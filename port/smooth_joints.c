/* Smooth joints between the pieces of a course. Each piece of a course is a model of its own, and the
 * snow of two pieces meets at the same points; but each piece keeps its own normals there (the way the
 * snow faces, which sets how much light it gets), and they differ by a few degrees. So the light jumps
 * where two pieces meet, and a straight line shows across the snow: the PS1's low picture hid it, a
 * sharp one does not. Before the course's models are set up (Course_SetUpParts), the normals that meet
 * at one point are made the same, their average, where they differ by less than SMOOTH_MOST: real edges,
 * such as snow meeting a wall, stay. Only the light changes, not the shape: riding is the same. */
#include "runtime.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

enum { SMOOTH_MOST = 30 };              /* degrees */
enum { PIECE_SIZE = 0x38, PIECE_OBJECTS = 0x20 };
static const int slots[] = {0, 4};       /* the snow, and the banks at its sides */

typedef struct {
    s32 x, y, z; /* the point on the course */
    s16 *normal;
    u32 object;
} Corner;

static int by_place(const void *a, const void *b)
{
    const Corner *p = a, *q = b;
    if (p->x != q->x)
        return p->x < q->x ? -1 : 1;
    if (p->y != q->y)
        return p->y < q->y ? -1 : 1;
    if (p->z != q->z)
        return p->z < q->z ? -1 : 1;
    if (p->normal != q->normal)
        return p->normal < q->normal ? -1 : 1;
    return 0;
}

static int by_normal(const void *a, const void *b)
{
    const Corner *p = a, *q = b;
    if (p->normal != q->normal)
        return p->normal < q->normal ? -1 : 1;
    return by_place(a, b);
}

/* tmd: the course's models, not yet set up (offsets, not addresses); pieces: n pieces of 0x38 bytes */
void port_smooth_joints(u8 *tmd, const u8 *pieces, s32 n)
{
    u32 objects = *(const u32 *)(tmd + 8), count = 0, room = 0;
    u8 *table = tmd + 0xC;
    Corner *all = NULL;
    if (*(const u32 *)(tmd + 4) & 1) /* set up already: the Big Air Master has the same models more than once */
        return;
    for (s32 i = 0; i < n; i++) {
        const u8 *piece = pieces + i * PIECE_SIZE;
        const s32 *pos = (const s32 *)piece, *object = (const s32 *)(piece + PIECE_OBJECTS);
        for (size_t s = 0; s < sizeof slots / sizeof *slots; s++) {
            u32 o = (u32)object[slots[s]];
            if (!o || o > objects)
                continue;
            const u32 *head = (const u32 *)(table + (o - 1) * 0x1C); /* vertices, count, normals, count, primitives, count */
            const s16 *v = (const s16 *)(table + head[0]);
            s16 *nm = (s16 *)(table + head[2]);
            const u8 *p = table + head[4];
            for (u32 k = 0; k < head[5]; k++) {
                u8 ilen = p[1], flag = p[2], mode = p[3];
                if (mode == 0x34 && flag == 0 && ilen == 6) /* a lit, smooth, textured triangle: N V pairs after the texture */
                    for (int c = 0; c < 3; c++) {
                        u16 ni = *(const u16 *)(p + 16 + 4 * c), vi = *(const u16 *)(p + 18 + 4 * c);
                        if (ni >= head[3] || vi >= head[1])
                            continue;
                        if (count == room) {
                            room = room ? room * 2 : 4096;
                            Corner *more = realloc(all, room * sizeof *all);
                            if (!more) {
                                free(all);
                                return;
                            }
                            all = more;
                        }
                        all[count++] = (Corner){pos[0] + v[vi * 4], pos[1] + v[vi * 4 + 1], pos[2] + v[vi * 4 + 2], nm + ni * 4, o};
                    }
                p += 4 + ilen * 4;
            }
        }
    }
    if (!count)
        return;
    /* a normal used at more than one point is left: changing it for one would move the light at the others */
    qsort(all, count, sizeof *all, by_normal);
    u32 kept = 0;
    for (u32 i = 0; i < count;) {
        u32 j = i + 1, places = 1;
        for (; j < count && all[j].normal == all[i].normal; j++)
            places += by_place(&all[j - 1], &all[j]) != 0;
        if (places == 1)
            all[kept++] = all[i];
        i = j;
    }
    /* the points where more than one piece meets: their normals become their average */
    qsort(all, kept, sizeof *all, by_place);
    for (u32 i = 0; i < kept;) {
        u32 j = i + 1;
        int pieces_here = 1;
        for (; j < kept && all[j].x == all[i].x && all[j].y == all[i].y && all[j].z == all[i].z; j++)
            pieces_here += all[j].object != all[j - 1].object;
        if (pieces_here > 1) {
            double sx = 0, sy = 0, sz = 0;
            for (u32 k = i; k < j; k++) {
                const s16 *m = all[k].normal;
                double len = sqrt((double)m[0] * m[0] + (double)m[1] * m[1] + (double)m[2] * m[2]);
                if (len > 0)
                    sx += m[0] / len, sy += m[1] / len, sz += m[2] / len;
            }
            double len = sqrt(sx * sx + sy * sy + sz * sz);
            int near = len > 0;
            for (u32 k = i; k < j && near; k++) {
                const s16 *m = all[k].normal;
                double ml = sqrt((double)m[0] * m[0] + (double)m[1] * m[1] + (double)m[2] * m[2]);
                near = ml > 0 && (m[0] * sx + m[1] * sy + m[2] * sz) / (ml * len) > cos(SMOOTH_MOST * M_PI / 180);
            }
            if (near)
                for (u32 k = i; k < j; k++) {
                    s16 *m = all[k].normal;
                    m[0] = (s16)lround(sx / len * 4096), m[1] = (s16)lround(sy / len * 4096), m[2] = (s16)lround(sz / len * 4096);
                }
        }
        i = j;
    }
    free(all);
}
