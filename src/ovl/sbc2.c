#define OVL_SBC2
#include "ovl/shared.h"
#define OVL_ASM_DIR "asm/ovl/sbc2/nonmatchings/sbc2"

extern void State_FreeFiles(u32 *h);
#ifdef NON_MATCHING
#define RACE_ENTRY ovl_sbc2_entry
#include "ovl/shared/race_entry.inc"
#undef RACE_ENTRY
#else
INCLUDE_ASM(OVL_ASM_DIR, ovl_sbc2_entry);
#endif

#include "ovl/shared/State_FreeFiles.c"

#include "ovl/shared/Race_SetUp__sbc2.c"

#include "ovl/shared/Race_Alloc.c"

#include "ovl/shared/Race_Free.c"

#include "ovl/shared/Race_StartFrame.c"

#include "ovl/shared/TimeLimit_Change.c"

#include "ovl/shared/RaceClock_Start.c"

#include "ovl/shared/RaceClock_Step.c"

#include "ovl/shared/Race_SetFrameRate.c"

#include "ovl/shared/Screen_Fade.c"

#include "ovl/shared/Screen_FadeLate.c"

#include "ovl/shared/Screen_SetLayout.c"

#include "ovl/shared/Race_Loop.c"

#include "ovl/shared/Race_DrawFrame.c"

#include "ovl/shared/Rider_DrawView.c"

#include "ovl/shared/Screen_DrawBox.c"

#include "ovl/shared/Course_HidesSky.c"

#include "ovl/shared/Course_Draw.c"

#include "ovl/shared/Course_DrawPiece.c"

#include "ovl/shared/Rider_Draw2.c"

#include "ovl/shared/Scenery_Move.c"

#include "ovl/shared/Flyer_Update.c"

#include "ovl/shared/Course_IsInFront.c"

#include "ovl/shared/Rider_RefreshParts2.c"

#include "ovl/shared/Rider_UpdateBoardSound2.c"

#include "ovl/shared/Hud_Draw.c"

#include "ovl/shared/Hud_DrawSigns__sbc2.c"


extern RiderStart g_Racers[8];
extern u8 g_RacerDistance[];      /* how far away each rider is, in triangles */
extern u8 g_RacerInPlace;        /* who is in each place, from [1] */
extern u8 *g_PlacePace;       /* s16 per place: % by which the others slow down (or hurry, below 0) */
extern u8 *g_Forks;       /* the places where the course forks: triangle, next, other way (s16) */
extern s32 g_ForkCount;       /* how many */
extern s32 g_RaceClock; /* frames since the start */
extern Rider *g_Riders[RIDERS];
extern ShContest *g_Contest; /* the championship */
#define RECORD(r) ((r)->start)

#ifdef NON_MATCHING
/* The player's place in the race, 1 to 8 */
s32 Racers_PlayersPlace(void) {
    return g_Riders[0]->place;
}
#else
INCLUDE_ASM(OVL_ASM_DIR, Racers_PlayersPlace);
#endif

extern s16 g_PlaceTalkWait; /* frames until the announcer may talk about places again */
extern s32 Course_Progress();
extern s32 Voices_AreSilent();
extern void Speaker_Say();
extern int rand();

#ifdef NON_MATCHING
/* The places in the race: finished riders by time, then by progress along the
   course; on the same triangle who gets to the next one first. Two full riders
   on one triangle: who is ahead in the direction of the course. Then the
   announcer may talk about a place won or lost. */
void Race_SetPlaces2(void) {
    s32 tri[8], rank[8], tri1[8], delay[8], time[8], time1[8], left[8], order[8], full[3] = { -1, -1, -1 }, prog[8];
    RiderStart *racer = g_Racers;
    s32 before = racer[0].place;
    s32 course = g_Race->course;
    s32 i, j, k, n, a, best, p, t, d, l, x;
    Rider *ri, *rj;
    CoursePiece *c0, *c1;

    for (i = 0; i < 8; i++) {
        rank[i] = i + 1;
        tri[i] = tri1[i] = racer[i].piece;
        left[i] = racer[i].pace - racer[i].count;
        delay[i] = racer[i].delay;
        time[i] = time1[i] = racer[i].time;
        prog[i] = time[i] < 0 ? Course_Progress(course, tri[i]) : 0x1FF;
        if (delay[i] < 0) {
            delay[i] = -1;
        }
        for (k = 0; k < 3; k++) {
            if (RECORD(g_Riders[k]) == &racer[i]) {
                full[k] = i;
            }
        }
    }
    for (i = 0; i < 8; i++) {
        n = -1;
        d = 10000;
        t = 10000;
        l = 10000;
        best = -1;
        p = -1;
        for (j = 0; j < 8; j++) {
            if (time1[j] >= 0 ? time1[j] < t : p < 0x100 && p < prog[j]) {
                if (time1[j] >= 0) {
                    t = time1[j];
                    p = 0x1FF;
                } else {
                    p = prog[j];
                }
                best = j;
                n = tri1[j];
                d = delay[j];
                l = left[j];
            } else if (time1[j] < 0 && p < 0x100 && tri1[j] == n) {
                if (delay[j] < d || (delay[j] < 0 && left[j] < l)) {
                    d = delay[j];
                    l = left[j];
                    best = j;
                }
            }
        }
        order[i] = best;
        tri1[best] = -2;
        delay[best] = 20000;
        time1[best] = 20000;
        left[best] = 20000;
        prog[best] = -2;
    }
    for (i = 0; i < 8; i++) {
        rank[order[i]] = i + 1;
    }
    for (i = 0; i < 8; i++) {
        for (j = 0; j < 8; j++) {
            if (i == j || tri[i] != tri[j] || time[i] >= 0 || time[j] >= 0) {
                continue;
            }
            ri = NULL;
            rj = NULL;
            for (k = 0; k < 3; k++) {
                if (RECORD(g_Riders[k])->delay < 0) {
                    if (full[k] == i) {
                        ri = g_Riders[k];
                    } else if (full[k] == j) {
                        rj = g_Riders[k];
                    }
                }
            }
            if (ri == NULL || rj == NULL) {
                continue;
            }
            n = tri[i];
            c0 = &g_CoursePieces[n];
            for (k = 0; k < 3; k++) {
                x = c0->next[k];
                if (n < x) {
                    n = x;
                }
            }
            c1 = &g_CoursePieces[n];
            a = ratan2(rj->last.pos[0] - ri->last.pos[0], rj->last.pos[2] - ri->last.pos[2]);
            a -= ratan2(c1->pos[0] - c0->pos[0], c1->pos[2] - c0->pos[2]);
            a = (a << 20) >> 20;
            if ((u32)(a + 0x400) >= 0x801 ? rank[j] < rank[i] : rank[i] < rank[j]) {
                x = rank[i];
                rank[i] = rank[j];
                rank[j] = x;
            }
        }
    }
    for (i = 0; i < 8; i++) {
        racer[i].place = rank[i];
        for (k = 0; k < 3; k++) {
            if (RECORD(g_Riders[k]) == &racer[i]) {
                g_Riders[k]->place = rank[i];
            }
        }
    }
    for (i = 0; i < 8; i++) {
        AROUND(&g_RacerInPlace)[rank[i]] = i;
    }
    if (racer[0].delay < 0) {
        if (Voices_AreSilent(0x20000) == -1 && racer[0].place != before && g_PlaceTalkWait == 0) {
            Speaker_Say(racer[0].place < before ? (rand() & 1 ? 0xB : 0xC) : (rand() & 1 ? 0x17 : 0x18));
            g_PlaceTalkWait = 60;
        }
        if (g_PlaceTalkWait != 0) {
            g_PlaceTalkWait--;
        }
    }
}
#else
INCLUDE_ASM(OVL_ASM_DIR, Race_SetPlaces2);
#endif

#include "ovl/shared/Race_BumpRiders.c"

#include "ovl/shared/Race_MeasureSpeeds.c"

#include "ovl/shared/Race_TotalPoints.c"

#include "ovl/shared/Rider_Restart2.c"

#include "ovl/shared/Figure_PlaceAt.c"

#include "ovl/shared/Rider_PassCheckpoint2__sbc2.c"

extern s16 *g_PathLengths[10];    /* per course: its length in triangles, for both ways */
extern void Racers_Replace();
extern void Racers_PickNeighbours();

#ifdef NON_MATCHING
/* The triangle after this one; where the course forks, path takes the other way */
static s32 _racer_next(s32 tri, s32 path) {
    s16 *fork = (s16 *)g_Forks;
    s32 i;

    for (i = 0; i < g_ForkCount; i++, fork += 4) {
        if (tri == fork[0]) {
            return fork[2] < 0 || path == 0 ? fork[1] : fork[2];
        }
    }
    return tri + 1;
}

/* One frame of the race for all 8 riders. Those that are full riders are only
   copied (unless alone == -1: then everybody moves in the short form). */
void Racers_Move(s32 paused, s32 alone) {
    RiderStart *racer = g_Racers;
    Rider *me = g_Riders[0];
    s32 place = me->place;
    s32 tri = me->now.piece;
    s32 help = ((s16 *)g_PlacePace)[place - 1];
    s32 full[4];
    s32 i, k, n, add, count;
    u32 total;
    RiderStart *w;
    Rider *r;

    /* the pace; riders ahead or behind wait for the player or leave him */
    for (i = 0; i < 8; i++) {
        w = &racer[i];
        total = w->total;
        add = 0;
        if (help > 0 && w->place < place) {
            total += total * help / 100;
            add = 1;
        } else if (help < 0 && place < w->place) {
            total -= total * -help / 100;
            add = -1;
        }
        w->pace = (s32)(total * 30 / (u32)g_PathLengths[g_Race->course][w->path]) / 1000 + add;
    }
    if (alone == 0) {
        for (k = 0; k < 3; k++) {
            r = g_Riders[k];
            w = RECORD(r);
            w->piece = r->now.piece;
            w->count = w->pace / 2;
            w->place = r->place;
            full[k] = w->who;
            if ((w->time == 0 || (w->piece >= w->end && w->time < 0)) && (racer[0].time < 0 || k == 0)) {
                w->time = g_RaceClock;
                if (k == 0 && r->checkpoint == 3) {
                    r->checkpoint = 4;
                }
            }
        }
    }
    for (i = 0; i < 8; i++) {
        w = &racer[i];
        if (paused != 0) {
            continue;
        }
        if (w->delay >= 0) {
            w->delay--;
        } else if (g_RaceClock < 0 && w->place == 1) {
            g_RaceClock = 0;
        }
        if (alone == 0) {
            for (k = 0; k < 3; k++) {
                if (full[k] == w->who) {
                    break;
                }
            }
            if (k < 3) {
                continue;
            }
        }
        if (w->delay >= 0) {
            continue;
        }
        count = w->count;
        if (alone == 0 && g_RacerDistance[w->who] < 3) { /* too near to be seen missing: put him elsewhere */
            if (w->place < place) {
                n = tri + 3;
                if (w->end < n) {
                    n = w->end - 1;
                }
            } else {
                n = tri - 2;
                if (n < 0) {
                    n = 0;
                }
            }
            if (w->piece < w->end && n >= w->end) {
                w->piece = w->end;
                count = w->pace;
            } else {
                w->piece = n;
                count = 0;
            }
        }
        if (count >= w->pace) {
            n = _racer_next(w->piece, w->path);
            if (n >= w->end) {
                if (w->time <= 0) {
                    w->time = g_RaceClock;
                }
                n = w->end;
            }
            w->piece = n;
            w->count = 0;
        } else {
            w->count = count + 1;
        }
    }
    if (racer[0].delay < 0) {
        Racers_Replace();
    } else {
        Racers_PickNeighbours();
    }
}
#else
INCLUDE_ASM(OVL_ASM_DIR, Racers_Move);
#endif

extern void Rider_Restart2(Rider *r, RiderStart *rec, s32 reset, s32 from);

#ifdef NON_MATCHING
/* Before the start: give the two other full riders to the neighbours of the
   rider whose turn it is, keeping those that are there already */
void Racers_PickNeighbours(void) {
    RiderStart *racer = g_Racers;
    RiderStart *want[2] = {NULL, NULL};
    s32 slot[2] = {-1, -1};
    s32 place[8], order[8];
    s32 i, k, n, best, who;
    RiderStart *w;

    for (i = 0; i < 8; i++) {
        place[i] = racer[i].place;
    }
    for (i = 0; i < 8; i++) {
        best = 0x100;
        who = -1;
        for (k = 0; k < 8; k++) {
            if (place[k] < best) {
                best = place[k];
                who = k;
            }
        }
        order[i] = who;
        place[who] = 0x1000;
    }
    for (i = 0; i < 8; i++) {
        if (racer[order[i]].delay >= 0) {
            if (i > 0) {
                i--;
            }
            n = 0;
            for (k = 0; k < 3 && n < 2 && i + k < 8; k++) {
                w = &racer[order[i + k]];
                if (w != RECORD(g_Riders[0])) {
                    want[n] = w;
                    slot[n++] = order[i + k];
                }
            }
            break;
        }
    }
    for (k = 1; k < 3; k++) {
        for (i = 0; i < 2; i++) {
            if (want[i] == RECORD(g_Riders[k])) {
                if (k != i + 1) {
                    n = slot[0], slot[0] = slot[1], slot[1] = n;
                    w = want[0], want[0] = want[1], want[1] = w;
                }
                break;
            }
        }
    }
    for (k = 1; k < 3; k++) {
        if (slot[k - 1] >= 0 && want[k - 1] != RECORD(g_Riders[k])) {
            Rider_Restart2(g_Riders[k], want[k - 1], -1, 0);
        }
    }
}
#else
INCLUDE_ASM(OVL_ASM_DIR, Racers_PickNeighbours);
#endif

extern void Racers_TakeNearest();

#ifdef NON_MATCHING
/* In the race: when one of the two other full riders is far away, or finished
   a second ago, let him be somebody else */
void Racers_Replace(void) {
    s32 other[2];
    s32 i, k, n, who = 0, done;
    RiderStart *w;

    for (i = 1; i < 3; i++) {
        n = 0;
        for (k = 0; k < 3; k++) {
            w = RECORD(g_Riders[k]);
            if (k == i) {
                who = w->who;
            } else {
                other[n++] = w->who;
            }
        }
        w = RECORD(g_Riders[i]);
        done = w->time >= 0 && g_RaceClock - w->time >= 31;
        if (done || g_RacerDistance[who] >= 3) {
            Racers_TakeNearest(g_Riders[i], other[0], other[1], done ? -1 : 0);
        }
    }
}
#else
INCLUDE_ASM(OVL_ASM_DIR, Racers_Replace);
#endif

#ifdef NON_MATCHING
/* Is place p no better than `best` for a rider to be shown? Those behind the
   player come first, then the nearest place (player: me) */
static s32 _racer_worse(s32 me, s32 p, s32 best) {
    if (me < p) {
        return best < p || best < me;
    }
    return best < me && p < best;
}

/* Let full rider r be the nearest rider who is still in the race and is not a
   or b (nothing calls this) */
void Racers_TakeNearestUnused(Rider *r, s32 a, s32 b) {
    RiderStart *racer = g_Racers;
    s32 me = RECORD(g_Riders[0])->place;
    s32 best = -1, far = 0x40, place = 8;
    s32 i, who;

    for (i = 0; i < 8; i++) {
        who = racer[i].who;
        if (racer[i].time > 0 || who == a || who == b || far < g_RacerDistance[who]) {
            continue;
        }
        if (g_RacerDistance[who] == far && _racer_worse(me, racer[i].place, place)) {
            continue;
        }
        far = g_RacerDistance[who];
        place = racer[i].place;
        best = i;
    }
    if (best >= 0 && RECORD(r) != &racer[best]) {
        Rider_Restart2(r, &racer[best], -1, -1);
    }
}
#else
INCLUDE_ASM(OVL_ASM_DIR, Racers_TakeNearestUnused);
#endif

#ifdef NON_MATCHING
/* Let full rider r be the nearest rider who is still in the race and is not a
   or b. One ahead of the player is put a triangle further. done: r finished;
   then the distance is counted from the player's triangle. */
void Racers_TakeNearest(Rider *r, s32 a, s32 b, s32 done) {
    RiderStart *racer = g_Racers;
    s32 me = RECORD(g_Riders[0])->place;
    s32 tri = RECORD(g_Riders[0])->piece;
    s32 best = -1, place = 8;
    s32 far = done == 0 ? 0x40 : RECORD(r)->end;
    s32 i, who, d;
    RiderStart *w;

    for (i = 0; i < 8; i++) {
        w = &racer[i];
        who = w->who;
        if (w->time >= 0 || who == a || who == b) {
            continue;
        }
        if (done == 0) {
            d = g_RacerDistance[who];
        } else {
            d = w->piece - tri;
            if (d < 0) {
                d = -d;
            }
        }
        if (far < d || (g_RacerDistance[who] == far && _racer_worse(me, w->place, place))) {
            continue;
        }
        far = g_RacerDistance[who];
        place = w->place;
        best = i;
    }
    if (best >= 0 && RECORD(r) != &racer[best]) {
        w = &racer[best];
        if (me < w->place) {
            w->piece = _racer_next(w->piece, w->path);
        }
        if ((u32)((u16)r->camera->view - 3) >= 2) {
            Rider_Restart2(r, w, -1, -1);
        }
    }
}
#else
INCLUDE_ASM(OVL_ASM_DIR, Racers_TakeNearest);
#endif

extern s32 Racer_Time();

#ifdef NON_MATCHING
/* End of the race: let the others finish, then write everybody's time into the
   championship. state 5: the player finished too, else he has no time. */
void Racers_Finish(s32 state) {
    RiderStart *racer = g_Racers;
    s32 place = racer[0].place;
    s32 time = g_Riders[0]->record.splits[3];
    s32 i;

    do {
        if (g_RaceClock >= 0) {
            g_RaceClock++;
        }
        Racers_Move(0, -1);
        for (i = 1; i < 8; i++) {
            if (racer[i].time <= 0) {
                break;
            }
        }
    } while (i < 8);
    if (state != 5) {
        time = -1;
    }
    for (i = 0; i < 8; i++) {
        g_Contest->e[racer[i].who].sum = i == 0 ? time : Racer_Time(&racer[i], place, time);
    }
}
#else
INCLUDE_ASM(OVL_ASM_DIR, Racers_Finish);
#endif

#ifdef NON_MATCHING
/* A rider's time in ms: from the frame he finished (but not the player's time,
   mine), or else guessed from his place and the player's */
s32 Racer_Time(RiderStart *w, s32 place, s32 mine) {
    s32 t;

    if (w->time > 0) {
        t = w->time * 33;
        if (t != mine) {
            t += rand() % 33;
        }
        return t;
    }
    t = mine != -1 ? mine + (w->place - place) * 2 * 1000 : w->total;
    return t + rand() % 2000 - 1000;
}
#else
INCLUDE_ASM(OVL_ASM_DIR, Racer_Time);
#endif

#ifdef NON_MATCHING
/* Run the race until the player's start is 180 frames away */
void Racers_RunAhead(void) {
    for (;;) {
        Racers_Move(0, -1);
        if (g_Racers[0].delay == 180) {
            return;
        }
        if (g_RaceClock >= 0) {
            g_RaceClock++;
        }
    }
}
#else
INCLUDE_ASM(OVL_ASM_DIR, Racers_RunAhead);
#endif

extern s16 g_PlacePoints[]; /* points of each place */

#ifdef NON_MATCHING
/* The first three of the championship by points, into out; the player's place
   there is returned (0 is the first) */
s32 Champ_FirstThree(s16 *out) {
    s32 points[8], order[8];
    s32 races = *(s16 *)((u8 *)g_Race + 0x2A);
    s32 me = g_Race->rider;
    s32 place = 0;
    s32 i, k, best, who;

    for (i = 0; i < 8; i++) {
        points[i] = 0;
        for (k = 0; k < races; k++) {
            if (g_Contest->e[i].places[k] >= 0) {
                points[i] += g_PlacePoints[g_Contest->e[i].places[k]];
            }
        }
    }
    for (i = 0; i < 8; i++) {
        if (i != me && points[me] < points[i]) {
            place++;
        }
    }
    for (k = 0; k < 7; k++) {
        best = -1;
        who = -1;
        for (i = 0; i < 8; i++) {
            if (i != me && best < points[i]) {
                best = points[i];
                who = i;
            }
        }
        order[k] = who;
        points[who] = -2;
    }
    k = 0;
    for (i = 0; i < 3; i++) {
        out[i] = i == place ? me : order[k++];
    }
    return place;
}
#else
INCLUDE_ASM(OVL_ASM_DIR, Champ_FirstThree);
#endif

extern s16 g_ChampMusic[]; /* music of each rider */
extern s16 g_ChampFirstThree[]; /* the first three of the championship */
extern s32 g_RaceEnd; /* how the race ended */
extern void RaceSound_LoadFiles();
extern void Sound_PlayEffectOn();
extern void SpuSetKey();
extern void Champ_Rank();
extern s32 Champ_ShowResults();
extern void Contest_Clear();

#ifdef NON_MATCHING
/* After a race of the championship: times, points and the results screen.
   Returns what comes next: 1 the next race, 0xA or 0xB the choices on the
   screen (0xB: the last three races again), 0xC the end of all races, 0 the
   menu. need: the place that must be reached to go on. */
s32 Champ_AfterRace(s32 need, s32 *places, s32 *points) {
    s32 last = *(s16 *)((u8 *)g_Race + 0x2A) - 1;
    s32 me = g_Race->rider;
    s32 next = 2;
    s32 res = -1;
    s32 i, k, first;
    ShContest *t;

    if (g_RaceEnd != 3) {
#ifdef PORT
        s32 starts[8];

        for (i = 0; i < 8; i++) {
            starts[i] = g_Contest->e[i].sum; /* how long after the first each began, until the times are written there */
        }
#endif
        RaceSound_LoadFiles(0x27, 0x28);
        Sound_PlayEffectOn(0xB9C, 0x800000, 2, 0xC0);
        Racers_Finish(g_RaceEnd);
#ifdef PORT
        if (port_cup_of(g_Setup->trickContest) >= 0) { /* a cup: the tricks and the time together */
            for (i = 0; i < 8; i++) {
                if (g_Contest->e[i].sum > 0) {
                    g_Contest->e[i].points = port_cup_total(g_Race->course, g_Contest->e[i].points, g_Contest->e[i].sum - starts[i], g_ContestFalls[i]);
                }
            }
        }
#endif
        Champ_Rank(places, points, g_Contest, me);
        res = Champ_ShowResults(1, g_Contest, me, need, places, points);
        if (g_Contest->round >= last
            && (need < 0 || (g_RaceEnd == 5 && need >= g_Racers[0].place - 1))) {
            next = 0xC;
        }
        if (next != 0xC) {
            SpuSetKey(0, 0x800000);
            RaceSound_LoadFiles(0x27, 0x28);
        }
    }
    if (res == 0) {
        next = 1;
        RaceSound_LoadFiles(0x1B, g_ChampMusic[me]);
    } else if (res == 1) {
        next = 0xA;
    } else if (res == 3) {
        next = 0xB;
        t = g_Contest;
        first = t->round / 3;
        if (first >= 3) {
            first = 2;
        }
        first *= 3;
        t->round = first - 1;
        t->run = 0;
        for (i = 0; i < 8; i++) {
            t->e[i].board = 0;
            for (k = 0; k < 2; k++) {
                t->e[i].score[k] = -1;
                t->e[i].s[k].line1 = 0;
                t->e[i].s[k].line2 = 0;
            }
            t->e[i].points = 0;
            t->e[i].sum = 0;
            for (k = first; k < 10; k++) {
                t->e[i].places[k] = -1;
            }
        }
    } else if (next != 0xC) {
        next = 0;
        Contest_Clear();
    }
    g_Contest->place = Champ_FirstThree(g_ChampFirstThree);
    return next;
}
#else
INCLUDE_ASM(OVL_ASM_DIR, Champ_AfterRace);
#endif

#include "ovl/shared/Contest_Clear.c"

#include "ovl/shared/RaceSound_Pause.c"

#include "ovl/shared/RaceSound_Resume.c"

#include "ovl/shared/Rider_SetName.c"

#include "ovl/shared/Camera_Clear.c"

#include "ovl/shared/Camera_NextView.c"

#include "ovl/shared/Camera_SetView.c"

#include "ovl/shared/Camera_AddPoint.c"

#include "ovl/shared/Camera_Smooth.c"

#include "ovl/shared/Camera_FollowClose2.c"

#include "ovl/shared/Camera_FollowFar2.c"

#include "ovl/shared/Camera_FollowSteering2.c"

#include "ovl/shared/Camera_SetOffset.c"

#include "ovl/shared/Camera_SetOffsetCopy.c"

#include "ovl/shared/Camera_LookAt.c"

#include "ovl/shared/Camera_LookDown.c"

#include "ovl/shared/Camera_MoveAtStart2.c"

#include "ovl/shared/Camera_Move.c"

#include "ovl/shared/Rider_AddGravity2.c"

#include "ovl/shared/Rider_LimitSpeed2.c"

#include "ovl/shared/Rider_TurnSpeed2.c"

#include "ovl/shared/Rider_GetSlope2.c"

#include "ovl/shared/Rider_JumpUp2.c"

#include "ovl/shared/Rider_Push2.c"

#include "ovl/shared/Rider_PushCopy2.c"

#include "ovl/shared/Race_Run.c"

#include "ovl/shared/Race_Start.c"

#include "ovl/shared/Course_Load2__sbc2.c"

#include "ovl/shared/Course_AllocParts.c"

#include "ovl/shared/Course_FreeParts.c"

#include "ovl/shared/Race_ClearFlags.c"

#include "ovl/shared/Lights_Set.c"

#include "ovl/shared/DrawTable_Init.c"

#include "ovl/shared/Camera_Init.c"

#include "ovl/shared/Course_SetUpParts.c"

#include "ovl/shared/Rider_PutAtStart.c"

#include "ovl/shared/Rider_FillStart2.c"

#include "ovl/shared/Rider_ClearState2.c"

#include "ovl/shared/Rider_Init.c"

#include "ovl/shared/Figure_Init__sbc2.c"

#include "ovl/shared/Figure_Start.c"

#include "ovl/shared/Figure_TakeRoot.c"

#include "ovl/shared/Rider_MirrorBoard.c"

#include "ovl/shared/Racer_LoadBoard.c"

#include "ovl/shared/RaceSound_LoadForCourse.c"

#include "ovl/shared/RaceSound_LoadFiles.c"

#include "ovl/shared/Figure_Play.c"

void Race_ClearSpare(s32 demo) {
}

#include "ovl/shared/Board_SetSpeeds.c"

#include "ovl/shared/Rider_Move.c"

#include "ovl/shared/Rider_SaveState2.c"

#include "ovl/shared/Rider_LoadState2.c"

#include "ovl/shared/Rider_SetMatrices2.c"

#include "ovl/shared/Rider_PutOnGround.c"

#include "ovl/shared/Voices_AreSilent.c"

#include "ovl/shared/Speaker_Say.c"

#include "ovl/shared/Rider_Cry2.c"

#include "ovl/shared/Trick_CountPoints2.c"

#include "ovl/shared/Trick_LosePoints.c"

#include "ovl/shared/Trick_AddUp.c"

#include "ovl/shared/Trick_ReadButtons2.c"

#include "ovl/shared/Rider_WindSpins.c"

#include "ovl/shared/Rider_WindSpin.c"

#include "ovl/shared/Camera_ClearSlopes.c"

#include "ovl/shared/Shadow_Init.c"

#include "ovl/shared/Rider_DrawSpeed.c"

#include "ovl/shared/Hud_DrawTimeLeft.c"

#include "ovl/shared/Hud_DrawReplaySign.c"

#include "ovl/shared/Hud_DrawFakieSign.c"

#include "ovl/shared/Shadow_Draw.c"

#include "ovl/shared/Rider_DrawArrow2.c"

#include "ovl/shared/Hud_DrawTrickName.c"

#include "ovl/shared/Trick_GetName.c"

#include "ovl/shared/Hud_DrawStartSign.c"

extern u32 *LapSign_Draw();

#ifdef NON_MATCHING
/* The lap sign */
void Hud_DrawLapSign(DrawTable *w, s32 unused, s32 *count, s32 hold, s32 kind) {
    g_NextPrim = LapSign_Draw(w->org + 3, g_NextPrim, count, kind == 1, hold);
}
#else
INCLUDE_ASM(OVL_ASM_DIR, Hud_DrawLapSign);
#endif

#include "ovl/shared/Hud_DrawCheckpoint.c"

#include "ovl/shared/Hud_DrawEndMenu.c"

#include "ovl/shared/Hud_DrawCourseSign.c"

#include "ovl/shared/Hud_DrawPlace.c"

#include "ovl/shared/Rider_IsOnScreen.c"

#include "ovl/shared/Hud_BlinkRiderMark.c"

#include "ovl/shared/Hud_DrawScore2.c"

#include "ovl/shared/Hud_DrawFalls.c"

#include "ovl/shared/Hud_DrawTurns.c"

#include "ovl/shared/Hud_DrawRaceBar.c"

#include "ovl/shared/Rails_SetUp.c"

#include "ovl/shared/Rider_Grind2.c"

#include "ovl/shared/Rail_FindPart.c"

#include "ovl/shared/Rider_MoveOnGround2.c"

#include "ovl/shared/Ground_Height.c"

#include "ovl/shared/Ground_FindFace.c"

#include "ovl/shared/Rider_HitCourseEdge.c"

#include "ovl/shared/Wall_FindEdge.c"

#include "ovl/shared/Rider_FindGround.c"

#include "ovl/shared/Ground_Find.c"

#include "ovl/shared/Ground_NearestPoint.c"

#include "ovl/shared/Ground_Reflect.c"

#include "ovl/shared/Ground_Slope.c"

#include "ovl/shared/Ground_SlopeTowards.c"

#include "ovl/shared/Rider_CheckGround2.c"

#include "ovl/shared/Rail_PointBeside.c"

#include "ovl/shared/Rail_Slide.c"

#include "ovl/shared/Walls_Set.c"

#include "ovl/shared/Walls_Init.c"

#include "ovl/shared/Rider_HitWalls.c"

#include "ovl/shared/Rider_CrossLines2.c"

#include "ovl/shared/Rider_HitPost2.c"

#include "ovl/shared/Walls_ClearSeenPosts.c"

#include "ovl/shared/Line_CrossLine.c"

#include "ovl/shared/Lines_Cross.c"

#include "ovl/shared/Lines_Cross16.c"

#include "ovl/shared/Rider_Bounce__sbc2.c"

#include "ovl/shared/Rider_SlideAlong__sbc2.c"

#include "ovl/shared/Rider_PushOff.c"

#include "ovl/shared/Rider_SetPose2.c"

#include "ovl/shared/Rider_PoseAtFinish.c"

#include "ovl/shared/Rider_PoseAtEnd.c"

#include "ovl/shared/TextMenu_Reset.c"

#include "ovl/shared/TextMenu_DrawBar.c"

#include "ovl/shared/TextMenu_Ask.c"

#include "ovl/shared/TextMenu_Run.c"

#include "ovl/shared/RespawnSpots_Select.c"

#include "ovl/shared/RespawnSpots_Mirror.c"

#include "ovl/shared/RunRecord_Start2.c"

#include "ovl/shared/Trick_Clear.c"

#include "ovl/shared/RunRecord_Save2.c"

#include "ovl/shared/RunRecord_Load2.c"

#include "ovl/shared/Rider_LeaveCourse2.c"

#include "ovl/shared/Rider_OffCourse2.c"

#include "ovl/shared/Rider_PutBack2.c"

#include "ovl/shared/Rider_WaitToPush2.c"

#include "ovl/shared/RacePads_Clear.c"

#include "ovl/shared/RacePads_Read.c"

#include "ovl/shared/RacePads_Swap.c"

#include "ovl/shared/Hud_SetPictures.c"

#include "ovl/shared/Hud_SetPicture.c"

#include "ovl/shared/Hud_AllocPictures.c"

#include "ovl/shared/Hud_FreePictures.c"

#include "ovl/shared/Hud_DrawPlaceLabel.c"

#include "ovl/shared/Hud_DrawSpeedUnit.c"

#include "ovl/shared/Hud_DrawRiderMark.c"

#include "ovl/shared/Hud_DrawScoreLabels2.c"

#include "ovl/shared/Hud_DrawBestLabels2.c"

#include "ovl/shared/Hud_DrawFakiePicture.c"

#include "ovl/shared/Hud_DrawReplayPicture.c"

#include "ovl/shared/Hud_DrawDemoPicture.c"

#include "ovl/shared/Hud_SetFonts.c"

#include "ovl/shared/Hud_SetDigits.c"

#include "ovl/shared/Hud_SetPlaceDigits.c"

#include "ovl/shared/Font_Add.c"

#include "ovl/shared/Hud_AllocDigits.c"

#include "ovl/shared/Hud_FreeDigits.c"

#include "ovl/shared/Hud_DrawNumber.c"

#include "ovl/shared/Hud_DrawSpeedNumber.c"

#include "ovl/shared/Text_DrawNumber.c"

#include "ovl/shared/Hud_DrawPlaceDigit.c"

#include "ovl/shared/Hud_DrawClock.c"

#include "ovl/shared/Text_DrawTime.c"

#include "ovl/shared/Hud_DrawPoints.c"

#include "ovl/shared/Hud_DrawBest2.c"

#include "ovl/shared/Hud_DrawFallCount.c"

void Race_ClearEvent(s32 demo) {
}

#include "ovl/shared/BigText_DrawInGrid.c"

#include "ovl/shared/BigText_DrawLetters.c"

#include "ovl/shared/BigText_DrawLetter.c"

#include "ovl/shared/Sky_Create.c"

#include "ovl/shared/Sky_Draw.c"

#include "ovl/shared/Sky_Free.c"

#include "ovl/shared/Snowfall_Create.c"

#include "ovl/shared/Snowfall_Draw.c"

#include "ovl/shared/Snowfall_Free.c"

#include "ovl/shared/SnowSpray_Create.c"

#include "ovl/shared/SnowSpray_Add.c"

#include "ovl/shared/SnowSpray_Draw.c"

#include "ovl/shared/SnowSpray_Clear.c"

#include "ovl/shared/SnowSpray_Free.c"

#include "ovl/shared/StartSign_Draw.c"

#include "ovl/shared/StartSign_DrawTurned.c"

#include "ovl/shared/StartSign_DrawPieces.c"

#include "ovl/shared/CourseSign_Draw.c"

#include "ovl/shared/JumpPoints_Draw.c"

#include "ovl/shared/Draw_TurnedCell.c"

#include "ovl/shared/JumpPoints_DrawNumber.c"

#include "ovl/shared/JumpPoints_DrawScaled.c"

#include "ovl/shared/JumpPoints_DrawGrowing.c"

#include "ovl/shared/BigWords_Draw.c"

#include "ovl/shared/BigWords_DrawCell.c"

#include "ovl/shared/Checkpoint_Draw.c"

#include "ovl/shared/Checkpoint_DrawGap.c"

#include "ovl/shared/Course_Progress.c"

#include "ovl/shared/Course_Progress5.c"

#include "ovl/shared/Course_Progress6.c"

#include "ovl/shared/Course_Progress8.c"

#include "ovl/shared/Course_Progress9.c"

#include "ovl/shared/BoardSound_Start.c"

#include "ovl/shared/BoardSound_Stop.c"

#include "ovl/shared/BoardSound_Update.c"

#include "ovl/shared/FadeSound_Start.c"

#include "ovl/shared/FadeSound_Update.c"

#include "ovl/shared/FadeSound_Stop.c"

#include "ovl/shared/RacePads_SetLayout.c"

#include "ovl/shared/Track_Set.c"

#include "ovl/shared/Computer_PressButtons.c"

#include "ovl/shared/Track_Point.c"

#include "ovl/shared/Track_Direction.c"

#include "ovl/shared/Waterfall_Draw.c"

#include "ovl/shared/Waterfall_SetUp.c"

#include "ovl/shared/Course_Mirror.c"

#include "ovl/shared/Model_Mirror.c"

#include "ovl/shared/Course_MirrorPieces.c"

#include "ovl/shared/Course_MirrorWalls.c"

#include "ovl/shared/Scenery_ScrollStrip.c"

#include "ovl/shared/StartLights_Save.c"

#include "ovl/shared/StartLights_ShowReady.c"

#include "ovl/shared/StartLights_ShowGo.c"

#include "ovl/shared/Flyer_SetUp.c"

#include "ovl/shared/Flyer_Draw.c"

#include "ovl/shared/Scenery_ScrollDown.c"

#include "ovl/shared/Scenery_ScrollLeft.c"

#include "ovl/shared/Scenery_NextPicture.c"

extern void *Draw_Sprite();
extern void *Draw_TexturePage();
extern void *Draw_Text();
extern void *Number_Draw();
extern void *Draw_SpriteRgb();
extern void *Number_DrawRight();
extern void *Sprite_DrawTurned();
extern void *Draw_Panel();
extern u32 *Sprite_DrawSlanted();
extern s16 g_WordSlantSteps[11];
extern u16 g_FrameCount;        /* frame counter */
extern s32 g_PointsOfPlace[];
extern TexCell g_BigDigit;    /* a digit, and the dot */
extern TexCell g_BigDot;
extern TexCell g_LapSigns[2]; /* the signs of LapSign_Draw */

#ifdef NON_MATCHING
/* A picture at (x, y), shaded grey, and its texture page */
static void *_res_cell(u32 *ot, void *p, s32 x, s32 y, TexCell *c, s32 shade) {
    p = Draw_Sprite(ot, p, x, y, c, shade & 0xFF);
    return Draw_TexturePage(ot, p, c->tpage);
}
#endif

#ifdef NON_MATCHING
/* A number, right-aligned: two digits, a dot and up to two more in front */
void *Champ_DrawNumber(u32 *ot, void *p, s32 value) {
    TexCell digit = g_BigDigit;
    s32 x = 0x16;
    s32 i;

    if (value < 0) {
        return p;
    }
    for (i = 0; i < 5; i++) {
        if (i == 4 && value == 0) {
            break;
        }
        if (i == 2) {
            x -= 8;
            p = _res_cell(ot, p, x, -0x30, &g_BigDot, 0x80);
        } else {
            x -= 0xC;
            /* every digit has its own palette */
            digit.clut = (((value % 10) * 16 + 0x300) >> 4 & 0x3F) | 0x7540;
            p = _res_cell(ot, p, x, -0x40, &digit, 0x80);
            value /= 10;
        }
    }
    return p;
}
#else
INCLUDE_ASM(OVL_ASM_DIR, Champ_DrawNumber);
#endif

#include "ovl/shared/EndMenu_Draw__sbc2.c"

#ifdef NON_MATCHING
/* The lap sign: it slides in and wobbles; with `two` it slides out again while
   a second one comes in. hold: the time stands still (pause) */
u32 *LapSign_Draw(u32 *ot, u32 *p, s32 *count, s32 two, s32 hold) {
    TexCell *c = &g_LapSigns[0];
    s32 t = *count;
    s32 step = 0;
    s32 w;

    if (t < 0) {
        return p;
    }
    if (two && t >= 0x24) {
        t -= 0x24;
        if (t < 5) {
            w = c->w / 2;
            p = Sprite_DrawSlanted(ot, p, 6, -t * (w + 0xA0) / 5 - w, -0x20 - c->h / 2, c);
        }
        c = &g_LapSigns[1];
    }
    if (t < 5) {
        w = c->w / 2;
        p = Sprite_DrawSlanted(ot, p, 6, (5 - t) * (w + 0xA0) / 5 - w, -0x20 - c->h / 2, c);
    } else {
        if (t - 5 < 11) {
            step = g_WordSlantSteps[t - 5];
        }
        p = Sprite_DrawSlanted(ot, p, step, -c->w / 2, -0x20 - c->h / 2, c);
    }
    if (!hold) {
        (*count)++;
    }
    return p;
}
#else
INCLUDE_ASM(OVL_ASM_DIR, LapSign_Draw);
#endif

/* An order of the riders: rank[i] is the line of rider i, same[n] the place
   shown on line n (equal results share a place; -1 = retired) */
typedef struct {
    s32 rank[8];
    s32 same[8];
} RankList;

#ifdef NON_MATCHING
/* The order of the last race by time, the places it gives, and the order of the
   championship by the sum of the points; `me` comes first among equals */
void Champ_Rank(RankList *places, RankList *points, ShContest *t, s32 me) {
    s32 in[8], v[8];
    s32 i, j, n, k = 0, last = -1, best;

    for (i = 0; i < 8; i++) {
        v[i] = t->e[i].sum > 0 ? t->e[i].sum : 999998;
#ifdef PORT /* the trick contest (shared/trick_contest.h): the most points first, but only having reached the end */
        if (g_Setup->trickContest != 0 && t->e[i].sum > 0) {
            v[i] = 999997 - t->e[i].points;
        }
#endif
        in[i] = 1;
    }
    for (n = 0; n < 8; n++) {
        best = 999999;
        for (i = 0; i < 8; i++) {
            if (in[i] && v[i] < best) {
                best = v[i];
                k = i;
            }
        }
        places->rank[k] = n;
        in[k] = 0;
        if (best > 999997) {
            places->same[n] = -1;
        } else if (n > 0 && v[k] == v[last]) {
            places->same[n] = places->same[n - 1];
        } else {
            places->same[n] = n;
        }
        last = k;
    }
    for (i = 0; i < 8; i++) {
        j = places->same[places->rank[i]];
        t->e[i].places[t->round] = j >= 0 ? j : -1;
        v[i] = 0;
        for (j = 0; j <= t->round; j++) {
            if (t->e[i].places[j] >= 0) {
                v[i] += g_PointsOfPlace[t->e[i].places[j]];
            }
        }
        in[i] = 1;
    }
    for (n = 0; n < 8; n++) {
        best = -1;
        for (i = 0; i < 8; i++) {
            if (in[i] && best < v[i]) {
                best = v[i];
                k = i;
            }
        }
        points->rank[k] = n;
        in[k] = 0;
        if (n > 0 && v[k] == v[last]) {
            points->same[n] = points->same[n - 1];
        } else {
            points->same[n] = n;
        }
        last = k;
    }
    for (n = points->rank[me]; n > 0 && points->same[n] == points->same[n - 1]; n--) {
        for (i = 0; i < 8; i++) {
            if (points->rank[i] == n - 1) {
                points->rank[i] = points->rank[me];
                points->rank[me] = n - 1;
                break;
            }
        }
    }
}
#else
INCLUDE_ASM(OVL_ASM_DIR, Champ_Rank);
#endif

/* What the results screen shows */
enum {
    RES_PLACES = 0,  /* the race: times */
    RES_IN = 1,      /* it slides in */
    RES_OUT = 2,     /* the championship slides out */
    RES_COUNT = 3,   /* the points are counted */
    RES_SORT = 4,    /* the lines move to the places of the championship */
    RES_POINTS = 5,  /* the championship */
    RES_RETRY = 6,   /* not good enough: game over, retry? */
    RES_RETRY_OUT = 7,
    RES_MENU = 8,    /* next round, gear select, save */
    RES_LEAVE = 10,
    RES_SAVING = 11,
    RES_FORMAT = 12, /* format the memory card? */
    RES_OVERWRITE = 13
};
typedef struct {
    s32 state;       /* RES_..., below 0 = done */
    ShContest *t;    /* 0x04, the championship */
    s32 me;          /* 0x08 */
    s32 need;        /* 0x0C, the place that must be reached, below 0 = any */
    s32 pad10[5];
    s32 timer;       /* 0x24, frames left in this state */
    s32 len;         /* 0x28, all its frames */
    s32 pad2C[2];
    s32 save;        /* 0x34, the menu has "save" */
    s32 sel;         /* 0x38 */
    s32 result;      /* 0x3C, 0 next round, 1 gear select, 3 the last races again */
} Results;
/* One of the two display buffers (Screen_InitBuffers) */
typedef struct {
    DRAWENV draw;
    DISPENV disp;
    u32 *ot;         /* 0x70 */
    void *packets;   /* 0x74 */
    void *next;      /* 0x78 */
} ResBuffer;

extern s16 g_DrawBuffer;   /* the display buffer to draw into */
extern s32 g_SaveNeeded;   /* save data changed */
extern void Screen_InitBuffers();
extern void Sound_PlayEffect();
extern void Speech_Clear();
extern void Speech_Say();
extern void SoundQueue_Clear();
extern void Music_Play();
extern void Music_Stop();
extern u32 Pad_Read();
void *Champ_DrawResults(u32 *ot, void *p, s32 press, Results *r, RankList *places, RankList *points, s32 x, s32 y);

#ifdef NON_MATCHING
/* The results screen after a race, a loop of its own. Returns Results.result */
s32 Champ_ShowResults(s32 state, ShContest *t, s32 me, s32 need, RankList *places, RankList *points) {
    ResBuffer db[2];
    u32 ot[2][3];
    Results r;
    ResBuffer *d;
    s32 place = places->same[places->rank[me]];
    s32 draw, pad, old;
    s16 *open;

    if (need >= 0 && (need < place || place < 0)) {
        Music_Play(0x11, 1);
        SpuSetKey(0, 0x800000);
#ifdef PORT
    } else if (port_cup_of(g_Setup->trickContest) >= 0) { /* a cup opens no courses */
#endif
    } else if (g_Setup->hardMode == 0 && g_Setup->noRecords == 0) {
        /* stages 3 and 6 of the championship open new courses */
        open = g_Setup->mirrorMode != 0 ? &g_Setup->mirrorCoursesOpen : &g_Setup->coursesOpen;
        if (t->round == 2 && *open < 6) {
            *open = 6;
            g_SaveNeeded = 1;
        }
        if (t->round == 5 && *open < 9) {
            *open = 9;
            g_SaveNeeded = 1;
        }
    }
    SoundQueue_Clear();
    Speech_Clear();
    r.state = state;
    r.t = t;
    r.me = me;
    r.need = need;
    r.sel = 0;
    r.result = -1;
    r.save = t->round == 2 || t->round == 5;
#ifdef PORT
    if (port_cup_of(g_Setup->trickContest) >= 0) { /* a cup is short: not saved half way */
        r.save = 0;
    }
#endif
    r.timer = r.len = 0; /* the original sets them for RES_IN and RES_COUNT only */
    if (state == RES_IN) {
        r.timer = r.len = 0x1E;
        if (place == 0) {
            Speech_Say(0);
        }
        Speech_Say(place < 0 ? 9 : place + 1);
    }
    Screen_InitBuffers(db, 0x2000);
    pad = -1;
    draw = g_DrawBuffer;
    db[0].ot = ot[0];
    db[1].ot = ot[1];
    while (r.state >= 0) {
        old = pad;
        pad = Pad_Read(0, 0);
        d = &db[draw];
        d->next = d->packets;
        ClearOTag((u_long *)d->ot, 3);
        d->next = Champ_DrawResults(d->ot, d->next, pad ^ (old & pad), &r, places, points, 0, 0);
        Speech_Update();
        SoundQueue_Play();
        DrawSync(0);
        VSync(0);
        PutDispEnv(&d->disp);
        PutDrawEnv(&d->draw);
        DrawOTag((u_long *)d->ot);
        draw = (draw + 1) % 2;
        g_FrameCount++;
    }
    DrawSync(0);
    PutDispEnv(&db[draw].disp);
    g_DrawBuffer = (draw + 1) % 2;
    Heap_Free(db[0].packets);
    Heap_Free(db[1].packets);
    Music_Stop();
    return r.result;
}
#else
INCLUDE_ASM(OVL_ASM_DIR, Champ_ShowResults);
#endif

extern TexCell g_ResultsHeadings[8]; /* title, race, -, then the headings of the columns */
extern TexCell g_ResultsChampTitle;
extern TexCell g_PlaceNeededWords[2]; /* in front of and behind the place needed */
extern TexCell g_PlaceNeededPicture;    /* places 1 to 6 */
extern TexCell g_PlaceNeededPicture7;    /* place 7 */
extern RECT g_ResultsRoundDigits;
extern u8 g_ResultsFrameColour[8];
extern s32 g_ResultsHeadingPlaces[5];
extern TexCell g_ResultsButtons[2]; /* buttons for cancel and ok */
extern RECT g_ResultsFont;
extern u8 g_ResultsFontColour[4];      /* its colour */
extern s32 g_CardMessage;        /* message of the memory card, below 0 */
extern s32 g_CardCheckSave;        /* look first whether there is a saved game */
extern char g_FormattingText[], g_SavingText[], g_DoNotRemoveText[], g_NotFormattedText[], g_AskFormatText[];
extern char g_OkCancelText[], g_AskOverwriteText[], g_LoadingText[], g_UnderlineText[];
extern s32 Card_Format();
extern s32 ChampSave_Exists();
extern s32 ChampSave_Write();
extern void *Champ_DrawRow();
extern void *Champ_DrawGameOver();
extern void *Champ_DrawMenu();
extern void *Champ_DrawLine();

#ifdef NON_MATCHING
/* Height and colour of the line of each rider: blue to green in the race, red
   to blue in the championship; while the lines are sorted, something between */
static void _results_lines(Results *r, RankList *places, RankList *points, s32 *ly, u8 (*col)[4]) {
    s32 i, a, b, t, u;

    for (i = 0; i < 8; i++) {
        a = places->rank[i];
        b = points->rank[i];
        col[i][3] = 0;
        switch (r->state) {
        case RES_SORT:
            t = r->len - r->timer - b * 5;
            if (t < 0) {
                t = 0;
            }
            if (t > 15) {
                t = 15;
            }
            u = 15 - t;
            ly[i] = b * 16 + (a - b) * (u * u * 16) / 225 + 0x4D;
            col[i][0] = u * 32 / 15 + (((7 - b) << 7) / 7 + 0x20) * t / 15;
            col[i][1] = ((a << 6) / 7 + 0x40) * u / 15 + t * 32 / 15;
            col[i][2] = (((7 - a) << 7) / 7 + 0x20) * u / 15 + ((b << 6) / 7 + 0x40) * t / 15;
            break;
        case RES_OUT:
        case RES_POINTS:
        case RES_MENU:
        case RES_LEAVE:
        case RES_SAVING:
        case RES_FORMAT:
        case RES_OVERWRITE:
            ly[i] = b * 16 + 0x4D;
            col[i][0] = ((7 - b) << 7) / 7 + 0x20;
            col[i][1] = 0x20;
            col[i][2] = (b << 6) / 7 + 0x40;
            break;
        default:
            ly[i] = a * 16 + 0x4D;
            col[i][0] = 0x20;
            col[i][1] = (a << 6) / 7 + 0x40;
            col[i][2] = ((7 - a) << 7) / 7 + 0x20;
            break;
        }
    }
}

/* The buttons, the time and the memory card. Returns the next state and puts its
   length in *timer (left alone: this state goes on) */
static s32 _results_next(Results *r, s32 press, RankList *places, s32 *timer, s32 *loading) {
    s32 next = r->state;
    s32 ok = press & 0x840; /* cross or start */
    s32 place, res;

    switch (r->state) {
    case RES_PLACES:
        if (ok) {
            Sound_PlayEffect(1, 0x80);
            next = RES_SORT;
            *timer = 0x37;
        }
        break;
    case RES_POINTS:
        if (ok) {
            Sound_PlayEffect(1, 0x80);
            if (r->t->round < g_Setup->stages - 1) {
                next = RES_MENU;
                *timer = 0xF;
                g_CardMessage = 0;
            } else {
                next = -1;
                r->result = -1;
                *loading = 0x80;
                *timer = 0;
            }
        }
        break;
    case RES_COUNT:
        if (r->len - r->timer < 0x3C && ok) {
            r->timer = r->len - 0x3C;
        } else if (r->timer == 0) {
            next = RES_PLACES;
            *timer = 0;
        }
        if (r->need >= 0 && r->timer == r->len - 0x3C) {
            place = places->same[places->rank[r->me]];
            if (r->need < place || place < 0) {
                next = RES_RETRY;
                *timer = 0x1E;
                Speech_Say(0xA);
                Speech_Say(0xF);
            }
        }
        break;
    case RES_IN:
        if (r->timer == 0 || (press & 0x800)) {
            next = RES_COUNT;
            *timer = 0x60;
        }
        break;
    case RES_SORT:
        if (r->timer == 0) {
            next = RES_POINTS;
            *timer = 0;
            if (r->t->round < g_Setup->stages - 1) {
                Speech_Say(rand() % 4 + 0xB);
            }
        }
        break;
    case RES_OUT:
    case RES_RETRY_OUT:
    case RES_LEAVE:
        if (r->timer == 0) {
            next = -1;
            *timer = 0;
        }
        break;
    case RES_RETRY:
        if (r->timer != 0) {
            break;
        }
        if ((press & 0x1000) && r->sel != 0) {
            Sound_PlayEffect(0, 0x80);
            r->sel = 0;
        } else if ((press & 0x4000) && r->sel == 0) {
            Sound_PlayEffect(0, 0x80);
            r->sel = 1;
        } else if (ok) {
            Sound_PlayEffect(1, 0x80);
            next = RES_RETRY_OUT;
            *timer = 0x1E;
            r->result = r->sel != 0 ? -1 : 3;
        }
        break;
    case RES_MENU:
        if (r->timer != 0) {
            break;
        }
        if ((press & 0x1000) && r->sel != 0) {
            Sound_PlayEffect(0, 0x80);
            r->sel--;
        } else if ((press & 0x4000) && r->sel < r->save + 1) {
            Sound_PlayEffect(0, 0x80);
            r->sel++;
        } else if (ok) {
            Sound_PlayEffect(1, 0x80);
            if (r->sel == 2) {
                next = RES_SAVING;
                *timer = 2;
                g_CardCheckSave = 1;
            } else {
                next = RES_LEAVE;
                *timer = 0xF;
                r->result = r->sel != 0 ? 1 : 0;
            }
        }
        break;
    case RES_SAVING:
        if (r->timer == 3 && Card_Format() != 0) { /* format the card */
            g_CardMessage = -6;
            next = RES_MENU;
            *timer = 0;
        }
        if (r->timer != 0) {
            break;
        }
        *timer = 0;
        res = 0;
        if (g_CardCheckSave != 0) {
            res = ChampSave_Exists();
            if (res == 1) {
                next = RES_OVERWRITE;
                break;
            }
        }
        if (res >= 0) {
            res = ChampSave_Write(r->t);
            if (res >= 0) {
                r->save = 0;
                r->sel = 0;
                res = -7; /* saved */
            }
        }
        next = res == -2 ? RES_FORMAT : RES_MENU;
        g_CardMessage = res;
        break;
    case RES_FORMAT:
        if (press & 0x40) {
            next = RES_SAVING;
            *timer = 5;
            g_CardMessage = 0;
        } else if (press & 0x30) {
            next = RES_MENU;
            *timer = 0;
            g_CardMessage = 0;
        }
        break;
    case RES_OVERWRITE:
        if (press & 0x40) {
            next = RES_SAVING;
            *timer = 2;
            g_CardMessage = 0;
            g_CardCheckSave = 0;
        } else if (press & 0x30) {
            next = RES_MENU;
            *timer = 0;
            g_CardMessage = 0;
        }
        break;
    }
    return next;
}

static void *_res_text(u32 *ot, void *p, s32 x, s32 y, char *s) {
    return Draw_Text(ot, p, &g_ResultsFont, 0x733E, x, y, s, g_ResultsFontColour, 0);
}
#endif

#ifdef NON_MATCHING
/* One frame of the results screen: buttons, state and the whole picture at
   (x, y). Returns the next free packet */
void *Champ_DrawResults(u32 *ot, void *p, s32 press, Results *r, RankList *places, RankList *points, s32 x, s32 y) {
    TexCell place = g_PlaceNeededPicture;
    s32 ly[8];
    u8 col[8][4];
    u8 rgb[4];
    s32 timer = -1;
    s32 loading = 0;
    s32 shade = 0x80;
    s32 slide = 0;   /* the whole screen, in or out */
    s32 out = 0;     /* the title of the race leaves */
    s32 in = 0;      /* the title of the championship comes */
    s32 gain = 0;    /* how many of the new points are counted already */
    s32 mode = 0;    /* columns: 0 the race, 1 between, 2 the championship */
    s32 dx = 0, hx = 0;
    s32 titles = 1;  /* bit 0: of the race, bit 1: of the championship */
    s32 ask = -1, menu = -1;
    s32 line = 0, line_y = -1;
    s32 blink = (0x20 - (g_FrameCount & 0x1F)) * 0x5F / 32 + 0xA0;
    s32 next, i, k, n, t, q, best, sx, sy;

    _results_lines(r, places, points, ly, col);

    /* a line above the first rider who does not go on */
    if (r->need >= 0 && r->need < 7) {
        k = 9;
        best = 9;
        for (i = 0; i < 8; i++) {
            n = places->rank[i];
            t = places->same[n];
            /* with a retired rider the original compares his line with the
               number of a rider (k), not with the best line */
            if (t < 0 ? n < k : (r->need < t && n < best)) {
                k = i;
                best = n;
            }
        }
        if (k < 8) {
            line_y = ly[k] - 2;
        }
    }

    next = _results_next(r, press, places, &timer, &loading);

    switch (r->state) {
    case RES_OUT:
    case RES_POINTS:
    case RES_MENU:
    case RES_LEAVE:
    case RES_SAVING:
    case RES_FORMAT:
    case RES_OVERWRITE:
        gain = 9;
        mode = 2;
        titles = 2;
        dx = -0x78;
        hx = -0x8E;
        break;
    }
    switch (r->state) {
    case RES_PLACES:
        gain = 9;
        line = blink;
        break;
    case RES_IN:
        slide = r->timer * r->timer * 0x140 / (r->len * r->len);
        line = blink;
        break;
    case RES_COUNT:
        t = r->len - r->timer - 0x3C;
        if (t > 0) {
            gain = t / 4;
            if ((t & 3) == 0) {
                Sound_PlayEffect(0, 0x50);
            }
        }
        line = blink;
        break;
    case RES_SORT:
        t = r->len - r->timer;
        q = r->len * r->len;
        out = t * (t * 0x140) / q;
        t = r->timer * r->timer;
        gain = 9;
        mode = 1;
        titles = 3;
        in = -(t * 0x140) / q;
        dx = -0x78 + t * 0x78 / q;
        hx = -0x8E + t * 0x8E / q;
        break;
    case RES_OUT:
        t = r->len - r->timer + 1;
        slide = t * t * 0x140 / (r->len * r->len);
        break;
    case RES_RETRY:
        ask = r->timer;
        shade = r->timer * 0x50 / r->len + 0x30;
        line = blink * shade / 128;
        break;
    case RES_RETRY_OUT:
        t = r->len - r->timer + 1;
        shade = 0x30;
        ask = 0;
        slide = t * t * 0x140 / (r->len * r->len);
        break;
    case RES_MENU:
        menu = r->timer;
        shade = r->timer * 0x50 / r->len + 0x30;
        break;
    case RES_LEAVE:
        if (r->timer >= 3) {
            shade = 0x80 - r->timer * 0x50 / (r->len - 2);
        }
        loading = 0x80;
        break;
    case RES_SAVING:
        shade = 0x30;
        if (r->timer >= 3) {
            p = _res_text(ot, p, 0x60, 0xA0, g_FormattingText);
        } else {
            p = _res_text(ot, p, 0x70, 0xA0, g_SavingText);
        }
        p = _res_text(ot, p, 0x3C, 0xB4, g_DoNotRemoveText);
        break;
    case RES_FORMAT:
    case RES_OVERWRITE:
        shade = 0x30;
        if (r->state == RES_FORMAT) {
            p = _res_text(ot, p, 0x2C, 0x8C, g_NotFormattedText);
            p = _res_text(ot, p, 0x48, 0xA0, g_AskFormatText);
        } else {
            p = _res_text(ot, p, 0x6C, 0xA0, g_AskOverwriteText);
        }
        p = _res_text(ot, p, 0x64, 0xB4, g_OkCancelText);
        p = Draw_Sprite(ot, p, 0x64, 0xB2, &g_ResultsButtons[1], 0x80);
        p = Draw_Sprite(ot, p, 0x9C, 0xB2, &g_ResultsButtons[0], 0x80);
        p = Draw_TexturePage(ot, p, g_ResultsButtons[1].tpage);
        break;
    }

    if (loading > 0) {
        p = _res_text(ot, p, 0x68, 0x2B, g_LoadingText);
    }
    if (ask >= 0) {
        p = Champ_DrawGameOver(ot, p, x, y, ask, r);
    }
    if (menu >= 0) {
        p = Champ_DrawMenu(ot, p, x, y, menu, r, g_CardMessage);
    }
    if (line > 0 && line_y > 0) {
        p = Champ_DrawLine(ot, p, x, line_y + y, line);
    }

    /* the titles, and which race it was */
    sy = y + 0x11;
    if (titles & 1) {
        sx = slide + out + 0x10 + x;
        p = _res_cell(ot, p, sx, sy, &g_ResultsHeadings[0], shade);
        p = Draw_Panel(ot, p, sx, sy, g_ResultsHeadings[0].w, g_ResultsHeadings[0].h, 2, g_ResultsFrameColour, shade, 0);
    }
    if (titles & 2) {
        sx = slide + in + 0x10 + x;
        p = _res_cell(ot, p, sx, sy, &g_ResultsChampTitle, shade);
        p = Draw_Panel(ot, p, sx, sy, g_ResultsChampTitle.w, g_ResultsChampTitle.h, 2, g_ResultsFrameColour, shade, 0);
    }
    sx = slide + x + 0xB0;
    p = _res_cell(ot, p, sx, sy, &g_ResultsHeadings[1], shade);
    rgb[0] = rgb[1] = rgb[2] = shade;
    rgb[3] = 0;
    p = Number_Draw(ot, p, &g_ResultsRoundDigits, 0x7472, slide + x + 0xE4, sy, r->t->round + 1, rgb);
    p = Draw_Panel(ot, p, sx, sy, g_ResultsHeadings[1].w + (r->t->round < 9 ? 8 : 16) + 4, g_ResultsHeadings[1].h, 2,
                      g_ResultsFrameColour, shade, 0);

    /* the place needed to go on */
    if (titles & 1) {
        sx = x - slide - out;
        sy = y + 0x27;
        p = _res_cell(ot, p, sx + 0x10, sy, &g_PlaceNeededWords[0], shade);
        if (r->need >= 0) {
            if (r->need < 6) {
                place.u += r->need * 16;
                p = _res_cell(ot, p, sx + 0x66, sy, &place, shade);
            } else {
                p = _res_cell(ot, p, sx + 0x66, sy, &g_PlaceNeededPicture7, shade);
            }
            p = _res_cell(ot, p, sx + 0x7C, sy, &g_PlaceNeededWords[1], shade);
        } else {
            p = _res_text(ot, p, sx + 0x66, y + 0x29, g_UnderlineText);
        }
        p = Draw_Panel(ot, p, sx + 0x10, sy, 0x7C, 0x10, 2, g_ResultsFrameColour, shade, 0);
    }

    /* the headings of the columns */
    sx = slide + 0x10 + x;
    sy = y + 0x3D;
    n = mode == 0 ? 5 : 2;
    for (i = 0; i < n; i++) {
#ifdef PORT /* a trick contest: SCORE in place of TIME, in the letters of the text */
        if (i == 2 && g_Setup->trickContest != 0) {
            rgb[0] = rgb[1] = rgb[2] = shade;
            rgb[3] = g_ResultsFontColour[3]; /* the first letter of the font */
            p = Draw_Text(ot, p, &g_ResultsFont, g_ResultsHeadings[3 + i].clut, sx + g_ResultsHeadingPlaces[i] - 4, sy + 1,
                          port_cup_of(g_Setup->trickContest) >= 0 ? "TOTAL" : "SCORE", rgb, 0);
            continue;
        }
#endif
        p = _res_cell(ot, p, sx + g_ResultsHeadingPlaces[i], sy, &g_ResultsHeadings[3 + i], shade);
    }
    p = _res_cell(ot, p, sx + g_ResultsHeadingPlaces[4] + hx, sy, &g_ResultsHeadings[7], shade);
    p = Draw_Panel(ot, p, sx, sy, 0x120, 0xC, 2, g_ResultsFrameColour, shade, 0);

    /* the eight riders, every other line from the other side */
    for (i = 0; i < 8; i++) {
        n = r->state == RES_IN || r->state == RES_RETRY_OUT ? places->rank[i] : points->rank[i];
        sx = n & 1 ? slide : -slide;
        p = Champ_DrawRow(ot, p, x + sx, ly[i] + y, places->same[places->rank[i]],
                          points->same[points->rank[i]], i, r->t->round, &r->t->e[i], gain, mode, dx, shade);
        if (i == r->me) { /* his line is blinking */
            t = ~g_FrameCount & 0x1F;
            for (k = 0; k < 3; k++) {
                col[i][k] += (0xC0 - col[i][k]) * t / 32;
            }
        }
        p = Draw_Panel(ot, p, x + 0x10 + sx, ly[i] + y, 0x120, 0xC, 2, col[i], shade, 0);
    }

    if (r->timer > 0) {
        r->timer--;
    }
    if (timer >= 0) {
        r->len = timer != 0 ? timer : 1;
        r->timer = timer;
    }
    r->state = next;
    return p;
}
#else
INCLUDE_ASM(OVL_ASM_DIR, Champ_DrawResults);
#endif

extern TexCell g_ResultsNames[8];
extern TexCell g_ResultsMakers[3]; /* names of the makers of the boards */
extern TexCell g_ResultsPtMark;
extern TexCell g_ResultsPlus;
extern TexCell g_ResultsRetired;    /* "R": retired, no place */
extern TexCell g_ResultsDash;    /* a dash between two races */
extern char *g_ResultsBoardNames[4];
extern u8 g_ResultsColours[3][4];   /* colours of points, places and units */
extern RECT g_ResultsDigits;
extern RECT g_ResultsTimeDigits;
#ifdef PORT
s32 port_rival(s32 player);
s32 port_other_board(s32 player); /* port/killing_session.c */
u8 *port_rival_plate(s32 who, void *own);
#endif
extern RECT g_ResultsBoardFont;       /* the font of the boards' names */
extern void *Champ_DrawTime();

#ifdef NON_MATCHING
static u8 *_res_shade(u8 *out, u8 *rgb, s32 shade) {
    out[0] = rgb[0] * shade / 128;
    out[1] = rgb[1] * shade / 128;
    out[2] = rgb[2] * shade / 128;
    out[3] = rgb[3];
    return out;
}
#endif

#ifdef NON_MATCHING
/* One line of the table. mode 0: place, time, board and the points won; 1: only
   name and sum; 2: the place and points of each race of the championship.
   place, rank: in the race and in the championship, from 0, -1 = none */
void *Champ_DrawRow(u32 *ot, void *p, s32 x, s32 y, s32 place, s32 rank, s32 who, s32 race, ShContestRider *e,
                    s32 gain, s32 mode, s32 dx, s32 shade) {
    u8 rgb[4];
    s32 i, total, n;

    if ((mode == 0 && place >= 0) || mode == 2) {
        _res_shade(rgb, g_ResultsColours[1], shade);
        p = Number_Draw(ot, p, &g_ResultsDigits, 0x733E, x + 0x1C, y, (mode == 0 ? place : rank) + 1, rgb);
    } else if (mode == 0) {
        p = _res_cell(ot, p, x + 0x1C, y, &g_ResultsRetired, shade);
    }
#ifdef PORT /* port/rivals.c: a rival has the place of the player's rider */
    {
        TexCell *name = (TexCell *)port_rival_plate(who, g_ResultsNames);

        p = _res_cell(ot, p, x - (name->w / 2 - 0x48), y, name, shade);
    }
#else
    p = _res_cell(ot, p, x - (g_ResultsNames[who].w / 2 - 0x48), y, &g_ResultsNames[who], shade);
#endif

    total = 0;
    for (i = 0; i <= race; i++) {
        if (e->places[i] >= 0) {
            total += g_PointsOfPlace[e->places[i]];
        }
    }
    if (place >= 0 && g_PointsOfPlace[place] >= gain) {
        total = total - g_PointsOfPlace[place] + gain;
    }
    _res_shade(rgb, g_ResultsColours[0], shade);
    p = Number_DrawRight(ot, p, &g_ResultsDigits, 0x733E, dx + x + 0xDA, y, total, 2, rgb);
    _res_shade(rgb, g_ResultsColours[2], shade);
    p = Draw_SpriteRgb(ot, p, dx + x + 0xEB, y, &g_ResultsPtMark, rgb, 0);
    p = Draw_TexturePage(ot, p, g_ResultsPtMark.tpage);

    if (mode == 0) {
#ifdef PORT /* the trick contest: the points of the race in place of the time */
        if (g_Setup->trickContest != 0 && e->sum > 0) {
            _res_shade(rgb, g_ResultsColours[0], shade);
            p = Number_DrawRight(ot, p, &g_ResultsDigits, 0x733E, x + 0x84 - 3 * g_ResultsDigits.w, y, e->points, 4, rgb);
            _res_shade(rgb, g_ResultsColours[2], shade);
            p = Draw_SpriteRgb(ot, p, x + 0x85 + g_ResultsDigits.w, y, &g_ResultsPtMark, rgb, 0);
            p = Draw_TexturePage(ot, p, g_ResultsPtMark.tpage);
        } else
#endif
        p = Champ_DrawTime(ot, p, &g_ResultsTimeDigits, 0x7376, x + 0x62, y, e->sum, shade);
        n = e->board % 4;
        _res_shade(rgb, g_ResultsFontColour, shade);
        p = Draw_Text(ot, p, &g_ResultsBoardFont, 0x733E, (n == 3 ? g_ResultsFont.w / 2 : 0) + x + 0xB0, y, g_ResultsBoardNames[n],
                          rgb, 0);
        p = _res_cell(ot, p, x + 0xA4, y, &g_ResultsMakers[e->board / 4], shade);
        if (place >= 0 && g_PointsOfPlace[place] - gain > 0) {
            _res_shade(rgb, g_ResultsColours[2], shade);
            p = Draw_SpriteRgb(ot, p, x + 0xFD, y, &g_ResultsPlus, rgb, 0);
            p = Draw_TexturePage(ot, p, g_ResultsPlus.tpage);
            _res_shade(rgb, g_ResultsColours[0], shade);
            p = Number_DrawRight(ot, p, &g_ResultsDigits, 0x733E, x + 0x107, y, g_PointsOfPlace[place] - gain, 2, rgb);
            _res_shade(rgb, g_ResultsColours[2], shade);
            p = Draw_SpriteRgb(ot, p, x + 0x118, y, &g_ResultsPtMark, rgb, 0);
            p = Draw_TexturePage(ot, p, g_ResultsPtMark.tpage);
        }
    } else if (mode == 2) {
        _res_shade(rgb, g_ResultsColours[0], shade);
        for (i = 0; i <= race; i++) {
            if (e->places[i] >= 0) {
                p = Number_DrawRight(ot, p, &g_ResultsDigits, 0x733E, x + 0x8A + i * 0x11, y, g_PointsOfPlace[e->places[i]], 1, rgb);
            } else {
                p = _res_cell(ot, p, x + 0x8A + i * 0x11, y, &g_ResultsRetired, shade);
            }
            if (i < race) {
                p = _res_cell(ot, p, x + 0x92 + i * 0x11, y, &g_ResultsDash, shade);
            }
        }
    }
    return p;
}
#else
INCLUDE_ASM(OVL_ASM_DIR, Champ_DrawRow);
#endif

extern RECT g_ResultsNoTime; /* the sign in place of the digits of a missing time */

#ifdef NON_MATCHING
/* Character n of a strip */
static SPRT *_res_digit(u32 *ot, SPRT *s, RECT *strip, s32 clut, s32 x, s32 y, s32 n, s32 shade) {
    setSprt(s);
    s->w = strip->w;
    s->h = strip->h;
    setRGB0(s, shade, shade, shade);
    s->x0 = x;
    s->y0 = y;
    s->u0 = strip->x % 64 * 4 + strip->w * n;
    s->v0 = strip->y % 256;
    s->clut = clut;
    addPrim(ot, s);
    return s + 1;
}

static s32 _res_page(RECT *r) {
    return (((u16)r->y >> 4) & 0x10) | (((u16)r->x & 0x3FF) >> 6);
}
#endif

#ifdef NON_MATCHING
/* A time as m:ss.cc in eight characters (10 in the strip is the dot, 11 the
   colon); below 0: no time */
void *Champ_DrawTime(u32 *ot, void *p, RECT *strip, s32 clut, s32 x, s32 y, s32 time, s32 shade) {
    s32 value = time;
    s32 i, n;

    for (i = 7; i >= 0; i--) {
        if (i == 1) {
            n = 10;
        } else if (i == 4) {
            n = 11;
        } else if (value < 0) {
            continue;
        } else if (i == 2) {
            n = value % 6;
            value /= 6;
        } else {
            n = value % 10;
            value /= 10;
        }
        p = _res_digit(ot, p, strip, clut, x + strip->w * i, y, n, shade);
    }
    p = Draw_TexturePage(ot, p, _res_page(strip));
    if (time < 0) {
        for (i = 7; i >= 0; i--) {
            if (i != 1 && i != 4) {
                p = _res_digit(ot, p, &g_ResultsNoTime, 0x733E, x + g_ResultsNoTime.w * i, y, 0, shade);
            }
        }
    }
    return Draw_TexturePage(ot, p, _res_page(&g_ResultsNoTime));
}
#else
INCLUDE_ASM(OVL_ASM_DIR, Champ_DrawTime);
#endif

extern TexCell g_GameOverWord;
extern TexCell g_GameOverItems[2]; /* retry, exit */
extern TexCell g_ResultsArrows[2]; /* the arrows beside the selected line */

#ifdef NON_MATCHING
/* The two arrows, moving to and fro */
static void *_res_arrows(u32 *ot, void *p, s32 left, s32 right, s32 y) {
    s32 t = (g_FrameCount & 0xF) >> 1;

    p = _res_cell(ot, p, left + (t >> 1), y, &g_ResultsArrows[0], 0x80);
    return _res_cell(ot, p, right - ((t + 1) >> 1), y, &g_ResultsArrows[1], 0x80);
}

/* How bright the selected line is */
static s32 _res_blink(void) {
    s32 t = (g_FrameCount & 0x1F) - 0x10;

    return (t < 0 ? -t : t) * 8 + 0x40;
}
#endif

#ifdef NON_MATCHING
/* "Game over", after a race that was not good enough: it comes turning while
   fade goes to 0, then the choice */
void *Champ_DrawGameOver(u32 *ot, void *p, s32 x, s32 y, s32 fade, Results *r) {
    s32 i;

    p = Sprite_DrawTurned(ot, p, &g_GameOverWord, x + 0xA0, y + 0x60, fade * 288, fade * 19 + 0x100, NULL);
    if (fade != 0) {
        return p;
    }
    for (i = 0; i < 2; i++) {
        if (r->state != RES_RETRY_OUT || r->sel == i) {
            p = _res_cell(ot, p, 0x8C + i * 4, 0x80 + i * 0x18, &g_GameOverItems[i], r->sel == i ? _res_blink() : 0x60);
        }
    }
    if (r->state != RES_RETRY_OUT) {
        p = _res_arrows(ot, p, 0x72, 0xBE, 0x80 + r->sel * 0x18);
    }
    return p;
}
#else
INCLUDE_ASM(OVL_ASM_DIR, Champ_DrawGameOver);
#endif

extern TexCell g_ChampMenuItems[3]; /* next round, gear select, save */
extern s32 g_ChampMenuPlaces[3];     /* where they are */
extern char *g_CardMessages[7];

#ifdef NON_MATCHING
/* The menu of the championship, and below it the message of the memory card
   (msg below 0; -7 = saved) */
void *Champ_DrawMenu(u32 *ot, void *p, s32 x, s32 y, s32 fade, Results *r, s32 msg) {
    u8 rgb[4];
    s32 i, n;
    char *s;

    if (fade != 0) {
        return p;
    }
    n = r->save != 0 ? 3 : 2;
    for (i = 0; i < n; i++) {
        p = _res_cell(ot, p, g_ChampMenuPlaces[i], 0x60 + i * 0x18, &g_ChampMenuItems[i], r->sel == i ? _res_blink() : 0x60);
    }
    p = _res_arrows(ot, p, 0x5E, 0xD2, 0x60 + r->sel * 0x18);
    if (msg < 0) {
        rgb[0] = rgb[1] = rgb[2] = 0x40;
        if (msg >= -6) {
            rgb[0] = 0xC0 - (g_FrameCount & 0x1F) * 4;
        } else {
            rgb[2] = _res_blink();
        }
        rgb[3] = 0x20;
        s = g_CardMessages[~msg];
        p = Draw_Text(ot, p, &g_ResultsFont, 0x733E, 0xA0 - (strlen(s) - 1) * 4, 0xB4, s, rgb, 0);
    }
    return p;
}
#else
INCLUDE_ASM(OVL_ASM_DIR, Champ_DrawMenu);
#endif

#ifdef NON_MATCHING
/* The line above the riders who do not go on, red */
void *Champ_DrawLine(u32 *ot, LINE_F2 *l, s32 x, s32 y, s32 bright) {
    setLineF2(l);
    setRGB0(l, bright, bright / 4, bright / 4);
    l->x0 = x;
    l->x1 = x + 0x140;
    l->y0 = l->y1 = y;
    addPrim(ot, l);
    return l + 1;
}
#else
INCLUDE_ASM(OVL_ASM_DIR, Champ_DrawLine);
#endif

extern char g_ChampSaveFile[]; /* the file on the memory card */
extern void Card_OpenEvents(s32 *events);
extern void Card_CloseEvents(s32 *events);
extern s32 Card_WaitEvent(s32 *events);
extern s32 Card_Check(s32 *events);
extern s32 Card_CheckFormat(s32 *events);
extern s32 Save_OpenFile(char *name, u8 *buf);
extern u32 Card_Checksum(u8 *data, u32 size);

#ifdef NON_MATCHING
/* Is there a saved game? 1 yes, 0 no, -1 no card, -2 not formatted, -6 error */
s32 ChampSave_Exists(void) {
    s32 events[8];
    s32 res = -1;
    s32 t;

    Card_OpenEvents(events);
    if (Card_Check(events) >= 0) {
        t = Card_CheckFormat(events);
        if (t == 0) {
            res = 0;
            t = open(g_ChampSaveFile, 1);
            if (t >= 0) {
                res = 1;
                close(t);
            }
        } else {
            res = t == 1 ? -2 : -6;
        }
    }
    Card_CloseEvents(events);
    return res;
}
#else
INCLUDE_ASM(OVL_ASM_DIR, ChampSave_Exists);
#endif

/* A championship in the saved game: places and boards of everybody */
typedef struct {
    s32 size;
    s16 stage;        /* 0x04, the next one */
    s16 sel[5];       /* 0x06 */
    s16 hardMode, mirrorMode; /* 0x10 */
    s16 board[8];     /* 0x14 */
    s16 place[8][10]; /* 0x24 */
} ContestSave; /* 0xC4 */
void ChampSave_Pack(ContestSave *out, ShContest *t);

#ifdef NON_MATCHING
/* Save the championship, behind the settings and records in the same file.
   0 done, below 0 as above and -3 no room on the card */
s32 ChampSave_Write(ShContest *t) {
    u8 buf[0x2000];
    s32 events[8];
    u8 *head = buf + 0x200;
    u8 *body = head + 0x9B4;
    s32 res = -1;
    s32 fd;

    Card_OpenEvents(events);
    if (Card_Check(events) >= 0) {
        fd = Card_CheckFormat(events);
        if (fd == 0) {
            fd = Save_OpenFile(g_ChampSaveFile, buf);
            if (fd >= 0) {
#ifdef PORT /* a trick contest has its own place in the file (CHAMP_TRICK_AT): the race for time stays */
                if (g_Setup->trickContest != 0) {
                    body = buf + CHAMP_TRICK_AT;
                    *(u32 *)body = CHAMP_TRICK_MARK;
                    ChampSave_Pack((ContestSave *)(body + 8), t);
                    *(u32 *)(body + 4) = Card_Checksum(body + 8, 0xC4);
                } else
#endif
                {
                    *(s32 *)(head + 0x10) = 0x9B4;
                    ChampSave_Pack((ContestSave *)body, t);
                    *(u32 *)(head + 0x18) = Card_Checksum(body, 0xC4);
                    *(u32 *)(head + 8) = Card_Checksum(head + 0xC, 0x10);
                }
                lseek(fd, 0, 0);
                write(fd, buf, 0x2000);
                res = Card_WaitEvent(events) > 0 ? -6 : 0;
                close(fd);
            } else {
                res = -3;
            }
        } else {
            res = fd == 1 ? -2 : -6;
        }
    }
    Card_CloseEvents(events);
    return res;
}
#else
INCLUDE_ASM(OVL_ASM_DIR, ChampSave_Write);
#endif

#ifdef NON_MATCHING
void ChampSave_Pack(ContestSave *out, ShContest *t) {
    s32 i, k;

    out->size = 0xC4;
    out->stage = t->round + 1;
    out->hardMode = g_Setup->hardMode;
    out->mirrorMode = g_Setup->mirrorMode;
    for (i = 0; i < 5; i++) {
        out->sel[i] = g_Setup->sel[0].v[i];
    }
#ifdef PORT /* a rival: in the upper half of the rider */
    out->sel[0] |= port_rival(0) << 8;
    out->sel[4] |= port_other_board(0) << 8; /* and a board of the other disc */
    out->hardMode |= (g_Setup->trickContest != 0) << 8; /* a trick contest: in the upper half of the hard mode */
#endif
    for (i = 0; i < 8; i++) {
        out->board[i] = t->e[i].board;
        for (k = 0; k < 10; k++) {
            out->place[i][k] = t->e[i].places[k];
        }
    }
}
#else
INCLUDE_ASM(OVL_ASM_DIR, ChampSave_Pack);
#endif

#include "ovl/shared/Vector_FromAngles.c"

#include "ovl/shared/Vector_ToAngles.c"

#include "ovl/shared/Replay_Pack.c"

#include "ovl/shared/Pack_Open.c"

#include "ovl/shared/Replay_Unpack.c"

#include "ovl/shared/NearModel_Draw.c"

#include "ovl/shared/NearModel_ClipCode.c"

#include "ovl/shared/NearModel_IsSmall.c"

#include "ovl/shared/NearModel_DrawTF3L.c"

#include "ovl/shared/NearModel_DrawTG3L.c"

#include "ovl/shared/NearModel_DrawNG3.c"

#include "ovl/shared/NearModel_DrawTNG3.c"

#include "ovl/shared/NearModel_DrawTNF3.c"

#include "ovl/shared/NearModel_SetClip.c"

#include "ovl/shared/NearModel_SetNearest.c"

#include "ovl/shared/NearModel_SetFar.c"

#include "ovl/shared/Vector_Length.c"

#include "ovl/shared/Vector_LengthRounded.c"

#include "ovl/shared/Vector_Between.c"

#include "ovl/shared/Line_CrossPlane.c"

#include "ovl/shared/Text_FromNumber.c"

#include "ovl/shared/Text_SetPage.c"

#include "ovl/shared/Text_DrawLetters.c"

#include "ovl/shared/Text_Draw.c"

#include "ovl/shared/Text_DrawInGrid.c"

#include "ovl/shared/Font_ClearAll.c"

#include "ovl/shared/Font_AddTim.c"

#include "ovl/shared/Font_SetColor.c"

#include "ovl/shared/Font_SetColorMode.c"

#include "ovl/shared/World_TurnBackLong.c"

#include "ovl/shared/World_TurnBack.c"

#include "ovl/shared/World_Turn.c"

#include "ovl/shared/World_SetTurn.c"

#include "ovl/shared/RacePads_SetButtons.c"

#include "ovl/shared/Model_SetUpPackets.c"

#include "ovl/shared/Draw_AddSprite.c"

#include "ovl/shared/Draw_AddMode.c"

#include "ovl/shared/Image_LoadSprite.c"

#include "ovl/shared/Parts_Init.c"

#include "ovl/shared/Anim_SetLights.c"

#include "ovl/shared/Anim_PlayFrame.c"

#include "ovl/shared/Anim_DoKey.c"

#include "ovl/shared/Parts_Find.c"

#include "ovl/shared/Parts_FindListed.c"

#include "ovl/shared/Parts_Take.c"

#include "ovl/shared/Parts_Release.c"

#include "ovl/shared/Parts_Swap.c"

#include "ovl/shared/Anim_Relocate.c"

#include "ovl/shared/Anim_PlayFrameBack.c"

#include "ovl/shared/Anim_DoKeyBack.c"
