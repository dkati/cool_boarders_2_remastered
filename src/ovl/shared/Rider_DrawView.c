/* for: bp comb free hp omt sbc1 sbc2 tm vs */
#if RIDERS > 1
#define VIEW_NEXT Camera_NextView
#else
#define VIEW_NEXT Camera_NextView2
#endif
#if OVL_RIDER == 0
#define VIEW_RIDER Rider_Draw
#else
#define VIEW_RIDER Rider_Draw2
#endif
extern u8 g_NearScale[];
extern s32 g_SnowFalls;    /* draw the snow particles */
extern s32 g_ScratchUsed;
extern void GsScaleScreen();
extern void Sky_Draw();
extern void Snowfall_Draw();
extern void VIEW_NEXT();
extern s32 Camera_Move(Rider *r, s32 hold);
#ifdef PORT
extern s32 port_redraw; /* port/between.c: the picture between two moments, only drawn (Race_DrawFrame.c) */
extern void port_between_hud(void *org); /* port/between.c: the drawing table with the panels and words, kept for it */
extern void GsSetRefView2L();
/* port/weather.c: what falls, in its own way; 0 = the weather is the course's own */
extern s32 port_weather_view(u32 *org, s32 length, MATRIX *m, s32 h, s32 dx, s32 dy, s32 dz, s32 who, s32 how, s32 outside, u32 **next, s32 room);
extern s32 port_packets_left(void); /* port/vars.c */
extern void port_weather_heard(s32 who);
extern void port_track_mark(s32 i, s32 *pos, SVECTOR *tri, s32 *piece, s32 yaw, s32 on); /* port/tracks.c: the boards' lines in the snow */
extern void port_tracks_draw(u32 *table, s32 length, MATRIX *m, s32 *move, s32 h, s32 *org, s32 shift, u32 **next, s32 room);
extern s32 g_DepthShift;
extern MATRIX g_GsViewMatrix;
extern long ReadGeomScreen(void);
#endif
extern void Camera_SetView();
extern void SnowSpray_Draw(DrawTable *ot, SnowSpray *tr, void *coord);
extern void Hud_Draw(DrawTable *ot, void *p, s32 a2, s32 a3);
extern s32 Course_HidesSky(s32 kind, s32 id);
#ifdef OVL_TM
extern void Course_Draw(Rider *r, DrawTable *ot, s32 *off, s32 a3, s32 idx);
#else
extern void Course_Draw(DrawTable *ot, Camera *cam, s32 *off, s32 near, s32 idx);
#endif
extern void VIEW_RIDER(DrawTable *ot, Rider *r, s32 size);
#if RIDERS > 1 && !defined(OVL_FREE)
#define VIEW_MARKS
extern s32 g_DepthShift;
extern s32 Rider_IsOnScreen();
extern void Hud_BlinkRiderMark();
#endif
extern void Flyer_Update(DrawTable *w, Rider *rider);
#ifdef OVL_VS
extern void Figure_PlaceAt(Figure *a, RiderStart *b, void *coord);
#endif

#if defined(OVL_BP) || defined(OVL_HP)
#define VIEW_SKY 3
#else
#define VIEW_SKY 1
#endif

#ifdef NON_MATCHING
/* One frame of a rider's view: handle the
   camera-mode button (the change waits until the camera rig allows it),
   run the camera, draw the sky and course, the snow, then the rider with
   its spray, and the HUD. Returns the course-section result (-1: draw the
   finish backdrop). paused != mode means the view is frozen. */
s32 Rider_DrawView(DrawTable *ot, s32 who, s32 paused, s32 mode, s32 draw) {
    Rider *r = g_Riders[who];
    Camera *cam = r->camera;
    s32 view = cam->view;
    s32 frozen = -(paused != mode);
    RiderStep *b = &r->now;
    s32 air = r->fall;
    s32 sw = 0;
    s32 res, i;
    Rider *o;
#ifdef VIEW_MARKS
    s32 *mark;
#endif
#ifdef OVL_SBC2
    RiderStart *run = r->start, *orun;
    s32 next = run->delay >= 0 ? run->place + 2 : -1;
#endif

#if defined(PORT) && !defined(OVL_VS)
    /* The picture between two moments shows the panels and words of this moment as they are: drawing them moves their
       animations on, so drawn again they would be a step ahead, and words that come in would shake */
    if (!port_redraw) {
        u32 *hud = g_NextPrim;
        Hud_Draw(ot, r, paused, mode);
        port_hud_wide(hud, g_NextPrim);
#ifdef OVL_FREE
        _endless_fog(ot); /* endless.h */
#endif
        port_between_hud(ot->org);
    } else {
        Hud_Draw(ot, r, paused, mode); /* only the arrow, halfway */
    }
#else
    Hud_Draw(ot, r, paused, mode);
#endif
#ifdef PORT
    if (port_redraw) {
        frozen = -1;
    } else
#endif
    if (paused == mode && mode != 3) {
        if (r->rail != 0) {
            if (r->lastRail == 0) {
                cam->viewBack = view;
                if (view == 1) {
                    sw = -1;
                }
            }
#ifdef PORT /* triangle and circle together, as triangle alone is for tricks */
        } else if ((r->last.keys & (g_Buttons[4] | g_Buttons[7])) == (g_Buttons[4] | g_Buttons[7]) &&
                   (r->last2.keys & (g_Buttons[4] | g_Buttons[7])) != (g_Buttons[4] | g_Buttons[7])) {
#else
        } else if ((((u32)r->last.keys ^ (u32)r->last2.keys) & (u32)r->last.keys & g_Buttons[4]) != 0) {
#endif
            if (mode == 0 && (u32)(view - 3) >= 2) {
                sw = -(air == 0);
            }
        } else if (mode == 5) {
            if (view == 1) {
                sw = -1;
            }
        } else if (r->lastRail != 0) {
            if (cam->viewBack != view && air == 0) {
                sw = -1;
            }
        } else if (air != 0) {
            if (r->lastFall == 0) {
                cam->viewBack = view;
                if (view == 1) {
                    sw = -1;
                }
            }
        } else if (r->lastFall != 0 && cam->viewBack != view) {
            sw = -1;
        }
        if (sw == -1 && r->start->delay < 0) {
            VIEW_NEXT(r);
            view = cam->view;
#ifndef OVL_VS
            Camera_SetView(r, view);
#endif
        }
#ifdef OVL_VS
        Camera_SetView(r, view); /* how far away it is depends on the way the screen is split */
#endif
    }
#ifdef PORT
    if (port_redraw) { /* the camera as it is, halfway between two moments */
        GsSetRefView2L(cam->from);
    } else
#endif
    Camera_Move(r, frozen);
#ifdef OVL_TM
    Course_Draw(r, ot, b->pos, VIEW_SKY, cam->piece);
#else
    Course_Draw(ot, cam, b->pos, VIEW_SKY, cam->piece);
#endif
    GsScaleScreen(g_NearScale);
    res = Course_HidesSky(g_Race->course, b->piece);
    if (res == -1) {
        Sky_Draw(ot, (u8 *)0x1F800000 + g_ScratchUsed * 4, mode != 3 ? -1 : 0x96);
    }
#ifdef PORT
    i = port_redraw ? 2 : paused != mode;
    sw = 0;
    if (i == 0) {
        port_weather_heard(who);
    }
    for (o = NULL; i == 0 && who == 0 && sw < RIDERS; sw++) {
        o = g_Riders[sw];
        if (o->record.active != 0 && (u32)o->now.piece < *(u16 *)((u8 *)g_CoursePieces - 4)) {
            port_track_mark(sw, o->now.pos, o->now.corners, g_CoursePieces[o->now.piece].pos, o->turn.vy,
                            o->now.air != 0 || o->rail != 0 || o->now.normal[1] == 0 ? 0 : o->fall != 0 ? 2 : 1);
        }
    }
    {
        s32 move[3];

        move[0] = g_GsViewMatrix.t[0];
        move[1] = g_GsViewMatrix.t[1];
        move[2] = g_GsViewMatrix.t[2];
        port_tracks_draw(ot->org, ot->length, &g_GsViewMatrix, move, ReadGeomScreen(), b->pos, g_DepthShift + 3, &g_NextPrim, port_packets_left());
    }
    o = view != 3 && view != 5 ? r : NULL; /* the camera stands still in those */
    if (port_weather_view(ot->org, ot->length, &g_GsViewMatrix, ReadGeomScreen(), o ? r->last.pos[0] - r->last2.pos[0] : 0,
                          o ? r->last.pos[1] - r->last2.pos[1] : 0, o ? r->last.pos[2] - r->last2.pos[2] : 0, who, i, res == -1,
                          &g_NextPrim, port_packets_left())) {
    } else
#endif
    if (g_SnowFalls != 0) {
        if (view != 3 && view != 5) {
            Snowfall_Draw(ot, r->last.pos[0] - r->last2.pos[0],
                            r->last.pos[1] - r->last2.pos[1],
                            r->last.pos[2] - r->last2.pos[2],
                            1, (u8 *)0x1F800000 + g_ScratchUsed * 4, paused != mode || frozen);
        } else {
            Snowfall_Draw(ot, 0, 0, 0, 1, (u8 *)0x1F800000 + g_ScratchUsed * 4, 0);
        }
    }
    for (i = 0; i < RIDERS; i++) {
        o = g_Riders[i];
        if (o->record.active == 0) {
            continue;
        }
        if (i == who) {
            if (view == 1 && cam->viewStep < 0 && air == 0 && r->rail != 3) {
                continue;
            }
            o->coord.coord.t[0] = 0;
            o->coord.coord.t[1] = 0;
            o->coord.coord.t[2] = 0;
        } else {
            if (draw == 0) {
                continue;
            }
#ifdef OVL_SBC2
            /* the rider two places on, and the ones behind */
            orun = o->start;
            if (next != -1 && orun->delay >= 0 && orun->place == next) {
                continue;
            }
            if (run->time > 0 && run->place < orun->place) {
                continue;
            }
#endif
            o->coord.coord.t[0] = o->now.pos[0] - b->pos[0];
            o->coord.coord.t[1] = o->now.pos[1] - b->pos[1];
            o->coord.coord.t[2] = o->now.pos[2] - b->pos[2];
        }
#ifdef OVL_VS
        if (i != who) {
            /* the other player is drawn with a simpler model: the one of the records 2 and 3 */
            o->start = &g_RiderStarts[2 + i];
            Figure_PlaceAt(&o->figure, o->start, &o->boardCoord);
        }
#elif !defined(OVL_HP)
#ifdef OVL_FREE
        if (i == 0)
#endif
        SnowSpray_Draw(ot, o->spray, &o->coord);
#endif
        VIEW_RIDER(ot, o, i);
#ifdef VIEW_MARKS
        /* a rider behind the camera: the arrow at the edge towards him */
        if (mode == 0 && i != who && Rider_IsOnScreen(ot, o, g_DepthShift + 3, -0x20) == 0) {
            mark = &r->near[who < i ? i - 1 : i].frames;
            Hud_BlinkRiderMark(ot, mark, frozen, ((s16 *)mark)[2],
                            ((cam->yaw
                              - ratan2(o->last.pos[0] - r->last.pos[0],
                                       o->last.pos[2] - r->last.pos[2])) << 20) >> 20);
        }
#endif
#ifdef OVL_VS
        if (i != who) {
            o->start = &g_RiderStarts[i];
            Figure_PlaceAt(&o->figure, o->start, &o->boardCoord);
        }
#endif
        o->coord.coord.t[0] = 0;
        o->coord.coord.t[1] = 0;
        o->coord.coord.t[2] = 0;
    }
    Flyer_Update(ot, r);
#ifdef OVL_TM
    if (r->start->delay >= 0) {
        r->start->delay--;
    }
#endif
    return res;
}
#else
INCLUDE_ASM(OVL_ASM_DIR, Rider_DrawView);
#endif
#undef VIEW_SKY
#undef VIEW_NEXT
#undef VIEW_RIDER
#undef VIEW_MARKS
