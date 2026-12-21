extern s32 Ground_FindFace();

#ifdef NON_MATCHING
/* Height of the ground under pos, for ground query q. If q's triangle is
   from track part idx and pos is still over it, its plane gives the
   height; else the part is searched (layer 0 = the ground, else its second
   layer) and q gets the new triangle, part (-1 = nothing there), place and
   height. */
s32 Ground_Height(VECTOR *pos, s32 idx, RiderStep *q, s32 layer) {
    CoursePiece *part = &g_CoursePieces[idx];
    SVECTOR *v = q->corners;
    s32 *n = q->normal;
    VECTOR p = *pos;
    SVECTOR at;
    SceneObject *l;
    u8 *list = NULL;
    s32 i = 0, left = 3, ny, r, y, c;

    if (layer == 0) {
        list = FROM32(u8 *, FROM32(SceneObject *, part->objects[0])->model);
    } else {
        l = FROM32(SceneObject *, part->objects[3]);
        if (l != NULL) {
            list = FROM32(u8 *, l->model);
        }
    }
    at.vx = p.vx - part->pos[0];
    at.vy = p.vy - part->pos[1];
    at.vz = p.vz - part->pos[2];
#if defined(PORT) && (defined(OVL_SBC2) || defined(OVL_FREE)) /* on a kicker of the trick contest (shared/kickers.h) the snow's plane is not
                                          enough: look again */
    if (idx == q->piece && !_kick_near(part, &at)) {
#else
    if (idx == q->piece) {
#endif
        v[3] = v[0];
        for (; i < 3; i++) {
            /* which side of the edge (the GTE's outer product, 16 bits) */
            c = (s16)(at.vx - v[i].vx) * (s16)(v[i + 1].vz - v[i].vz)
                - (s16)(at.vz - v[i].vz) * (s16)(v[i + 1].vx - v[i].vx);
            if (c < 0 || (c == 0 && --left == 0)) {
                break;
            }
        }
    }
    if (i < 3) {
        if (list != NULL) {
            r = Ground_FindFace(list, &at, q);
#if defined(PORT) && (defined(OVL_SBC2) || defined(OVL_FREE))
            if (layer == 0 && (s16)r >= 0) {
                r = _kick_ground(part, &at, q, r);
            }
#endif
            if ((s16)r < 0) {
                idx = -1;
            }
        } else {
            r = 0xFFFF;
            idx = -1;
        }
        q->face = (s16)r;
        y = (r >> 16) + part->pos[1];
    } else {
        ny = n[1] != 0 ? n[1] : 1;
        y = (n[0] * (v[0].vx - at.vx) + ny * v[0].vy + n[2] * (v[0].vz - at.vz)) / ny + part->pos[1];
    }
    q->piece = idx;
    *(VECTOR *)q->pos = p;
    q->height = y;
    return y;
}
#else
INCLUDE_ASM(OVL_ASM_DIR, Ground_Height);
#endif
