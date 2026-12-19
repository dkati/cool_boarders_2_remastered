/* Software GPU: 1024x512 16-bit VRAM, the GP0 drawing commands and GP1 display
 * control, as the PS1 GPU does them. Commands arrive through gpu_gp0().
 * Everything is passed on to video.c, which draws it again for a better picture. */
#include "runtime.h"
#include "video.h"
#include "big_buffer.h"
#include "tracks.h"
#include "prize_boards.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

extern int rt_verbose;

u16 gpu_vram[512][1024];
const void *gpu_packet; /* the packet that is being sent */
static const WeatherLook *look; /* of the race's frame that is drawn; NULL = the game's own */
static int sky_over; /* the course has begun: the sky is drawn before it */
static int hazy; /* VIDEO_HAZY or VIDEO_SKY, of the polygon that is drawn */
int gpu_race_list; /* what is drawn now was made by a race for this frame: the course, not the riders' models */

/* ---- state ------------------------------------------------------------- */
static struct {
    /* drawing */
    int area_x0, area_y0, area_x1, area_y1; /* drawing area, inclusive */
    int off_x, off_y;                       /* drawing offset */
    u32 texpage;                            /* E1 */
    int tw_mask_x, tw_mask_y, tw_off_x, tw_off_y;
    int set_mask, check_mask;
    /* display */
    int disp_x, disp_y;
    int hrange0, hrange1, vrange0, vrange1;
    u32 disp_mode;
    int disp_enabled;
    /* command assembly */
    u32 cmd[16];
    int cmd_len, cmd_need;
    int polyline; /* collecting a polyline */
    /* CPU <-> VRAM transfers */
    int xfer; /* 0 none, 1 to VRAM, 2 from VRAM */
    int xfer_x, xfer_y, xfer_w, xfer_h, xfer_i, xfer_n;
    u32 gpuread;
} g;

/* ---- helpers ----------------------------------------------------------- */
static inline int sx11(u32 v)
{
    return (int)((v & 0x7FF) ^ 0x400) - 0x400;
}

static inline u16 rgb24to15(u32 c)
{
    return (u16)(((c >> 3) & 0x1F) | (((c >> 11) & 0x1F) << 5) | (((c >> 19) & 0x1F) << 10));
}

static inline u16 blend(u16 back, u16 front, int mode)
{
    int br = back & 31, bg = (back >> 5) & 31, bb = (back >> 10) & 31;
    int fr = front & 31, fg = (front >> 5) & 31, fb = (front >> 10) & 31;
    int r, gg, b;
    switch (mode) {
    case 0:
        r = (br + fr) >> 1, gg = (bg + fg) >> 1, b = (bb + fb) >> 1;
        break;
    case 1:
        r = br + fr, gg = bg + fg, b = bb + fb;
        break;
    case 2:
        r = br - fr, gg = bg - fg, b = bb - fb;
        break;
    default:
        r = br + (fr >> 2), gg = bg + (fg >> 2), b = bb + (fb >> 2);
        break;
    }
    r = r < 0 ? 0 : r > 31 ? 31 : r;
    gg = gg < 0 ? 0 : gg > 31 ? 31 : gg;
    b = b < 0 ? 0 : b > 31 ? 31 : b;
    return (u16)(r | gg << 5 | b << 10 | (front & 0x8000));
}

/* debugging: CB2_PROBE=x,y logs every primitive that draws on that VRAM pixel */
int gpu_probe_x = -1, gpu_probe_y = -1;
static const u32 *cur_cmd;
static int cur_len;

static int probe_y;
static void probe_hit(u16 old, u16 c, int semi, int semi_mode)
{
    fprintf(stderr, "probe: y%d %04X -> %04X semi %d/%d texpage %03X cmd", probe_y, old, c, semi, semi_mode,
            g.texpage);
    for (int i = 0; i < cur_len && i < 12; i++)
        fprintf(stderr, " %08X", cur_cmd[i]);
    fprintf(stderr, "\n");
}

static inline void plot(int x, int y, u16 c, int semi, int semi_mode)
{
    if (x < g.area_x0 || x > g.area_x1 || y < g.area_y0 || y > g.area_y1)
        return;
    u16 *p = &gpu_vram[y & 511][x & 1023];
    if (x == gpu_probe_x && (y & 255) == gpu_probe_y)
        probe_y = y, probe_hit(*p, c, semi, semi_mode);
    if (g.check_mask && (*p & 0x8000))
        return;
    if (semi)
        c = blend(*p, c, semi_mode);
    *p = c | (g.set_mask ? 0x8000 : 0);
}

/* texture lookup; returns 0 for the transparent texel */
static inline u16 texel(int u, int v, u32 tpage, int clut_x, int clut_y)
{
    int tx = (tpage & 15) * 64, ty = ((tpage >> 4) & 1) * 256;
    int depth = (tpage >> 7) & 3;
    u &= 255;
    v &= 255;
    u = (u & ~(g.tw_mask_x * 8)) | ((g.tw_off_x & g.tw_mask_x) * 8);
    v = (v & ~(g.tw_mask_y * 8)) | ((g.tw_off_y & g.tw_mask_y) * 8);
    if (depth == 0) {
        u16 w = gpu_vram[(ty + v) & 511][(tx + u / 4) & 1023];
        int idx = (w >> ((u & 3) * 4)) & 15;
        return gpu_vram[clut_y & 511][(clut_x + idx) & 1023];
    }
    if (depth == 1) {
        u16 w = gpu_vram[(ty + v) & 511][(tx + u / 2) & 1023];
        int idx = (w >> ((u & 1) * 8)) & 255;
        return gpu_vram[clut_y & 511][(clut_x + idx) & 1023];
    }
    return gpu_vram[(ty + v) & 511][(tx + u) & 1023];
}

static inline u16 modulate(u16 t, int r, int gg, int b)
{
    int tr = ((t & 31) * r) >> 7, tg = (((t >> 5) & 31) * gg) >> 7, tb = (((t >> 10) & 31) * b) >> 7;
    tr = tr > 31 ? 31 : tr;
    tg = tg > 31 ? 31 : tg;
    tb = tb > 31 ? 31 : tb;
    return (u16)(tr | tg << 5 | tb << 10 | (t & 0x8000));
}

/* ---- the same for video.c ------------------------------------------------- */
static VideoPrim video_prim(int textured, int raw, int semi, u32 tpage, int clut_x, int clut_y)
{
    u32 window = (u32)g.tw_mask_x | (u32)g.tw_mask_y << 5 | (u32)g.tw_off_x << 10 | (u32)g.tw_off_y << 15;
    return (VideoPrim){g.area_x0, g.area_y0, g.area_x1, g.area_y1, textured != 0, raw != 0, semi != 0, tpage,
                       (u32)(clut_x / 16) | (u32)clut_y << 6, window, 0, 0, 0, 0, 0};
}

/* Drawn between these corners, as far as the drawing area goes */
static void touched(int x0, int y0, int x1, int y1)
{
    x0 = x0 < g.area_x0 ? g.area_x0 : x0;
    y0 = y0 < g.area_y0 ? g.area_y0 : y0;
    x1 = x1 > g.area_x1 ? g.area_x1 : x1;
    y1 = y1 > g.area_y1 ? g.area_y1 : y1;
    if (x0 <= x1 && y0 <= y1)
        video_touch(x0, y0, x1 - x0 + 1, y1 - y0 + 1);
}

/* ---- soft snow spray and shadows -------------------------------------------
   The game marks a POLY_FT4 in the halves of its last two words that the PS1's GPU leaves alone: pad1 says what it
   is, pad2 is a sum over its corners and picture. What else comes into that memory later has another sum, so an old
   mark is not taken for a new one. Only video.c's picture is soft; graphics=ps1 stays as it was. */
static u16 soft_sum(u32 xy0, u32 clut_uv, u32 page_uv, u32 xy3, u32 mark)
{
    u32 h = 0x9E37u;
    const u32 all[5] = {xy0, clut_uv >> 16, page_uv >> 16, xy3, mark};
    for (int i = 0; i < 5; i++)
        h = (h ^ all[i]) * 0x01000193u, h ^= h >> 15;
    return (u16)(h | 1);
}

/* For src/ovl/shared/SnowSpray_Draw.c and Shadow_Draw.c: what (VIDEO_SOFT_SPRAY, _SHADOW) with a number
   0-255 (spray: how new the puff is) */
void port_soft(void *prim, int what, int n)
{
    u32 *w = prim; /* tag, colour, xy0, uv0 clut, xy1, uv1 page, xy2, uv2 pad1, xy3, uv3 pad2 */
    u32 mark = (u32)(what << 8 | (n & 255));
    w[7] = (w[7] & 0xFFFF) | mark << 16;
    w[9] = (w[9] & 0xFFFF) | (u32)soft_sum(w[2], w[3], w[5], w[8], mark) << 16;
}

int port_soft_on(void) /* are they soft: the modern picture is shown */
{
    return video_renders;
}

static int soft_of(const u32 *w) /* a quad with flat colour and a texture, as it comes to gpu_gp0 */
{
    u32 mark = w[6] >> 16, what = mark >> 8;
    if ((what != VIDEO_SOFT_SPRAY && what != VIDEO_SOFT_SHADOW) || w[8] >> 16 != soft_sum(w[1], w[2], w[4], w[7], mark))
        return 0;
    return (int)mark;
}

/* ---- triangles ----------------------------------------------------------- */
typedef struct {
    int x, y;
    int r, g, b;
    int u, v;
    float z;      /* depth for video.c, 0 = none */
    float fx, fy; /* x, y for video.c: exact, if the GTE made them */
    float dist;    /* and the distance, for textures in perspective; 1 = flat */
    int shape;     /* all corners are from the 3D maths */
} Vtx;

/* ---- the depth of a rider's faces -------------------------------------------
   The PS1 draws them in the order of the middle of each face, and so an arm can show through a jacket. libgs.c tells
   where the corners of each face are on the screen and how far away (gpu_note_depth); when libgpu.c sends that face
   (gpu_depth_for) and its corners are still there, video.c draws it with the depth test. */
enum { NOTES = 1 << 14 };
typedef struct {
    u32 at; /* the face's packet */
    u32 xy[4];
    float z[4];
} Note;
static Note *notes; /* NOTES of them, in big_buffer: not among the variables the GPU's links reach */
static int depth_now = -1; /* the note of the face that is being sent */

static u32 note_of(u32 packet)
{
    packet &= 0xFFFFFF;
    return (packet >> 2) * 0x9E3779B1u >> (32 - 14);
}

void gpu_note_depth(u32 packet, const u32 *xy, const u16 *z, int n)
{
    if (!video_renders)
        return;
    if (!notes)
        notes = big_buffer(NOTES * sizeof *notes);
    u32 i = note_of(packet);
    notes[i].at = packet & 0xFFFFFF;
    for (int k = 0; k < 4; k++) {
        notes[i].xy[k] = xy[k < n ? k : n - 1];
        /* 1/z changes evenly over the screen, z does not */
        notes[i].z[k] = 1 - 64.0f / ((float)z[k < n ? k : n - 1] + 64);
    }
}

void gpu_depth_for(u32 packet) /* ~0: none */
{
    u32 i = note_of(packet);
    depth_now = notes && packet != ~0u && notes[i].at == (packet & 0xFFFFFF) ? (int)i : -1;
}

static u16 sky_haze(u16 c) /* on the PS1's picture only the sky has the weather's haze */
{
    int out = 0;
    for (int i = 0; i < 3; i++)
        out |= (int)((float)(c >> i * 5 & 31) * (1 - look->sky) + look->haze[i] * 31 * look->sky + 0.5f) << i * 5;
    return (u16)(out | (c & 0x8000));
}

static u16 sky_dye(u16 c, int v) /* another time of day: the sky's own colours (v: how far down in its picture); video_shaders.h has the same */
{
    float t = powf((float)v / 255, 1.3f), l = 0.299f * (float)(c & 31) + 0.587f * (float)(c >> 5 & 31) + 0.114f * (float)(c >> 10 & 31);
    int out = c & 0x8000;
    for (int i = 0; i < 3; i++) {
        int k = (int)((look->top[i] + (look->low[i] - look->top[i]) * t) * (look->plain * 31 + look->by_light * l) + 0.5f);
        out |= (k > 31 ? 31 : k) << i * 5;
    }
    return (u16)out;
}

/* For Rider_DrawArrow.c: the arrow belongs to the panels, the weather leaves its colours alone (polygon) */
void port_weather_not(u32 *p, const u32 *to)
{
    for (; p < to; p += (p[0] >> 24) + 1)
        if ((p[0] >> 24) && (p[1] >> 24 & 0xE4) == 0x20)
            p[1] |= 1u << 24;
}

static void triangle(const Vtx *a, const Vtx *b, const Vtx *c, int textured, int raw, int gouraud,
                     int semi, u32 tpage, int clut_x, int clut_y, int soft, int depth)
{
    int semi_mode = (tpage >> 5) & 3;
    /* PS1 skips polygons bigger than 1023x511 */
    int minx = a->x, maxx = a->x, miny = a->y, maxy = a->y;
    if (b->x < minx) minx = b->x;
    if (c->x < minx) minx = c->x;
    if (b->x > maxx) maxx = b->x;
    if (c->x > maxx) maxx = c->x;
    if (b->y < miny) miny = b->y;
    if (c->y < miny) miny = c->y;
    if (b->y > maxy) maxy = b->y;
    if (c->y > maxy) maxy = c->y;
    if (maxx - minx >= 1024 || maxy - miny >= 512)
        return;
    s64 area = (s64)(b->x - a->x) * (c->y - a->y) - (s64)(c->x - a->x) * (b->y - a->y);
    if (area == 0)
        return;
    if (video_renders) {
        const Vtx *from[3] = {a, b, c};
        VideoPrim p = video_prim(textured, raw, semi, tpage, clut_x, clut_y);
        VideoVtx t[3];
        for (int i = 0; i < 3; i++) {
            const Vtx *s = from[gouraud ? i : 0];
            t[i] = (VideoVtx){from[i]->fx, from[i]->fy, from[i]->dist,
                              0xFF000000u | (u32)s->r | (u32)s->g << 8 | (u32)s->b << 16,
                              (float)from[i]->u, (float)from[i]->v, from[i]->z};
        }
        p.grow = gpu_race_list;
        p.weather = hazy;
        p.soft = soft;
        p.depth = depth;
        p.shape = a->shape;
        video_triangle(t, &p);
    }
    if (area < 0) { /* make it counter-clockwise */
        const Vtx *t = b;
        b = c;
        c = t;
        area = -area;
    }
    if (minx < g.area_x0) minx = g.area_x0;
    if (miny < g.area_y0) miny = g.area_y0;
    if (maxx > g.area_x1 + 1) maxx = g.area_x1 + 1;
    if (maxy > g.area_y1 + 1) maxy = g.area_y1 + 1;

    /* edge functions; top-left rule: right and bottom edges are not drawn */
    const Vtx *v[3] = {a, b, c};
    for (int y = miny; y < maxy; y++) {
        for (int x = minx; x < maxx; x++) {
            s64 w[3];
            int inside = 1;
            for (int e = 0; e < 3 && inside; e++) {
                const Vtx *p = v[(e + 1) % 3], *q = v[(e + 2) % 3];
                w[e] = (s64)(q->x - p->x) * (y - p->y) - (s64)(q->y - p->y) * (x - p->x);
                int dy = q->y - p->y, dx = q->x - p->x;
                int topleft = dy < 0 || (dy == 0 && dx > 0);
                if (w[e] < 0 || (w[e] == 0 && !topleft))
                    inside = 0;
            }
            if (!inside)
                continue;
            int r = a->r, gg = a->g, bb = a->b;
            if (gouraud) {
                r = (int)((w[0] * a->r + w[1] * b->r + w[2] * c->r) / area);
                gg = (int)((w[0] * a->g + w[1] * b->g + w[2] * c->g) / area);
                bb = (int)((w[0] * a->b + w[1] * b->b + w[2] * c->b) / area);
            }
            u16 col;
            if (textured) {
                int u = (int)((w[0] * a->u + w[1] * b->u + w[2] * c->u) / area);
                int tv = (int)((w[0] * a->v + w[1] * b->v + w[2] * c->v) / area);
                u16 t = texel(u, tv, tpage, clut_x, clut_y);
                if (t == 0)
                    continue;
                col = raw ? t : modulate(t, r, gg, bb);
                if (hazy == VIDEO_SKY && look->dyed)
                    col = sky_dye(t, tv);
                if (hazy == VIDEO_SKY)
                    col = sky_haze(col);
                plot(x, y, col, semi && (t & 0x8000), semi_mode);
            } else {
                col = (u16)((r >> 3) | ((gg >> 3) << 5) | ((bb >> 3) << 10));
                if (hazy == VIDEO_SKY && look->dyed)
                    col = sky_dye(col, 0);
                if (hazy == VIDEO_SKY)
                    col = sky_haze(col);
                plot(x, y, col, semi, semi_mode);
            }
        }
    }
    touched(minx, miny, maxx, maxy);
}

/* A flake of snow or a drop of rain: soft and round at its ends; on the PS1's picture a line, half see-through */
static void flake(const Flake *f)
{
    float x0 = f->x0 + (float)g.off_x, y0 = f->y0 + (float)g.off_y, x1 = f->x1 + (float)g.off_x, y1 = f->y1 + (float)g.off_y;
    float dx = x1 - x0, dy = y1 - y0, len = sqrtf(dx * dx + dy * dy);
    if (video_renders) {
        float h = f->half, ax = len > 0.01f ? dx / len : 0, ay = len > 0.01f ? dy / len : 1, l = len / h;
        u32 c = (f->colour & 0xFFFFFF) | (u32)(f->alpha * 255) << 24;
        VideoPrim p = video_prim(0, 0, 1, 0, 0, 0);
        VideoVtx q[4];
        for (int i = 0; i < 4; i++) {
            float along = i & 2 ? len + h : -h, side = i & 1 ? h : -h;
            q[i] = (VideoVtx){x0 + ax * along - ay * side, y0 + ay * along + ax * side, 1, c, along / h, side / h, 0};
        }
        p.window = (u32)(l < 4000 ? l * 256 : 4000 * 256);
        p.weather = VIDEO_FLAKE;
        video_quad(q, &p);
    }
    int n = (int)(fabsf(dx) > fabsf(dy) ? fabsf(dx) : fabsf(dy)) + 1, wide = f->half > 1.2f;
    if (f->alpha < 0.25f)
        return;
    if (f->half > 4) { /* the sun, the moon */
        for (int y = (int)-f->half; y <= f->half; y++)
            for (int x = (int)-f->half; x <= f->half; x++)
                if ((float)(x * x + y * y) <= f->half * f->half * (f->alpha < 0.8f ? 0.2f : 0.6f))
                    plot((int)x0 + x, (int)y0 + y, rgb24to15(f->colour), f->alpha < 0.8f, 0);
        return;
    }
    for (int i = 0; i < n && n < 512; i++)
        for (int k = 0; k <= wide; k++)
            plot((int)(x0 + dx * (float)i / (float)n) + k, (int)(y0 + dy * (float)i / (float)n), rgb24to15(f->colour), f->alpha < 0.8f, 0);
}

static int tinted(int c, int i)
{
    c = (int)((float)c * (gpu_race_list ? look->tint : look->rider)[i] + 0.5f);
    return c > 255 ? 255 : c;
}

/* A stretch of a board's track: a groove across it, deepest along its middle; on the PS1's picture flat */
static void track(const Track *t)
{
    u32 c = 0;
    for (int i = 0; i < 3; i++) {
        int k = (int)(t->colour >> i * 8 & 255);
        c |= (u32)(look ? tinted(k, i) : k) << i * 8;
    }
    if (video_renders) {
        VideoPrim p = video_prim(0, 0, 1, 0, 0, 0);
        VideoVtx q[4];
        for (int i = 0; i < 4; i++)
            q[i] = (VideoVtx){t->x[i] + (float)g.off_x, t->y[i] + (float)g.off_y, t->z[i], c | (u32)(t->alpha * 255) << 24, t->colour ? 1 : 0, i & 1 ? 1 : -1, 0};
        p.weather = VIDEO_TRACK;
        p.shape = 1;
        video_quad(q, &p);
    }
    if (t->alpha < 0.3f)
        return;
    Vtx v[4];
    memset(v, 0, sizeof v);
    u32 flat = t->colour ? c : 0x101820; /* that is taken away from the snow */
    for (int i = 0; i < 4; i++)
        v[i].x = sx11(t->xy[i]) + g.off_x, v[i].y = sx11(t->xy[i] >> 16) + g.off_y,
        v[i].r = flat & 255, v[i].g = flat >> 8 & 255, v[i].b = flat >> 16 & 255;
    int renders = video_renders;
    video_renders = 0; /* it has been drawn there */
    triangle(&v[0], &v[1], &v[2], 0, 0, 0, 1, t->colour ? 0 : 2 << 5, 0, 0, 0, 0);
    triangle(&v[1], &v[2], &v[3], 0, 0, 0, 1, t->colour ? 0 : 2 << 5, 0, 0, 0, 0);
    video_renders = renders;
}

static void polygon(const u32 *w)
{
    u32 op = w[0] >> 24;
    int gouraud = op & 0x10, quad = op & 0x08, textured = op & 0x04, semi = op & 0x02, raw = op & 0x01;
    int n = quad ? 4 : 3;
    Vtx v[4];
    int k = 0, exact = 0;
    u32 xys[4];
    u32 tpage = g.texpage;
    int clut_x = 0, clut_y = 0;
    for (int i = 0; i < n; i++) {
        u32 col = (i == 0 || !gouraud) ? w[0] : w[k++];
        if (i == 0)
            k = 1;
        u32 xy = w[k++];
        v[i].r = col & 255;
        v[i].g = (col >> 8) & 255;
        v[i].b = (col >> 16) & 255;
        v[i].x = sx11(xy) + g.off_x;
        v[i].y = sx11(xy >> 16) + g.off_y;
        v[i].fx = (float)v[i].x, v[i].fy = (float)v[i].y;
        xys[i] = xy;
        v[i].u = v[i].v = 0;
        v[i].z = depth_now >= 0 && notes[depth_now].xy[i] == xy ? notes[depth_now].z[i] : -1;
        if (textured) {
            u32 uv = w[k++];
            v[i].u = uv & 255;
            v[i].v = (uv >> 8) & 255;
            if (i == 0) {
                clut_x = ((uv >> 16) & 63) * 16;
                clut_y = (uv >> 22) & 511;
            } else if (i == 1) {
                tpage = (uv >> 16) & 0x9FF;
                g.texpage = (g.texpage & ~0x9FFu) | tpage;
            }
        }
    }
    float fx[4], fy[4], dist[4];
    if ((video_renders || look) && gte_exact_polygon(n, xys, fx, fy, dist)) {
        exact = n;
        for (int i = 0; i < n; i++)
            v[i].fx = fx[i], v[i].fy = fy[i], v[i].dist = dist[i];
    }
    for (int i = 0; i < n; i++) { /* exact only if all corners are from the 3D maths: not pictures and menus */
        v[i].shape = exact == n;
        if (exact == n)
            v[i].fx += (float)g.off_x, v[i].fy += (float)g.off_y;
        else
            v[i].fx = (float)v[i].x, v[i].fy = (float)v[i].y, v[i].dist = 1;
    }
    int soft = quad && textured && !gouraud ? soft_of(w) : 0;
    int glows = textured && exact == n && !gpu_race_list && clut_x == 768 && (clut_y == 0x1EF || clut_y == 0x1F6) &&
                prize_board_glows(&gpu_vram[clut_y][clut_x]); /* a neon board: as bright in the dark */
    for (int i = 0; i < n && glows; i++)
        v[i].r = v[i].g = v[i].b = 160;
    int sky = textured ? clut_y == 511 && clut_x == 768 : raw && !sky_over; /* Sky_Draw.c; after it raw is the arrow's */
    if (look && !glows && exact == n && soft >> 8 != VIDEO_SOFT_SHADOW && (textured || !raw || sky)) { /* the light of the weather */
        sky_over |= !sky;
        for (int i = 0; i < n; i++) {
            if (textured && raw)
                v[i].r = v[i].g = v[i].b = 128;
            if (!(sky && look->dyed) && !(soft && video_renders)) /* (the spray gets its light in the shader) */
                v[i].r = tinted(v[i].r, 0), v[i].g = tinted(v[i].g, 1), v[i].b = tinted(v[i].b, 2);
        }
        hazy = sky ? VIDEO_SKY : VIDEO_HAZY;
        raw = 0;
    }
    int depth = 1;
    for (int i = 0; i < n; i++)
        depth &= v[i].z >= 0;
    for (int i = 0; i < n; i++)
        v[i].z = depth ? v[i].z : 0;
    triangle(&v[0], &v[1], &v[2], textured, raw, gouraud, semi, tpage, clut_x, clut_y, soft, depth);
    if (quad)
        triangle(&v[1], &v[2], &v[3], textured, raw, gouraud, semi, tpage, clut_x, clut_y, soft, depth);
    hazy = 0;
}

/* ---- lines and rectangles -------------------------------------------------- */
static void line(int x0, int y0, u32 c0, int x1, int y1, u32 c1, int gouraud, int semi)
{
    int dx = abs(x1 - x0), dy = abs(y1 - y0);
    int n = dx > dy ? dx : dy;
    if (dx >= 1024 || dy >= 512)
        return;
    if (video_renders) { /* as a strip one pixel wide, from the left or the top */
        int wide = dx >= dy, turn = wide ? x1 < x0 : y1 < y0;
        float xa = (float)(turn ? x1 : x0), ya = (float)(turn ? y1 : y0);
        float xb = (float)(turn ? x0 : x1) + (float)wide, yb = (float)(turn ? y0 : y1) + (float)!wide;
        u32 ca = 0xFF000000u | (turn && gouraud ? c1 : c0), cb = 0xFF000000u | (turn || !gouraud ? c0 : c1);
        VideoPrim p = video_prim(0, 0, semi, g.texpage, 0, 0);
        VideoVtx q[4] = {{xa, ya, 1, ca, 0, 0, 0}, {xb, yb, 1, cb, 0, 0, 0},
                         {xa + (float)!wide, ya + (float)wide, 1, ca, 0, 0, 0}, {xb + (float)!wide, yb + (float)wide, 1, cb, 0, 0, 0}};
        video_quad(q, &p);
        touched(x0 < x1 ? x0 : x1, y0 < y1 ? y0 : y1, x0 > x1 ? x0 : x1, y0 > y1 ? y0 : y1);
    }
    for (int i = 0; i <= n; i++) {
        int x = n ? x0 + (x1 - x0) * i / n : x0;
        int y = n ? y0 + (y1 - y0) * i / n : y0;
        u32 c = c0;
        if (gouraud && n) {
            int r = (int)(c0 & 255) + ((int)(c1 & 255) - (int)(c0 & 255)) * i / n;
            int gg = (int)((c0 >> 8) & 255) + ((int)((c1 >> 8) & 255) - (int)((c0 >> 8) & 255)) * i / n;
            int b = (int)((c0 >> 16) & 255) + ((int)((c1 >> 16) & 255) - (int)((c0 >> 16) & 255)) * i / n;
            c = (u32)(r | gg << 8 | b << 16);
        }
        plot(x, y, rgb24to15(c), semi, (g.texpage >> 5) & 3);
    }
}

static void rect(const u32 *w)
{
    u32 op = w[0] >> 24;
    int textured = op & 0x04, semi = op & 0x02, raw = op & 0x01;
    int size = (op >> 3) & 3;
    int k = 1;
    u32 xy = w[k++];
    int x0 = sx11(xy) + g.off_x, y0 = sx11(xy >> 16) + g.off_y;
    int u0 = 0, v0 = 0, clut_x = 0, clut_y = 0;
    if (textured) {
        u32 uv = w[k++];
        u0 = uv & 255;
        v0 = (uv >> 8) & 255;
        clut_x = ((uv >> 16) & 63) * 16;
        clut_y = (uv >> 22) & 511;
    }
    int ww, hh;
    if (size == 0) {
        u32 wh = w[k++];
        ww = wh & 0x3FF;
        hh = (wh >> 16) & 0x1FF;
    } else {
        ww = hh = size == 1 ? 1 : size == 2 ? 8 : 16;
    }
    int r = w[0] & 255, gg = (w[0] >> 8) & 255, b = (w[0] >> 16) & 255;
    int semi_mode = (g.texpage >> 5) & 3;
    int flip_x = (g.texpage >> 12) & 1, flip_y = (g.texpage >> 13) & 1;
    if (video_renders) {
        VideoPrim p = video_prim(textured, raw, semi, g.texpage, clut_x, clut_y);
        float xa = (float)x0, xb = (float)(x0 + ww), ya = (float)y0, yb = (float)(y0 + hh);
        /* mirrored: from the far side of the first texel, but still in it */
        float ua = (float)u0 + (flip_x ? 1 - 1 / 256.0f : 0), va = (float)v0 + (flip_y ? 1 - 1 / 256.0f : 0);
        float ub = ua + (float)(flip_x ? -ww : ww), vb = va + (float)(flip_y ? -hh : hh);
        u32 c = w[0] | 0xFF000000u;
        VideoVtx q[4] = {{xa, ya, 1, c, ua, va, 0}, {xb, ya, 1, c, ub, va, 0}, {xa, yb, 1, c, ua, vb, 0}, {xb, yb, 1, c, ub, vb, 0}};
        video_quad(q, &p);
        touched(x0, y0, x0 + ww - 1, y0 + hh - 1);
    }
    for (int y = 0; y < hh; y++) {
        for (int x = 0; x < ww; x++) {
            if (textured) {
                int u = flip_x ? u0 - x : u0 + x, v = flip_y ? v0 - y : v0 + y;
                u16 t = texel(u, v, g.texpage, clut_x, clut_y);
                if (t == 0)
                    continue;
                plot(x0 + x, y0 + y, raw ? t : modulate(t, r, gg, b), semi && (t & 0x8000), semi_mode);
            } else {
                plot(x0 + x, y0 + y, rgb24to15(w[0]), semi, semi_mode);
            }
        }
    }
}

/* ---- GP0 ------------------------------------------------------------------- */
static int cmd_words(u32 w)
{
    u32 op = w >> 24;
    if (op >= 0x20 && op < 0x40) {
        int n = (op & 8) ? 4 : 3;
        int per = 1 + ((op & 4) ? 1 : 0) + ((op & 0x10) ? 1 : 0);
        return 1 + n * per - ((op & 0x10) ? 1 : 0);
    }
    if (op >= 0x40 && op < 0x60) {
        if (op & 8)
            return -1; /* polyline: until the terminator */
        return (op & 0x10) ? 4 : 3;
    }
    if (op >= 0x60 && op < 0x80)
        return 2 + ((op & 4) ? 1 : 0) + (((op >> 3) & 3) == 0 ? 1 : 0);
    if (op == 0x02)
        return 3;
    if (op >= 0x80 && op < 0xA0)
        return 4;
    if (op >= 0xA0 && op < 0xE0)
        return 3;
    return 1;
}

static void execute(const u32 *w, int n)
{
    u32 op = w[0] >> 24;
    cur_cmd = w;
    cur_len = n;
    if (gpu_probe_x >= 0 && (op == 0x02 || (op >= 0x80 && op < 0xE0)))
        fprintf(stderr, "probe: op %08X %08X %08X %08X\n", w[0], n > 1 ? w[1] : 0,
                n > 2 ? w[2] : 0, n > 3 ? w[3] : 0);
    if (op == 0x02) { /* fill rectangle (ignores drawing area and mask) */
        int x = w[1] & 0x3F0, y = (w[1] >> 16) & 0x1FF;
        int ww = ((w[2] & 0x3FF) + 15) & ~15, hh = (w[2] >> 16) & 0x1FF;
        u32 rgb = w[0] & 0xFFFFFF;
        if (look) { /* what is behind the course: dark at night too */
            rgb = 0;
            for (int i = 0; i < 3; i++)
                rgb |= (u32)fminf((float)(w[0] >> i * 8 & 255) * look->tint[i], 255) << i * 8;
        }
        u16 c = rgb24to15(rgb);
        for (int j = 0; j < hh; j++)
            for (int i = 0; i < ww; i++)
                gpu_vram[(y + j) & 511][(x + i) & 1023] = c;
        video_touch(x, y, ww, hh);
        video_fill(x, y, ww, hh, rgb | 0xFF000000u);
    } else if (op >= 0x20 && op < 0x40) {
        if (op == FLAKE_CODE && gpu_race_list && ((const Flake *)gpu_packet)->mark == FLAKE_MARK)
            flake(gpu_packet);
        else if (op == TRACK_CODE && gpu_race_list && ((const Track *)gpu_packet)->mark == TRACK_MARK)
            track(gpu_packet);
        else
            polygon(w);
    } else if (op >= 0x40 && op < 0x60) { /* lines: (colour,) point pairs */
        int gouraud = op & 0x10, semi = op & 2;
        u32 c0 = w[0];
        int x0 = sx11(w[1]) + g.off_x, y0 = sx11(w[1] >> 16) + g.off_y;
        int k = 2;
        while (k < n) {
            u32 c1 = w[0], xy;
            if (gouraud) {
                if (k + 1 >= n)
                    break;
                c1 = w[k];
                xy = w[k + 1];
                k += 2;
            } else {
                xy = w[k];
                k += 1;
            }
            int x1 = sx11(xy) + g.off_x, y1 = sx11(xy >> 16) + g.off_y;
            line(x0, y0, c0, x1, y1, c1, gouraud, semi);
            x0 = x1;
            y0 = y1;
            c0 = c1;
        }
    } else if (op >= 0x60 && op < 0x80) {
        rect(w);
    } else if (op >= 0x80 && op < 0xA0) { /* VRAM -> VRAM copy */
        int sx = w[1] & 0x3FF, sy = (w[1] >> 16) & 0x1FF, dx = w[2] & 0x3FF, dy = (w[2] >> 16) & 0x1FF;
        int ww = ((w[3] - 1) & 0x3FF) + 1, hh = (((w[3] >> 16) - 1) & 0x1FF) + 1;
        static u16 *tmp;
        if (!tmp)
            tmp = big_buffer(512 * 1024 * sizeof *tmp);
        for (int j = 0; j < hh; j++)
            for (int i = 0; i < ww; i++)
                tmp[j * ww + i] = gpu_vram[(sy + j) & 511][(sx + i) & 1023];
        for (int j = 0; j < hh; j++)
            for (int i = 0; i < ww; i++)
                gpu_vram[(dy + j) & 511][(dx + i) & 1023] = tmp[j * ww + i];
        video_touch(dx, dy, ww, hh);
        video_copied(sx, sy, dx, dy, ww, hh);
    } else if (op >= 0xA0 && op < 0xE0) { /* CPU <-> VRAM: data follows / is read */
        g.xfer_x = w[1] & 0x3FF;
        g.xfer_y = (w[1] >> 16) & 0x1FF;
        g.xfer_w = ((w[2] - 1) & 0x3FF) + 1;
        g.xfer_h = (((w[2] >> 16) - 1) & 0x1FF) + 1;
        g.xfer_i = 0;
        g.xfer_n = g.xfer_w * g.xfer_h;
        g.xfer = op < 0xC0 ? 1 : 2;
    } else {
        switch (op) {
        case 0xE1:
            g.texpage = w[0] & 0x3FFF;
            break;
        case 0xE2:
            g.tw_mask_x = w[0] & 31;
            g.tw_mask_y = (w[0] >> 5) & 31;
            g.tw_off_x = (w[0] >> 10) & 31;
            g.tw_off_y = (w[0] >> 15) & 31;
            break;
        case 0xE3:
            g.area_x0 = w[0] & 0x3FF;
            g.area_y0 = (w[0] >> 10) & 0x1FF;
            break;
        case 0xE4:
            g.area_x1 = w[0] & 0x3FF;
            g.area_y1 = (w[0] >> 10) & 0x1FF;
            break;
        case 0xE5:
            g.off_x = sx11(w[0]);
            g.off_y = sx11(w[0] >> 11);
            break;
        case 0xE6:
            g.set_mask = w[0] & 1;
            g.check_mask = (w[0] >> 1) & 1;
            break;
        default: /* nop, cache clear, interrupt request */
            break;
        }
    }
}

void gpu_gp0(u32 w)
{
    if (g.xfer == 1) { /* pixels for a CPU -> VRAM transfer */
        for (int h = 0; h < 2 && g.xfer_i < g.xfer_n; h++, g.xfer_i++) {
            int x = g.xfer_x + g.xfer_i % g.xfer_w, y = g.xfer_y + g.xfer_i / g.xfer_w;
            u16 p = (u16)(w >> (h * 16));
            u16 *d = &gpu_vram[y & 511][x & 1023];
            if (!(g.check_mask && (*d & 0x8000)))
                *d = p | (g.set_mask ? 0x8000 : 0);
        }
        if (g.xfer_i >= g.xfer_n) {
            g.xfer = 0;
            video_touch(g.xfer_x, g.xfer_y, g.xfer_w, g.xfer_h);
            video_loaded(g.xfer_x, g.xfer_y, g.xfer_w, g.xfer_h);
        }
        return;
    }
    if (g.polyline) {
        if ((w & 0xF000F000) == 0x50005000 && g.cmd_len >= 3) {
            execute(g.cmd, g.cmd_len);
            g.polyline = 0;
            g.cmd_len = 0;
            return;
        }
        if (g.cmd_len < 16)
            g.cmd[g.cmd_len++] = w;
        if (g.cmd_len == 16) { /* draw what we have, keep the last point */
            execute(g.cmd, g.cmd_len);
            int keep = (g.cmd[0] >> 24) & 0x10 ? 2 : 1;
            u32 first = g.cmd[0];
            memmove(g.cmd + 1, g.cmd + 16 - keep, keep * 4);
            g.cmd[0] = first;
            g.cmd_len = 1 + keep;
        }
        return;
    }
    if (g.cmd_len == 0) {
        int n = cmd_words(w);
        g.cmd[0] = w;
        g.cmd_len = 1;
        if (n == -1) {
            g.polyline = 1;
            return;
        }
        g.cmd_need = n;
    } else {
        g.cmd[g.cmd_len++] = w;
    }
    if (g.cmd_len >= g.cmd_need) {
        execute(g.cmd, g.cmd_len);
        g.cmd_len = 0;
    }
}

/* ---- the panels at the edges of the wide picture -------------------------------
   The game draws its panels (time, record, speed) for a screen 320 wide. In the wide picture of a race a panel on the
   left goes as far to the left as the picture is wider, one on the right as far to the right; what lies across the
   middle stays. A panel is the primitives one after another that touch or nearly touch. */
static int xy_at(const u32 *c, int n, int *at) /* the words with corners of a GPU command; returns how many */
{
    u32 op = c[0] >> 24;
    int k = 0;
    if (op >= 0x20 && op < 0x40) {
        int gouraud = op & 0x10, corners = op & 8 ? 4 : 3, textured = op & 4, w = 1;
        for (int i = 0; i < corners; i++) {
            if (gouraud && i)
                w++;
            at[k++] = w++;
            if (textured)
                w++;
        }
    } else if (op >= 0x40 && op < 0x60) {
        int gouraud = op & 0x10;
        for (int w = 1; w < n && k < 32; w += gouraud ? 2 : 1) { /* a polyline ends with 5xxx5xxx */
            if (w > 2 && ((c[w] & 0xF000F000) == 0x50005000 || (gouraud && (c[w - 1] & 0xF000F000) == 0x50005000)))
                break;
            at[k++] = w;
        }
    } else if (op >= 0x60 && op < 0x80) {
        at[k++] = 1;
    }
    for (int i = 0; i < k; i++)
        if (at[i] >= n)
            return i;
    return k;
}

void port_hud_wide(void *from, void *to)
{
    enum { MOST = 2048, NEAR = 12 };
    typedef struct { u32 *c; int n, x0, y0, x1, y1; } Seen;
    static Seen *at; /* MOST of them, in big_buffer: not among the variables the GPU's links reach */
    int room = port_side_room(), count = 0, log = getenv("CB2_HUDLOG") != NULL;
    if (!room)
        return;
    if (!at)
        at = big_buffer(MOST * sizeof *at);
    for (u32 *p = from; p < (u32 *)to && count < MOST;) {
        int n = (int)(p[0] >> 24), w[32], k = n ? xy_at(p + 1, n, w) : 0;
        if (k) {
            int x0 = 9999, y0 = 9999, x1 = -9999, y1 = -9999;
            for (int i = 0; i < k; i++) {
                int x = sx11(p[1 + w[i]]), y = sx11(p[1 + w[i]] >> 16);
                x0 = x < x0 ? x : x0, x1 = x > x1 ? x : x1, y0 = y < y0 ? y : y0, y1 = y > y1 ? y : y1;
            }
            if ((p[1] >> 24) >= 0x60 && (p[1] >> 24) < 0x80) { /* a rectangle: its size */
                u32 op = p[1] >> 24, size = op >> 3 & 3, wh = size ? 0 : p[1 + 2 + ((op & 4) ? 1 : 0)];
                x1 += size == 1 ? 1 : size == 2 ? 8 : size == 3 ? 16 : (int)(wh & 0x3FF);
                y1 += size == 1 ? 1 : size == 2 ? 8 : size == 3 ? 16 : (int)(wh >> 16 & 0x1FF);
            }
            at[count++] = (Seen){p + 1, n, x0, y0, x1, y1};
        }
        p += n + 1;
    }
    for (int i = 0; i < count;) { /* a panel: from i to j */
        int x0 = at[i].x0, y0 = at[i].y0, x1 = at[i].x1, y1 = at[i].y1, j = i + 1;
        while (j < count && at[j].x0 <= x1 + NEAR && at[j].x1 >= x0 - NEAR && at[j].y0 <= y1 + NEAR && at[j].y1 >= y0 - NEAR) {
            x0 = at[j].x0 < x0 ? at[j].x0 : x0, x1 = at[j].x1 > x1 ? at[j].x1 : x1;
            y0 = at[j].y0 < y0 ? at[j].y0 : y0, y1 = at[j].y1 > y1 ? at[j].y1 : y1;
            j++;
        }
        int dx = x1 < 0 ? -room : x0 > 0 ? room : 0; /* the middle of the screen is 0 */
        if (log)
            fprintf(stderr, "hud: %d primitives %d,%d - %d,%d: %+d\n", j - i, x0, y0, x1, y1, dx);
        for (; dx && i < j; i++) {
            int w[32], k = xy_at(at[i].c, at[i].n, w);
            for (int m = 0; m < k; m++) {
                u32 *c = &at[i].c[w[m]];
                *c = (*c & 0xFFFF0000u) | (u32)(u16)(sx11(*c) + dx);
            }
        }
        i = j;
    }
}

/* ---- direct calls for libgpu.c -------------------------------------------- */
void gpu_reset(void)
{
    memset(&g, 0, sizeof g);
    g.area_x1 = 1023;
    g.area_y1 = 511;
    g.disp_mode = 1; /* 320 wide */
}

void gpu_show(int on)
{
    g.disp_enabled = on;
}

void gpu_set_display(int x, int y, int mode)
{
    g.disp_x = x & 0x3FE;
    g.disp_y = y & 0x1FF;
    g.disp_mode = (u32)mode;
    look = NULL;
    video_frame_done();
}

/* For src/ovl/shared/Race_DrawFrame.c: the frame of a race that comes now is drawn wider than the
   PS1's screen, if the window is */
void port_wide_frame(void)
{
    look = weather_look();
    sky_over = 0;
    video_wide(g.area_y0);
    video_weather(look);
}

void gpu_fill(int x, int y, int w, int h, u32 rgb)
{
    u16 c = rgb24to15(rgb);
    for (int j = 0; j < h && y + j < 512; j++)
        for (int i = 0; i < w && x + i < 1024; i++)
            if (y + j >= 0 && x + i >= 0)
                gpu_vram[y + j][x + i] = c;
    video_touch(x, y, w, h);
    video_fill(x, y, w, h, rgb | 0xFF000000u);
}

void gpu_load(int x, int y, int w, int h, const u16 *p)
{
    for (int j = 0; j < h; j++)
        for (int i = 0; i < w; i++, p++) {
            u16 *d = &gpu_vram[(y + j) & 511][(x + i) & 1023];
            if (!(g.check_mask && (*d & 0x8000)))
                *d = *p | (g.set_mask ? 0x8000 : 0);
        }
    video_touch(x, y, w, h);
    video_loaded(x, y, w, h);
}

void gpu_store(int x, int y, int w, int h, u16 *p)
{
    for (int j = 0; j < h; j++)
        for (int i = 0; i < w; i++)
            *p++ = gpu_vram[(y + j) & 511][(x + i) & 1023];
}

/* the picture as 32-bit pixels for the window; returns width and height */
void gpu_display(u32 *out, int *w, int *h)
{
    static const int widths[4] = {256, 320, 512, 640};
    int ww = (g.disp_mode & 0x40) ? 368 : widths[g.disp_mode & 3];
    int hh = ((g.disp_mode & 4) && (g.disp_mode & 0x20)) ? 480 : 240;
    *w = ww;
    *h = hh;
    if (!g.disp_enabled) {
        memset(out, 0, (size_t)ww * hh * 4);
        return;
    }
    for (int y = 0; y < hh; y++) {
        int vy = (g.disp_y + y) & 511;
        if (g.disp_mode & 0x10) { /* 24-bit colour (movies) */
            const u8 *row = (const u8 *)gpu_vram[vy];
            for (int x = 0; x < ww; x++) {
                int o = (g.disp_x * 2 + x * 3) & 2047;
                out[y * ww + x] = (u32)row[o] << 16 | (u32)row[(o + 1) & 2047] << 8 | row[(o + 2) & 2047];
            }
        } else {
            for (int x = 0; x < ww; x++) {
                u16 p = gpu_vram[vy][(g.disp_x + x) & 1023];
                u32 r = (p & 31) << 3, gg = ((p >> 5) & 31) << 3, b = ((p >> 10) & 31) << 3;
                out[y * ww + x] = r << 16 | gg << 8 | b;
            }
        }
    }
}

/* Show it in the window through video.c; out as from gpu_display */
void gpu_present(const u32 *out, int w, int h)
{
    int from_video = video_renders && g.disp_enabled && !(g.disp_mode & 0x10);
    video_show(g.disp_x, g.disp_y, w, h, from_video ? NULL : out);
}

void gpu_debug(void)
{
    fprintf(stderr, "gpu: display %s at %d,%d mode %02X, draw area %d,%d-%d,%d offset %d,%d\n",
            g.disp_enabled ? "on" : "off", g.disp_x, g.disp_y, g.disp_mode, g.area_x0, g.area_y0,
            g.area_x1, g.area_y1, g.off_x, g.off_y);
    if (getenv("CB2_VRAM")) { /* raw 1024x512 16-bit dump for inspection */
        FILE *f = fopen(getenv("CB2_VRAM"), "wb");
        if (f) {
            fwrite(gpu_vram, sizeof gpu_vram, 1, f);
            fclose(f);
        }
    }
}
