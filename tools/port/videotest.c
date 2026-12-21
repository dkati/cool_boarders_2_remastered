/* Compares the two renderers: random primitives go to gpu.c, which draws them itself and passes them
 * on to video.c; at the PS1's size both pictures must be the same. Built by videotest.sh.
 *   videotest ROUNDS [warp]      warp = Windows' software renderer instead of the graphics card
 * Then it draws a test picture and saves it as build/videotest/NAME.bmp, to look at. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include "../../port/video.h"

int rt_verbose;
extern u16 gpu_vram[512][1024];
void gpu_gp0(u32 w);
void gpu_reset(void);
void gpu_show(int on);
void gpu_set_display(int x, int y, int mode);
void gpu_fill(int x, int y, int w, int h, u32 rgb);
void gpu_load(int x, int y, int w, int h, const u16 *p);
void gpu_display(u32 *out, int *w, int *h);
void port_wide_frame(void);
void gpu_present(const u32 *out, int w, int h);

static u32 seed = 1;
static u32 rnd(void)
{
    seed ^= seed << 13;
    seed ^= seed >> 17;
    return seed ^= seed << 5;
}
static int range(int a, int b) { return a + (int)(rnd() % (u32)(b - a + 1)); }

static u32 xy(int x, int y) { return (u32)(x & 0xFFFF) | (u32)y << 16; }

static void area(int x, int y, int w, int h)
{
    gpu_gp0(0xE3000000 | (u32)y << 10 | (u32)x);
    gpu_gp0(0xE4000000 | (u32)(y + h - 1) << 10 | (u32)(x + w - 1));
    gpu_gp0(0xE5000000 | (u32)(y + h / 2) << 11 | (u32)(x + w / 2));
}

static u32 out[640 * 480 * 144], plain[640 * 480];

static void bmp(const char *path, const u32 *p, int w, int h, int swap)
{
    FILE *f = fopen(path, "wb");
    BITMAPFILEHEADER a = {0x4D42, 54 + (DWORD)(w * h * 4), 0, 0, 54};
    BITMAPINFOHEADER b = {40, w, -h, 1, 32, 0, 0, 0, 0, 0, 0};
    fwrite(&a, 14, 1, f);
    fwrite(&b, 40, 1, f);
    for (int i = 0; i < w * h; i++) {
        u32 c = p[i];
        if (swap)
            c = (c & 0xFF00FF00) | (c & 255) << 16 | (c >> 16 & 255);
        fwrite(&c, 4, 1, f);
    }
    fclose(f);
}

enum { KINDS = 8 };
static const char *const names[KINDS] = {"flat", "shaded", "textured", "textured shaded", "line", "block", "sprite", "copies, loads"};

static void textures(void) /* the right side of VRAM, where the game has them */
{
    static u16 p[512 * 640];
    for (int i = 0; i < 512 * 640; i++)
        p[i] = rnd() % 5 ? (u16)rnd() : 0;
    gpu_load(384, 0, 640, 512, p);
}

static void primitive(int kind)
{
    int quad = (int)(rnd() & 1), semi = rnd() % 3 == 0, raw = rnd() % 4 == 0;
    u32 depth = rnd() % 3; /* no texture may go on at the left side, into the picture */
    u32 page = (u32)range(6, depth == 2 ? 12 : depth == 1 ? 14 : 15) | (rnd() & 1) << 4 | (rnd() & 3) << 5;
    page |= depth << 7;
    u32 clut = (u32)range(24, depth == 1 ? 47 : 63) | (rnd() & 511) << 6, op = semi ? 2 : 0;
    int cx = range(-150, 150), cy = range(-110, 110), size = rnd() % 8 ? 40 : 300;
    u32 color = rnd() & 0xFFFFFF;
    if (rnd() % 10 == 0)
        gpu_gp0(0xE2000000 | (rnd() & 0xFFFFF & 0x18C63));
    switch (kind) {
    case 0: case 1: case 2: case 3: {
        int shaded = kind & 1, tex = kind >> 1, n = quad ? 4 : 3;
        op |= 0x20 | (shaded ? 0x10 : 0) | (quad ? 8 : 0) | (tex ? 4 : 0) | (raw && tex);
        int u = range(0, 190), v = range(0, 190);
        for (int i = 0; i < n; i++) {
            if (i == 0)
                gpu_gp0(op << 24 | color);
            else if (shaded)
                gpu_gp0(rnd() & 0xFFFFFF);
            gpu_gp0(xy(cx + range(-size, size), cy + range(-size, size)));
            if (tex)
                gpu_gp0((u32)(u + range(0, 63)) | (u32)(v + range(0, 63)) << 8 | (i == 0 ? clut : i == 1 ? page : 0) << 16);
        }
        break;
    }
    case 4: /* straight ones: the others are not stepped alike */
        gpu_gp0(0xE1000000 | page);
        gpu_gp0((op | 0x40) << 24 | color);
        gpu_gp0(xy(cx, cy));
        gpu_gp0(rnd() & 1 ? xy(cx + range(-size, size), cy) : xy(cx, cy + range(-size, size)));
        break;
    case 5: case 6:
        gpu_gp0(0xE1000000 | page | (rnd() & 3) << 12);
        op |= kind == 6 ? 0x64 | raw : 0x60;
        op |= (rnd() & 3) << 3;
        gpu_gp0(op << 24 | color);
        gpu_gp0(xy(cx, cy));
        if (kind == 6)
            gpu_gp0((rnd() & 0xFFFF) | clut << 16);
        if (!(op & 0x18))
            gpu_gp0(xy(range(0, size), range(0, size)));
        break;
    default:
        if (rnd() & 1) { /* within the picture */
            int w = range(1, 60), h = range(1, 60);
            gpu_gp0(0x80000000);
            gpu_gp0(xy(range(0, 260), range(0, 440)));
            gpu_gp0(xy(range(0, 260), range(0, 440)));
            gpu_gp0(xy(w, h));
        } else {
            static u16 p[64 * 64];
            for (int i = 0; i < 64 * 64; i++)
                p[i] = (u16)rnd();
            gpu_load(rnd() & 1 ? range(0, 250) : range(384, 960), range(0, 440), range(1, 64), range(1, 64), p);
        }
    }
    gpu_gp0(0xE2000000);
}

static int compare(int kind, int rounds)
{
    long long wrong = 0, all = 0;
    int worst = 0, scale;
    for (int n = 0; n < rounds; n++) {
        textures();
        area(0, 0, 320, 240);
        gpu_gp0(0x02000000 | (rnd() & 0xFFFFFF));
        gpu_gp0(0);
        gpu_gp0(xy(320, 511));
        for (int i = 0; i < 30; i++)
            primitive(kind);
        video_read(0, 0, 320, 240, out, &scale);
        for (int y = 0; y < 240; y++)
            for (int x = 0; x < 320; x++) {
                u32 c = out[y * 320 + x];
                u16 p = gpu_vram[y][x];
                int d = 0;
                for (int k = 0; k < 3; k++) {
                    int e = abs((int)(c >> 8 * k & 255) * 31 / 255 - (p >> 5 * k & 31));
                    d = e > d ? e : d;
                }
                all++;
                wrong += d > 2; /* the PS1 rounds every step to 5 bits */
                worst = d > worst ? d : worst;
            }
    }
    printf("%-16s %9.5f%% of the pixels differ\n", names[kind], 100.0 * (double)wrong / (double)all);
    return (double)wrong / (double)all > 0.005; /* some pixels on the edge between two texels */
}

static int wide;
static void scene(void) /* something to look at */
{
    static u16 t[128 * 64];
    for (int y = 0; y < 64; y++) /* one picture with a hole and a see-through part, others next to it */
        for (int x = 0; x < 128; x++) {
            int dx = x - 32, dy = y - 32, r = dx * dx + dy * dy;
            t[y * 128 + x] = x >= 64 ? 0x7C1F : r > 900 ? 0 : r < 100 ? 0x801F : (u16)(((x / 8 + y / 8) & 1 ? 0x7FFF : 0x2D08) | (r < 300 ? 0x8000 : 0));
        }
    gpu_load(640, 0, 128, 64, t);
    area(0, 0, 320, 240);
    gpu_set_display(0, 0, 1);
    if (wide)
        port_wide_frame();
    gpu_fill(0, 0, 320, 512, 0x603010);
    u32 sky[] = {0x38E08040, xy(-160, -120), 0xE08040, xy(160, -120), 0xF8E8D0, xy(-160, 20), 0xF8E8D0, xy(160, 20)};
    for (int i = 0; i < 8; i++)
        gpu_gp0(sky[i]);
    u32 hill[] = {0x30F0F0F0, xy(-160, 20), 0x806040, xy(160, 60), 0xFFFFFF, xy(-40, -40)};
    for (int i = 0; i < 6; i++)
        gpu_gp0(hill[i]);
    for (u32 k = 0; k < 4; k++) { /* turned pictures, all four kinds of half transparent */
        int x = -120 + 75 * (int)k;
        u32 p[] = {0x2E808080, xy(x, -60), 0x0000, xy(x + 50, -50), (2u << 7 | k << 5 | 10) << 16 | 64, xy(x - 10, -5), 64 << 8, xy(x + 45, 5), 64 << 8 | 64};
        for (int i = 0; i < 9; i++)
            gpu_gp0(p[i]);
    }
    for (u32 k = 0; k < 4; k++) {
        gpu_gp0(0xE1000000 | 2u << 7 | k << 5 | 10);
        gpu_gp0(0x66808080);
        gpu_gp0(xy(-140 + 75 * (int)k, 30));
        gpu_gp0(0);
        gpu_gp0(xy(64, 64));
        gpu_gp0(0x62402060);
        gpu_gp0(xy(-130 + 75 * (int)k, 80));
        gpu_gp0(xy(60, 30));
    }
    gpu_gp0(0x40FFFFFF);
    gpu_gp0(xy(-150, 115));
    gpu_gp0(xy(150, 100));
    gpu_gp0(0x80000000); /* a copy of a piece of it */
    gpu_gp0(xy(10, 10));
    gpu_gp0(xy(250, 180));
    gpu_gp0(xy(60, 50));
}

static LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l) { return DefWindowProcA(h, m, w, l); }

int main(int argc, char **argv)
{
    int rounds = argc > 1 ? atoi(argv[1]) : 20, bad = 0, w, h, scale;
    WNDCLASSA wc = {.lpfnWndProc = proc, .hInstance = GetModuleHandleA(NULL), .lpszClassName = "videotest"};
    RegisterClassA(&wc);
    HWND wnd = CreateWindowA("videotest", "", WS_POPUP, 0, 0, 1280, 960, NULL, NULL, wc.hInstance, NULL); /* not shown */
    if (!video_start(wnd, argc > 2))
        return 1;
    opt_resolution = 1;
    opt_smooth = 0;
    video_resize(1280, 960);
    gpu_reset();
    gpu_show(1);
    gpu_set_display(0, 0, 1);
    for (int k = 0; k < KINDS; k++)
        bad += compare(k, rounds);
    static const char *const files[] = {"1x", "4x", "4x_smooth", "4x_scanlines", "4x_crt", "ps1", "ps1_crt"};
    for (int i = 0; i < 7; i++) {
        char path[80];
        opt_graphics = i >= 5 ? GRAPHICS_PS1 : GRAPHICS_MODERN;
        opt_resolution = i ? 4 : 1;
        opt_smooth = i >= 2;
        opt_effect = i == 3 ? EFFECT_SCANLINES : i == 4 || i == 6 ? EFFECT_CRT : EFFECT_NONE;
        video_options();
        scene();
        gpu_display(plain, &w, &h);
        LARGE_INTEGER a, b, f;
        QueryPerformanceCounter(&a);
        for (int k = 0; k < 20; k++) {
            scene();
            gpu_present(plain, w, h);
        }
        QueryPerformanceCounter(&b);
        QueryPerformanceFrequency(&f);
        video_read_window(out);
        snprintf(path, sizeof path, "build/videotest/%s.bmp", files[i]);
        bmp(path, out, 1280, 960, 0);
        printf("%-14s %.2f ms a frame\n", files[i], (double)(b.QuadPart - a.QuadPart) * 1000 / (double)f.QuadPart / 20);
    }
    (void)scale;
    /* a wide window: the hill and the sky go on at the sides, a 4:3 picture does not */
    opt_graphics = GRAPHICS_MODERN;
    opt_effect = EFFECT_NONE;
    opt_resolution = 0;
    video_resize(1280, 720);
    for (wide = 1; wide >= 0; wide--) {
        scene();
        gpu_gp0(0x20303090);
        gpu_gp0(xy(-220, 118));
        gpu_gp0(xy(220, 118));
        gpu_gp0(xy(0, 90));
        gpu_gp0(0x62000000); /* darkness over the whole screen */
        gpu_gp0(xy(-160, 60));
        gpu_gp0(xy(320, 60));
        gpu_present(plain, w, h);
        video_read_window(out);
        bmp(wide ? "build/videotest/wide.bmp" : "build/videotest/not_wide.bmp", out, 1280, 720, 0);
    }
    /* two players side by side in a wide window: each half has its background up to the window's side
       and the middle of its view in its own middle, and nothing comes into the other half */
    static const struct { int x; u32 back, mark; } view[2] = {{0, 0x800000, 0x00FF00}, {160, 0x000080, 0x00FFFF}};
    area(0, 0, 320, 240);
    gpu_set_display(0, 0, 1);
    port_wide_frame();
    for (int i = 0; i < 2; i++) {
        int middle = view[i].x + 80 + port_view_shift(view[i].x, 160);
        gpu_gp0(0xE3000000 | (u32)view[i].x);
        gpu_gp0(0xE4000000 | (u32)(view[i].x + 159) | 239u << 10);
        gpu_gp0(0xE5000000 | ((u32)middle & 0x7FF) | 120u << 11);
        gpu_gp0(0x60000000 | view[i].back);
        gpu_gp0(xy(-80, -120));
        gpu_gp0(xy(160, 240));
        gpu_gp0(0x60000000 | view[i].mark); /* too wide for the view */
        gpu_gp0(xy(-300, 50));
        gpu_gp0(xy(600, 20));
        gpu_gp0(0x60FFFFFF);
        gpu_gp0(xy(-10, -10));
        gpu_gp0(xy(20, 20));
    }
    port_view_shift(0, 320);
    gpu_present(plain, w, h);
    video_read_window(out);
    bmp("build/videotest/two_views.bmp", out, 1280, 720, 0);
    {
        static const struct { int x, y; u32 rgb; } want[] = {
            {4, 100, 0x000080}, {636, 100, 0x000080}, {644, 100, 0x800000}, {1275, 100, 0x800000}, /* backgrounds */
            {320, 360, 0xFFFFFF}, {960, 360, 0xFFFFFF},                                            /* the middles */
            {4, 540, 0x00FF00}, {636, 540, 0x00FF00}, {644, 540, 0xFFFF00}, {1275, 540, 0xFFFF00}};
        for (unsigned i = 0; i < sizeof want / sizeof want[0]; i++) {
            u32 is = out[want[i].y * 1280 + want[i].x] & 0xFFFFFF;
            if (is != want[i].rgb) {
                printf("two views: %06X at %d, %d, not %06X\n", is, want[i].x, want[i].y, want[i].rgb);
                bad++;
            }
        }
    }
    printf("%d kinds, %d different\n", KINDS, bad);
    return bad != 0;
}

/* no 3D maths here (gte.c): no exact positions */
int gte_exact_polygon(int n, const u32 *xy, float *x, float *y, float *dist) { (void)n, (void)xy, (void)x, (void)y, (void)dist; return 0; }
void gte_exact_frame(void) {}
void mc_spare(void *data, int size, int save) { (void)data, (void)size, (void)save; } /* in place of memcard.c */
s32 port_metres(void) { return 0; } /* in place of units.c */
int cd_read_file(const char *name, unsigned char *out, unsigned max) { (void)name, (void)out, (void)max; return -1; }
