/* The boards that are won: drawn here, not from a file. own_boards.c has them after the player's own ones */
#include "prize_boards.h"
#include "board_file.h"
#include "big_buffer.h"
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

int prize_board(int n, Board *b)
{
    if (n < 0 || n >= PRIZE_BOARDS)
        return 0;
    memset(b, 0, sizeof *b);
    b->style = n % 3;
    b->type = 2;
    neon(b);
    return 1;
}
