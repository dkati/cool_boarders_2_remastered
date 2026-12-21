/* for: bp free hp omt sbc1 sbc2 tm */
extern void Speaker_Say();  /* start a tune */
extern void Race_StartFrame();
extern void Race_DrawFrame();
extern u32 RacePads_Read(void);
extern s32 RacePads_Swap(u32 pad);
extern u8 g_EndDarkness;     /* how dark the picture is */
#if defined(OVL_SBC1) || defined(OVL_SBC2) || defined(OVL_TM)
#define TIMED_POSE
#endif
#define TUNE BY_TUNE
#if defined(OVL_BP) || defined(OVL_FREE)
#define BY_TUNE 0x14
#elif defined(OVL_SBC2)
#define BY_TUNE 0x21
#elif defined(OVL_TM)
#define BY_TUNE 0xC
#else
#define BY_TUNE -1 /* none */
#endif
#if defined(OVL_OMT) || defined(OVL_SBC1) || defined(OVL_TM)
#define TURN_BY 0
#else
#define TURN_BY -1
#endif
#ifdef OVL_TM
#define FADE Screen_Fade
#else
#define FADE Screen_FadeLate
#endif
#if defined(OVL_HP) || defined(OVL_FREE)
#define POSE_STEP Rider_SetPose
#else
#define POSE_STEP Rider_SetPose2
#endif
#if defined(OVL_FREE) || defined(OVL_SBC2)
#define VIEW_TURN Race_MeasureSpeeds
#else
#define VIEW_TURN Race_MeasureSpeeds2
#endif
#ifdef OVL_FREE
#define VIEW_MOVE Rider_UpdateBoardSound
#else
#define VIEW_MOVE Rider_UpdateBoardSound2
#endif
extern void FADE(DrawTable *w, u8 v);
extern void POSE_STEP();
extern void VIEW_TURN();
extern void VIEW_MOVE();

#ifdef NON_MATCHING
/* After the race: the riders pose while the camera goes round, with a
   tune. Some overlays wait for the panel (r->endSign = -2), the others
   three seconds or a button, and then go dark. */
void Rider_PoseAtEnd(Rider *r, Rider *r2) {
    EndPose pose[RIDERS];
    EndPose *p;
    Rider *o;
    s32 i;
    u32 pad;
    s32 other;
#if defined(PORT) && defined(OVL_FREE)
    s32 shown = 0;
#endif
#ifdef TIMED_POSE
    u32 prev = 0;
    s32 time = 0;
#endif

    r->tilt = 0;
    r->countFalls = 0;
    if (r2 != NULL) {
        r2->tilt = 0;
        r2->countFalls = 0;
    }
    for (i = 0; i < RIDERS; i++) {
        pose[i].anim[0] = 0x5E;
        pose[i].anim[1] = 0x5F;
        pose[i].base = 0;
        pose[i].which = 0;
        pose[i].step = 1;
    }
    r->endSign = 0;
    g_EndDarkness = 0;
    Speaker_Say(TUNE);
#ifdef TIMED_POSE
    pad = 0;
    for (;; time++) {
        prev = pad;
#else
    do {
#endif
        Race_StartFrame();
        pad = RacePads_Read();
        other = RacePads_Swap(pad);
        r->now.keys = pad;
        if (r2 != NULL) {
            r2->now.keys = other;
        }
        FADE(g_DrawTable[0], g_EndDarkness);
        for (i = 0; i < RIDERS; i++) {
            p = &pose[i];
            o = g_Riders[i];
            if (o->figure.pose == p->anim[0] + p->base && o->figure.framesLeft == -1) {
                p->which = 1;
                p->step = 2;
            }
            POSE_STEP(o, p->anim[p->which] + pose[0].base, p->step, 0);
        }
        VIEW_TURN(2, TURN_BY);
        VIEW_MOVE(r, r->moved);
        Race_DrawFrame(5, 5, -1);
#ifdef TIMED_POSE
        if (((pad ^ prev) & pad & g_Buttons[15]) != 0 && time < 180) {
            time = 180;
        }
        if (g_EndDarkness == 0xFF) {
            break;
        }
        if (time >= 180) {
            g_EndDarkness = g_EndDarkness + 5 < 0x100 ? g_EndDarkness + 5 : 0xFF;
        }
    }
#else
#if defined(PORT) && defined(OVL_FREE)
        if (port_endless() && ++shown >= 90) { /* its own results, not the menu that comes now */
            break;
        }
#endif
    } while (r->endSign != -2);
#endif
}
#else
INCLUDE_ASM(OVL_ASM_DIR, Rider_PoseAtEnd);
#endif
#undef FADE
#undef POSE_STEP
#undef VIEW_TURN
#undef VIEW_MOVE
#undef TUNE
#undef TURN_BY
#undef TIMED_POSE
#undef BY_TUNE
