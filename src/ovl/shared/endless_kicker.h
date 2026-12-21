/* PC: ENDLESS has one big kicker on each course, a little before the finish line (kickers.h builds it as the trick
   contest's). Its jump goes into the fog that hides the way to the next course (endless_race.h). Included in
   Race_Loop.c */
#define KICKERS_ON port_endless()
#define KICKERS_OWN _endless_kicker
#define KICKERS_MOST 1 /* one on each course */
#define ENDLESS_KICK_HEIGHT 700  /* up to its lip */
#define ENDLESS_KICK_LENGTH 3000 /* of its ramp */
#define ENDLESS_KICK_WIDTH 6000  /* as wide as the course lets it be, at most this */
#define ENDLESS_KICK_GAP 2500    /* from the foot of its back to the finish line */
#define ENDLESS_KICK_LIFT 4      /* he jumps off it as many times as high as with the button */
extern u8 *g_WallPoints;
extern u8 *g_WallLines;
static s32 _endless_kicker(s32 (*out)[10], s32 n);
#include "ovl/shared/kickers.h"

/* The kicker before the finish line, as a line of kickers.txt would give it: how many (0 or 1) */
static s32 _endless_kicker(s32 (*out)[10], s32 n) {
    s32 p, i, back = ENDLESS_KICK_HEIGHT * 8 / 5, x, z;
    s32 *a = NULL, *b = NULL, fin = -1;
    double mx, mz, fx, fz, d, ax, az;
    KickSnow s;

    for (p = 0; p < n && fin < 0; p++) { /* the finish line: a line of kind 0x34 */
        CoursePiece *c = &g_CoursePieces[p];
        u16 *ids = FROM32(u16 *, c->lines);

        for (i = 0; i < c->lineCount; i++) {
            u16 *line = (u16 *)(g_WallLines + ids[i] * 6);

            if (line[2] == 0x34) {
                a = (s32 *)(g_WallPoints + line[0] * 8);
                b = (s32 *)(g_WallPoints + line[1] * 8);
                fin = p;
                break;
            }
        }
    }
    if (fin < 4) {
        return 0;
    }
    mx = (a[0] + b[0]) / 2.0;
    mz = (a[1] + b[1]) / 2.0;
    fx = b[1] - a[1]; /* across the line */
    fz = a[0] - b[0];
    d = _kick_sqrt(fx * fx + fz * fz);
    if (d <= 0) {
        return 0;
    }
    fx /= d;
    fz /= d;
    ax = g_CoursePieces[fin].pos[0] - g_CoursePieces[fin - 4].pos[0]; /* the way down the course */
    az = g_CoursePieces[fin].pos[2] - g_CoursePieces[fin - 4].pos[2];
    if (fx * ax + fz * az < 0) {
        fx = -fx;
        fz = -fz;
    }
    d = ENDLESS_KICK_LENGTH + back + ENDLESS_KICK_GAP;
    x = (s32)(mx - fx * d);
    z = (s32)(mz - fz * d);
    if (port_endless_kick_test() > 0 && port_endless_kick_test() + 1 < n) { /* tests: near the start */
        CoursePiece *c = &g_CoursePieces[port_endless_kick_test()];

        fx = c[1].pos[0] - c[0].pos[0];
        fz = c[1].pos[2] - c[0].pos[2];
        d = _kick_sqrt(fx * fx + fz * fz);
        fx = d > 0 ? fx / d : 0;
        fz = d > 0 ? fz / d : 1;
        x = c->pos[0];
        z = c->pos[2];
    }
    for (p = 0; p < n; p++) { /* the piece whose snow is there */
        if (_kick_snow_in(p, x, z, &s)) {
            break;
        }
    }
    if (p == n) {
        return 0;
    }
    out[0][0] = p;
    out[0][1] = x;
    out[0][2] = 0; /* the snow says */
    out[0][3] = z;
    out[0][4] = (s32)(fx * 4096);
    out[0][5] = (s32)(fz * 4096);
    out[0][6] = ENDLESS_KICK_HEIGHT;
    out[0][7] = ENDLESS_KICK_LENGTH;
    out[0][8] = ENDLESS_KICK_WIDTH;
    out[0][9] = ENDLESS_KICK_HEIGHT * 2;
    return 1;
}
