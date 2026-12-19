/* The boards that are won: drawn here, not from a file. own_boards.c has them after the player's own ones */
#include "prize_boards.h"
#include "board_file.h"
#include "big_buffer.h"
#include "cups.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

int cd_read_file(const char *name, unsigned char *out, unsigned max); /* cdrom.c: size, or -1 */

/* Which points are on the board, as in the workshop (editor/files.c: the disc's board editor has them) */
static const uint8_t *outline(int style)
{
    enum { EDIT = 98836, HEAD = 20, LINE = 384 };
    static const int at[3][2] = {{0, 32}, {128, 32}, {0, 96}};
    static uint8_t (*there)[BOARD_POINTS]; /* not among the variables, which have little room left */
    if (!there) {
        there = big_buffer(3 * sizeof *there);
        uint8_t *q = malloc(EDIT + 2048);
        int read = q && cd_read_file("\\EDIT\\EDIT.FBD;1", q, EDIT + 2048) >= EDIT;
        for (int s = 0; s < 3; s++)
            for (int i = 0; i < BOARD_POINTS; i++) {
                int x = i % BOARD_W, y = i / BOARD_W;
                float end = x < BOARD_W / 2 ? (float)x + 0.5f : BOARD_W - 0.5f - (float)x;
                float half = end < 17 ? 16 * sqrtf(1 - powf(1 - end / 17, 2.2f)) : 14.5f;
                there[s][i] = read ? !(q[HEAD + 512 + (at[s][1] + y) * LINE + (at[s][0] + x) / 2] >> x % 2 * 4 & 15)
                                   : fabsf((float)(y % 32) - 15.5f) < half;
            }
        free(q);
    }
    return there[style];
}

static uint16_t colour(float r, float g, float b) /* 0-1 */
{
    float v[3] = {r, g, b};
    unsigned c = 0x8000;
    for (int k = 0; k < 3; k++)
        c |= (unsigned)((v[k] < 0 ? 0 : v[k] > 1 ? 1 : v[k]) * 31 + 0.5f) << k * 5;
    return (uint16_t)c;
}

/* In the neon boards' last colours, which no point has: by this gpu.c knows them and lets them glow in the dark */
static const uint16_t sign[4] = {0x8A51, 0x9234, 0xA1B5, 0x9C63};
enum { SIGN_AT = 250, LIGHTS = 4, STEPS = 60 };
int prize_board_glows(const uint16_t *colours) { return !memcmp(colours + SIGN_AT, sign, sizeof sign); }

static void neon(Board *b)
{
    static const float light[LIGHTS][3] = {{0, 0.95f, 1}, {1, 0.1f, 0.85f}, {0.35f, 1, 0.1f}, {1, 0.45f, 0}};
    const uint8_t *on = outline(b->style);
    for (int i = 0; i < LIGHTS * STEPS; i++) { /* from black over the colour to nearly white */
        const float *l = light[i / STEPS];
        float v = (float)(i % STEPS) / (STEPS - 1), white = v > 0.75f ? (v - 0.75f) * 3 : 0, c = v < 0.75f ? v / 0.75f : 1;
        b->colours[i] = colour(0.03f + c * l[0] + white, 0.02f + c * l[1] + white, 0.07f + c * l[2] + white);
    }
    memcpy(b->colours + SIGN_AT, sign, sizeof sign);
    for (int i = 0; i < BOARD_POINTS; i++) {
        int x = i % BOARD_W, y = i / BOARD_W, side = y / 32, best = 0;
        float at = (float)(y % 32) - 15.5f, most = 0, edge = 99;
        for (int dy = -4; dy <= 4; dy++) /* how far from the board's edge */
            for (int dx = -4; dx <= 4; dx++) {
                int px = x + dx, py = y % 32 + dy;
                if (px < 0 || px >= BOARD_W || py < 0 || py >= 32 || !on[(side * 32 + py) * BOARD_W + px]) {
                    float d = sqrtf((float)(dx * dx + dy * dy));
                    edge = d < edge ? d : edge;
                }
            }
        for (int l = 0; l < 3; l++) { /* two waves through each other, and the edge */
            float d = l == 2 ? fabsf(edge - 1.5f) : fabsf(at - (l ? -8.0f : 8.0f) * sinf((float)x * 0.12f + (float)b->style)) * 0.8f;
            float v = d < 1 ? 1 : expf(-(d - 1) * 0.42f) * 0.75f;
            if (v > most)
                most = v, best = l < 2 ? (l + side * 2) % LIGHTS : 2 + side;
        }
        b->points[i] = on[i] ? (uint8_t)(best % LIGHTS * STEPS + (int)(most * (STEPS - 1))) : BOARD_NONE;
    }
}

/* ---- a board for each course, won with its three challenges ---------------------------------------
 * Each picture has five colour ranges of 48 steps. It is made of shapes, with up (h) from the tail, 0, to the nose, 128,
 * and across (a) from -16 to 16 */
enum { RANGES = 5, SHADES = 48 };
typedef struct { int range; float v; } Dot; /* v: 0-1 along the range */

static float noise(int x, int y) /* 0-1, always the same for a place */
{
    uint32_t n = (uint32_t)x * 374761393u + (uint32_t)y * 668265263u;
    n = (n ^ n >> 13) * 1274126177u;
    return (float)((n ^ n >> 16) & 1023) / 1023;
}
static float smooth(float x) /* 0-1, waves of different lengths, for grounds that are not plain */
{
    int i = (int)floorf(x);
    float f = x - (float)i;
    f = f * f * (3 - 2 * f);
    return noise(i, 77) * (1 - f) + noise(i + 1, 77) * f;
}
static float peak(float a, float at, float top, float steep) { return top - fabsf(a - at) * steep; } /* how high a mountain is */

static Dot white_resort(float h, float a, int side) /* peaks under a blue sky; below, ski tracks in the snow */
{
    float m1 = peak(a, -5, 92, 4.2f), m2 = peak(a, 9, 74, 3.6f), m = m1 > m2 ? m1 : m2;
    float cap = (m1 > m2 ? 72 : 58) + 5 * smooth(a * 0.7f), sun = hypotf(h - 108, a - 6);
    if (side) {
        float t = fabsf(a - 8 * sinf(h * 0.06f));
        return fabsf(t - 2.5f) < 1 ? (Dot){0, 0.2f} : (Dot){1, 0.55f + 0.45f * smooth(h * 0.1f + a * 0.2f)};
    }
    if (h < 34 + 5 * sinf(a * 0.25f))
        return (Dot){1, 0.75f + 0.25f * h / 34};
    if (h < m)
        return h > cap ? (Dot){1, a > (m1 > m2 ? -5 : 9) ? 0.55f : 1} : (Dot){2, a > (m1 > m2 ? -5 : 9) ? 0.1f : 0.6f};
    return sun < 5.5f ? (Dot){3, 1} : (Dot){0, 0.25f + (h - 34) / 130};
}
static Dot sunset_downhill(float h, float a, int side) /* a low striped sun over dark hills */
{
    float r = hypotf(h - 62, a), hill = 34 + 7 * sinf(a * 0.22f + 1) + 2 * sinf(a * 0.7f);
    if (side)
        return (Dot){sinf(h * 0.2f + 0.35f * a) > 0 ? 0 : 1, h / 128};
    if (h < hill)
        return (Dot){2, 0.2f + h / 60};
    if (r < 13 && !(h < 62 && fmodf(62 - h, 4) > 2.6f - (62 - h) * 0.06f + 0.4f))
        return (Dot){3, 0.25f + (h - 49) / 34};
    return (Dot){h < 80 ? 0 : 1, h < 80 ? 1 - (h - 30) / 60 : 1 - (h - 80) / 48};
}
static int tree(float h, float a, float foot, float at, float tall) /* 1 branches, 2 snow on them, 3 trunk */
{
    float y = h - foot, x = fabsf(a - at);
    if (y < 0 || y > tall)
        return 0;
    if (y < tall * 0.14f)
        return x < 1 ? 3 : 0;
    float part = fmodf((y / tall - 0.14f) * 3.5f, 1), wide = (1 - y / tall) * tall * 0.26f + (1 - part) * tall * 0.07f;
    return x > wide ? 0 : part < 0.25f && x > wide * 0.5f ? 2 : 1;
}
static Dot bear_in_the_forest(float h, float a, int side) /* firs; below, a bear's paw prints */
{
    if (side) {
        float y = fmodf(h, 32) - 16, x = a - (fmodf(h, 64) < 32 ? -6 : 6);
        int paw = hypotf((y + 3) * 1.15f, x * 0.85f) < 4.6f;
        for (int k = -1; k <= 1; k++)
            paw |= hypotf(y - 5 + (float)(k * k) * 1.5f, x - (float)k * 4) < 1.9f;
        return paw ? (Dot){2, 0.1f} : (Dot){1, 0.35f + 0.3f * smooth(h * 0.15f + a * 0.3f)};
    }
    static const float trees[][3] = {{8, -9, 40}, {4, 3, 52}, {14, 12, 38}, {44, -4, 44}, {50, 10, 36}, {62, -12, 34}, {80, 3, 34}};
    for (int i = 0; i < 7; i++) {
        int t = tree(h, a, trees[i][0], trees[i][1], trees[i][2]);
        if (t)
            return t == 2 ? (Dot){4, 1} : t == 3 ? (Dot){2, 0.4f} : (Dot){0, 0.15f + (float)i * 0.1f + (a > trees[i][1] ? 0 : 0.15f)};
    }
    return h < 12 ? (Dot){4, 0.8f} : (Dot){1, 0.4f + h / 220};
}
static Dot railroad_trip(float h, float a, int side) /* rails and sleepers; yellow and black ends */
{
    float x = fabsf(a), end = h < 64 ? h : 127 - h;
    if (end < 22)
        return fmodf(h + a + 128, 10) < 5 ? (Dot){3, 0.9f} : (Dot){2, 0};
    if (end < 24)
        return (Dot){2, 0};
    if (side)
        return fabsf(fmodf(h + x * 1.2f, 20) - 10) < 4 ? (Dot){3, 0.9f} : (Dot){1, 0.3f + 0.3f * smooth(h * 0.3f + a)};
    if (fabsf(x - 7.5f) < 1.7f)
        return (Dot){0, x < 7.5f ? 1 : 0.5f};
    if (fmodf(h, 9) < 4.2f && x < 12.5f)
        return (Dot){1, 0.45f + 0.35f * noise((int)a, (int)(h / 9))};
    return (Dot){2, 0.25f + 0.5f * noise((int)h, (int)a)};
}
static Dot take_it_easy(float h, float a, int side) /* soft waves */
{
    float w = h * 0.5f + 5 * sinf(a * 0.21f + (float)side * 2) + 4 * sinf(h * 0.05f + a * 0.1f);
    int band = (int)(w / 9) % 4;
    return (Dot){band, 0.45f + 0.55f * fmodf(w, 9) / 9};
}
static Dot pipeline_canyon(float h, float a, int side) /* layers of red rock; a pipe runs along it */
{
    float layer = h + 4 * sinf(a * 0.3f) + 7 * smooth(h * 0.05f) + 3 * smooth(a * 0.4f + 9), x = fabsf(a + (side ? 0 : 5));
    if (x < 4.5f) {
        if (fmodf(h, 32) < 4)
            return (Dot){2, 1 - x / 6};
        return (Dot){3, 1 - x / 5};
    }
    if (x < 5.8f)
        return (Dot){2, 0};
    int band = (int)(layer / 7);
    return (Dot){band % 3 == 2 ? 1 : 0, 0.2f + 0.6f * noise(band, 3) + 0.2f * noise((int)h, (int)a)};
}
static Dot freezing_point(float h, float a, int side) /* ice crystals in the night */
{
    static const float at[][3] = {{98, 3, 13}, {62, -6, 10}, {36, 6, 12}, {14, -5, 8}, {80, 11, 5}, {118, -6, 5}, {50, 12, 5}};
    float best = 9;
    for (int i = 0; i < 7; i++) {
        float y = h - at[i][0], x = (side ? -a : a) - at[i][1], r = hypotf(x, y), t = atan2f(x, y);
        t = fabsf(fmodf(t + 6.2832f + 0.5236f, 1.0472f) - 0.5236f); /* six arms */
        float along = r * cosf(t), off = r * sinf(t);
        if (along > at[i][2])
            continue;
        float d = off;
        for (int k = 1; k <= 2; k++) /* the small branches */
            d = fminf(d, fabsf(off - (along - at[i][2] * 0.32f * (float)k)) * 0.7f + (off > at[i][2] * 0.3f ? 9 : 0));
        best = fminf(best, d);
    }
    if (best < 0.8f)
        return (Dot){1, 1};
    if (best < 2)
        return (Dot){1, 0.35f};
    return (Dot){0, 0.15f + h / 170 + 0.15f * smooth(h * 0.1f - a * 0.25f)};
}
static Dot winding_river(float h, float a, int side) /* a river from the top of the board to its end */
{
    float middle = 8 * sinf(h * 0.085f + (float)side * 1.6f) + 2 * sinf(h * 0.2f), wide = 4.5f + (128 - h) / 50, d = fabsf(a - middle);
    if (d < wide)
        return (Dot){0, sinf(h * 0.5f + (a - middle) * 0.7f) > 0.75f ? 1 : 0.25f + 0.35f * d / wide};
    if (d < wide + 1.6f)
        return (Dot){3, 0.9f};
    int t = (int)(h / 16), right = noise(t, 5) > 0.5f;
    if (tree(h, a, (float)t * 16 + 1, right ? 11 : -11, 14) && d > wide + 2)
        return (Dot){1, 0.1f};
    return (Dot){2, 0.6f + 0.4f * smooth(h * 0.12f + a * 0.3f)};
}
static Dot snow_ruins(float h, float a, int side) /* old blocks of stone with snow and golden signs */
{
    int row = (int)(h / 9);
    float y = fmodf(h, 9), x = fmodf(a + 32 + (float)(row % 2) * 6, 12);
    int block = (int)((a + 32 + (float)(row % 2) * 6) / 12);
    float gold = fabsf(hypotf(h - 64, a) - 11);
    if (!side && (gold < 1.4f || hypotf(h - 64, a) < 3 || (fabsf(a) < 1 && hypotf(h - 64, a) < 11) || (fabsf(h - 64) < 1 && fabsf(a) < 11)))
        return (Dot){3, 0.55f + 0.45f * noise((int)h, (int)a)};
    if (y < 1 || x < 1)
        return (Dot){1, 0};
    if (y > 6.4f - 2 * smooth(a * 0.6f + (float)row * 5))
        return noise(block, row + 9) > 0.35f ? (Dot){2, 0.9f} : (Dot){0, 0.8f};
    return (Dot){noise(block, row) > 0.75f ? 1 : 0, 0.25f + 0.4f * noise(block, row + 40) + 0.2f * noise((int)h, (int)a)};
}
static Dot dive_into_the_cave(float h, float a, int side) /* rings of rock towards the light at the end */
{
    float r = hypotf((h - 64) * 0.36f, a * (side ? 0.8f : 1)) + 1.4f * smooth(atan2f(a, h - 64) * 4 + 20), ring = fmodf(r, 5) / 5;
    if (r < 4.2f)
        return (Dot){3, 1 - r / 9};
    if (r < 6)
        return (Dot){3, 0.2f};
    return (Dot){(int)(r / 5) % 2, (1 - ring) * (0.95f - r / 60) + 0.05f};
}

static const struct {
    Dot (*dot)(float h, float a, int side);
    uint32_t from[RANGES], to[RANGES]; /* 0xRRGGBB */
} pictures[COURSES] = {
    {white_resort, {0x9CD4FF, 0xB8D4F4, 0x28406C, 0xFF9800, 0}, {0x0C50C8, 0xFFFFFF, 0x7C98C4, 0xFFF080, 0}},
    {sunset_downhill, {0xE02870, 0x281058, 0x100418, 0xFF3C50, 0}, {0xFF9C30, 0xB02080, 0x301040, 0xFFF060, 0}},
    {bear_in_the_forest, {0x043018, 0x589858, 0x3C1C08, 0, 0xB0D8D0}, {0x289848, 0xC8ECA0, 0x8C5020, 0, 0xFFFFFF}},
    {railroad_trip, {0x707888, 0x401808, 0x100C10, 0xA07000, 0}, {0xF4F8FF, 0xB86028, 0x585058, 0xFFDC10, 0}},
    {take_it_easy, {0xFF60A0, 0x18A8B0, 0xFF9830, 0x7048C8, 0}, {0xFFC4DC, 0xA0F4E0, 0xFFF090, 0xC8B0FF, 0}},
    {pipeline_canyon, {0x702008, 0xC87838, 0x181820, 0x304048, 0}, {0xF07830, 0xFFD898, 0xD04020, 0xD8F0F8, 0}},
    {freezing_point, {0x020824, 0x3078D8, 0, 0, 0}, {0x1858C0, 0xF0FFFF, 0, 0, 0}},
    {winding_river, {0x0450B0, 0x085028, 0xC8D8E8, 0x806040, 0}, {0x70D8FF, 0x40A850, 0xFFFFFF, 0xE0C890, 0}},
    {snow_ruins, {0x685840, 0x281C30, 0xA8B8D8, 0xA06000, 0}, {0xD8C090, 0x806888, 0xFFFFFF, 0xFFE860, 0}},
    {dive_into_the_cave, {0x080410, 0x100428, 0, 0xFF8800, 0}, {0x706080, 0xA838E0, 0, 0xFFFFD8, 0}},
};

static void of_course(Board *b, int course)
{
    const uint8_t *on = outline(b->style);
    for (int i = 0; i < RANGES * SHADES; i++) {
        uint32_t from = pictures[course].from[i / SHADES], to = pictures[course].to[i / SHADES];
        float v = (float)(i % SHADES) / (SHADES - 1), rgb[3];
        for (int k = 0; k < 3; k++)
            rgb[k] = ((float)(from >> (16 - k * 8) & 255) * (1 - v) + (float)(to >> (16 - k * 8) & 255) * v) / 255;
        b->colours[i] = colour(rgb[0], rgb[1], rgb[2]);
    }
    for (int i = 0; i < BOARD_POINTS; i++) {
        int x = i % BOARD_W, y = i / BOARD_W;
        Dot d = pictures[course].dot((float)(BOARD_W - 1 - x), (float)(y % 32) - 15.5f, y / 32);
        float v = d.v < 0 ? 0 : d.v > 1 ? 1 : d.v;
        b->points[i] = on[i] ? (uint8_t)(d.range * SHADES + (int)(v * (SHADES - 1) + 0.5f)) : BOARD_NONE;
    }
}

int prize_board(int n, Board *b)
{
    if (n < 0 || n >= PRIZE_BOARDS)
        return 0;
    memset(b, 0, sizeof *b);
    b->style = (n < NEON_BOARDS ? n : n - NEON_BOARDS) % 3;
    b->type = 2;
    if (n < NEON_BOARDS)
        neon(b);
    else
        of_course(b, n - NEON_BOARDS);
    return 1;
}
