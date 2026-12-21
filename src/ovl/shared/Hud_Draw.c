/* for: bp comb free hp omt sbc1 sbc2 tm vs */
#if defined(OVL_OMT) || defined(OVL_SBC1)
#define FEW_PANELS /* only the last trick and the score */
#endif
extern s32 Hud_DrawFakieSign();
#ifndef FEW_PANELS
extern void Hud_DrawTurns();
#endif
#if defined(OVL_COMB) || defined(OVL_FREE) || defined(OVL_HP) || defined(OVL_TM) || defined(OVL_SBC2) || defined(OVL_VS)
extern void Hud_DrawCheckpoint();
#endif

/* Where the counters of the panel are (as in COMB), and the score panel */
#if defined(OVL_COMB) || defined(OVL_FREE)
#define SCORE Hud_DrawScore
#elif defined(OVL_SBC2)
#define SCORE Hud_DrawScore2
#else
#ifdef FEW_PANELS
#define SCORE Hud_DrawScore
#elif defined(OVL_BP)
#define SCORE Hud_DrawScore2
#else
#define SCORE Hud_DrawScore3
#endif
#endif
extern void SCORE();

#if defined(OVL_COMB) || defined(OVL_FREE) || defined(OVL_TM) || defined(OVL_VS)
#define LAP_PANEL Hud_DrawBigWords
extern void LAP_PANEL();
#elif defined(OVL_SBC2)
#define LAP_PANEL Hud_DrawLapSign
extern void LAP_PANEL();
#endif
#if defined(OVL_COMB) || defined(OVL_FREE) || defined(OVL_HP) || defined(OVL_SBC2)
extern void Hud_DrawFalls();
#endif
#if defined(OVL_COMB) || defined(OVL_FREE) || defined(OVL_HP)
extern void Hud_DrawCourseSign();
#endif
#if !defined(OVL_BP) && !defined(OVL_VS) && (defined(PORT) || !defined(OVL_SBC2)) /* PC: in the competition too */
#define TRICK_NAMES
extern s16 g_ShowTrickNames;
extern void Hud_DrawTrickName();
#endif
#if defined(OVL_COMB) || defined(OVL_FREE)
#define ARROW Rider_DrawArrow
extern s32 ARROW();
extern void Hud_DrawJumpPoints();
#elif defined(OVL_SBC2)
#define ARROW Rider_DrawArrow2
extern s32 ARROW();
#endif
#if defined(OVL_COMB) || defined(OVL_VS)
extern s32 g_ScoreKind; /* game mode */
extern void Hud_DrawPlace();
#endif
#ifdef OVL_VS
extern void Hud_DrawJumpPoints();
#endif
#ifdef OVL_SBC2
extern s32 g_PlaceNeeded;
extern s32 Racers_PlayersPlace();
#ifdef PORT
extern ShContest *g_Contest;
#ifdef OVL_SBC2
extern void Hud_DrawPoints(DrawTable *w, s32 x, s32 y, s32 val, s32 mode);
extern u32 *JumpPoints_Draw(u32 *ot, u32 *p, s32 val, s32 *cnt, s32 hold);
extern RiderStart g_Racers[8];

extern s32 g_RaceClock;
extern s32 port_cup_of(s32 contest); /* port/cups.c */
extern s32 port_cup_total(s32 course, s32 tricks, s32 time, s32 falls);
extern s32 port_cup_goal(s32 course);

/* What rider n has so far. In a cup the total with the time he would have by now at the course's own speed: at the finish
   it is right */
static s32 Hud_ContestPoints(s32 n) {
    s32 points = g_Contest->e[n].points, i, time, goal;
    RiderStart *w;

    if (port_cup_of(g_SetupBlock.trickContest) < 0) {
        return points;
    }
    for (i = 0; i < 7 && g_Racers[i].who != n; i++) {
    }
    w = &g_Racers[i];
    goal = port_cup_goal(g_Race->course);
    if (w->time > 0) {
        time = w->time * 33 - g_Contest->e[n].sum;
    } else {
        time = (g_RaceClock > 0 ? g_RaceClock * 33 : 0) - g_Contest->e[n].sum; /* sum: how long after the first he starts */
        time = time < 0 ? 0 : time;
        time += w->end > 0 ? goal - (s32)((float)goal * w->piece / w->end) : goal;
    }
    return port_cup_total(g_Race->course, points, time, g_ContestFalls[n]);
}

/* A trick contest: whether rider a is before rider b by points, the same by who is ahead on the slope */
static s32 Hud_ContestBefore(s32 a, s32 b) {
    s32 pa = Hud_ContestPoints(a), pb = Hud_ContestPoints(b), i, at[2] = {0, 0};

    if (pa != pb) {
        return pa > pb;
    }
    for (i = 0; i < 8; i++) {
        if (g_Racers[i].who == a) {
            at[0] = g_Racers[i].place;
        }
        if (g_Racers[i].who == b) {
            at[1] = g_Racers[i].place;
        }
    }
    return at[0] < at[1];
}
#endif
#endif
extern void Hud_DrawPlace();
#endif

#ifdef PORT
extern s32 port_redraw; /* port/between.c: the picture between two moments is drawn */
#endif
#if defined(PORT) && defined(ARROW)
extern s32 port_arrow_between[3]; /* port/between.c */
extern void *port_between_old(const void *p);
extern void port_between_blank(u32 *p);
static u32 *Hud_ArrowFrom, *Hud_ArrowTo; /* the arrow's packets of this moment, and whose */
static Rider *Hud_ArrowOf;

/* The picture between two moments: the arrow turns 30 times a second, a big step each time; here it is drawn halfway
   between the last two, in place of the one of this moment (which the picture's drawing table has) */
static void Hud_ArrowBetween(DrawTable *ot, Rider *r) {
    Rider *o = port_between_old(r);
    u32 *p;
    s32 i, d, g, grow = 1;

    if (Hud_ArrowOf != r || o == NULL) {
        return;
    }
    for (p = Hud_ArrowFrom, i = 0; p < Hud_ArrowTo && i < 256; i++) { /* this moment's arrow: left out, put back after */
        d = *p >> 24;
        port_between_blank(p);
        p += d + 1;
    }
    d = ((r->arrowDir - o->arrowDir) << 20) >> 20;
    g = r->arrowGrow - o->arrowGrow; /* this moment drew with o's, the moment before with one step less */
    g = g >= -1 && g <= 1 ? o->arrowGrow * 2 - g : o->arrowGrow * 2;
    g = g <= 0 ? 0 : g * 0x160 / 2;
    port_arrow_between[0] = 1;
    port_arrow_between[1] = ((o->arrowDir + d / 2) << 20) >> 20;
    port_arrow_between[2] = g > 0x1000 ? 0x1000 : g;
    ARROW(ot, &grow, 1, r, r->arrow, r->arrowDir, 0, 3);
    port_arrow_between[0] = 0;
}
#endif

#ifdef NON_MATCHING
/* Per-frame panels for rider r, each overlay with those it needs: speed,
   time, place, the last trick, the turn counter, the arrow to the rider
   behind and the score. `paused` != mode: they stand still; mode 3 is a
   replay. With two views on the screen there is less, and it is closer to
   the middle. */
void Hud_Draw(DrawTable *ot, void *p, s32 paused, s32 mode) {
    Rider *r = p;
    s32 on = -(paused != mode);
    s32 last = r->trickCount - 1;
    s32 course = r->camera->view;
    s32 k = *(u16 *)&r->bonus;
    s32 n MAYBE_UNUSED, dir MAYBE_UNUSED;
#ifdef OVL_VS
    s32 low = g_SplitKind == 2; /* one above the other */
#endif

    if (last < 0) {
        last = 0;
    }
#if defined(PORT) && defined(OVL_FREE)
    if (s_endless.results) {
        return;
    }
#endif
#ifdef PORT
    if (port_redraw) { /* the picture between two moments: it has the panels of this one, but for the arrow */
#ifdef ARROW
        Hud_ArrowBetween(ot, r);
#endif
        return;
    }
#ifdef ARROW
    Hud_ArrowOf = NULL;
#endif
#endif
#ifdef PORT /* in every view, not only through the rider's eyes; 3 and 5 are those of the start and the end */
    if (course == 1 || g_Race->mode == 6 || (mode != 3 && course != 3 && course != 5)) {
#else
    if (course == 1 || g_Race->mode == 6) {
#endif
#ifdef OVL_VS
        r->fakieSign = Hud_DrawFakieSign(ot, r->fakie, r->fakieSign, low ? 0 : -0x40, low ? 0x1C : -0xA);
#else
        r->fakieSign = Hud_DrawFakieSign(ot, r->fakie, r->fakieSign, 0, 0);
#endif
    } else {
        r->fakieSign = 0xC8;
    }
#if defined(OVL_VS)
    Hud_DrawCheckpoint(ot, -g_SplitKind, &r->gap, on, r->gapTime);
#elif !defined(OVL_BP) && !defined(FEW_PANELS)
    Hud_DrawCheckpoint(ot, 2, &r->gap, on, r->gapTime);
#endif
#ifdef LAP_PANEL
    LAP_PANEL(ot, r->bigWordKind, &r->bigWord, on, r->place);
#endif
#if defined(OVL_COMB) || defined(OVL_FREE) || defined(OVL_HP) || defined(OVL_SBC2)
    Hud_DrawFalls(ot, &r->fallsSign, on, r->record.falls);
#endif
#if defined(OVL_COMB) || defined(OVL_FREE) || defined(OVL_HP)
    Hud_DrawCourseSign(ot, &r->sign, on);
#endif
#ifdef TRICK_NAMES
    if (g_ShowTrickNames != 0) {
#if defined(PORT) && defined(OVL_SBC2)
        Hud_DrawTrickName(ot, (u8 *)g_ContestTrick, &r->trickName, on, 0x78);
#else
        Hud_DrawTrickName(ot, (u8 *)r->tricks + last * TRICK_SIZE, &r->trickName, on, 0x78);
#endif
    }
#endif
    if (mode == 3) {
        return;
    }
#if defined(PORT) && defined(OVL_FREE)
    _challenges_draw(ot, r, paused != mode);
    _endless_draw(ot, r, paused != mode);
#endif
#ifndef FEW_PANELS
    n = r->halfTurns * 180;
    if (n != 0) {
        Hud_DrawTurns(ot, &r->turnsSign, on, n < 0 ? -n : n, r->turnsLeave);
    }
#endif
#ifdef ARROW
    if (mode != 4) {
        dir = 0;
        if (course != 3 && course != 5 && paused != 5 && r->now.piece >= 5) {
            if (r->speed < r->speeds.fast) {
                dir = -1;
            } else if (r->arrowLeft != 0) {
                dir = -1;
                if (on == 0) {
                    r->arrowLeft--;
                }
            }
        }
#ifdef PORT
        Hud_ArrowFrom = g_NextPrim;
#endif
        r->arrowDir = ARROW(ot, &r->arrowGrow, on, r, r->arrow, r->arrowDir, dir, 3);
#ifdef PORT
        Hud_ArrowTo = g_NextPrim;
        Hud_ArrowOf = r;
#endif
    }
#endif
#if defined(OVL_COMB) || defined(OVL_VS)
    if (g_ScoreKind == 4) {
        k = r->record.falls;
    }
#ifdef OVL_VS
    SCORE(ot, r->record.splits, r->checkpoint, (u8 *)r->tricks, r->trickCount, low ? 0 : 0x50, low ? 0 : -0x24,
          g_ScoreKind, k);
#else
    SCORE(ot, r->record.splits, r->checkpoint, (u8 *)r->tricks, r->trickCount, 0, 0, g_ScoreKind, k);
#endif
    if (g_ScoreKind == 1 && r->jumpPoints >= 0) {
        r->jumpPoints = -1;
    }
#elif defined(OVL_TM)
    SCORE(ot, r->record.splits, r->checkpoint, (u8 *)r->tricks, r->trickCount, 0, -8, 5, k);
#elif defined(PORT) && defined(OVL_SBC2)
    if (g_SetupBlock.trickContest != 0) { /* a trick contest (trick_contest.h): the points so far, top right, in place of the
                                             times and the record */
        Hud_DrawPoints(ot, 0x44, -0x6C, g_Contest->e[r->start->who].points, -1);
        if (r->jumpPoints >= 0 && g_ContestWordsIn) { /* "Good" and the points of each trick, as at the course's jumps in the free ride */
            g_NextPrim = JumpPoints_Draw(ot->org + 3, g_NextPrim,
                                         r->jumpResult < 0 ? -g_ContestShown : r->jumpResult == 0 ? 0 : g_ContestShown,
                                         &r->jumpPoints, on);
        }
    } else {
        SCORE(ot, r->record.splits, r->checkpoint, (u8 *)r->tricks, r->trickCount, 0, 0, 0, k);
    }
#elif defined(OVL_FREE) || defined(OVL_SBC2)
    SCORE(ot, r->record.splits, r->checkpoint, (u8 *)r->tricks, r->trickCount, 0, 0, 0, k);
#else
    SCORE(ot, r->record.splits, r->checkpoint, (u8 *)r->tricks, r->trickCount, 0, 0, -1, k);
#endif
#if defined(PORT) && (defined(OVL_COMB) || defined(OVL_FREE) || defined(OVL_VS))
    { /* a trick on the snow has no place in the list: its own points (Rider_Move.c) */
        PortSnow *snow = (s8)r->who <= 0 ? port_snow(r, sizeof(PortSnow)) : NULL;
        u8 *shown = (u8 *)r->tricks + last * TRICK_SIZE;

        if (snow != NULL && snow->shown && r->jumpResult == 1) {
            shown = snow->sign;
        }
#ifdef OVL_VS
        Hud_DrawJumpPoints(ot, shown, &r->jumpPoints, r->jumpResult, on, g_SplitKind);
#else
        Hud_DrawJumpPoints(ot, shown, &r->jumpPoints, r->jumpResult, on, 0);
#endif
    }
#elif defined(OVL_COMB) || defined(OVL_FREE)
    Hud_DrawJumpPoints(ot, (u8 *)r->tricks + last * TRICK_SIZE, &r->jumpPoints, r->jumpResult, on, 0);
#endif
#ifdef OVL_VS
#ifndef PORT
    Hud_DrawJumpPoints(ot, (u8 *)r->tricks + last * TRICK_SIZE, &r->jumpPoints, r->jumpResult, on, g_SplitKind);
#endif
    Hud_DrawPlace(ot, r->place, 1, low ? -8 : 0x48, low ? -0x28 : 0x10);
#endif
#ifdef OVL_COMB
    Hud_DrawPlace(ot, r->place, 1, 0, 0);
#endif
#if defined(PORT) && defined(OVL_SBC2)
    if (g_SetupBlock.trickContest != 0) { /* a trick contest: the place by points, the same: who is ahead (as the list,
                                             Hud_DrawSigns__sbc2.c) */
        s32 i, place = 1;

        for (i = 0; i < 8; i++) {
            if (i != r->start->who && Hud_ContestBefore(i, r->start->who)) {
                place++;
            }
        }
        Hud_DrawPlace(ot, place, g_PlaceNeeded + 1, 0, 0);
    } else {
        Hud_DrawPlace(ot, Racers_PlayersPlace(), g_PlaceNeeded + 1, 0, 0);
    }
#elif defined(OVL_SBC2)
    Hud_DrawPlace(ot, Racers_PlayersPlace(), g_PlaceNeeded + 1, 0, 0);
#endif
}
#else
INCLUDE_ASM(OVL_ASM_DIR, Hud_Draw);
#endif
#undef Q
#undef QO
#undef SCORE
#undef LAP_PANEL
#undef ARROW
#undef FEW_PANELS
#undef TRICK_NAMES
