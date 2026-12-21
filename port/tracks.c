/* The boards' tracks: the line that each rider leaves in the snow stays until the race is over, the rivals' too. Only seen:
 * nothing rides differently on it, and nothing here is in the game's memory.
 *
 * src/ovl/shared/Rider_DrawView.c says after each moment where the riders are on the snow (port_track_mark) and has the
 * tracks near the camera put into the race's drawing table (port_tracks_draw): each stretch right over the triangle of
 * the course under it, which is as far back in the table as its corners are on average. gpu.c and video_shaders.h draw
 * them: a soft groove that makes the snow under it darker, or one in a colour. */
#include "runtime.h"
#include "big_buffer.h"
#include "tracks.h"
#include <math.h>
#include <string.h>

enum { WHO = 4, POINTS = 8192, FAR_AWAY = 14000 };
typedef struct {
    float side[2][3]; /* the groove's left and right edge, on the course */
    float mid[3];     /* the middle of the triangle of the snow under it */
    float along;      /* how far from where the track began */
    int joined;       /* to the point before it */
} Point;
static Point *points[WHO];
static struct {
    unsigned n;       /* made so far; the last POINTS of them are there */
    float at[3];      /* the last one's place */
    int down;         /* the last moment was on the snow */
} tracks[WHO];

void port_tracks_clear(void) { memset(tracks, 0, sizeof tracks); }

/* Big air master: its hill has no end, so the game puts the riders and the hill back up by one part (tm.c). The tracks go
 * with them: else they lie on the snow ahead, once more every time */
void port_tracks_move(s32 y, s32 z)
{
    for (int i = 0; i < WHO; i++) {
        tracks[i].at[1] += (float)y, tracks[i].at[2] += (float)z;
        for (unsigned k = 0; points[i] && k < tracks[i].n && k < POINTS; k++) {
            Point *p = &points[i][k];
            for (int s = 0; s < 2; s++)
                p->side[s][1] += (float)y, p->side[s][2] += (float)z;
            p->mid[1] += (float)y, p->mid[2] += (float)z;
        }
    }
}

/* Rider i in this moment: his place, the triangle of the snow under him and its piece's place, where the board points
 * (4096 = all round); on: he is on the snow (2 = lying in it) */
void port_track_mark(s32 i, const s32 *pos, const s16 (*tri)[4], const s32 *piece, s32 yaw, s32 on)
{
    if (i < 0 || i >= WHO)
        return;
    float go[3], far = 0;
    for (int k = 0; k < 3; k++)
        go[k] = (float)pos[k] - tracks[i].at[k], far += go[k] * go[k];
    far = sqrtf(far);
    if (!opt_tracks || !on || far > 900) { /* in the air, or put somewhere else */
        tracks[i].down = 0;
        for (int k = 0; k < 3; k++)
            tracks[i].at[k] = (float)pos[k];
        if (!opt_tracks || !on)
            return;
        far = 0;
    }
    if (tracks[i].down && far < 50)
        return;
    if (!points[i])
        points[i] = big_buffer(POINTS * sizeof(Point));
    float a[3], b[3], n[3], mid[3];
    for (int k = 0; k < 3; k++) {
        a[k] = (float)(tri[1][k] - tri[0][k]);
        b[k] = (float)(tri[2][k] - tri[0][k]);
        mid[k] = (float)piece[k] + (float)(tri[0][k] + tri[1][k] + tri[2][k]) / 3;
    }
    for (int k = 0; k < 3; k++)
        n[k] = a[(k + 1) % 3] * b[(k + 2) % 3] - a[(k + 2) % 3] * b[(k + 1) % 3];
    float turn = (float)yaw * 6.2831853f / 4096, dx = far > 0 ? go[0] : sinf(turn), dz = far > 0 ? go[2] : cosf(turn);
    float flat = sqrtf(dx * dx + dz * dz);
    if (flat < 0.01f || fabsf(n[1]) < 1)
        return;
    dx /= flat, dz /= flat;
    float across = fabsf(sinf(turn) * dz - cosf(turn) * dx); /* 1 = the board slides sideways */
    float half = on == 2 ? 75 : 24 + 60 * across * across;
    Point *p = &points[i][tracks[i].n % POINTS];
    for (int s = 0; s < 2; s++) {
        float x = (s ? half : -half) * dz, z = (s ? -half : half) * dx;
        p->side[s][0] = (float)pos[0] + x;
        p->side[s][1] = (float)pos[1] - (n[0] * x + n[2] * z) / n[1];
        p->side[s][2] = (float)pos[2] + z;
        if (fabsf(p->side[s][1] - (float)pos[1]) > 2 * half) /* a wall is no snow */
            p->side[s][1] = (float)pos[1];
    }
    memcpy(p->mid, mid, sizeof mid);
    p->joined = tracks[i].down && tracks[i].n > 0;
    p->along = p->joined ? points[i][(tracks[i].n - 1) % POINTS].along + far : 0;
    tracks[i].n++;
    tracks[i].down = 1;
    for (int k = 0; k < 3; k++)
        tracks[i].at[k] = (float)pos[k];
}

static unsigned rainbow(float t) /* 0-1 round */
{
    unsigned c = 0;
    for (int k = 0; k < 3; k++) {
        float v = 0.55f + 0.6f * cosf(6.2831853f * (t - (float)k / 3));
        c |= (unsigned)((v < 0 ? 0 : v > 1 ? 1 : v) * 255) << k * 8;
    }
    return c;
}

/* 0xBBGGRR; 0 = as the snow is */
unsigned effect_colour(int kind, float along)
{
    static const unsigned colours[] = {0, 0xFF8A20, 0xB040FF, 0x50E030};
    return kind == EFFECT_RAINBOW ? rainbow(along / 4000) : kind > 0 && kind < EFFECT_RAINBOW ? colours[kind] : 0;
}

/* The tracks that this view sees. m: the view's turn and place, from org on the course; h: the distance to the screen;
 * a place z away is in the table at z >> shift */
void port_tracks_draw(u32 *table, s32 length, const s16 *m, const s32 *move, s32 h, const s32 *org, s32 shift, u8 **next, s32 room)
{
    Track *p = (Track *)(void *)*next;
    room -= 0x4000;
    for (int i = 0; i < WHO && opt_tracks; i++) {
        unsigned n = tracks[i].n, first = n > POINTS - 1 ? n - (POINTS - 1) : 0;
        int known = 0; /* the point before is worked out */
        float v[2][2][3] = {{{0}}}, key[2] = {0};
        for (unsigned k = first; k < n && room >= (s32)sizeof *p; k++) {
            const Point *q = &points[i][k % POINTS];
            float dx = q->side[0][0] - (float)org[0], dz = q->side[0][2] - (float)org[2];
            if (dx * dx + dz * dz > (float)FAR_AWAY * FAR_AWAY) {
                known = 0;
                continue;
            }
            memcpy(v[0], v[1], sizeof v[0]);
            key[0] = key[1];
            for (int s = 0; s < 3; s++) {
                const float *a = s < 2 ? q->side[s] : q->mid;
                float d[3] = {a[0] - (float)org[0], a[1] - (float)org[1], a[2] - (float)org[2]}, o[3];
                for (int r = 0; r < 3; r++)
                    o[r] = ((float)m[r * 3] * d[0] + (float)m[r * 3 + 1] * d[1] + (float)m[r * 3 + 2] * d[2]) / 4096 + (float)move[r];
                if (s < 2)
                    memcpy(v[1][s], o, sizeof o);
                else
                    key[1] = o[2];
            }
            int both = known && q->joined;
            known = 1;
            if (!both || (v[0][0][2] < 60 && v[1][0][2] < 60) || (v[0][1][2] < 60 && v[1][1][2] < 60))
                continue;
            float x[4], y[4], z[4], near = FAR_AWAY, off = 0;
            for (int c = 0; c < 4; c++) { /* before, left and right; now, left and right */
                const float *a = v[c >> 1][c & 1], *b = v[!(c >> 1)][c & 1];
                float t = a[2] < 60 ? (60 - a[2]) / (b[2] - a[2]) : 0; /* cut where the camera is */
                z[c] = a[2] + (b[2] - a[2]) * t;
                x[c] = (a[0] + (b[0] - a[0]) * t) * (float)h / z[c];
                y[c] = (a[1] + (b[1] - a[1]) * t) * (float)h / z[c];
                near = z[c] < near ? z[c] : near;
                off += fabsf(x[c]) > 300 || fabsf(y[c]) > 400;
            }
            if (off >= 4)
                continue;
            float alpha = (FAR_AWAY - near) / (FAR_AWAY * 0.6f), back = key[0] < key[1] ? key[0] : key[1];
            back = back < near + 700 ? back : near + 700; /* what is near is cut into smaller triangles (NearModel_Draw.c) */
            s32 place = ((s32)(back / 4) >> shift) + 0x18 - 2; /* the snow is put 0x18 further back (Course_DrawPiece.c) */
            place = place < 1 ? 1 : place >= 1 << length ? (1 << length) - 1 : place;
            *p = (Track){.tag = (table[place] & 0xFFFFFF) | 5u << 24, .code = (u32)TRACK_CODE << 24, .mark = TRACK_MARK,
                         .colour = effect_colour(i == 0 ? port_track_colour() : 0, q->along), .alpha = alpha > 1 ? 1 : alpha};
            for (int c = 0; c < 4; c++) {
                p->x[c] = x[c], p->y[c] = y[c], p->z[c] = z[c];
                p->xy[c] = (u32)(u16)(s16)(x[c] < -999 ? -999 : x[c] > 999 ? 999 : x[c]) | (u32)(u16)(s16)(y[c] < -999 ? -999 : y[c] > 999 ? 999 : y[c]) << 16;
            }
            table[place] = (u32)(uptr)p & 0xFFFFFF;
            p++;
            room -= (s32)sizeof *p;
        }
    }
    *next = (u8 *)p;
}

