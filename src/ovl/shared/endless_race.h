/* PC: the rest of endless.h, with the race's own functions. Included in Race_Loop.c */
extern void Rider_UpdateBoardSound();
extern void World_SetTurn(SVECTOR *r);
extern void World_Turn();
extern void Rider_SetPose(Rider *r, s32 pose, s32 a2, s32 from);
extern void RacePads_Clear(void);
extern s32 g_JumpPower; /* of a jump with the button (Rider_JumpUp.c) */

/* The course is done: the next one follows at once, at this speed */
static void _endless_finish(Rider *r) {
    if (port_endless_finish(g_TimeLimit - g_RaceClock * 33, g_Race->course, (s32 *)g_SectionTimes, r->velocity[0],
                            r->velocity[2]) &&
        !(g_SetupBlock.ridersOpen & 0x20)) {
        g_SetupBlock.ridersOpen |= 0x20;
        port_endless_save(1);
        s_endless.won = 200;
    }
    s_endless.gain = ENDLESS_SHOWN;
    r->timeLeft = port_endless_clock();
}

/* The course before was finished: no start, he goes on riding at its speed, straight down from the gate */
static void _endless_go(Rider *r) {
    s32 m = port_endless_carry() >> 10;
    SVECTOR v;

    World_SetTurn(&r->turn);
    v.vx = 0;
    v.vy = 0;
    v.vz = r->switched != 0 ? m : -m;
    World_Turn(&v, &v);
    r->velocity[0] = v.vx << 10;
    r->velocity[2] = v.vz << 10;
    Rider_SetPose(r, r->switched + 0x24, 1, -1);
    RacePads_Clear();
    s_endless.clear = s_endless.fog ? ENDLESS_FOG_OUT : 0; /* it came out of the fog */
    s_endless.fog = 0;
}

/* Each moment of the race: the fog thickens, and when it is all fog the next course comes */
static void _endless_air(Rider *r) {
    if (s_endless.clear > 0) {
        s_endless.clear--;
    }
    if (s_endless.fog > 0 && ++s_endless.fog >= ENDLESS_FOG_WAIT + ENDLESS_FOG_IN + ENDLESS_FOG_HOLD && g_RaceEnd == 0) {
        g_RaceEnd = 5;
    }
}

/* In Rider_Move, where a jump begins: at the lip of the big kicker he jumps, as with the button but much higher, and
   the fog comes */
static void _endless_launch(Rider *r) {
    Kicker *k = g_Kickers;
    s32 *from, *lip, x = r->now.pos[0], z = r->now.pos[2];
    double dx, dz, len, along;

    if (!port_endless() || r->who < 0 || s_endless.fog != 0 || r->now.air != 0 || r->last.air != 0 ||
        g_KickerCount == 0 || k == NULL || x < k->box[0] || x > k->box[2] || z < k->box[1] || z > k->box[3]) {
        return;
    }
    from = k->at[KICK_ACROSS / 2]; /* the middle of its foot and of its lip */
    lip = k->at[KICK_RAMP * KICK_ACROSS + KICK_ACROSS / 2];
    dx = lip[0] - from[0];
    dz = lip[2] - from[2];
    len = dx * dx + dz * dz;
    along = len > 0 ? ((x - from[0]) * dx + (z - from[2]) * dz) / len : 0; /* 0 at its foot, 1 at the lip */
    if (along >= 0.9 && along < 1.3) {
        r->push[1] -= g_JumpPower * (*(s32 *)r->skills >> 6) / 64 * ENDLESS_KICK_LIFT;
        r->now.air = 2;
        s_endless.fog = 1;
    }
}

/* The run is over. Returns 1 for another one, 0 for the main menu */
static s32 _endless_results(void) {
    static char *const names[4] = {"Courses", "Distance", "Trick points", "Best run"};
    static const u8 texts[4] = {END_COURSES, END_METRES, END_POINTS, END_BEST};
    static char *const what[2] = {"Ride again", "Main menu"};
    s32 sel = 0, wait = 0, i, on, y;
    u32 pad = -1, old, hit, *ot;

    port_endless_end();
    s_endless.results = 1;
    s_endless.fog = 0;
    s_endless.clear = 0;
    for (;; wait++) {
        _race_buffers();
        old = pad;
        pad = RacePads_Read();
        pad |= RacePads_Swap(pad);
        hit = (pad ^ old) & pad;
        ot = g_DrawTable[0]->org + 3;
        _endless_words(ot, "ENDLESS", 0, -0x66, 20, 28, 1, 0x40E0FF);
        for (i = 0; i < 4; i++) {
            y = -0x3A + i * 0x16;
            _endless_words(ot, names[i], -0x78, y, 9, 14, 0, 0x50A0B0);
            _endless_words(ot, port_endless_text(texts[i]), 0x08, y, i == 3 ? 7 : 10, 14, 0, 0xFFFFFF);
        }
        if (port_endless_new_best() && (g_FrameCount >> 3 & 1)) {
            _endless_words(ot, "NEW BEST RUN!", 0, 0x24, 14, 18, 1, 0x40FF40);
        }
        for (i = 0; i < 2; i++) {
            on = i == sel;
            _endless_words(ot, what[i], i ? 0x50 : -0x50, 0x4A, on ? 11 : 9, on ? 17 : 14, 1, on ? 0x40FF40 : 0x505050);
        }
        Screen_FadeLate(g_DrawTable[0], 0x70);
        Race_DrawFrame(5, 5, 0);
        if (hit & 0xA000) {
            sel = !sel;
            SoundQueue_AddEffect(0x11, 0x80);
        }
        if ((hit & 0x840) && wait > 10) {
            SoundQueue_AddEffect(0x12, 0x80);
            return !sel;
        }
    }
}

/* What Race_Loop returns: 10 a race follows, 0 the main menu */
static s32 _endless_end(Rider *r) {
    BoardSound_Stop(0);
    if (g_RaceEnd == 5) {
        _endless_finish(r);
        return 10;
    }
    if (g_RaceEnd == 4) { /* out of time */
        Rider_PoseAtEnd(r, 0, 0);
    }
    if (_endless_results()) {
        port_endless_begin();
        return 10;
    }
    return 0;
}
