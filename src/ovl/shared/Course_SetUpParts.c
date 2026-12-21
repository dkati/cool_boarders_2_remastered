/* for: bp comb free hp omt sbc1 sbc2 tm vs */
extern SceneObject *g_CourseObjects;
extern Coord2 *g_CourseCoords;
extern void GsMapModelingData();
extern void GsLinkObject4();
extern void Rails_SetUp();
extern void RespawnSpots_Mirror();
extern void Course_Mirror();
#if defined(OVL_HP) || defined(OVL_OMT)
#define PARTS_FILE g_CourseFile2
#else
#define PARTS_FILE g_CourseFile
#endif
extern u8 *PARTS_FILE;

#ifdef PORT
void port_smooth_joints(u8 *tmd, const u8 *pieces, s32 n); /* port/smooth_joints.c: no light lines where pieces meet */
#endif

#ifdef NON_MATCHING
/* Set up the moving course parts: n coordinate systems at their places, the
   models of file `tmd` linked to them. On a mirrored course the course data
   is mirrored first, and the places read again. */
void Course_SetUpParts(u8 *tmd, CoursePiece *parts, s32 n) {
    Coord2 *c;
    CoursePiece *p;
    SceneObject *o;
    s32 i, j, count;

    for (i = 0; i < n; i++) {
        p = &parts[i];
        c = &g_CourseCoords[i];
        GsInitCoordinate2(NULL, c);
        c->coord.t[0] = p->pos[0];
        c->flag = 0;
        c->coord.t[1] = p->pos[1];
        c->coord.t[2] = p->pos[2];
        p->walls += TO32(p);
        p->lines += TO32(p);
    }
#ifdef PORT
    port_smooth_joints(tmd, (const u8 *)parts, n);
#endif
    GsMapModelingData(tmd + 4);
    count = *(s32 *)(tmd + 8);
    for (i = 0; i < count; i++) {
        GsLinkObject4(tmd + 0xC + i * 0x1C, &g_CourseObjects[i], 0);
    }
    for (i = 0; i < n; i++) {
        p = &parts[i];
        for (j = 0; j < 6; j++) {
            o = &g_CourseObjects[p->objects[j] - 1];
            if (p->objects[j] != 0) {
                o->coord = TO32(&g_CourseCoords[i]);
                o->attribute = 0;
                p->objects[j] = TO32(o);
            } else if (j == 0) {
                p->objects[0] = TO32(o); /* as the original, though it has no model */
            }
        }
    }
    if (g_Mirrored == -1) {
        Rails_SetUp(g_Race->course, -1);
        RespawnSpots_Mirror();
        Course_Mirror(PARTS_FILE);
        for (i = 0; i < n; i++) {
            p = &parts[i];
            c = &g_CourseCoords[i];
            c->coord.t[0] = p->pos[0];
            c->coord.t[1] = p->pos[1];
            c->flag = 0;
            c->coord.t[2] = p->pos[2];
        }
    } else {
        Rails_SetUp(g_Race->course, 0);
    }
#if defined(PORT) && (defined(OVL_SBC2) || defined(OVL_FREE)) /* the trick contest's kickers (shared/kickers.h), on the course as it now is */
    _kick_build(n);
#endif
}
#else
INCLUDE_ASM(OVL_ASM_DIR, Course_SetUpParts);
#endif
#undef PARTS_FILE
