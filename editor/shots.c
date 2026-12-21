/* Pictures of the game for the page of the settings, made from the player's own discs: the title screen, the main
 * menu and the pictures while a race loads, each as the American and as the Japanese version has it, and the European title screen.
 *
 * All are the PS1's: 16 bits per colour, and a colour of 0 is a hole. */
#include "editor.h"
#include <stdlib.h>
#include <string.h>

typedef int8_t s8;
typedef uint8_t u8;
typedef int16_t s16;
typedef uint16_t u16;
typedef int32_t s32;
#include "../port/menu_look.h"

enum { HEAD = 20, SECTOR = 2048, COLOURS = 512, MENU = 524308, MENU_FILE = 699356, TITLE = 77332, TITLE_EUROPE = TITLE + 16 * SHOT_W };
static int get2(const uint8_t *p) { return p[0] | p[1] << 8; }
static size_t get4(const uint8_t *p) { return (size_t)get2(p) | (size_t)get2(p + 2) << 16; }

/* A picture of 256 colours, 240 high: a header, the colours, the points */
static void whole(uint32_t *out, int x, const uint8_t *p, int wide)
{
    for (int i = 0; i < wide * SHOT_H; i++) {
        int c = get2(p + HEAD + p[HEAD + COLOURS + i] * 2);
        out[i / wide * SHOT_W + x + i % wide] = (uint32_t)(red(c) << 16 | green(c) << 8 | blue(c));
    }
}

/* ---- the main menu -------------------------------------------------------------- */
/* As in src/ovl/mode_sel.c, where each picture is described: deep = 256 colours, quarter = only a quarter of its
 * light is added, page and colours in the video memory, the corners there and on the screen (0, 0 = the middle) */
typedef struct {
    short deep, quarter, px, py, cx, cy, u0, v0, u1, v1, x0, y0, x1, y1;
} Part;
enum { DARK = 1, ALWAYS, CHOSEN, /* half transparent; solid, but not in the light; in the light */
       WORD_LIT = 0x5C, WORD_DIM = 0x55, TITLE_DIM = 0x58 }; /* solid, and how bright */
typedef struct {
    int how;
    Part p;
} Drawn;

static const Drawn american[] = { /* the titles and words that are the disc's; its paint and the blue words: american_menu */
    {TITLE_DIM, {0, 0, 0x200, 0x100, 0x300, 0x1C3, 0, 0, 0x7F, 0x17, -129, -62, -22, -42}}, /* free style */
    {WORD_DIM, {0, 0, 0x240, 0x100, 0x380, 0x1C8, 0xD0, 0x30, 0xE7, 0x41, -8, -58, 9, -45}},
    {WORD_DIM, {0, 0, 0x280, 0x100, 0x390, 0x1C8, 0, 0x70, 0x17, 0x81, 13, -58, 32, -45}},
    {TITLE_DIM, {0, 0, 0x240, 0x100, 0x300, 0x1C2, 0, 0x60, 0x57, 0x77, -109, -36, -35, -16}}, /* big air */
    {WORD_DIM, {0, 0, 0x280, 0, 0x340, 0x1C8, 0xB8, 0x90, 0xFF, 0xA7, -21, -35, 39, -13}},
    {WORD_DIM, {0, 0, 0x200, 0x100, 0x350, 0x1C8, 0xA8, 0xD0, 0xEF, 0xE7, 46, -36, 106, -13}},
    {TITLE_DIM, {0, 0, 0x200, 0, 0x300, 0x1C4, 0, 0xB0, 0x6F, 0xC7, -91, -12, 3, 9}}, /* half pipe */
    {CHOSEN, {0, 0, 0x280, 0, 0x300, 0x1C1, 0, 0, 0x97, 0x17, -141, -98, -15, -80}}, /* competition */
    {0, {0}}};
static const Part new_load[2] = {{0, 0, 0x200, 0x100, 0x310, 0x1C8, 0x70, 0xD0, 0xA7, 0xEF, 0, 0, 0, 0},
                                 {0, 0, 0x280, 0x100, 0x320, 0x1C8, 0x30, 0x70, 0x67, 0x8F, 0, 0, 0, 0}};
static const Drawn japanese[] = {
    {DARK, {0, 0, 0x200, 0x100, 0x370, 0x1C8, 0, 0xD0, 0x3F, 0xFF, 97, -3, 161, 45}}, /* free ride */
    {DARK, {0, 0, 0x240, 0x100, 0x360, 0x1C8, 0xD0, 0, 0xFF, 0x2F, 103, -36, 151, 12}},
    {DARK, {1, 0, 0x200, 0x100, 0x300, 0x1C3, 0, 0, 0x97, 0x5F, -34, -64, 118, 32}},
    {DARK, {0, 0, 0x280, 0x100, 0x390, 0x1C8, 0, 0x70, 0x2F, 0x8F, 106, 6, 154, 38}},
    {DARK, {0, 0, 0x240, 0x100, 0x380, 0x1C8, 0xD0, 0x30, 0xFF, 0x4F, 104, -26, 152, 6}},
    {DARK, {1, 0, 0x200, 0, 0x300, 0x1C4, 0, 0xB0, 0x7F, 0xFF, -152, -36, -24, 44}}, /* half pipe */
    {DARK, {0, 0, 0x280, 0, 0x330, 0x1C8, 0, 0x60, 0x4F, 0x9F, 39, -83, 119, -19}}, /* one make jump */
    {DARK, {1, 0, 0x240, 0x100, 0x300, 0x1C2, 0, 0x60, 0x77, 0x9F, 24, -113, 144, -49}},
    {DARK, {0, 0, 0x280, 0, 0x340, 0x1C8, 0xB8, 0x90, 0xF7, 0xAF, 41, -79, 105, -47}},
    {DARK, {0, 0, 0x200, 0x100, 0x350, 0x1C8, 0xA8, 0xD0, 0xE7, 0xEF, 60, -57, 124, -25}},
    {CHOSEN, {0, 0, 0x280, 0, 0x300, 0x1C8, 0xA0, 0xB8, 0xF7, 0xF7, -64, -117, 24, -53}}, /* the competition */
    {ALWAYS, {0, 0, 0x280, 0x100, 0x320, 0x1C8, 0x30, 0x70, 0x67, 0x8F, -38, -89, 18, -57}},
    {ALWAYS, {0, 0, 0x200, 0x100, 0x310, 0x1C8, 0x70, 0xD0, 0xA7, 0xEF, -45, -110, 11, -78}},
    {CHOSEN, {1, 0, 0x280, 0, 0x300, 0x1C1, 0, 0, 0x7F, 0x5F, -160, -115, -32, -19}},
    {0, {0}}};
static const Drawn below[] = { /* the snow, the television and the signs */
    {ALWAYS, {1, 0, 0x280, 0x100, 0x300, 0x1C5, 0, 0x90, 0x7F, 0xFF, -0xA0, 8, -0x20, 0x78}},
    {ALWAYS, {1, 0, 0x200, 0x100, 0x300, 0x1C6, 0, 0x60, 0x7F, 0xCF, -0x20, 8, 0x60, 0x78}},
    {ALWAYS, {1, 0, 0x280, 0x100, 0x300, 0x1C7, 0, 0, 0x3F, 0x6F, 0x60, 8, 0xA0, 0x78}},
    {DARK, {0, 0, 0x200, 0x100, 0x3F0, 0x1C8, 0x40, 0xD0, 0x6F, 0xFF, -0x49, 0x24, -0x19, 0x54}},
    {DARK, {0, 0, 0x280, 0, 0x3C0, 0x1C8, 0, 0xB8, 0x50, 0xF8, -0x8F, 0x19, -0x3F, 0x59}},
    {DARK, {0, 0, 0x280, 0x100, 0x3A0, 0x1C8, 0xC0, 0x50, 0xFF, 0x8F, 0x49, 0x19, 0x89, 0x59}},
    {DARK, {1, 1, 0x240, 0x100, 0x300, 0x1CA, 0x18, 0, 0x68, 0x50, -0x1A, 0x11, 0x36, 0x61}},
    {DARK, {0, 0, 0x280, 0, 0x3D0, 0x1C8, 0x50, 0xB8, 0x9F, 0xF7, -0x8F, 0x17, -0x3F, 0x57}},
    {DARK, {0, 0, 0x280, 0x100, 0x3B0, 0x1C8, 0x68, 0x70, 0xA7, 0x8F, 0x51, 0x21, 0x91, 0x41}},
    {0, {0}}};
static const Part tile = {0, 0, 0x240, 0, 0x360, 0x1C9, 0xC0, 0, 0xFF, 0x2F, -0xA0, -0x78, -0x60, -0x48};
static const Part wall = {0, 0, 0x240, 0, 0x3C0, 0x1C9, 0, 0xA0, 0xBF, 0xFF, -0x60, -0x18, 0x60, 0x48};
static const Part screen = {0, 0, 0x280, 0x100, 0x300, 0x1C9, 0x80, 0, 0xD0, 0x50, -0x1C, 0xC, 0x34, 0x5C};

enum { MEMORY = 512, FROM = 0x200 }; /* the file has the right half of the video memory */
static int memory(const uint8_t *m, int x, int y)
{
    return x < FROM || x >= FROM + MEMORY || y >= MEMORY ? 0 : get2(m + HEAD + (y * MEMORY + x - FROM) * 2);
}

/* light: 128 = as it is */
static void part(uint32_t *out, const uint8_t *m, const Part *p, int x, int y, int grow, int light, int see_through)
{
    int x0 = p->x0 + x - grow, y0 = p->y0 + y - grow, w = p->x1 - p->x0 + 2 * grow, h = p->y1 - p->y0 + 2 * grow;
    for (int i = 0; i < w * h; i++) {
        int to_x = x0 + i % w + SHOT_W / 2, to_y = y0 + i / w + SHOT_H / 2;
        int u = p->u0 + i % w * (p->u1 - p->u0) / w, v = p->v0 + i / w * (p->v1 - p->v0) / h;
        if (to_x < 0 || to_x >= SHOT_W || to_y < 0 || to_y >= SHOT_H)
            continue;
        int n = p->deep ? memory(m, p->px + u / 2, p->py + v) >> u % 2 * 8 & 255 : memory(m, p->px + u / 4, p->py + v) >> u % 4 * 4 & 15;
        int c = memory(m, p->cx + n, p->cy), rgb[3] = {blue(c), green(c), red(c)};
        uint32_t *q = &out[to_y * SHOT_W + to_x], sum = 0;
        if (!c)
            continue;
        for (int k = 0; k < 3; k++) {
            int under = (int)(*q >> k * 8 & 255), over = rgb[k] * light / 128;
            if (see_through && c & 0x8000)
                over = p->quarter ? under + over / 4 : (under + over) / 2;
            sum |= (uint32_t)(over > 255 ? 255 : over) << k * 8;
        }
        *q = sum;
    }
}

static void parts(uint32_t *out, const uint8_t *m, const Drawn *d, int dark)
{
    for (; d->how; d++) /* the chosen one is a little larger */
        part(out, m, &d->p, 0, 0, d->how == CHOSEN ? 8 : 0, d->how == CHOSEN ? 127 : d->how >= WORD_DIM ? d->how : dark, d->how == DARK);
}

/* The first of the moving pictures on the television: the PS1's TIM, which names its places in the video memory */
static void television(uint8_t *m, const uint8_t *file, size_t size)
{
    size_t at = get4(file + 4) * 4 + 8;
    for (int block = 0; block < 2 && at + 12 < size; block++) {
        const uint8_t *t = file + at;
        int x = get2(t + 4) - FROM, y = get2(t + 6), w = get2(t + 8), h = get2(t + 10);
        if (x < 0 || x + w > MEMORY || y + h > MEMORY || at + 12 + (size_t)(w * h) * 2 > size)
            return;
        for (int i = 0; i < h; i++)
            memcpy(m + HEAD + ((y + i) * MEMORY + x) * 2, t + 12 + i * w * 2, (size_t)w * 2);
        at += get4(t);
    }
}

/* Points into the video memory, as LoadImage does it */
static void put(uint8_t *m, int x, int y, int w, int h, const u16 *from)
{
    for (int i = 0; i < w * h; i++) {
        uint8_t *to = m + HEAD + ((y + i / w) * MEMORY + x + i % w - FROM) * 2;
        to[0] = (uint8_t)from[i], to[1] = (uint8_t)(from[i] >> 8);
    }
}

static void paint(uint32_t *out, const uint8_t *m, const MenuPaint *q, int x, int y, int light, int see_through)
{
    Part p = {0, 0, (short)(PAINT_X + q->page * 0x40), PAINT_Y, PAINT_X, PAINT_Y + PAINT_H - 1, q->u, q->v, (short)(q->u + q->w - 1),
              (short)(q->v + q->h - 1), (short)x, (short)y, (short)(x + q->w - 1), (short)(y + q->h - 1)};
    part(out, m, &p, 0, 0, 0, light, see_through);
}

/* The American menu in the PC's look, COMPETITION chosen: the paint, the titles, and the rows TIME, TRICK, CUPS and ENDLESS */
static void american_menu(uint32_t *out, uint8_t *m)
{
    static u16 pages[PAINT_W * PAINT_H], colours[16], word[MENU_WORD_H * ENDLESS_W / 4];
    memset(pages, 0, sizeof pages);
    _menu_paint_points(pages);
    for (int i = 0; i < 16; i++)
        colours[i] = (u16)memory(m, MENU_WORDS_CLUT_X + i, MENU_WORDS_CLUT_Y0);
    _menu_blue(colours);
    for (int i = 0; i < 3; i++)
        for (int k = 0; k < 17 * s_word_from[i].w / 4; k++) {
            int wide = s_word_from[i].w / 4;
            s_word_points[i][k / wide][k % wide] = (u16)memory(m, s_word_from[i].x + k % wide, s_word_from[i].y + k / wide);
        }
    put(m, PAINT_X, PAINT_Y, PAINT_W, PAINT_H, pages);
    put(m, MENU_WORDS_X, MENU_WORDS_CLUT_Y, 16, 1, colours);
    for (int n = 0; n < 4; n++) {
        int wide = n < 3 ? MENU_WORD_W : ENDLESS_W;
        _menu_word(n, wide, word);
        put(m, MENU_WORDS_X, n < 3 ? MENU_WORDS_Y + n * MENU_WORD_H : ENDLESS_Y, wide / 4, MENU_WORD_H, word);
    }

    for (int i = 0; i < 4; i++)
        paint(out, m, &s_paint[i][PAINT_STROKE], s_paint[i][PAINT_STROKE].x, s_paint[i][PAINT_STROKE].y, 127, 1);
    paint(out, m, &s_paint[0][PAINT_SPLASH], s_paint[0][PAINT_SPLASH].x, s_paint[0][PAINT_SPLASH].y, 127, 0);
    parts(out, m, american, 0);
    paint(out, m, &s_paint[0][PAINT_SNOW], s_paint[0][PAINT_SNOW].x, s_paint[0][PAINT_SNOW].y, 127, 0);
    paint(out, m, &s_slash, -19, -58, 0x68, 0);
    paint(out, m, &s_slash, -31, -34, 0x68, 0);
    for (int n = 0; n < 4; n++) {
        int wide = n < 3 ? MENU_WORD_W : ENDLESS_W, v = (n < 3 ? MENU_WORDS_Y + n * MENU_WORD_H : ENDLESS_Y) & 0xFF;
        int x = n < 2 ? 4 : n == 2 ? 2 : 50, y = s_comp_y[n < 3 ? n : 2];
        Part p = {0, 0, MENU_WORDS_X, MENU_WORDS_Y & 0x100, MENU_WORDS_X, MENU_WORDS_CLUT_Y, 0, (short)v, (short)(wide - 1),
                  (short)(v + MENU_WORD_H - 1), (short)x, (short)y, (short)(x + wide * 7 / 10), (short)(y + 16)};
        part(out, m, &p, 0, 0, 0, WORD_LIT, 0);
        for (int i = 0; i < 2 && n < 2; i++) {
            p = new_load[i];
            p.x0 = s_comp_new[i][0], p.x1 = s_comp_new[i][1];
            p.y0 = (short)(y - 1 - i), p.y1 = (short)(p.y0 + 26 + i);
            part(out, m, &p, 0, 0, 0, WORD_LIT, 0);
        }
    }
}

static void main_menu(uint32_t *out, uint8_t *m, int other)
{
    int dark = other ? 0x4C : 0x3F;
    part(out, m, &screen, 0, 0, 0, 127, 0);
    part(out, m, &wall, 0, 0, 0, dark, 0);
    for (int i = 0; i < 20; i++)
        if (i < 10 || i % 5 == 0 || i % 5 == 4)
            part(out, m, &tile, i % 5 * 0x40, i / 5 * 0x30, 0, dark, 0);
    if (other)
        parts(out, m, japanese, dark);
    else
        american_menu(out, m);
    parts(out, m, below, dark);
}

/* As Options_DrawBigText of the game has them */
int shot_letters(uint32_t *out)
{
    uint8_t *m = game_file(0, "TITLE", "MODE_SEL.FBD;1", MENU);
    for (int i = 0; m && i < LETTERS_W * LETTERS_H; i++) {
        int x = i % LETTERS_W, c = memory(m, 0x310 + (memory(m, 0x200 + x / 4, i / LETTERS_W) >> x % 4 * 4 & 15), 0x1CF);
        out[i] = c ? 0xFF000000u | (uint32_t)(red(c) << 16 | green(c) << 8 | blue(c)) : 0;
    }
    free(m);
    return m != NULL;
}

/* ---- all of them ------------------------------------------------------------------ */
/* LOAD.DAT: the American has 11 whole pictures in 38 sectors each. The Japanese has 12 riders 120 wide in 15 sectors
 * each, after 20 sectors that the game does not use, then 22 tricks 200 wide in 24 each: one of each side by side */
static void loading(uint32_t *out, const uint8_t *p, int other, int random)
{
    if (!other) {
        whole(out, 0, p + random % 11 * 38 * SECTOR, SHOT_W);
        return;
    }
    whole(out, 0, p + (20 + random % 12 * 15) * SECTOR, 120);
    whole(out, 120, p + (20 + 12 * 15 + random / 12 % 22 * 24) * SECTOR, 200);
}

int shot_make(uint32_t *out, int what, int other, int random)
{
    uint8_t *p;
    memset(out, 0, sizeof *out * SHOT_W * SHOT_H);
    if (what == SHOT_TITLE) {
        static const char *const name[] = {"CB2T1A.FBD;1", "CB2T1.FBD;1", "CB2T1E.FBD;1"};
        if (!(p = game_file(other, "ETC", name[other], other == 2 ? TITLE_EUROPE : TITLE)))
            return 0;
        if (other == 2) /* 256 high: without 8 lines at both ends, as the game shows it */
            memmove(p + HEAD + COLOURS, p + HEAD + COLOURS + 8 * SHOT_W, SHOT_W * SHOT_H);
        whole(out, 0, p, SHOT_W);
    } else if (other == 2) {
        return 0;
    } else if (what == SHOT_MENU) {
        if (!(p = game_file(other, "TITLE", "MODE_SEL.FBD;1", MENU)))
            return 0;
        uint8_t *moving = game_file(other, "TITLE", "MODE.DAT;1", MENU_FILE);
        if (moving)
            television(p, moving, MENU_FILE);
        free(moving);
        main_menu(out, p, other);
    } else {
        if (!(p = game_file(other, "LOAD", "LOAD.DAT;1", other ? 1490944 : 856064)))
            return 0;
        loading(out, p, other, random);
    }
    free(p);
    return 1;
}
