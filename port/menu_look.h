/* How the PC's main menu looks: the words TIME, TRICK, CUPS and ENDLESS, the paint, and where they are. For the game
 * (src/ovl/mode_sel.c) and the preview in the workshop (editor/shots.c). Needs s8, u8, s16, u16, s32. */
#define MENU_WORDS_X 0x380 /* where they are put */
#define MENU_WORDS_Y 0x120
#define MENU_WORD_W 64
#define MENU_WORD_H 20
#define MENU_WORDS 3
#define MENU_WORDS_CLUT_Y (MENU_WORDS_Y + MENU_WORDS * MENU_WORD_H) /* their own colours, at MENU_WORDS_X under them: */
#define ENDLESS_W 80 /* ENDLESS is wider: a picture of its own under the colours, so that the HD pictures of the others stay */
#define ENDLESS_Y (MENU_WORDS_CLUT_Y + 3)
#define MENU_WORDS_CLUT_X 0x310 /* those of the yellow words, made blue */
#define MENU_WORDS_CLUT_Y0 0x1C8
typedef struct {
    s16 x, y;       /* the word's place in the video memory: in 16 bit words, the first row */
    u8 w;           /* in points */
} MenuWordFrom;
static const MenuWordFrom s_word_from[3] = {
    {0x280 + 0xB8 / 4, 0x90, 72},   /* CONTEST */
    {0x200 + 0xA8 / 4, 0x1D0, 72},  /* MASTER */
    {0x240 + 0xD0 / 4, 0x130, 24},  /* 1P */
};
typedef struct {
    u8 from, y0, y1, x0, x1; /* rows and columns of the word, both ends in */
    s8 dy;                   /* moved down by */
    u8 up;                   /* turned upside down, in the colours of the top half */
    s8 dx;                   /* moved to the right by */
} MenuLetterPiece;
static const MenuLetterPiece s_pieces[] = {
    {0, 0, 4, 58, 70, 0, 0, 0}, {0, 5, 16, 61, 68, 0, 0, 0}, /* 0, 1: T */
    {2, 0, 16, 0, 7, 0, 0, 0},                           /* 2: I, the 1 */
    {1, 0, 16, 0, 15, 0, 0, 0},                          /* 3: M */
    {0, 0, 16, 42, 51, 0, 0, 0},                         /* 4: E */
    {1, 0, 16, 53, 64, 0, 0, 0},                         /* 5: R */
    {0, 0, 16, 0, 12, 0, 0, 0},                          /* 6: C */
    {1, 0, 16, 53, 58, 0, 0, 0}, {1, 9, 16, 57, 64, 0, 0, 0}, {1, 9, 16, 57, 64, -9, 1, 0}, /* 7, 8, 9: K */
    {0, 5, 16, 11, 21, 0, 0, 0}, {0, 5, 7, 11, 21, -3, 0, 0}, {0, 5, 6, 11, 21, -5, 0, 0}, /* 10, 11, 12: U, the O without its top */
    {2, 0, 16, 8, 19, 0, 0, 0},                          /* 13: P */
    {1, 0, 16, 27, 34, 0, 0, 0},                         /* 14: S */
    {0, 0, 16, 22, 34, 0, 0, 0},                         /* 15: N */
    {0, 0, 16, 42, 47, 0, 0, 0}, {0, 0, 16, 17, 22, 0, 0, 31}, /* 16, 17: D, E's stem and the O's right half */
    {0, 0, 16, 42, 46, 0, 0, 0}, {0, 11, 16, 42, 51, 0, 0, 0}, /* 18, 19: L, the E without its upper bars */
};
/* each letter: its first piece and how many */
static const u8 s_letters[MENU_WORDS + 1][8][2] = {
    {{0, 2}, {2, 1}, {3, 1}, {4, 1}},            /* TIME */
    {{0, 2}, {5, 1}, {2, 1}, {6, 1}, {7, 3}},    /* TRICK */
    {{6, 1}, {10, 3}, {13, 1}, {14, 1}},         /* CUPS */
    {{4, 1}, {15, 1}, {16, 2}, {18, 2}, {4, 1}, {14, 1}, {14, 1}}, /* ENDLESS */
};
static const u8 s_letter_count[MENU_WORDS + 1] = {4, 5, 4, 7};
static u16 s_word_points[3][17][18]; /* the menu's three words, as they are in the video memory */

/* Put word n together, wide points, into to: 4 bits a point */
static void _menu_word(s32 n, s32 wide, u16 *to) {
    static u8 out[MENU_WORD_H][ENDLESS_W];
    static const u8 up[16] = {0, 1, 2, 3, 4, 5, 6, 1, 3, 3, 7, 11, 12, 14, 14, 15}; /* bottom colours to top ones */
    const MenuLetterPiece *q;
    s32 k, i, x, y, left, right, c, at = 1;

    memset(out, 15, sizeof(out)); /* nothing */
    for (k = 0; k < s_letter_count[n]; k++) {
        q = &s_pieces[s_letters[n][k][0]];
        left = q->x0 + q->dx;
        right = 0;
        for (i = 0; i < s_letters[n][k][1]; i++) {
            left = q[i].x0 + q[i].dx < left ? q[i].x0 + q[i].dx : left;
        }
        for (i = 0; i < s_letters[n][k][1]; i++, q++) {
            for (y = q->y0; y <= q->y1; y++) {
                for (x = q->x0; x <= q->x1; x++) {
                    s32 sy = q->up ? q->y1 - (y - q->y0) : y, tx = at + x + q->dx - left;
                    c = s_word_points[q->from][sy][x / 4] >> (x % 4 * 4) & 15;
                    if (c != 15 && tx < wide) {
                        out[y + q->dy][tx] = q->up ? up[c] : c;
                    }
                }
            }
            right = q->x1 + q->dx - left > right ? q->x1 + q->dx - left : right;
        }
        at += right; /* the next one begins on its last column: the edges are shared */
    }
    for (y = 0; y < MENU_WORD_H; y++) { /* with a dark edge where a cut left a letter open */
        for (x = 0; x < wide; x++) {
            c = out[y][x];
            if (c == 15 && ((y > 0 && out[y - 1][x] < 15 && out[y - 1][x] != 11)
                            || (y < MENU_WORD_H - 1 && out[y + 1][x] < 15 && out[y + 1][x] != 11)
                            || (x > 0 && out[y][x - 1] < 15 && out[y][x - 1] != 11)
                            || (x < wide - 1 && out[y][x + 1] < 15 && out[y][x + 1] != 11))) {
                c = 11;
            }
            to[y * wide / 4 + x / 4] &= ~(15 << (x % 4 * 4));
            to[y * wide / 4 + x / 4] |= c << (x % 4 * 4);
        }
    }
}

/* The colours of the yellow words, made blue: red and blue change places, less green */
static void _menu_blue(u16 *colours) {
    s32 i;

    for (i = 0; i < 16; i++) {
        u16 c = colours[i];
        s32 red = c & 31, green = c >> 5 & 31, blue = c >> 10 & 31;
        if (c & 0x7FFF) {
            colours[i] = (c & 0x8000) | (red << 10) | (green * 3 / 4 << 5) | (blue * 2 / 3);
        }
    }
}

/* PC: the paint on the wall: brush strokes under the words, and white paint and snow for the title that is chosen. Two
   texture pages (menu_paint.h) where the menu's pictures leave room, their colours under the first one */
#include "menu_paint.h"
#define PAINT_X 0x300
#define PAINT_Y 0x100
#define PAINT_W 128 /* 16 bit words: two pages */
#define PAINT_H 192

/* The two pages as they are in the video memory; want: zeros */
static void _menu_paint_points(u16 *want) {
    s32 i, k, at = 0;

    for (i = 0; i < (s32)(sizeof(menu_paint_runs) / 2); i++) {
        for (k = menu_paint_runs[i] & 0xFFF; k >= 0; k--, at++) {
            want[at / 4] |= (menu_paint_runs[i] >> 12) << (at % 4 * 4);
        }
    }
    for (i = 0; i < 16; i++) {
        want[(PAINT_H - 1) * PAINT_W + i] = menu_paint_colours[i];
    }
}

typedef struct {
    s16 page, u, v, w, h; /* in menu_paint.h */
    s16 x, y;             /* on the screen; of the snow: when its title has grown */
} MenuPaint;
enum { PAINT_STROKE, PAINT_SPLASH, PAINT_SNOW };
static const MenuPaint s_paint[4][3] = { /* by item: competition, big air, half pipe, free style */
    {{0, 0, 76, 172, 56, -18, -119}, {0, 0, 132, 162, 46, -160, -110}, {1, 0, 84, 150, 22, -153, -114}},
    {{0, 0, 0, 244, 27, -121, -38}, {1, 130, 42, 112, 36, -138, -43}, {1, 134, 106, 98, 22, -129, -48}},
    {{0, 0, 50, 130, 26, -100, -15}, {1, 0, 42, 126, 36, -112, -19}, {1, 0, 128, 118, 22, -103, -24}},
    {{0, 0, 27, 178, 23, -141, -62}, {1, 0, 0, 145, 36, -158, -69}, {1, 0, 106, 131, 22, -149, -74}},
};
static const MenuPaint s_slash = {0, 200, 28, 9, 14, 0, 0};
static const s8 s_comp_y[3] = {-114, -98, -83}; /* TIME, TRICK, CUPS */
static const s16 s_comp_new[2][2] = {{50, 92}, {92, 138}}; /* NEW, LOAD: left and right */
