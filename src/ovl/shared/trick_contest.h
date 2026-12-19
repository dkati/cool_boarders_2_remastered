/* The trick contest (only the PC program): the competition's races without the big airs, won by trick points
   (g_SetupBlock.trickContest, chosen in src/ovl/mode_sel.c). Included in Race_Loop.c of OVL_SBC2.

   The points of the race are kept in g_Contest->e[who].points, which only the big air uses: State_SetUpRace clears
   them before each stage, and save states keep them. Places are given by them in Champ_Rank (src/ovl/sbc2.c).

   Of the 8 riders only 3 are full riders at a time (the player and the two others nearest to him); the rest go on
   in a short form (Racers_Move). A full rider's jumps are scored as the game works them out (_rider_lands in
   Rider_Move.c calls _contest_scored); the computer presses the buttons of a grab in the air and lets go in time for
   the landing, spins or flips (_contest_turns) and stops in time, or not quite, by its skill. A rider in the short form gets points, about as many as those riders make, for the
   jumping spots of his line that he passes and the places where full riders have made long jumps. */
#ifndef TRICK_CONTEST_H
#define TRICK_CONTEST_H

#define CONTEST_ON (g_SetupBlock.trickContest != 0)

static u32 g_ContestRandom = 0x2545F491;
static s32 _contest_rand(s32 n) { /* its own: the game's random numbers stay as they are */
    g_ContestRandom = g_ContestRandom * 1103515245 + 12345;
    return n > 0 ? (s32)((g_ContestRandom >> 16) % (u32)n) : 0;
}

/* The pieces of the course where a full rider has made a long jump in this race: those in the short form trick
   there too */
#define CONTEST_PIECES 512
static u8 g_ContestJumps[CONTEST_PIECES];
static s32 g_ContestFarthest, g_ContestJumpCount; /* the farthest piece a full rider has reached; long jumps seen */

#include "ovl/shared/kickers.h" /* the kickers of kickers.txt: built, drawn and ridden on */

extern s32 port_cup_of(s32 contest); /* port/cups.c: which cup it is, or -1 */
extern s32 port_cup_total(s32 course, s32 tricks, s32 time, s32 falls);
#define CUP_ON (port_cup_of(g_SetupBlock.trickContest) >= 0)
/* In a cup a fall costs points, as in the free ride's TOTAL: how often each of the 8 has fallen in this race */
static u8 g_ContestFalls[8];
static void _contest_falls(void) {
    static u8 down[8];
    s32 k, who;

    for (k = 0; k < RIDERS; k++) {
        who = g_Riders[k]->start->who;
        if (who < 0 || who >= 8) {
            continue;
        }
        if (g_RaceClock < 0) {
            g_ContestFalls[who] = 0;
        } else if (g_Riders[k]->fall != 0 && !down[who] && g_ContestFalls[who] < 99) {
            g_ContestFalls[who]++;
        }
        down[who] = g_Riders[k]->fall != 0;
    }
}

static void _contest_add(s32 who, s32 points) {
    s32 n;

    if (who < 0 || who >= 8 || points <= 0) {
        return;
    }
    n = g_Contest->e[who].points + points;
    g_Contest->e[who].points = n > 0x7FFF ? 0x7FFF : n;
}

/* The points of the player's last trick: the words in the middle of the screen show them (Hud_Draw.c) */
static s32 g_ContestShown;
/* And that trick itself, for its name: the competition has no list of them */
static s32 g_ContestTrick[(TRICK_SIZE + 3) / 4];

/* Those words ("Good", "Great" ...) are pictures of the free ride's EFCT_FR.FBD, which the competition does not load:
   its own pictures are where they would go. They are put into the 16 rows under the first screen (y 240 to 255, in
   the pages at x 0, 64 and 128), which nothing uses, and their colours into rows 480 and 481; g_JumpWords
   (JumpPoints_Draw.c) points there. The number under them is the same picture in both */
extern TexCell g_JumpWords[7];
extern const u16 *port_contest_words(void); /* port/kickers.c: that file */
static const struct {
    u8 u, v, w;  /* in the free ride's page */
    u8 page, at; /* here: which of the three, and where in it */
} g_ContestWordPlaces[7] = {
    {0x50, 0x60, 48, 0, 192}, {0x80, 0x10, 64, 0, 128}, {0xC0, 0x10, 64, 1, 96}, {0x80, 0x20, 96, 1, 0},
    {0x80, 0x00, 128, 0, 0},  {0x80, 0x90, 112, 2, 0},  {0x00, 0x60, 80, 1, 160},
};
static s32 g_ContestWordsIn; /* they are there */

/* Before each race: the menus between them may draw over those rows */
static void _contest_words(void) {
    static TexCell before[7]; /* g_JumpWords as it was */
    static s32 kept;
    const u16 *q, *img;
    u16 cell[32 * 16];
    RECT r;
    s32 i, x, y, w;

    if (!kept) {
        memcpy(before, g_JumpWords, sizeof(before));
        kept = 1;
    }
    g_ContestWordsIn = 0;
    q = port_contest_words(); /* not into the game's memory: the largest course (CS2) leaves too little */
    if (q == NULL) {
        return;
    }
    if (q[2] == 768 && q[3] == 460 && q[4] == 256 && q[5] == 13 && q[6] == 320 && q[7] == 0 && q[8] == 192) {
        img = q + 10 + 256 * 13; /* after the colours: 192 wide */
        for (i = 0; i < 7; i++) {
            w = g_ContestWordPlaces[i].w / 4;
            for (y = 0; y < 16; y++) {
                for (x = 0; x < w; x++) {
                    cell[y * w + x] = img[(g_ContestWordPlaces[i].v + y) * 192 + g_ContestWordPlaces[i].u / 4 + x];
                }
            }
            r.x = g_ContestWordPlaces[i].page * 64 + g_ContestWordPlaces[i].at / 4;
            r.y = 240;
            r.w = w;
            r.h = 16;
            LoadImage(&r, (u_long *)cell);
            DrawSync(0);
            g_JumpWords[i] = before[i];
            g_JumpWords[i].u = g_ContestWordPlaces[i].at;
            g_JumpWords[i].v = 240;
            g_JumpWords[i].clut += (480 - 466) << 6;
            g_JumpWords[i].tpage = (g_JumpWords[i].tpage & ~0x1F) | g_ContestWordPlaces[i].page;
        }
        r.x = 768; /* rows 466 and 467 of the colours */
        r.y = 480;
        r.w = 256;
        r.h = 2;
        memcpy(cell, q + 10 + 256 * 6, sizeof(cell));
        LoadImage(&r, (u_long *)cell);
        DrawSync(0);
        g_ContestWordsIn = 1;
    }
}

/* A full rider has landed: the game has worked out the points of the jump t (Rider_Move.c), which it counts for
   the player at the course's jumps only. Here every jump with a grab, spin, flip, Rodeo or Cork counts, for
   everybody; the player sees "Good" and the points, as at those jumps. After a fall what is left counts, as in the
   free ride: Trick_LosePoints has taken the last grab and two thirds of the spins and flips, and he sees "Uncool" */
static void _contest_scored(Rider *r, u8 *t, s32 fell) {
    s32 points = *(s32 *)(t + TRICK_TOTAL);
    s32 air = t[TRICK_PORT_AIR];
    s32 p = r->now.piece;
    s32 grab = r->grabs[0][1] != 0 ? r->grabs[0][1] : r->grabs[0][0];

    if (CONTEST_ON && r->airFrames >= 12 && p >= 0 && p < CONTEST_PIECES && !g_ContestJumps[p]) {
        g_ContestJumps[p] = 1;
        g_ContestJumpCount++;
    }
    if (air != 0) { /* a Rodeo or Cork: its points are not in the total, the results add them up (Trick_AddUp) */
        points += port_air_points(air, *(s16 *)(t + TRICK_PORT_COUNT));
    }
    if (r == g_Riders[0]) {
        g_ContestShown = points;
    }
    if (t[TRICK_GRABS] == 0 && *(s16 *)(t + TRICK_SPIN) == 0 && *(s16 *)(t + TRICK_FLIP) == 0 && air == 0 &&
        !(fell && (grab >= 0 || r->halfTurns != 0 || r->flips != 0))) { /* no trick, nor one that he fell from */
        return;
    }
    if (r == g_Riders[0] && !fell) {
        memcpy(g_ContestTrick, t, TRICK_SIZE);
        r->trickName = 0; /* it starts */
    }
    if (CONTEST_ON && g_RaceStage < 6 && r->start != NULL && points > 0) {
        _contest_add(r->start->who, points);
        if (r == g_Riders[0]) {
            r->jumpPoints = 0; /* the words start */
            r->jumpResult = fell ? -1 : 1;
        }
    }
}

/* What a computer rider in the air is doing, by rider slot */
typedef struct {
    s32 who;            /* whose it is */
    s32 air;            /* in the air since the last frame */
    s32 d, v, a;        /* height above the course, how it changed in the last frame, and how that changed */
    s32 known;          /* frames those have been measured */
    s32 phase;          /* 0 nothing, 1 pressing the buttons of a grab, 2 holding it, 3 done */
    s32 cmd, step, up;  /* which grab, its button, released between two */
    s32 margin;         /* frames before the landing he lets go */
    s32 grabs;          /* in this jump */
    s32 turn;           /* 0 nothing, 1 a spin, 2 a flip */
    s32 target, sign;   /* how far it goes (spinAngle or flipAngle), and which way */
    s32 last;           /* the angle a frame ago */
    s32 late;           /* he will not stop it in time */
} ContestAir;
static ContestAir g_ContestAir[RIDERS];

/* The skill of a rider, 0 to 3 */
static s32 _contest_skill(s32 who) {
    s32 s = g_RacerSkills[who] / 4;

    return s < 0 ? 0 : s > 3 ? 3 : s;
}

/* Frames until he lands, worked out from how his height above the course changes; 99 = not known yet */
static s32 _contest_frames_left(ContestAir *c) {
    s32 d = c->d, v = c->v, a = c->a, n;

    if (c->known < 4 || a >= 0) {
        return 99;
    }
    for (n = 0; n < 99 && d > 0; n++) {
        v += a;
        d += v;
    }
    return n;
}

/* A grab for a computer rider: one of the game's button sequences; the better ones choose longer ones */
static s32 _contest_pick(Rider *r, s32 skill) {
    s32 best = -1, i, k, tries = 1 + skill;

    for (k = 0; k < tries; k++) {
        i = _contest_rand(13);
        if (r->commands[i].count <= 0 || r->commands[i].count > 16) {
            continue;
        }
        if (best < 0 || r->commands[i].count > r->commands[best].count) {
            best = i;
        }
    }
    return best;
}

/* A spin or flip for computer rider r, chosen when it is known how long the jump is (frames until the landing):
   as a player winds one up before the take-off, here it starts a few frames after, as fast as it must be to be done
   in time. The better ones turn more, and some flip on long jumps */
static void _contest_turns(Rider *r, ContestAir *c, s32 skill, s32 left) {
    s32 board = *(s32 *)(r->skills + 4), frames = left - 2, k, most, rate, n;

    if (board <= 0) {
        board = 0x1000;
    }
    if (frames < 8 || _contest_rand(100) >= 40 + skill * 15) {
        return; /* too short, or not this time */
    }
    c->sign = _contest_rand(2) ? 1 : -1;
    c->late = _contest_rand(100) < 12 - skill * 4;
    c->last = 0;
    if (skill >= 1 && frames >= 18 && _contest_rand(100) < 15 + skill * 10) {
        most = frames / 18; /* full flips at about 230 a frame */
        if (most > 1 + skill / 2) {
            most = 1 + skill / 2;
        }
        k = 1 + _contest_rand(most);
        rate = k * 0x1000 / frames + 1; /* the flip turns n * 12 * board / 0x1000 a frame (_rider_turn) */
        n = (rate * 0x1000 + 12 * board - 1) / (12 * board);
        r->flip = c->sign * (n <= 10 ? n * 10 : n * n);
        c->turn = 2;
        c->target = k * 0x1000;
    } else {
        most = frames * 300 / 0x800; /* half turns at most 300 a frame */
        if (most > 2 + skill) {
            most = 2 + skill;
        }
        if (most < 1) {
            return;
        }
        k = 1 + _contest_rand(most);
        if (k < 2 && most >= 2) {
            k = 2;
        }
        rate = k * 0x800 / frames + 1; /* the spin turns n * board / 0x1000 * 28 a frame (_rider_turn) */
        n = ((rate + 27) / 28 * 0x1000 + board - 1) / board;
        r->spin = c->sign * (n <= 10 ? n * 10 : n * n);
        c->turn = 1;
        c->target = k * 0x800;
    }
}

/* The spin or flip goes on until the frame that would take it past the turns chosen: that frame ends it there */
static void _contest_turning(Rider *r, ContestAir *c) {
    s32 a, step;

    if (c->turn == 0 || c->late) {
        return;
    }
    a = c->turn == 1 ? r->spinAngle : r->flipAngle;
    a = a < 0 ? -a : a;
    step = a - c->last;
    c->last = a;
    if (a + step < c->target) {
        return;
    }
    if (c->turn == 1) {
        r->turn.vy = (s16)((s32)((u32)(r->turn.vy + c->sign * (c->target - a)) << 20) >> 20);
        r->spinAngle = c->sign * c->target;
        r->halfTurns = c->sign * (c->target >> 11);
        r->spin = 0;
    } else {
        r->flipAngle = c->sign * c->target;
        r->flips = c->sign * (c->target >> 12);
        r->tilt = 0;
        r->flip = 0;
    }
    c->turn = 0;
}

/* The buttons of computer rider r (slot k) in a trick contest: keys are those Computer_PressButtons chose */
static s32 _contest_keys(Rider *r, s32 k, s32 keys) {
    ContestAir *c = &g_ContestAir[k];
    s32 who = r->start->who;
    s32 skill = _contest_skill(who);
    s32 d, left, out = 0;
    RiderCommand *e;

    if (c->who != who) {
        memset(c, 0, sizeof(*c));
        c->who = who;
    }
    if (r->now.air == 0 || r->fall != 0) {
        c->air = 0;
        c->phase = 0;
        c->turn = 0;
        return keys;
    }
    d = r->now.height - r->now.pos[1]; /* up is less */
    if (d < 0) {
        d = -d;
    }
    if (!c->air) { /* he has just left the ground */
        c->air = 1;
        c->known = 0;
        c->v = c->a = 0;
        c->grabs = 0;
        c->turn = 0;
        c->phase = _contest_rand(100) < 55 + skill * 15 ? 1 : 3; /* not every jump */
        c->cmd = c->phase == 1 ? _contest_pick(r, skill) : -1;
        c->step = 0;
        c->up = 0;
        c->margin = 8 - skill + _contest_rand(3) - (_contest_rand(100) < 14 - skill * 4 ? 5 : 0); /* sometimes too late */
        if (c->cmd < 0) {
            c->phase = 3;
        }
    } else {
        if (c->known >= 3) { /* the pull down, the course's slope with it; not from the take-off's frames */
            c->a = c->known == 3 ? (d - c->d) - c->v : (c->a + (d - c->d) - c->v) / 2;
        }
        c->v = d - c->d;
    }
    c->d = d;
    c->known++;
    left = _contest_frames_left(c);
    if (c->known == 5 && left < 99) {
        _contest_turns(r, c, skill, left);
    }
    _contest_turning(r, c);
    e = c->cmd >= 0 ? &r->commands[c->cmd] : NULL;
    switch (c->phase) {
    case 1: /* its buttons one after the other, each pressed anew, at once: letting go early is safe */
        if (c->known >= 5 && left < c->margin + e->count * 2) {
            c->phase = 3; /* no time for it */
            break;
        }
        if (c->up) {
            c->up = 0;
        } else if (c->step < e->count - 1) {
            out = e->keys[c->step++];
            c->up = 1;
        } else {
            out = e->keys[c->step];
            c->phase = 2;
        }
        break;
    case 2: /* held until it is time to let go (the first frames give no good guess: the push of the take-off) */
        if (c->known < 5 || left > c->margin) {
            out = e->keys[e->count - 1];
        } else {
            c->grabs++;
            c->phase = 3;
        }
        break;
    case 3: /* another one in a long jump, for the better ones */
        if (c->grabs > 0 && c->grabs <= skill && left < 99 && left > c->margin + 30) {
            c->cmd = _contest_pick(r, skill);
            if (c->cmd >= 0) {
                c->phase = 1;
                c->step = 0;
                c->up = 0;
            }
        }
        break;
    }
    return keys | out;
}

/* Riders in the short form: points for each jumping spot of their line that they pass */
static void _contest_short_form(void) {
    static s16 last[8];
    static s32 started;
    s32 full[RIDERS], i, k, who, p, skill, n, fell;
    RiderStart *w;
    ShTrack *t;

    if (!started || g_RaceClock < 0) { /* before the start */
        for (i = 0; i < 8; i++) {
            last[i] = g_Racers[i].piece;
        }
        memset(g_ContestJumps, 0, sizeof(g_ContestJumps));
        memset(g_ContestFalls, 0, sizeof(g_ContestFalls));
        g_ContestFarthest = 0;
        g_ContestJumpCount = 0;
        started = 1;
    }
    for (k = 0; k < RIDERS; k++) {
        full[k] = g_Riders[k]->start->who;
        if (g_ContestFarthest < g_Riders[k]->now.piece) {
            g_ContestFarthest = g_Riders[k]->now.piece;
        }
    }
    for (i = 0; i < 8; i++) {
        w = &g_Racers[i];
        who = w->who;
        p = w->piece;
        if (p == last[i]) {
            continue;
        }
        last[i] = p;
        for (k = 0; k < RIDERS && full[k] != who; k++) {
        }
        if (k < RIDERS || w->time > 0 || p < 0 || p >= w->end) {
            continue;
        }
        t = &g_Track[p];
        if (p > g_ContestFarthest) { /* where no full rider has been yet: as often as jumps came before */
            n = g_ContestFarthest >= 20 ? g_ContestJumpCount * 1000 / g_ContestFarthest : 80;
            if (_contest_rand(1000) >= n) {
                continue;
            }
        } else if (t->dx[who] == 0 && t->dz[who] == 0 && (p >= CONTEST_PIECES || (!g_ContestJumps[p] && !g_KickerPieces[p]))) {
            continue; /* no jump here, nor a kicker */
        }
        skill = _contest_skill(who);
        if (_contest_rand(100) >= 55 + skill * 15) {
            continue; /* no trick here */
        }
        fell = _contest_rand(100) < 14 - skill * 4;
        n = 100 + skill * 20 + _contest_rand(60 + skill * 20); /* about what the full ones make */
        if (_contest_rand(100) < 40 + skill * 15) { /* with a spin or flip, as _contest_turns */
            if (skill >= 1 && _contest_rand(100) < 15 + skill * 10) {
                n += 200 * (1 + _contest_rand(1 + skill / 2));
            } else {
                n += 50 * (2 + _contest_rand(1 + skill));
            }
        }
        if (fell) {
            g_ContestFalls[who]++;
            n /= 3; /* about what a fall leaves (Trick_LosePoints) */
        }
        _contest_add(who, n);
    }
}

/* Each frame of the race, not paused */
static void _contest_frame(void) {
    if (CONTEST_ON && g_RaceStage < 6) {
        _contest_falls();
        _contest_short_form();
    }
}

#endif
