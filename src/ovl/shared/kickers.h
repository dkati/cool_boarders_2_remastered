/* Kickers in the trick contest (only the PC program; part of trick_contest.h, OVL_SBC2). The places are in
   kickers.txt (port/kickers.c), which F4 in the race adds to: each kicker starts where the player was, facing the
   way he went.

   The course's snow is coarse (a triangle is about 2300 units across), so a kicker cannot be made by lifting its
   points. Each kicker is its own fine piece of snow on top: a grid that follows the course under it, lifted into a
   ramp that curves up to the lip, a back that falls away behind it, and rounded sides, so that it can be ridden from
   anywhere and nothing about it is upright. Its faces take the picture of the snow under each of them.

   It is drawn with the piece of the course under its lip, after that piece's snow (Course_DrawPiece.c): the course
   is drawn back to front, with nothing that keeps the snow behind it. So the snow under a kicker is not drawn at all,
   or a large triangle of it could cover the ramp (_kick_cut). And the ground under a rider (Ground_Height.c)
   is the kicker's where it is higher than the snow, for whichever piece he is on, with the snow's face, so all that
   the snow makes him do stays. */
#ifndef KICKERS_H
#define KICKERS_H
#ifndef KICKERS_ON /* the free ride's ENDLESS has its own (endless_kicker.h) */
#define KICKERS_ON CONTEST_ON
#endif

extern s32 port_kickers_read(s32 course, s32 mirrored, s32 (*out)[10], s32 most); /* port/kickers.c */
extern void port_kicker_mark(s32 course, s32 mirrored, s32 piece, s32 x, s32 y, s32 z, s32 dx, s32 dz);
extern s32 port_kicker_key(void); /* port/platform.c: F4 was pressed */
extern s32 port_packets_left(void); /* port/vars.c: room for what is drawn */
extern s32 port_kicker_paint(u16 *out, u16 *colours); /* port/kickers.c: the big air's pink, from the disc */
extern void *port_kicker_room(s32 bytes); /* port/kickers.c: memory that 4-byte pointers reach */
extern Coord2 *g_CourseCoords;
extern void GsMapModelingData();
extern void GsLinkObject4();
extern void GsSortObject4();
extern void VectorNormal();
static const u8 Ground_FindFaceIn[0x1E][4]; /* Ground_FindFace.c: the size of each kind of face, and its corners */

#ifndef KICKERS_MOST
#define KICKERS_MOST 24
#endif
#define KICK_RAMP 10    /* steps up the ramp */
#define KICK_BACK 4     /* and down its back */
#define KICK_SIDE 3     /* across: on each rounded side, and the flat top */
#define KICK_ALONG (KICK_RAMP + KICK_BACK + 1)
#define KICK_ACROSS (3 * KICK_SIDE + 1)
#define KICK_POINTS (KICK_ALONG * KICK_ACROSS)
#define KICK_FACES ((KICK_ALONG - 1) * (KICK_ACROSS - 1) * 2)
#define KICK_FACE_SIZE 36 /* the most that one takes. The kinds of textured triangles, as the snow's under it:
                             0x34 lit and smooth (28 bytes), 0x25 unlit with one shade (28, in tunnels),
                             0x35 unlit with a shade at each corner (36, on a part of course 6) */
#define KICK_PACKETS (KICK_FACES * 40 + 0x1000) /* the room its faces take to draw, with some to spare */

/* A model file (TMD) of one object, as Course_SetUpParts maps and links them */
typedef struct {
    u32 id, flags, count;
    u32 object[7]; /* vertices, count, normals, count, faces, count, scale: from here */
    SVECTOR points[KICK_POINTS];
    SVECTOR normals[KICK_POINTS];
    u8 faces[KICK_FACES * KICK_FACE_SIZE]; /* one right after the other, whatever their sizes */
} KickerModel;

typedef struct {
    s32 piece;                /* drawn with it */
    s32 box[4];               /* on the course: smallest x, z and largest x, z */
    s32 at[KICK_POINTS][3];   /* its points on the course */
    u16 tri[KICK_FACES][3];   /* its triangles, turned as those of the snow (Ground_FindFace's test) */
    s32 from;                 /* the piece it was marked on */
    double hole[4][2];        /* x, z of the corners of the snow that it hides, a little inside its edge */
    SceneObject object;
} Kicker;

static Kicker *g_Kickers; /* KICKERS_MOST of each, in port_kicker_room: as variables they would be too large */
static KickerModel *g_KickerModels;
static s32 g_KickerCount;
static s32 g_KickerCoursePieces; /* the course's pieces */
static u8 g_KickerPieces[512]; /* CONTEST_PIECES: pieces with a kicker, for the riders in the short form */

/* The ramp is painted pink as the big air's kickers, its lip darker. The trick contest's race has the free ride's
   pictures, not the competition's that have the paint: a strip of it is put where nothing is, beside the words of the
   points (trick_contest.h), its colours beside it */
#define KICK_PAINT_X 192 /* the strip of 64 x 16 points: page 3 */
#define KICK_PAINT_Y 240
#define KICK_PAINT_CLUT_X 256 /* its colours, and the lip's */
#define KICK_PAINT_CLUT_Y 240
static s32 g_KickerPaint; /* the paint is there */

/* The snow at x, z of the course: the face of piece p, or of one near it, under that place */
typedef struct {
    s32 y;          /* the snow's height there */
    s32 c[3][3];    /* the face's corners on the course */
    u8 *face;       /* its record, if it has a picture (KICK_FACE_SIZE; or 0x24, lit but not smooth); else NULL */
    s16 *normals;   /* of its model */
} KickSnow;

static s32 _kick_snow_in(s32 p, s32 x, s32 z, KickSnow *s) {
    CoursePiece *part = &g_CoursePieces[p];
    SceneObject *o = FROM32(SceneObject *, part->objects[0]);
    ModelObject *m;
    SVECTOR *v;
    u8 *rec;
    s32 ax = x - part->pos[0], az = z - part->pos[2];
    s32 i, j, k, c, left, size;
    u32 n;
    SVECTOR t[4];

    if (o == NULL || o->model == 0 || ax < -0x7FFF || ax > 0x7FFF || az < -0x7FFF || az > 0x7FFF) {
        return 0;
    }
    m = FROM32(ModelObject *, o->model);
    v = FROM32(SVECTOR *, m->points);
    rec = FROM32(u8 *, m->faces);
    n = m->faceCount;
    for (i = 0; i < (s32)n; i++, rec += size) {
        k = rec[3] - 0x20;
        if (k < 0 || k >= 0x1E || Ground_FindFaceIn[k][0] == 0) {
            return 0; /* not a kind that Ground_FindFace knows: it would be lost there too */
        }
        size = Ground_FindFaceIn[k][0];
        for (j = 0; j < 3; j++) {
            t[j] = v[*(u16 *)(rec + Ground_FindFaceIn[k][j + 1])];
        }
        t[3] = t[0];
        left = 3;
        for (j = 0; j < 3; j++) { /* as Ground_FindFace */
            c = (ax - t[j].vx) * (t[j + 1].vz - t[j].vz) - (az - t[j].vz) * (t[j + 1].vx - t[j].vx);
            if (c < 0 || (c == 0 && --left == 0)) {
                break;
            }
        }
        if (j < 3) {
            continue;
        }
        for (j = 0; j < 3; j++) {
            s->c[j][0] = t[j].vx + part->pos[0];
            s->c[j][1] = t[j].vy + part->pos[1];
            s->c[j][2] = t[j].vz + part->pos[2];
        }
        s->face = ((rec[3] == 0x34 || rec[3] == 0x24) && rec[2] == 0) || rec[3] == 0x25 || rec[3] == 0x35 ? rec : NULL;
        s->normals = FROM32(s16 *, m->normals);
        return 1;
    }
    return 0;
}

/* The pieces that a kicker marked on p can be on: p, the pieces before and after it, and those it touches */
static void _kick_pieces(s32 p, s32 *near) {
    near[0] = p;
    near[1] = p + 1;
    near[2] = p - 1;
    near[3] = p + 2;
    near[4] = g_CoursePieces[p].next[0];
    near[5] = g_CoursePieces[p].next[1];
    near[6] = g_CoursePieces[p].next[2];
}

/* Where x, z is in triangle c: the shares of its corners, out of 1 */
static void _kick_shares(s32 (*c)[3], s32 x, s32 z, double *w) {
    double ax = c[1][0] - c[0][0], az = c[1][2] - c[0][2];
    double bx = c[2][0] - c[0][0], bz = c[2][2] - c[0][2];
    double px = x - c[0][0], pz = z - c[0][2];
    double d = ax * bz - bx * az;

    if (d == 0) {
        w[0] = 1;
        w[1] = w[2] = 0;
        return;
    }
    w[1] = (px * bz - bx * pz) / d;
    w[2] = (ax * pz - px * az) / d;
    w[0] = 1 - w[1] - w[2];
}

/* The snow at x, z: piece p, or one near it */
static s32 _kick_snow(s32 p, s32 n, s32 x, s32 z, KickSnow *s) {
    s32 near[7], i;
    double w[3];

    _kick_pieces(p, near);
    for (i = 0; i < 7; i++) {
        if (near[i] >= 0 && near[i] < n && _kick_snow_in(near[i], x, z, s)) {
            _kick_shares(s->c, x, z, w);
            s->y = (s32)(w[0] * s->c[0][1] + w[1] * s->c[1][1] + w[2] * s->c[2][1]);
            return near[i] + 1;
        }
    }
    return 0;
}

static s32 _kick_sqrt(double v) {
    double r = v > 0 ? v : 0, x = r > 1 ? r / 2 : 1;
    s32 i;

    for (i = 0; i < 40; i++) {
        x = (x + r / x) / 2;
    }
    return (s32)x;
}

/* Turn triangle t so that the inside passes Ground_FindFace's test, as every face of the snow that it finds */
static void _kick_turn(Kicker *k, u16 *t) {
    s32 *a = k->at[t[0]], *b = k->at[t[1]], *c = k->at[t[2]];
    double mx = (a[0] + b[0] + c[0]) / 3.0, mz = (a[2] + b[2] + c[2]) / 3.0;
    u16 s;

    if ((mx - a[0]) * (b[2] - a[2]) - (mz - a[2]) * (b[0] - a[0]) < 0) {
        s = t[1];
        t[1] = t[2];
        t[2] = s;
    }
}

/* Across the kicker: the flat top of half width `top`, and the sides round down to the snow over `side` */
static void _kick_across(s32 top, s32 side, double *across, double *out) {
    double u;
    s32 j;

    for (j = 0; j < KICK_ACROSS; j++) {
        if (j <= KICK_SIDE) {
            u = 1 - (double)j / KICK_SIDE;
            across[j] = -top - side * u;
        } else if (j <= 2 * KICK_SIDE) {
            u = 0;
            across[j] = -top + 2.0 * top * (j - KICK_SIDE) / KICK_SIDE;
        } else {
            u = (double)(j - 2 * KICK_SIDE) / KICK_SIDE;
            across[j] = top + side * u;
        }
        out[j] = 1 - u * u * (3 - 2 * u);
    }
}

/* How many points of the kicker's edge, starting at x, z, are on the course's snow; not on a bank or in a wall */
static s32 _kick_edge_on_snow(s32 p, s32 n, double x, double z, double fx, double fz, double rx, double rz,
                              double *along, double *across) {
    s32 i, j, on = 0;
    KickSnow s;

    for (i = 0; i < KICK_ALONG; i++) {
        for (j = 0; j < KICK_ACROSS; j++) {
            if (i != 0 && i != KICK_ALONG - 1 && j != 0 && j != KICK_ACROSS - 1) {
                continue;
            }
            on += _kick_snow(p, n, (s32)(x + fx * along[i] + rx * across[j]), (s32)(z + fz * along[i] + rz * across[j]), &s) != 0;
        }
    }
    return on;
}

#define KICK_EDGE (2 * KICK_ALONG + 2 * KICK_ACROSS - 4) /* points on the edge */
#define KICK_HOLE 60                                  /* how far inside its edge the snow under it ends */
#define KICK_STEP 100                                 /* how far it is moved at a time to fit */

/* One kicker: in = piece, x, y, z, dx, dz, height, length, width, side (port/kickers.c). 0 = it does not fit.
   Where its edge is not on the snow (marked beside a wall) it moves to the side, the least it must and at most half
   its width, until all of it is; where that is not enough, it is narrower too */
static s32 _kick_make(Kicker *k, KickerModel *m, s32 *in, s32 n) {
    s32 hgt = in[6], len = in[7], top = in[8] / 2, side = in[9], back = hgt * 8 / 5;
    s32 i, j, f, e, piece, dp;
    double fx, fz, rx, rz, d = _kick_sqrt((double)in[4] * in[4] + (double)in[5] * in[5]);
    double along[KICK_ALONG], up[KICK_ALONG], across[KICK_ACROSS], out[KICK_ACROSS], w[3], u, h;
    s16 *sn;
    s32 snowNormal[3];
    KickSnow s, lip;
    u8 *rec, *r;

    if (d <= 0 || in[0] < 0 || in[0] >= n) {
        return 0;
    }
    fx = in[4] / d;
    fz = in[5] / d;
    rx = fz;
    rz = -fx;
    { /* the place where it fits */
        s32 widest = top, most = top + side, best = -1, bestShift = 0, bestTop = top, wide, t, shift, on;

        for (i = 0; i < KICK_ALONG; i++) { /* only how far along: the rest is worked out below */
            along[i] = i <= KICK_RAMP ? (double)len * i / KICK_RAMP : len + (double)back * (i - KICK_RAMP) / KICK_BACK;
        }
        for (wide = 10; wide >= 4 && best < KICK_EDGE; wide -= 2) {
            top = widest * wide / 10;
            _kick_across(top, side, across, out);
            for (t = 0; t <= 2 * most / KICK_STEP; t++) {
                shift = (t + 1) / 2 * KICK_STEP * (t & 1 ? 1 : -1); /* 0, then each side in turn */
                on = _kick_edge_on_snow(in[0], n, in[1] + rx * shift, in[3] + rz * shift, fx, fz, rx, rz, along, across);
                if (on > best) {
                    best = on;
                    bestShift = shift;
                    bestTop = top;
                }
                if (on == KICK_EDGE) {
                    break;
                }
            }
        }
        top = bestTop;
        in[1] += (s32)(rx * bestShift);
        in[3] += (s32)(rz * bestShift);
    }
    for (i = 0; i < KICK_ALONG; i++) { /* the ramp curves up to the lip; the back falls away, flat at its foot */
        if (i <= KICK_RAMP) {
            u = (double)i / KICK_RAMP;
            along[i] = len * u;
            up[i] = hgt * u * u;
        } else {
            u = (double)(i - KICK_RAMP) / KICK_BACK;
            along[i] = len + back * u;
            up[i] = hgt * (1 - u) * (1 - u);
        }
    }
    _kick_across(top, side, across, out);
    /* the piece it is drawn with: the one under the lip */
    piece = _kick_snow(in[0], n, (s32)(in[1] + fx * len), (s32)(in[3] + fz * len), &lip);
    if (!piece || !_kick_snow(in[0], n, in[1], in[3], &s)) {
        return 0;
    }
    dp = piece - 1;
    k->piece = dp;
    k->from = in[0];
    for (i = 0; i < 4; i++) { /* its corners, one after another */
        u = i == 0 || i == 3 ? 10 : len + back - KICK_HOLE;
        h = (i < 2 ? -1 : 1) * (top + side - KICK_HOLE);
        k->hole[i][0] = in[1] + fx * u + rx * h;
        k->hole[i][1] = in[3] + fz * u + rz * h;
    }
    k->box[0] = k->box[1] = 0x7FFFFFFF;
    k->box[2] = k->box[3] = -0x7FFFFFFF;
    for (i = 0; i < KICK_ALONG; i++) {
        for (j = 0; j < KICK_ACROSS; j++) {
            s32 *p = k->at[i * KICK_ACROSS + j];

            p[0] = (s32)(in[1] + fx * along[i] + rx * across[j]);
            p[2] = (s32)(in[3] + fz * along[i] + rz * across[j]);
            if (_kick_snow(in[0], n, p[0], p[2], &lip)) {
                p[1] = lip.y;
            } else { /* off the course: the plane of the snow where it starts */
                _kick_shares(s.c, p[0], p[2], w);
                p[1] = (s32)(w[0] * s.c[0][1] + w[1] * s.c[1][1] + w[2] * s.c[2][1]);
            }
            p[1] -= (s32)(up[i] * out[j]); /* up is less */
            if (p[0] - g_CoursePieces[dp].pos[0] < -0x7FFF || p[0] - g_CoursePieces[dp].pos[0] > 0x7FFF ||
                p[2] - g_CoursePieces[dp].pos[2] < -0x7FFF || p[2] - g_CoursePieces[dp].pos[2] > 0x7FFF ||
                p[1] - g_CoursePieces[dp].pos[1] < -0x7FFF || p[1] - g_CoursePieces[dp].pos[1] > 0x7FFF) {
                return 0;
            }
            k->box[0] = p[0] < k->box[0] ? p[0] : k->box[0];
            k->box[1] = p[2] < k->box[1] ? p[2] : k->box[1];
            k->box[2] = p[0] > k->box[2] ? p[0] : k->box[2];
            k->box[3] = p[2] > k->box[3] ? p[2] : k->box[3];
            m->points[i * KICK_ACROSS + j].vx = (s16)(p[0] - g_CoursePieces[dp].pos[0]);
            m->points[i * KICK_ACROSS + j].vy = (s16)(p[1] - g_CoursePieces[dp].pos[1]);
            m->points[i * KICK_ACROSS + j].vz = (s16)(p[2] - g_CoursePieces[dp].pos[2]);
            m->points[i * KICK_ACROSS + j].pad = 0;
        }
    }
    /* the way the snow faces where it starts, for the side of the kicker's normals that the light is on */
    snowNormal[0] = 0;
    snowNormal[1] = -4096;
    snowNormal[2] = 0;
    if (s.face != NULL && (s.face[3] & 1) == 0) { /* (an unlit face has none) */
        sn = s.normals + *(u16 *)(s.face + 16) * 4;
        snowNormal[0] = sn[0];
        snowNormal[1] = sn[1];
        snowNormal[2] = sn[2];
    }
    for (i = 0; i < KICK_ALONG; i++) {
        for (j = 0; j < KICK_ACROSS; j++) {
            s32 *a0 = k->at[(i > 0 ? i - 1 : i) * KICK_ACROSS + j], *a1 = k->at[(i < KICK_ALONG - 1 ? i + 1 : i) * KICK_ACROSS + j];
            s32 *b0 = k->at[i * KICK_ACROSS + (j > 0 ? j - 1 : j)], *b1 = k->at[i * KICK_ACROSS + (j < KICK_ACROSS - 1 ? j + 1 : j)];
            double ax = a1[0] - a0[0], ay = a1[1] - a0[1], az = a1[2] - a0[2];
            double bx = b1[0] - b0[0], by = b1[1] - b0[1], bz = b1[2] - b0[2];
            double nx = ay * bz - az * by, ny = az * bx - ax * bz, nz = ax * by - ay * bx;
            SVECTOR *o = &m->normals[i * KICK_ACROSS + j];

            h = (double)_kick_sqrt(nx * nx + ny * ny + nz * nz);
            if (h <= 0) {
                nx = snowNormal[0], ny = snowNormal[1], nz = snowNormal[2], h = 4096;
            }
            if (nx * snowNormal[0] + ny * snowNormal[1] + nz * snowNormal[2] < 0) {
                h = -h;
            }
            o->vx = (s16)(nx * 4096 / h);
            o->vy = (s16)(ny * 4096 / h);
            o->vz = (s16)(nz * 4096 / h);
            o->pad = 0;
        }
    }
    /* the faces: each with the picture of the snow under its middle, its corners where they would be on it */
    f = 0;
    rec = NULL;
    r = m->faces;
    for (i = 0; i < KICK_ALONG - 1; i++) {
        for (j = 0; j < KICK_ACROSS - 1; j++) {
            s32 a = i * KICK_ACROSS + j;
            u16 quad[2][3];

            quad[0][0] = a;
            quad[0][1] = a + KICK_ACROSS;
            quad[0][2] = a + KICK_ACROSS + 1;
            quad[1][0] = a;
            quad[1][1] = a + KICK_ACROSS + 1;
            quad[1][2] = a + 1;
            for (e = 0; e < 2; e++) {
                u16 *t = k->tri[f];
                s32 mx, mz, c, lo[2], hi[2], uv, kind;

                t[0] = quad[e][0];
                t[1] = quad[e][1];
                t[2] = quad[e][2];
                _kick_turn(k, t);
                mx = (k->at[t[0]][0] + k->at[t[1]][0] + k->at[t[2]][0]) / 3;
                mz = (k->at[t[0]][2] + k->at[t[1]][2] + k->at[t[2]][2]) / 3;
                if (_kick_snow(in[0], n, mx, mz, &lip) && lip.face != NULL) {
                    rec = lip.face;
                    s = lip;
                }
                if (rec == NULL) {
                    if (s.face == NULL) {
                        return 0; /* no snow with a picture here */
                    }
                    rec = s.face;
                }
                kind = (rec[3] & 1) != 0 ? rec[3] : 0x34; /* as the snow under it, lit or unlit */
                r[0] = kind == 0x25 ? 0x07 : 0x09;        /* GPU words */
                r[1] = kind == 0x35 ? 0x08 : 0x06;        /* words after the head */
                r[2] = rec[2];
                r[3] = kind;
                *(u16 *)(r + 6) = *(u16 *)(rec + 6);   /* palette */
                *(u16 *)(r + 10) = *(u16 *)(rec + 10); /* page */
                *(u16 *)(r + 14) = 0;
                for (uv = 0; uv < 2; uv++) {
                    lo[uv] = rec[4 + uv];
                    hi[uv] = rec[4 + uv];
                    for (c = 1; c < 3; c++) {
                        lo[uv] = rec[4 + c * 4 + uv] < lo[uv] ? rec[4 + c * 4 + uv] : lo[uv];
                        hi[uv] = rec[4 + c * 4 + uv] > hi[uv] ? rec[4 + c * 4 + uv] : hi[uv];
                    }
                }
                for (c = 0; c < 3; c++) {
                    _kick_shares(s.c, k->at[t[c]][0], k->at[t[c]][2], w);
                    for (uv = 0; uv < 2; uv++) {
                        h = w[0] * rec[4 + uv] + w[1] * rec[8 + uv] + w[2] * rec[12 + uv] + 0.5;
                        r[4 + c * 4 + uv] = (u8)(h < lo[uv] ? lo[uv] : h > hi[uv] ? hi[uv] : h);
                    }
                    if (kind == 0x35) { /* its shade there: between those of the snow's corners */
                        for (uv = 0; uv < 3; uv++) {
                            h = w[0] * rec[16 + uv] + w[1] * rec[20 + uv] + w[2] * rec[24 + uv] + 0.5;
                            r[16 + c * 4 + uv] = (u8)(h < 0 ? 0 : h > 255 ? 255 : h);
                        }
                        r[19 + c * 4] = 0;
                        *(u16 *)(r + 28 + c * 2) = t[c];
                    } else if (kind == 0x25) {
                        *(u16 *)(r + 20 + c * 2) = t[c];
                    } else {
                        *(u16 *)(r + 16 + c * 4) = t[c]; /* the normal of each point has its number */
                        *(u16 *)(r + 18 + c * 4) = t[c];
                    }
                }
                if (kind == 0x25) { /* its shade */
                    memcpy(r + 16, rec + 16, 4);
                }
                if (kind != 0x34) { /* the end of the record */
                    *(u16 *)(r + 4 + r[1] * 4 - 2) = 0;
                }
                if (g_KickerPaint && i < KICK_RAMP && j >= KICK_SIDE && j < 2 * KICK_SIDE) { /* the ramp: painted */
                    *(u16 *)(r + 6) = (KICK_PAINT_CLUT_Y << 6) | ((KICK_PAINT_CLUT_X >> 4) + (i == KICK_RAMP - 1));
                    *(u16 *)(r + 10) = (*(u16 *)(rec + 10) & 0x60) | (KICK_PAINT_X >> 6); /* 4 bits, its blending */
                    for (c = 0; c < 3; c++) {
                        r[4 + c * 4] = (u8)((t[c] % KICK_ACROSS - KICK_SIDE) * 63 / KICK_SIDE);
                        r[5 + c * 4] = (u8)(KICK_PAINT_Y + (t[c] / KICK_ACROSS & 1) * 15);
                    }
                }
                r += 4 + r[1] * 4;
                f++;
            }
        }
    }
    m->id = 0x41;
    m->flags = 0;
    m->count = 1;
    m->object[0] = (u32)((u8 *)m->points - (u8 *)m->object);
    m->object[1] = KICK_POINTS;
    m->object[2] = (u32)((u8 *)m->normals - (u8 *)m->object);
    m->object[3] = KICK_POINTS;
    m->object[4] = (u32)((u8 *)m->faces - (u8 *)m->object);
    m->object[5] = KICK_FACES;
    m->object[6] = 0;
    GsMapModelingData((u8 *)m + 4);
    GsLinkObject4((u8 *)m->object, &k->object, 0);
    k->object.coord = TO32(&g_CourseCoords[dp]);
    k->object.attribute = 0;
    k->object.id = 0;
    for (i = in[0] < dp ? in[0] : dp; i <= (in[0] > dp ? in[0] : dp) && i < 512; i++) {
        g_KickerPieces[i] = 1;
    }
    return 1;
}

/* The snow of a piece as it is drawn, without what is under the kickers: a model file of its own. The course's stays as
   it is for all that rides on it */
#define KICK_CUTS (KICKERS_MOST * 3)
#define KICK_CUT_POINTS 2048 /* the most in one piece */
#define KICK_CUT_FACES 2048
#define KICK_CUT_ROOM 0x200000 /* for all of them */

typedef struct {
    double v[11]; /* x, y, z in the piece; place in the picture; normal; shade */
} KickCorner;

typedef struct {
    s32 piece;
    SceneObject object;
} KickCut;

static KickCut g_KickCuts[KICK_CUTS];
static s32 g_KickCutCount;
static u32 *g_KickCutRoom; /* on the PC side, with g_KickCutNow after it: as variables they would be too large */
static s32 g_KickCutUsed; /* words */
typedef struct { /* the piece that is being cut */
    SVECTOR points[KICK_CUT_POINTS], normals[KICK_CUT_POINTS];
    s32 pointCount, normalCount, faceCount, size, full;
    u8 faces[KICK_CUT_FACES * KICK_FACE_SIZE];
} KickCutNow;
static KickCutNow *g_KickCutNow;

static s16 _kick_round(double v) {
    return (s16)(v < 0 ? v - 0.5 : v + 0.5);
}

/* Split polygon in (n corners) at the line from a to b: the part on the side of `sign` into out, how many corners */
static s32 _kick_split(KickCorner *in, s32 n, double *a, double *b, double sign, KickCorner *out) {
    s32 i, j, count = 0;

    for (i = 0; i < n; i++) {
        KickCorner *p = &in[i], *q = &in[(i + 1) % n];
        double dp = sign * ((b[0] - a[0]) * (p->v[2] - a[1]) - (b[1] - a[1]) * (p->v[0] - a[0]));
        double dq = sign * ((b[0] - a[0]) * (q->v[2] - a[1]) - (b[1] - a[1]) * (q->v[0] - a[0]));

        if (dp >= 0) {
            out[count++] = *p;
        }
        if ((dp > 0 && dq < 0) || (dp < 0 && dq > 0)) {
            for (j = 0; j < 11; j++) {
                out[count].v[j] = p->v[j] + (q->v[j] - p->v[j]) * dp / (dp - dq);
            }
            count++;
        }
    }
    return count;
}

/* One more face for the piece: that of record rec, with other corners (c) or as it is (NULL) */
static void _kick_cut_add(u8 *rec, KickCorner **c) {
    s32 k = rec[3] - 0x20, size = Ground_FindFaceIn[k][0], i, j;
    u8 *r = g_KickCutNow->faces + g_KickCutNow->size;

    if (g_KickCutNow->faceCount >= KICK_CUT_FACES || g_KickCutNow->pointCount + 3 > KICK_CUT_POINTS ||
        g_KickCutNow->normalCount + 3 > KICK_CUT_POINTS) {
        g_KickCutNow->full = 1;
        return;
    }
    memcpy(r, rec, size);
    r[0] = 0; /* GsLinkObject4 counts the faces of a kind here */
    r[1] = (size - 4) / 4;
    g_KickCutNow->size += size;
    g_KickCutNow->faceCount++;
    for (i = 0; c != NULL && i < 3; i++) {
        double *v = c[i]->v;
        SVECTOR *o = &g_KickCutNow->points[g_KickCutNow->pointCount];
        s32 at = Ground_FindFaceIn[k][i + 1];

        o->vx = _kick_round(v[0]);
        o->vy = _kick_round(v[1]);
        o->vz = _kick_round(v[2]);
        o->pad = 0;
        *(u16 *)(r + at) = g_KickCutNow->pointCount++;
        if ((rec[3] & 4) != 0) {
            r[4 + i * 4] = (u8)_kick_round(v[3]);
            r[5 + i * 4] = (u8)_kick_round(v[4]);
        }
        if (rec[3] == 0x30 || rec[3] == 0x34) {
            o = &g_KickCutNow->normals[g_KickCutNow->normalCount];
            o->vx = _kick_round(v[5]);
            o->vy = _kick_round(v[6]);
            o->vz = _kick_round(v[7]);
            o->pad = 0;
            *(u16 *)(r + at - 2) = g_KickCutNow->normalCount++;
        }
        for (j = 0; j < 3 && rec[3] == 0x35; j++) {
            r[16 + i * 4 + j] = (u8)_kick_round(v[8 + j]);
        }
    }
}

/* Face rec without what is under kickers i and after */
static void _kick_cut_face(u8 *rec, KickCorner *poly, s32 n, s32 p, s32 i, s32 whole) {
    KickCorner inside[2][16], outside[16];
    s32 near[7], j, e, m, on;

    for (; i < g_KickerCount; i++) {
        Kicker *k = &g_Kickers[i];
        double turn = (k->hole[1][0] - k->hole[0][0]) * (k->hole[2][1] - k->hole[1][1]) -
                      (k->hole[1][1] - k->hole[0][1]) * (k->hole[2][0] - k->hole[1][0]);
        double sign = turn > 0 ? 1 : -1, c[4][2];

        _kick_pieces(k->from, near);
        for (j = 0; j < 7 && near[j] != p; j++) {
        }
        if (j == 7) {
            continue;
        }
        for (e = 0; e < 4; e++) {
            c[e][0] = k->hole[e][0] - g_CoursePieces[p].pos[0];
            c[e][1] = k->hole[e][1] - g_CoursePieces[p].pos[2];
        }
        memcpy(inside[0], poly, n * sizeof(KickCorner));
        m = n;
        on = 0;
        for (e = 0; e < 4 && m >= 3; e++) { /* is any of it under the kicker? */
            m = _kick_split(inside[on], m, c[e], c[(e + 1) % 4], sign, inside[on ^ 1]);
            on ^= 1;
        }
        if (m < 3) {
            continue;
        }
        memcpy(inside[0], poly, n * sizeof(KickCorner));
        m = n;
        on = 0;
        for (e = 0; e < 4; e++) { /* then what is outside each of its edges stays */
            s32 left = _kick_split(inside[on], m, c[e], c[(e + 1) % 4], -sign, outside);

            if (left >= 3) {
                _kick_cut_face(rec, outside, left, p, i + 1, 0);
            }
            m = _kick_split(inside[on], m, c[e], c[(e + 1) % 4], sign, inside[on ^ 1]);
            on ^= 1;
        }
        return;
    }
    if (whole) {
        _kick_cut_add(rec, NULL);
        return;
    }
    for (j = 1; j < n - 1; j++) {
        KickCorner *t[3];
        double area;

        t[0] = &poly[0];
        t[1] = &poly[j];
        t[2] = &poly[j + 1];
        area = (t[1]->v[0] - t[0]->v[0]) * (t[2]->v[2] - t[0]->v[2]) - (t[1]->v[2] - t[0]->v[2]) * (t[2]->v[0] - t[0]->v[0]);
        if (area > 200 || area < -200) { /* not a sliver */
            _kick_cut_add(rec, t);
        }
    }
}

/* The snow of piece p without what is under the kickers, if there are any on it */
static void _kick_cut(s32 p) {
    SceneObject *o = FROM32(SceneObject *, g_CoursePieces[p].objects[0]);
    ModelObject *m;
    KickCut *cut = &g_KickCuts[g_KickCutCount];
    SVECTOR *v, *normals;
    u8 *rec;
    u32 *at, *object, words;
    s32 i, j, k, n;

    if (g_KickCutRoom == NULL) {
        g_KickCutRoom = port_kicker_room(KICK_CUT_ROOM + sizeof(KickCutNow));
        g_KickCutNow = (KickCutNow *)((u8 *)g_KickCutRoom + KICK_CUT_ROOM);
    }
    if (g_KickCutRoom == NULL || g_KickCutCount >= KICK_CUTS || o == NULL || o->model == 0) {
        return;
    }
    m = FROM32(ModelObject *, o->model);
    if (m->pointCount > KICK_CUT_POINTS || m->normalCount > KICK_CUT_POINTS) {
        return;
    }
    v = FROM32(SVECTOR *, m->points);
    normals = FROM32(SVECTOR *, m->normals);
    memcpy(g_KickCutNow->points, v, m->pointCount * sizeof(SVECTOR));
    memcpy(g_KickCutNow->normals, normals, m->normalCount * sizeof(SVECTOR));
    g_KickCutNow->pointCount = m->pointCount;
    g_KickCutNow->normalCount = m->normalCount;
    g_KickCutNow->faceCount = g_KickCutNow->size = g_KickCutNow->full = 0;
    rec = FROM32(u8 *, m->faces);
    n = m->faceCount;
    for (i = 0; i < n; i++) {
        KickCorner c[3];

        k = rec[3] - 0x20;
        if (k < 0 || k >= 0x1E || Ground_FindFaceIn[k][0] == 0) {
            return;
        }
        if (rec[3] != 0x20 && rec[3] != 0x24 && rec[3] != 0x25 && rec[3] != 0x30 && rec[3] != 0x34 && rec[3] != 0x35) {
            return; /* (no course's snow has others) */
        }
        for (j = 0; j < 3; j++) {
            s32 at3 = Ground_FindFaceIn[k][j + 1];
            SVECTOR *s = &v[*(u16 *)(rec + at3)];

            memset(&c[j], 0, sizeof c[j]);
            c[j].v[0] = s->vx;
            c[j].v[1] = s->vy;
            c[j].v[2] = s->vz;
            c[j].v[3] = rec[4 + j * 4];
            c[j].v[4] = rec[5 + j * 4];
            if (rec[3] == 0x30 || rec[3] == 0x34) {
                s = &normals[*(u16 *)(rec + at3 - 2)];
                c[j].v[5] = s->vx;
                c[j].v[6] = s->vy;
                c[j].v[7] = s->vz;
            } else if (rec[3] == 0x35) {
                c[j].v[8] = rec[16 + j * 4];
                c[j].v[9] = rec[17 + j * 4];
                c[j].v[10] = rec[18 + j * 4];
            }
        }
        _kick_cut_face(rec, c, 3, p, 0, 1);
        rec += Ground_FindFaceIn[k][0];
    }
    words = 3 + 7 + (g_KickCutNow->pointCount + g_KickCutNow->normalCount) * 2 + g_KickCutNow->size / 4;
    if (g_KickCutNow->full || g_KickCutNow->faceCount == 0 || g_KickCutUsed + words > KICK_CUT_ROOM / 4) {
        return; /* drawn as it was */
    }
    at = &g_KickCutRoom[g_KickCutUsed];
    g_KickCutUsed += words;
    at[0] = 0x41;
    at[1] = 0;
    at[2] = 1;
    object = at + 3;
    object[0] = 7 * 4;
    object[1] = g_KickCutNow->pointCount;
    object[2] = object[0] + object[1] * sizeof(SVECTOR);
    object[3] = g_KickCutNow->normalCount;
    object[4] = object[2] + object[3] * sizeof(SVECTOR);
    object[5] = g_KickCutNow->faceCount;
    object[6] = 0;
    memcpy((u8 *)object + object[0], g_KickCutNow->points, object[1] * sizeof(SVECTOR));
    memcpy((u8 *)object + object[2], g_KickCutNow->normals, object[3] * sizeof(SVECTOR));
    memcpy((u8 *)object + object[4], g_KickCutNow->faces, g_KickCutNow->size);
    GsMapModelingData((u8 *)at + 4);
    GsLinkObject4((u8 *)object, &cut->object, 0);
    cut->piece = p;
    g_KickCutCount++;
}

/* The model to draw piece p's snow with, instead of `model` */
static s32 _kick_snow_model(s32 p, s32 model) {
    s32 i;

    for (i = 0; i < g_KickCutCount; i++) {
        if (g_KickCuts[i].piece == p) {
            return g_KickCuts[i].object.model;
        }
    }
    return model;
}

/* After the course is set up (Course_SetUpParts.c), mirrored or not: the kickers of this course */
static void _kick_build(s32 n) {
    s32 in[KICKERS_MOST][10], near[7], i, j, count;

    g_KickerCount = 0;
    g_KickCutCount = 0;
    g_KickCutUsed = 0;
    g_KickerCoursePieces = n;
    memset(g_KickerPieces, 0, sizeof(g_KickerPieces));
    if (!KICKERS_ON) {
        return;
    }
    if (g_Kickers == NULL) {
        g_Kickers = port_kicker_room(KICKERS_MOST * (s32)(sizeof(Kicker) + sizeof(KickerModel)));
        if (g_Kickers == NULL) {
            return;
        }
        g_KickerModels = (KickerModel *)(g_Kickers + KICKERS_MOST);
    }
#ifdef KICKERS_OWN
    count = KICKERS_OWN(in, n);
#else
    count = port_kickers_read(g_Race->course, g_Mirrored != 0, in, KICKERS_MOST);
#endif
    g_KickerPaint = 0;
    if (count > 0) {
        u16 strip[16 * 16], colours[32];
        RECT rc;

        if (port_kicker_paint(strip, colours)) {
            rc.x = KICK_PAINT_X;
            rc.y = KICK_PAINT_Y;
            rc.w = 16;
            rc.h = 16;
            LoadImage(&rc, (u_long *)strip);
            DrawSync(0);
            rc.x = KICK_PAINT_CLUT_X;
            rc.y = KICK_PAINT_CLUT_Y;
            rc.w = 32;
            rc.h = 1;
            LoadImage(&rc, (u_long *)colours);
            DrawSync(0);
            g_KickerPaint = 1;
        }
    }
    for (i = 0; i < count; i++) {
        if (_kick_make(&g_Kickers[g_KickerCount], &g_KickerModels[g_KickerCount], in[i], n)) {
            g_KickerCount++;
        }
    }
    for (i = 0; i < g_KickerCount; i++) {
        _kick_pieces(g_Kickers[i].from, near);
        for (j = 0; j < 7; j++) {
            if (near[j] >= 0 && near[j] < n && _kick_snow_model(near[j], 0) == 0) {
                _kick_cut(near[j]);
            }
        }
    }
}

/* Is the place at of piece part on a kicker? Then the triangle of the last frame is not enough (Ground_Height.c) */
static s32 _kick_near(CoursePiece *part, SVECTOR *at) {
    s32 x = at->vx + part->pos[0], z = at->vz + part->pos[2], i;
    Kicker *k;

    for (i = 0; i < g_KickerCount; i++) {
        k = &g_Kickers[i];
        if (x >= k->box[0] && x <= k->box[2] && z >= k->box[1] && z <= k->box[3]) {
            return 1;
        }
    }
    return 0;
}

/* The ground at `at` of piece part, where Ground_FindFace found the snow (r: its height and face): a kicker's
   triangle there instead if it is higher, in q as Ground_FindFace gives it */
static s32 _kick_ground(CoursePiece *part, SVECTOR *at, RiderStep *q, s32 r) {
    s32 x = at->vx + part->pos[0], z = at->vz + part->pos[2];
    s32 best = r >> 16, found = 0, i, f, j, c, left, y, max, sh;
    s32 nrm[3];
    Kicker *k;
    SVECTOR v[4];
    VECTOR o;

    for (i = 0; i < g_KickerCount; i++) {
        k = &g_Kickers[i];
        if (x < k->box[0] || x > k->box[2] || z < k->box[1] || z > k->box[3]) {
            continue;
        }
        for (f = 0; f < KICK_FACES; f++) {
            s32 *p[4];

            for (j = 0; j < 3; j++) {
                p[j] = k->at[k->tri[f][j]];
            }
            p[3] = p[0];
            left = 3;
            for (j = 0; j < 3; j++) {
                c = (x - p[j][0]) * (p[j + 1][2] - p[j][2]) - (z - p[j][2]) * (p[j + 1][0] - p[j][0]);
                if (c < 0 || (c == 0 && --left == 0)) {
                    break;
                }
            }
            if (j < 3) {
                continue;
            }
            for (j = 0; j < 3; j++) { /* as Ground_FindFace, in the piece's own places */
                v[j].vx = (s16)(p[j][0] - part->pos[0]);
                v[j].vy = (s16)(p[j][1] - part->pos[1]);
                v[j].vz = (s16)(p[j][2] - part->pos[2]);
            }
            o.vx = (v[1].vy - v[0].vy) * (v[2].vz - v[1].vz) - (v[1].vz - v[0].vz) * (v[2].vy - v[1].vy);
            o.vy = (v[1].vz - v[0].vz) * (v[2].vx - v[1].vx) - (v[1].vx - v[0].vx) * (v[2].vz - v[1].vz);
            o.vz = (v[1].vx - v[0].vx) * (v[2].vy - v[1].vy) - (v[1].vy - v[0].vy) * (v[2].vx - v[1].vx);
            max = o.vx < 0 ? -o.vx : o.vx;
            c = o.vy < 0 ? -o.vy : o.vy;
            max = c > max ? c : max;
            c = o.vz < 0 ? -o.vz : o.vz;
            max = c > max ? c : max;
            for (sh = 0, max >>= 14; max > 0; max >>= 1) {
                sh++;
            }
            o.vx >>= sh;
            o.vy >>= sh;
            o.vz >>= sh;
            VectorNormal(&o, &o);
            c = o.vy != 0 ? o.vy : 1;
            y = (o.vx * (v[0].vx - at->vx) + c * v[0].vy + o.vz * (v[0].vz - at->vz)) / c;
            if (y < best) { /* higher: up is less */
                best = y;
                found = 1;
                nrm[0] = o.vx;
                nrm[1] = o.vy;
                nrm[2] = o.vz;
                for (j = 0; j < 3; j++) {
                    q->corners[j] = v[j];
                }
            }
            break; /* the grid has one triangle at each place */
        }
    }
    if (!found) {
        return r;
    }
    q->normal[0] = nrm[0];
    q->normal[1] = nrm[1];
    q->normal[2] = nrm[2];
    q->normal[3] = 0;
    if (best < -0x8000) {
        best = -0x8000;
    }
    return (best << 16) | (r & 0xFFFF);
}

/* Draw the kickers of piece `piece` after its snow, as Course_DrawPiece draws its objects. Never cut up as near
   objects are (NearModel_Draw): its faces are small already, and the pieces would not fit in the packets' room */
static void _kick_draw(s32 piece, DrawTable *ot, s32 shift, u32 *scr, s32 attribute) {
    s32 i;
    Kicker *k;

    for (i = 0; i < g_KickerCount; i++) {
        k = &g_Kickers[i];
        if (k->piece != piece || port_packets_left() < KICK_PACKETS) {
            continue;
        }
        k->object.attribute = attribute;
        ot->org += 0x8;
        GsSortObject4(&k->object, ot, shift, scr);
        ot->org -= 0x8;
    }
}

#ifndef KICKERS_OWN
/* F4 in the race: a kicker where the player is, facing the way he goes (or down the course, standing) */
static void _kick_mark(Rider *r) {
    s32 p = r->now.piece, n = g_KickerCoursePieces;
    s32 dx = r->now.pos[0] - r->last2.pos[0], dz = r->now.pos[2] - r->last2.pos[2];

    if (p < 0 || p >= n) {
        return;
    }
    if (dx * dx + dz * dz < 20 * 20) {
        s32 a = p + 1 < n ? p : p - 1;

        if (a < 0) {
            return;
        }
        dx = g_CoursePieces[a + 1].pos[0] - g_CoursePieces[a].pos[0];
        dz = g_CoursePieces[a + 1].pos[2] - g_CoursePieces[a].pos[2];
    }
    port_kicker_mark(g_Race->course, g_Mirrored != 0, p, r->now.pos[0], r->now.pos[1], r->now.pos[2], dx, dz);
}
#endif

#endif
