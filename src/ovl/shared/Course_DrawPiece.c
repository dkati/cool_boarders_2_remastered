/* for: bp comb free hp omt sbc1 sbc2 tm vs */
extern s32 g_PiecesDrawnCount;  /* pieces drawn this frame */
extern void *g_PiecesDrawn; /* their list */
#ifdef PORT
s32 *port_pieces_drawn(void); /* port/vars.c: a longer list */
#endif
extern s32 g_MainPiece;  /* the piece it starts from */
extern s32 g_CourseFog;
extern s32 g_DepthShift;
extern s32 g_ScratchUsed;
extern u8 g_NearScale[], g_FarScale[]; /* screen scales near / far */
extern void GsScaleScreen();
extern void GsGetLs();
extern void GsSetLsMatrix();
extern void GsSortObject4();
extern void NearModel_Draw();
#ifdef OVL_SBC2
extern RiderStart g_Racers[8];
extern u8 g_RacerDistance[];  /* how far away each slot's rider is, in pieces */
#endif
extern s32 Course_IsInFront();
extern void Scenery_Move(DrawTable *ot, s32 a1, s32 kind, s32 id);
extern void PushMatrix(void);
extern void PopMatrix(void);
extern VECTOR *ApplyMatrixLV(MATRIX *m, VECTOR *v0, VECTOR *v1);

#ifdef NON_MATCHING
/* Draw one piece of the course, its ground and its objects (moved by -off
   while drawn),
   then walk on to its neighbours, `depth` steps from the start, up to
   maxd. Past `near` steps a piece is drawn only when it is in view;
   up to `hi` steps its objects get the lit/highlight attribute. */
void Course_DrawPiece(DrawTable *ot, Camera *cam, s32 *off, s32 piece, s32 from, s32 depth, s32 maxd, s32 near, s32 hi) {
    CoursePiece *t = &g_CoursePieces[piece];
#ifdef PORT
    s32 *list = port_pieces_drawn();
#define PIECES_MOST 48 /* PORT_PIECES_MOST */
#else
    s32 *list = (s32 *)g_PiecesDrawn;
#define PIECES_MOST 20
#endif
    s32 shift = 3;
    s32 i, vis, a, b, close;
    Coord2 *co;
    SceneObject *o;
    u32 *scr;
    MATRIX m;
    VECTOR d;

    for (i = 0; i < g_PiecesDrawnCount; i++) {
        if (list[i] == piece) {
            break;
        }
    }
    if (i == g_PiecesDrawnCount && depth < maxd) {
        co = FROM32(Coord2 *, FROM32(SceneObject *, t->objects[0])->coord);
        co->coord.t[0] -= off[0];
        co->coord.t[1] -= off[1];
        co->coord.t[2] -= off[2];
        co->flag = 0;
        vis = 0;
#ifdef OVL_SBC2
        for (i = 0; i < 8; i++) {
            RiderStart *w = &g_Racers[i];

            if (w->piece == piece) {
                g_RacerDistance[w->who] = g_MainPiece >= 0 ? depth : depth + 1;
            }
        }
#endif
        if (near < depth) {
            d.vx = cam->at[0] - cam->from[0];
            d.vy = cam->at[1] - cam->from[1];
            d.vz = cam->at[2] - cam->from[2];
            if (cam->super != 0) {
                PushMatrix();
                ApplyMatrixLV(&cam->coord.work, &d, &d);
                PopMatrix();
            }
            vis = Course_IsInFront(0, &co->coord, &d);
        }
        if (vis != 0 || near >= depth) {
            list[g_PiecesDrawnCount++] = piece;
            if (depth < 2) {
                GsScaleScreen(g_NearScale);
                shift = g_DepthShift + 3;
            } else {
                GsScaleScreen(g_FarScale);
            }
            GsGetLs(co, &m);
            GsSetLsMatrix(&m);
            a = (g_CourseFog != 0) * 8;
            b = a;
            if (hi >= depth) {
#ifdef OVL_VS
                a |= 0x200;
#else
                a |= piece == g_MainPiece ? 0x400 : 0x200;
#endif
                b |= 0x200;
            }
            close = depth < 2;
            scr = (u32 *)((u8 *)0x1F800000 + g_ScratchUsed * 4);
#define DRAW(N, ATTR, DEEP, NEARFN)                                \
    o = FROM32(SceneObject *, t->objects[N]);                                  \
    if (o != NULL) {                                               \
        o->attribute = (ATTR);                                        \
        ot->org += (DEEP);                                \
        if (NEARFN && close) {                                     \
            NearModel_Draw(o, ot, shift, scr);                    \
        } else {                                                   \
            GsSortObject4(o, ot, shift, scr);                      \
        }                                                          \
        ot->org -= (DEEP);                                \
    }
#ifdef OVL_VS
            DRAW(1, (g_CourseFog != 0) * 8, 0x8, 0)
            DRAW(2, b, 0x30, 0)
#else
            DRAW(1, b, 0x8, 0)
            DRAW(2, b, 0x30, 1)
#endif
            DRAW(3, b, 0x8, 1)
            DRAW(4, a, 0x20, 1)
#ifdef OVL_VS
            DRAW(5, b, 0x8, 0)
#else
            DRAW(5, b, 0x8, 1)
#endif
#if defined(PORT) && (defined(OVL_SBC2) || defined(OVL_FREE)) /* the snow without what is under the trick contest's kickers */
            o = FROM32(SceneObject *, t->objects[0]);
            i = o->model;
            o->model = _kick_snow_model(piece, i);
            DRAW(0, a, 0x18, 1)
            o->model = i;
#else
            DRAW(0, a, 0x18, 1)
#endif
#undef DRAW
#if defined(PORT) && (defined(OVL_SBC2) || defined(OVL_FREE)) /* the trick contest's kickers (shared/kickers.h): after the snow, over it */
            _kick_draw(piece, ot, shift, scr, a);
#endif
#ifndef OVL_VS
            Scenery_Move(ot, shift, g_Race->course, piece);
#endif
        }
        co = FROM32(Coord2 *, FROM32(SceneObject *, t->objects[0])->coord);
        co->coord.t[0] += off[0];
        co->coord.t[1] += off[1];
        co->coord.t[2] += off[2];
    }
    if (depth < maxd - 1) {
        for (i = 0; i < 3; i++) {
            s16 nb = t->next[i];
            if (nb != from && nb != -1 && g_PiecesDrawnCount < PIECES_MOST) {
                Course_DrawPiece(ot, cam, off, nb, piece, depth + 1,
                                t->next[2] == -1 ? maxd : maxd - 1, near, hi);
            }
        }
    }
}
#else
INCLUDE_ASM(OVL_ASM_DIR, Course_DrawPiece);
#endif
