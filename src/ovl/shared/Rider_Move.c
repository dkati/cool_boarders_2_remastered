/* for: bp comb free hp omt sbc1 sbc2 tm vs */
/* what differs between the overlays */
#if OVL_RIDER == 0
#define CHOOSE_TRICK Trick_ReadButtons
#define PUSH Rider_PushCopy
#define JUMP Rider_JumpUp
#define STEP_1 Rider_AddGravity
#define MOVE Rider_LimitSpeed
#define STOP Rider_Push
#define COLLIDE Rider_Grind
#define EDGE Rider_TurnSpeed
#define POINTS Trick_CountPoints
#define LEAN Rider_GetSlope
#define COMBOS g_GrabPairs
#else
#define CHOOSE_TRICK Trick_ReadButtons2
#define PUSH Rider_PushCopy2
#define JUMP Rider_JumpUp2
#define STEP_1 Rider_AddGravity2
#define MOVE Rider_LimitSpeed2
#define STOP Rider_Push2
#define COLLIDE Rider_Grind2
#define EDGE Rider_TurnSpeed2
#define POINTS Trick_CountPoints2
#define LEAN Rider_GetSlope2
#define COMBOS g_GrabPairs2
#endif
#if defined(OVL_HP) || defined(OVL_OMT) || defined(OVL_SBC1)
#define KEEP_LEAN   /* the lean is used whole, and kept in the air */
#define DRAW_LEAN Rider_SetMatricesTilted
#elif OVL_RIDER == 0
#define DRAW_LEAN Rider_SetMatrices
#else
#define DRAW_LEAN Rider_SetMatrices2
#endif
#if OVL_RIDER == 0 || defined(OVL_BP) || defined(OVL_HP)
#define SAY Rider_Cry
#else
#define SAY Rider_Cry2
#endif
/* Voices: from VOICE on, 3 for a grab, 2 for a combo, then the falls. Tunes
   by kind of fall, and by points (5 from TUNE_POINTS on, then one for none). */
#if defined(OVL_COMB)
#define VOICE 0x1D
#define VOICE_SIT 0x43
#define TUNE_FALL 0x1A
#define TUNE_DIVE 0x1B
#define TUNE_HIT 0xF
#define TUNE_POINTS 6
#elif defined(OVL_FREE) || defined(OVL_BP)
#define VOICE 0x1D
#define TUNE_FALL 0x18
#define TUNE_DIVE 0x19
#define TUNE_HIT 0xE
#ifdef OVL_FREE
#define TUNE_POINTS 5
#endif
#elif defined(OVL_HP)
#define VOICE 0x31
#define VOICE_SIT -0xC
#define VOICE_HIT -0xB
#define TUNE_FALL 0x2D
#define TUNE_DIVE -1
#define TUNE_HIT -1
#elif defined(OVL_SBC2)
#define VOICE 0x27
#define TUNE_FALL 0x1F
#define TUNE_DIVE 0x20
#define TUNE_HIT 5
#elif defined(OVL_TM)
#define VOICE 0x10
#define TUNE_FALL 8
#define TUNE_DIVE 9
#define TUNE_HIT 0xA
#define TUNE_POINTS 3
#elif defined(OVL_VS)
#define VOICE 0xF
#define TUNE_FALL 0xC
#define TUNE_DIVE 0xD
#define TUNE_HIT 3
#else
#define VOICE 0x25
#define TUNE_FALL -1
#define TUNE_DIVE -1
#define TUNE_HIT -1
#endif
#define VOICE_COMBO (VOICE + 3)
#define VOICE_FALL (VOICE + 5)
#ifndef VOICE_HIT
#define VOICE_HIT (VOICE + 7)
#endif
#ifndef VOICE_SIT
#define VOICE_SIT (VOICE + 8)
#endif
extern s16 CHOOSE_TRICK();
extern void PUSH();
extern void JUMP();
extern void STEP_1();
extern void MOVE();
extern void STOP();
extern void COLLIDE();
extern s32 EDGE();
extern s32 POINTS();
extern s32 LEAN();
extern void DRAW_LEAN();
extern void SAY();
extern void Speaker_Say(); /* start a tune */
extern void Rider_WindSpins();
extern s16 Board_SetSpeeds();
extern void Figure_Play();
extern void Camera_ClearSlopes();
extern void Camera_AddPoint();
extern void SoundQueue_AddEffect();
extern int rand();
extern long SquareRoot0();
extern s16 COMBOS[];            /* pairs of tricks that go together, 0 ends */
extern s16 g_SpinVoices[];  /* 3 voices for a jump with a spin */
extern s32 g_EdgeTurnStep;    /* turning per frame held: edge, plain */
extern s32 g_TurnStep;
extern s32 g_RaceFlags;
extern s32 g_UnusedFlag2;
extern s32 g_UnusedFlag4;
#if !defined(OVL_HP) && !defined(OVL_VS)
extern void SnowSpray_Add();
#endif
#ifdef OVL_HP
extern s16 g_PipeWall;          /* which wall of the pipe */
extern u16 g_PipeJumps;
extern u8 g_JudgedJump[], g_JudgedRun[];
extern void Trick_SayName();
extern void Judges_AddJump();
extern void Sound_PlayEffect();
extern void Speech_Say();
extern long SquareRoot12();
#endif
#ifdef OVL_TM
extern s32 Park_CheckTrick();
extern void Trick_KeepLast();
extern u32 TimeLimit_Change(u32 n, s32 mode);
#endif
/* what each button does: masks set by the options */
extern u16 g_Buttons[16];
#define KEY_UP g_Buttons[0]
#define KEY_DOWN g_Buttons[1]
#define KEY_LEFT g_Buttons[2]
#define KEY_RIGHT g_Buttons[3]
#define KEY_JUMP g_Buttons[5]
#define KEY_EDGE g_Buttons[6]
#define KEY_10 g_Buttons[10]
#define KEY_TURN_R g_Buttons[11]
#define KEY_TURN_L g_Buttons[13]
#define KEY_15 g_Buttons[15]

/* parts of the rider */
#define AIR r->now.air        /* 0 = on the ground */
#define WAS_AIR r->last.air    /* the same, one frame ago */
#define YAW r->turn.vy
#define JUMPING r->jumping    /* 1 = crouching, 2 = ready, 3 and 4 = off, 5 = trick */
#define ANIM (&r->figure)
#define FRAMES_LEFT r->figure.framesLeft /* ANIM + 0x4DC, -1 = it is over */
#define POSE r->figure.pose
#define FRAME r->figure.frame
#define PLAY r->figure.play
#define LIMITS (&r->speeds)
#define FALL_KIND r->fallKind
#define FALL_LEFT r->fall
#define WOBBLE r->wobble    /* frames left before a dive, its sign the side */
#define FLIP r->flip
#define SPIN r->spin
#define FLIP_LEFT r->flipLeft
#define SPIN_LEFT r->spinLeft
#define TRACK ((u8 *)&r->jump) /* the jump being made */
#define WAITING r->inJump
#define BOARD (r->skills)
#define TRICK(slot, i) r->grabs[slot][i]
#define SECOND(slot) r->grabPart[slot]
#define LET_GO r->letGo
#define JUST r->grabNew
#define SWITCH r->switched /* 0 or 0x2A: added to the pose */
#define TILT r->tilt
#define SPEED r->speed
#define RAIL r->rail /* 3 = sliding along something, 1 and 2 = turning off it */
#define TURNING r->turning
#define WRAP(a) ((s32)((u32)(a) << 20) >> 20)
/* heard: the rider of a person, and not in a replay */
#define HEARD (w->demo == 0 && w->pad != 0)

#ifdef PORT
#define AIR_TRICKS /* Rodeo and Cork (port/new_grabs.c), everywhere */
#ifndef OVL_HP
#define SNOW_TRICKS /* the tricks on the snow; not in the half pipe, where it is all walls */
#endif
#define KEY_SNOW g_Buttons[7]
#define SNOW_OF(r) ((s8)(r)->who <= 0 ? (PortSnow *)port_snow(r, sizeof(PortSnow)) : NULL)
enum { SNOW_LEAST = 15, SNOW_MOST = 125, SNOW_TURN = 30, SNOW_BACK = 8 }; /* frames; points; the butter's turn; back to riding */
enum { AIR_WIND_1 = 15, AIR_WIND_2 = 30 }; /* frames held in the crouch for a Rodeo or Cork with one or two turns more */
extern MATRIX *MulMatrix2(MATRIX *m0, MATRIX *m1);
static s32 _rider_air_crash(Rider *r);
#define AIR_CRASH(r) _rider_air_crash(r)
#endif

#ifdef NON_MATCHING
typedef struct { s32 w[13]; } TrickWords;
/* what the parts of Rider_Move share */
typedef struct {
    s32 keys, old, hit;     /* buttons now, before, just pressed */
    s32 speed;              /* at the start of the frame */
    s32 slot;               /* which of the two tricks of a jump */
    s32 grab;               /* trick the buttons ask for */
    s32 fell;               /* a fall was already counted this frame */
    s32 turn_held, edge_held; /* frames turning, < 0 = left */
    s32 now;                /* pose shown now, without SWITCH */
    s32 low, high;          /* the same from 0x26 on: remainder and half */
    s32 pose, mode, to;     /* next pose, and how to change to it */
    s32 demo, pad, voice;
} RiderMoveWork;

/* The rider falls: kind 1 to 3 (fall), what 0 to 4 (fallKind). */
static void _rider_falls(Rider *r, s32 kind, s32 what) {
    s32 pad;

    if (FALL_LEFT == 0) {
        FALL_LEFT = kind;
        FALL_KIND = what;
        r->fallSpeed = SPEED;
        if (r->countFalls != 0 && r->camera->view != 3) {
            r->record.falls++;
        }
    }
    pad = r->sound;
    if (pad != 0) {
        SoundQueue_AddEffect(7, pad);
    }
}

/* 35 % of the speed is left, along the direction of movement */
static void _rider_slows(Rider *r, s32 way) {
    YAW = way;
    r->velocity[0] = r->velocity[0] * 0x23 / 100;
    r->velocity[1] = r->velocity[1] * 0x23 / 100;
    r->velocity[2] = r->velocity[2] * 0x23 / 100;
    SPEED = SPEED * 0x23 / 100;
}

/* How fast the rider can turn: less at speed. */
static s32 _rider_turn_limit(BoardSpeeds *lim, s32 speed) {
    s32 slow = lim->fast, fast = lim->veryFast, least = lim->turn[0];
    s32 range;

    if (speed < slow) {
        return 0x71;
    }
    if (speed >= fast) {
        return least;
    }
    range = 0x71 - least;
    if (range < 0) {
        range = 0;
    }
    return range * ((fast - speed) >> 6) / ((fast - slow) >> 6) + least;
}

/* Left and right: counts the frames held, returns the turn of this frame. */
static s32 _rider_steer(Rider *r, RiderMoveWork *w, s32 *held, s32 rate, s32 edge) {
    s32 way = r->sideHeld;
    s32 turn = 0, n, max;

    if (way >= 0 && (w->keys & KEY_RIGHT) && !(w->old & KEY_LEFT)) {
        if (*held > 0) {
            n = *held * rate;
            max = edge ? 0x71 : _rider_turn_limit(LIMITS, w->speed);
            turn = max < n ? max : n;
        }
        ++*held;
    } else if (*held > 0) {
        *held = 0;
    }
    if (way <= 0 && (w->keys & KEY_LEFT) && !(w->old & KEY_RIGHT)) {
        if (*held < 0) {
            n = *held * rate;
            max = edge ? -0x71 : -_rider_turn_limit(LIMITS, w->speed);
            turn = n < max ? max : n;
        }
        --*held;
    } else if (*held < 0) {
        *held = 0;
    }
    return turn;
}

/* One button of a spin or flip being wound up before the jump. */
static void _rider_wind(Rider *r, RiderMoveWork *w, s32 key, s32 *count, s32 step) {
    if ((w->keys & key) && (w->old & key)) {
        if (r->speeds.fast < w->speed) {
            *count += step;
        }
    } else if (*count * step > 0) {
        *count = 0;
    }
}

/* Crouch, jump and leave the ground. */
static void _rider_jump(Rider *r, RiderMoveWork *w) {
#ifdef OVL_HP
    s32 no_push = -1;
#else
    s32 no_push = -(r->zone == 0x1E);
#endif
    s32 n;

    if (!(w->keys & KEY_EDGE) && (u32)(JUMPING - 1) >= 2) {
        if (AIR == 0) {
            n = r->lean; /* leaning forward > 0, back < 0 */
            if (w->keys & KEY_UP) {
                r->lean = n >= 0 ? n + 1 : 1;
            } else if (w->keys & KEY_DOWN) {
                r->lean = n <= 0 ? n - 1 : -1;
            } else {
                r->lean = 0;
            }
        }
    } else {
        r->lean = 0;
    }
    if (JUMPING == 2 && r->crouched != 0 && !(w->keys & KEY_JUMP)) {
        JUMPING = 3;
        r->jumpMade = 0;
    }
    switch (JUMPING) {
    case 2:
        if (r->crouched == 0) {
            JUMPING = 0;
        } else {
            r->crouched++; /* the button is still held, see above */
        }
        break;
    case 3:
        if (WAS_AIR == 0) {
            if (no_push == 0 && w->speed <= 0x8FC8) {
                PUSH(r, 0);
                PUSH(r, 0);
            }
            if (r->jumpMade == 0) {
                JUMP(r, 0);
                r->jumpMade = -1;
                if (w->demo <= 0) {
                    SoundQueue_AddEffect(3, w->pad);
                }
            }
            AIR = 2;
            if (SPIN != 0 || FLIP != 0) {
                n = g_SpinVoices[rand() % 3];
                if (HEARD) {
                    SAY(n, w->voice);
                }
            }
        }
        break;
    case 4:
        if (no_push == 0 && w->speed <= 0x8FC8) {
            PUSH(r, 0);
            PUSH(r, 0);
        }
        JUMP(r, 1);
        AIR = 1;
        JUMPING = 0;
        if (w->demo <= 0) {
            SoundQueue_AddEffect(3, w->pad);
        }
        break;
    }
}

/* Turning on the snow, spinning and flipping in the air. */
static void _rider_turn(Rider *r, RiderMoveWork *w) {
    s32 turn, n, v;

    if (w->keys & KEY_EDGE) {
        if ((w->turn_held > 0 && (w->keys & KEY_RIGHT)) || (w->turn_held < 0 && (w->keys & KEY_LEFT))) {
            w->to = 6;
        }
        w->turn_held = 0;
        turn = _rider_steer(r, w, &w->edge_held, g_EdgeTurnStep, 1);
    } else {
        if ((w->edge_held > 0 && (w->keys & KEY_RIGHT)) || (w->edge_held < 0 && (w->keys & KEY_LEFT))) {
            w->to = 6;
        }
        w->edge_held = 0;
        turn = _rider_steer(r, w, &w->turn_held, g_TurnStep, 0);
    }
    if (AIR == 0) {
        n = r->leanSide;
        if (SWITCH == 0) {
            n = -n;
        }
        if ((n < 0 && turn < 0) || (n > 0 && turn > 0)) {
            if (n < 0) {
                n = -n;
            }
            if (n > 0x200) {
                n = 0x200;
            }
            turn += (turn * n) >> 9;
        }
        if (r->lean < 0) {
            turn >>= 2;
        }
    } else if (SPIN != 0) {
        n = SPIN;
        if (n >= -100 && n <= 100) {
            n /= 10;
        } else if (n >= 0) {
            n = SquareRoot0(n);
        } else {
            n = -SquareRoot0(-n);
        }
        n = n * *(s32 *)((u8 *)BOARD + 4) / 0x1000;
        turn += (TILT != 0 ? n * 3 : n * 7) * 4;
        if (SPIN > 0 && turn < 0) {
            turn = 1;
        } else if (SPIN < 0 && turn > 0) {
            turn = -1;
        }
        r->spinAngle += turn;
        r->halfTurns = (r->spinAngle + 0x200) >> 11; /* half turns */
    }
    if (RAIL == 0) {
        YAW += turn;
    }
    if (AIR != 0) {
        n = FLIP;
        if (n != 0) {
            n = n >= 0 ? SquareRoot0(n) : -SquareRoot0(-n);
            if (SWITCH != 0) {
                n = -n;
            }
            n = n * 12 * *(s32 *)((u8 *)BOARD + 4) / 0x1000;
            v = r->flipAngle;
            v = SWITCH != 0 ? v - n : v + n;
            r->flipAngle = v;
            r->flips = v >= 0 ? (v + 0x400) >> 12 : -((0x400 - v) >> 12); /* full flips */
        }
        TILT += n;
    }
    TILT = WRAP(TILT);
    if (AIR == 0 && RAIL == 0) {
        if (w->keys & KEY_EDGE) {
            EDGE(r, r->speeds.turn[2], r->speeds.turn[3]);
        } else {
            EDGE(r, r->speeds.turn[0], r->speeds.turn[1]);
        }
    }
}

/* The jump is over: points, and the tricks go to the list of the run. */
static void _rider_scores(Rider *r, RiderMoveWork *w) {
    u8 *t = TRACK, *list;
    s32 tune = -1, n;

    if (FALL_LEFT != 0) {
        r->jumpResult = -1;
#ifdef AIR_TRICKS /* a Rodeo or Cork counts too */
    } else if (*((u8 *)t + TRICK_GRABS) != 0 || *(s16 *)((u8 *)t + TRICK_SPIN) != 0 || *(s16 *)((u8 *)t + TRICK_FLIP) != 0 ||
               t[TRICK_PORT_AIR] != 0) {
#else
    } else if (*((u8 *)t + TRICK_GRABS) != 0 || *(s16 *)((u8 *)t + TRICK_SPIN) != 0 || *(s16 *)((u8 *)t + TRICK_FLIP) != 0) {
#endif
        n = *(s32 *)((u8 *)t + TRICK_TOTAL);
#ifdef OVL_HP
        tune = n < 0x1F4 ? 0x23 : n < 0x258 ? 0x24 : n < 0x2BC ? 0x25 : n < 0x320 ? 0x26
             : n < 0x384 ? 0x27 : n < 0x3E8 ? 0x28 : 0x29;
#elif defined(TUNE_POINTS)
        tune = TUNE_POINTS + (n < 0x258 ? 0 : n < 0x2BC ? 1 : n < 0x320 ? 2 : n < 0x384 ? 3 : 4);
#endif
        r->jumpResult = 1;
#ifdef SNOW_TRICKS /* the points of the tricks on the snow before it */
        if (SNOW_OF(r) != NULL) {
            *(s32 *)((u8 *)t + TRICK_TOTAL) += SNOW_OF(r)->waiting;
            SNOW_OF(r)->waiting = 0;
            SNOW_OF(r)->shown = 0;
        }
#endif
#if defined(PORT) && defined(OVL_FREE)
        if (HEARD) {
            _endless_trick(*(s32 *)((u8 *)t + TRICK_TOTAL));
        }
#endif
    } else {
#ifdef TUNE_POINTS
        tune = TUNE_POINTS + 5;
#endif
        r->jumpResult = 0;
        *(s32 *)((u8 *)t + TRICK_TOTAL) = 0;
        *(s16 *)((u8 *)t + TRICK_MADE) = 0;
    }
#ifdef OVL_HP
    if (*(s16 *)((u8 *)t + TRICK_MADE) == -1 && HEARD) {
        Trick_SayName(t);
        if (*(s32 *)((u8 *)t + TRICK_TOTAL) >= 0x384) {
            Sound_PlayEffect(0x1A, w->pad);
        }
    }
    Judges_AddJump(g_JudgedJump, g_JudgedRun);
    g_PipeJumps++;
    if (tune >= 0 && w->demo == 0) {
        Speech_Say(tune);
    }
#else
#ifdef OVL_TM
    if (Park_CheckTrick(g_DrawTable[0], t, w->pad) == -1) {
        TimeLimit_Change(0x2710, 1);
    } else if (tune >= 0) {
        tune = 8;
    }
#endif
    if (tune >= 0 && HEARD) {
        Speaker_Say(tune);
    }
#endif
    r->unused7B0 = 0x5A;
    r->unused7B4 = -0x400;
    n = r->trickCount;
    list = (u8 *)r->tricks;
    if (n < r->trickMax && list != 0) {
        if (w->demo >= 0) {
            ((TrickWords *)list)[n] = *(TrickWords *)t;
            r->bonus += *(s32 *)((u8 *)t + TRICK_TOTAL);
        }
        r->trickCount++;
        r->jumpPoints = 0;
        r->trickName = 0;
#ifdef OVL_TM
        Trick_KeepLast(r);
#endif
    }
    WAITING = 0;
}

/* The first frame on the ground. off = direction of movement against the
   board, way = direction of movement. */
static void _rider_lands(Rider *r, RiderMoveWork *w, s32 off, s32 way) {
    s32 n, i, j;

#ifdef OVL_HP
    n = YAW;
    if (g_PipeWall == 1) {
        n = -n;
    }
    if (n < 0) {
        n += 0x800;
    }
    i = r->velocity[2];
    i = i != 0 ? ratan2(r->velocity[1], -i) : 0x400;
    *(s32 *)(TRACK + TRICK_FROM_Z) = WRAP(n - i);
#endif
#ifdef PORT
    if (PLAY != 3 && ((u32)(w->now - 0x17) < 0xD || IS_PORT_GRAB(w->now) || AIR_CRASH(r))) { /* still in a trick */
#else
    if (PLAY != 3 && (u32)(w->now - 0x17) < 0xD) { /* still holding a trick */
#endif
        YAW = way;
        r->arrowLeft = 0x3C;
        if (w->fell == 0) {
            _rider_falls(r, 3, 0);
            w->fell = -1;
        }
    }
    if (r->airFrames >= 0x1F && r->speeds.fast < SPEED) {
        n = off < 0 ? -off : off;
        if (n > 0x400) {
            n = 0x800 - n;
        }
        if (n + *(s16 *)((u8 *)BOARD + 8) >= r->speeds.tiltMax) { /* too far across */
            r->arrowLeft = 0x3C;
            if (w->fell == 0) {
                _rider_falls(r, 3, 0);
                w->fell = -1;
            }
            _rider_slows(r, way);
        }
        r->softLanding = 0;
    } else {
        r->softLanding = -1;
    }
    if (WOBBLE != 0 || (u16)(TILT + 0x400) > 0x800) { /* upside down */
        r->arrowLeft = 0x3C;
        if (w->fell == 0) {
            if (WOBBLE != 0) {
                _rider_falls(r, 1, WOBBLE > 0 ? 2 : 1);
            } else {
                _rider_falls(r, 3, 0);
            }
            w->fell = -1;
        }
        _rider_slows(r, way);
    }
#ifdef OVL_HP
    *(s16 *)(TRACK + TRICK_LIP) = g_PipeWall;
#endif
    *(s32 *)(TRACK + TRICK_TOTAL) = POINTS(r, TRACK);
#if defined(PORT) && defined(OVL_SBC2) /* the trick contest (trick_contest.h): every rider's jumps with a trick */
    _contest_scored(r, TRACK, FALL_LEFT != 0);
#endif
    if (WAITING != 0) {
        _rider_scores(r, w);
    }
    r->unused7C2 = 0;
    r->crouched = 0;
    SPIN = 0;
    FLIP = 0;
    TILT = 0;
    r->spinAngle = 0;
    r->flipAngle = 0;
    JUMPING = 0;
    SPIN_LEFT = -1;
    FLIP_LEFT = -1;
    for (i = 0; i < 2; i++) {
        for (j = 0; j < 2; j++) {
            r->winds[i][j].boosted = 0;
        }
    }
    r->sliding = 0;
    if (WAS_AIR == 2) {
        r->camera->close = 0x1E;
    }
    r->snowNow = Board_SetSpeeds(LIMITS, r->snow);
    n = r->airFrames * 4 + 0x30;
    if (n > 0xFF) {
        n = 0xFF;
    }
    if (w->demo <= 0 && w->pad != 0) {
        SoundQueue_AddEffect(r->speeds.sound, n);
    }
}

/* Frames a spin or flip still goes on; it starts with 30 at least. */
static s32 _rider_start_spin(s32 *count) {
    s32 n = *count;

    if (n > 0) {
        if (n < 0x1E) {
            n = 0x1E;
        }
    } else if (n >= -0x1D) {
        n = -0x1E;
    }
    *count = n;
    if (n < 0) {
        n = -n;
    }
    return n != 0 ? n / 10 + 1 : -1;
}

/* The first frame in the air: an empty record of the jump. */
static void _rider_takes_off(Rider *r, RiderMoveWork *w) {
    u8 *t = TRACK;
    s32 spins = 0;

    r->unused7B6 = 0x3C;
    r->unused7B8 = 0x400;
    r->unused7C4 = 0;
    r->halfTurns = 0;
    r->flips = 0;
    r->trickHeld = 0;
    if (r->winds[0][0].boosted != 0 || r->winds[0][1].boosted != 0) {
        SPIN_LEFT = _rider_start_spin(&SPIN);
        spins = -1;
    }
    if (r->winds[1][0].boosted != 0 || r->winds[1][1].boosted != 0) {
        FLIP_LEFT = _rider_start_spin(&FLIP);
        spins = -1;
    }
    PLAY = 1;
    if (TURNING == 0) {
        JUMPING = 3;
        r->jumpMade = -1;
    }
    *((u8 *)t + TRICK_GRABS) = 0;
    *((u8 *)t + TRICK_GRABS + 1) = 0;
    *((u8 *)t + TRICK_HOLD) = 0;
    *((u8 *)t + TRICK_LANDING) = 0;
    *((u8 *)t + TRICK_BACKSIDE) = 0;
    *((u8 *)t + TRICK_ALLEYOOP) = 0;
    *((u8 *)t + TRICK_TO_FAKIE) = 0;
    *(s16 *)((u8 *)t + TRICK_SPIN) = 0;
    *(s16 *)((u8 *)t + TRICK_FLIP) = 0;
    *(s16 *)((u8 *)t + TRICK_BOTH) = 0;
    *(s16 *)((u8 *)t + TRICK_LENGTH) = 0;
    *(s32 *)((u8 *)t + TRICK_TOTAL) = 0;
    *(s16 *)((u8 *)t + TRICK_GRAB1) = -1;
    *(s16 *)((u8 *)t + TRICK_GRAB2) = -1;
    *(s16 *)((u8 *)t + TRICK_HALF_TURNS) = 0;
    *(s16 *)((u8 *)t + TRICK_FLIPS) = 0;
    *(s16 *)((u8 *)t + TRICK_LIP) = 0;
    *(s16 *)((u8 *)t + TRICK_WOUND_UP) = spins;
    *(s16 *)((u8 *)t + TRICK_MADE) = -1;
#ifdef OVL_HP
    *(s32 *)((u8 *)t + TRICK_TAKEOFF) = SquareRoot12((w->speed >> 6) * (w->speed >> 6)
                                + (r->velocity[1] >> 6) * (r->velocity[1] >> 6));
    *(s32 *)((u8 *)t + TRICK_FROM_X) = 0; /* height */
    *(s32 *)((u8 *)t + TRICK_FROM_Z) = 0;
#else
    *(s32 *)((u8 *)t + TRICK_TAKEOFF) = w->speed;
    *(s32 *)((u8 *)t + TRICK_FROM_X) = r->now.pos[0];
    *(s32 *)((u8 *)t + TRICK_FROM_Z) = r->now.pos[2];
#endif
    *((u8 *)t + TRICK_FAKIE) = SWITCH != r->startSwitched ? 0x28 : 0;
#ifdef AIR_TRICKS
    *((u8 *)t + TRICK_PORT_AIR) = 0;
    *(s16 *)((u8 *)t + TRICK_PORT_COUNT) = 0;
#endif
}

/* A fall: which pose, and the wound up spins are lost. */
static void _rider_fall_pose(Rider *r, RiderMoveWork *w) {
    switch (FALL_KIND) {
    case 1:
        w->pose = 0xA;
        if (HEARD && w->now == 0xA && FRAME == 0x14) {
            SAY(VOICE_FALL, w->voice);
        }
        break;
    case 2:
        w->pose = 0xB;
        if (HEARD && w->now == 0xB && FRAME == 0x14) {
            SAY(VOICE_FALL, w->voice);
        }
        break;
    case 3:
    case 4:
        if (AIR == 0 && FALL_LEFT == 1) {
            w->pose = 0xF;
            if (HEARD && FRAME == 1) {
                SAY(VOICE_SIT, w->voice);
            }
        } else {
            w->pose = FALL_KIND == 3 ? 9 : 0xE;
        }
        break;
    default:
        if (AIR == 0 && FALL_LEFT == 1) {
            w->pose = 8;
        } else {
            w->pose = 7;
            w->mode = 2;
        }
        break;
    }
    r->crouched = 0;
    SPIN = 0;
    FLIP = 0;
    WOBBLE = 0;
    r->wobbleFrom = 0;
}

/* Losing balance: the other direction saves the rider, else it is a dive. */
static void _rider_wobble(Rider *r, RiderMoveWork *w) {
    s32 n = WOBBLE;
    s32 right = n > 0;

    if (w->hit & (right ? KEY_LEFT : KEY_RIGHT)) {
        WOBBLE = 0;
        r->wobbleFrom = 0;
        if (AIR != 0 && TRICK(w->slot, 0) != 0) {
            w->pose = 6;
            JUST = 0;
            LET_GO = 1;
        }
        return;
    }
    WOBBLE = right ? n - 1 : n + 1;
    if (WOBBLE != 0) {
        w->pose = right ? 0xD : 0xC;
        return;
    }
    r->arrowLeft = 0x3C;
    w->pose = right ? 0xB : 0xA;
    if (w->fell == 0) {
        _rider_falls(r, 1, right ? 2 : 1);
    }
}

/* Is the trick `next` a combo with `first`? */
static s32 _rider_combo(s32 first, s32 next) {
    s16 *p;

    for (p = COMBOS; p[0] != 0; p += 2) {
        if (p[1] == next) {
            return p[0] == first;
        }
    }
    return 0;
}

/* The pose of a spin or flip; returns 1 if there is one. */
static s32 _rider_spin_pose(Rider *r, RiderMoveWork *w) {
    s32 any = 0;

    if (SPIN != 0 && SPIN_LEFT >= 0) {
        w->pose = SPIN > 0 ? 0x11 : 0x10;
        any = 1;
    }
    if (FLIP != 0 && FLIP_LEFT >= 0) {
        w->pose = FLIP > 0 ? 0x12 : 0x13;
        any = 1;
    }
    return any;
}

/* The pose in the air: spins, or up to two tricks of two parts each. */
static void _rider_air_pose(Rider *r, RiderMoveWork *w) {
    s32 slot = w->slot, part, combo = 0;

    if (TRICK(slot, 0) == 0) {
        if (w->grab != 0) { /* the first trick of this jump */
            w->pose = w->grab;
            TRICK(slot, 0) = w->grab;
            JUST = -1;
            if (HEARD) {
                SAY(rand() % 3 + VOICE, w->voice);
            }
        } else {
            w->pose = 6;
            if (_rider_spin_pose(r, w)) {
                w->mode = PLAY;
                if (w->mode == 0 || w->mode == 2) {
                    w->mode = 1;
                }
            }
        }
        return;
    }
    if (JUST != 0) {
        if (w->grab != TRICK(slot, 0)) {
            JUST = 0;
        }
        w->pose = FRAMES_LEFT;
        if (w->pose < 0) {
            r->trickHeld++;
        }
        return;
    }
    if (w->grab != 0 && LET_GO == 0) {
        if (TRICK(slot, 1) == 0 && _rider_combo(TRICK(slot, 0), w->grab)) {
            combo = -1;
            TRICK(slot, 1) = w->grab;
            if (HEARD) {
                SAY(rand() % 2 + VOICE_COMBO, w->voice);
            }
        }
        if (!combo && slot == 0 && w->grab != TRICK(0, 0) && w->grab != TRICK(0, 1)) {
            if (TRICK(1, 0) == 0) {
                TRICK(1, 0) = w->grab;
                if (HEARD) {
                    SAY(rand() % 3 + VOICE, w->voice);
                }
            } else if (TRICK(1, 1) == 0 && _rider_combo(TRICK(1, 0), w->grab)) {
                TRICK(1, 1) = w->grab;
                if (HEARD) {
                    SAY(rand() % 2 + VOICE_COMBO, w->voice);
                }
            }
        }
    }
    part = SECOND(slot);
    if (w->now == TRICK(slot, part) && FRAMES_LEFT == -1) { /* it is done: the next? */
        if (LET_GO != 0) {
            if (part != 0) {
                SECOND(slot) = 0;
            } else {
                LET_GO++;
            }
        } else if (part == 0 && TRICK(slot, 1) != 0) {
            SECOND(slot) = 1;
            r->trickHeld = 0;
        } else if (slot == 0 && TRICK(1, 0) != 0) {
            w->slot = slot = 1;
            SECOND(0) = 0;
            r->trickHeld = 0;
        } else if (w->grab != TRICK(slot, part)) {
            LET_GO = 1;
        }
    }
    if (LET_GO == 0 && FRAMES_LEFT < 0) {
        r->trickHeld++; /* frames it is held */
    }
    if (PLAY == 3 && w->now == 0x18 && FRAME == 4) {
        LET_GO = 2;
    }
    if (LET_GO == 0 || LET_GO == 1) {
        if (LET_GO == 1) {
            w->mode = 3;
        }
        w->pose = TRICK(slot, SECOND(slot));
    } else {
        w->pose = 6;
        r->unused7C2 = 0;
    }
}

#ifdef SNOW_TRICKS

/* The trick is over: its points go to the last jump, or wait for the first. The screen shows them at once */
static void _rider_snow_scores(Rider *r, RiderMoveWork *w, PortSnow *p) {
    s32 points = port_grab_points(p->trick);
    u8 *t;

    if (p->trick != PORT_SNOW + 2) {
        points = p->frames * points / 30;
    }
    if (points > SNOW_MOST) {
        points = SNOW_MOST;
    }
#ifdef OVL_SBC2 /* a trick contest (trick_contest.h): they count at once */
    if (CONTEST_ON && g_RaceStage < 6 && r->start != NULL) {
        _contest_add(r->start->who, points);
        if (r == g_Riders[0]) {
            g_ContestShown = points;
        }
    }
#endif
    if (r->trickCount > 0 && r->tricks != 0) {
        t = (u8 *)r->tricks + (r->trickCount - 1) * TRICK_SIZE;
        *(s32 *)(t + TRICK_TOTAL) += points;
        r->bonus += points;
#if defined(PORT) && defined(OVL_FREE)
        port_endless_snow(points);
#endif
    } else {
        p->waiting += points;
    }
    *(s32 *)(p->sign + TRICK_TOTAL) = points;
    p->shown = 1;
    r->jumpPoints = 0;
    r->jumpResult = 1;
#ifdef TUNE_POINTS /* the announcer, as for a jump with as many points: "Good" */
    if (HEARD) {
        Speaker_Say(TUNE_POINTS + (points < 0x258 ? 0 : 1));
    }
#endif
}

/* Each frame: a trick on the snow starts, goes on, or is over. Only the riders of people do them */
static void _rider_snow_trick(Rider *r, RiderMoveWork *w) {
    PortSnow *p = SNOW_OF(r);
    s32 free = AIR == 0 && RAIL == 0 && TURNING == 0 && JUMPING == 0 && FALL_LEFT == 0 && WOBBLE == 0 &&
               WAITING == 0 && !(w->keys & g_Buttons[4]); /* Triangle with Circle changes the view */
    s32 held = w->keys & KEY_SNOW;
    s32 was;

    if (p == NULL) {
        return;
    }
    if (!free) {
        p->back = 0;
    }
    if (p->trick == 0) {
        if (free && held) {
            p->back = 0;
            p->frames = 0;
            p->turn = 0;
            if (w->keys & KEY_UP) {
                p->trick = PORT_SNOW;
            } else if (w->keys & KEY_DOWN) {
                p->trick = PORT_SNOW + 1;
            } else if (w->hit & (KEY_LEFT | KEY_RIGHT)) {
                p->trick = PORT_SNOW + 2;
                p->turn = w->hit & KEY_LEFT ? -1 : 1;
            }
        }
        return;
    }
    p->frames++;
    was = p->trick;
    if (p->trick == PORT_SNOW + 2) { /* once round, then it is done */
        p->turn = p->turn < 0 ? -p->frames : p->frames;
        if (!free) {
            p->trick = 0; /* not made */
        } else if (p->frames >= SNOW_TURN) {
            _rider_snow_scores(r, w, p);
            p->trick = 0;
        }
    } else if (!free || !held || !(w->keys & (p->trick == PORT_SNOW ? KEY_UP : KEY_DOWN))) {
        if (FALL_LEFT == 0 && p->frames >= SNOW_LEAST) {
            _rider_snow_scores(r, w, p);
        }
        p->trick = 0;
    }
    if (p->trick == 0) {
        p->turn = 0;
        if (free) { /* the movement backwards, to riding again */
            p->back = SNOW_BACK;
            p->move = PORT_GRAB_MOVE + was;
        }
    }
}

/* The pose of the trick on the snow; 0 = none */
static s32 _rider_snow_pose(Rider *r, RiderMoveWork *w) {
    PortSnow *p = SNOW_OF(r);

    if (p == NULL) {
        return 0;
    }
    if (p->trick == 0) {
        if (p->back > 0 && p->back < SNOW_BACK && FRAMES_LEFT == -1) {
            p->back = 0; /* back at the start */
        }
        if (p->back <= 0) {
            return 0;
        }
        p->back--;
        w->pose = p->move;
        w->mode = 3;
        w->to = 0;
        return 1;
    }
    w->pose = PORT_GRAB_MOVE + p->trick;
    w->mode = 1;
    w->to = 0;
    return 1;
}

#endif

#ifdef AIR_TRICKS
/* 0 at a, 0x1000 at b, smooth in between: a < b, all from 0 to 0x1000 */
static s32 _rider_ease(s32 a, s32 b, s32 x) {
    if (x <= a) {
        return 0;
    }
    if (x >= b) {
        return 0x1000;
    }
    x = (x - a) * 0x1000 / (b - a);
    return (x * x / 0x1000) * (0x3000 - 2 * x) / 0x1000;
}

/* The lean of a Cork at the turn s: over to 135 degrees and back up in every 720 */
static s32 _rider_cork_lean(s32 s) {
    s32 x = (s & 0x1FFF) / 2; /* 0 to 0x1000 in each 720 */

    return (_rider_ease(0, 0x800, x) - _rider_ease(0x800, 0x1000, x)) * 0x600 / 0x1000;
}

/* Each frame in the air: a Rodeo or Cork prepared in the crouch (_rider_air_wind) starts as he takes off and goes on
 * until he lands, as fast as the game's flips and spins after a crouch as long: the Rodeo turns over as a flip does,
 * one and a half times round for each flip; the Cork turns as a spin does. Grabs while it turns multiply its points */
static void _rider_air_trick(Rider *r, RiderMoveWork *w) {
    PortSnow *p = SNOW_OF(r);
    s32 n;

    if (p == NULL) {
        return;
    }
    if (AIR == 0 || FALL_LEFT != 0) {
        p->air = 0;
        if (JUMPING == 0 || FALL_LEFT != 0) {
            p->windKind = 0; /* not crouching: nothing prepared */
        }
        return;
    }
    if (p->air != 0) {
        if ((u32)(w->now - 0x17) < 0xD || IS_PORT_GRAB(w->now)) { /* a grab: two different ones count */
            if (p->airGrabs == 0) {
                p->airGrabs = 1;
                p->airGrab = w->now;
            } else if (p->airGrab != w->now) {
                p->airGrabs = 2;
            }
        }
        n = SquareRoot0(p->wind) * *(s32 *)((u8 *)BOARD + 4) / 0x1000;
        p->airSpin += p->air == PORT_RODEO ? n * 12 : n * 7 * 4; /* as _rider_turn does for flips and spins */
        return;
    }
    if (p->windKind == 0 || p->wind <= 0 || WOBBLE != 0 || RAIL != 0) {
        p->windKind = 0;
        return;
    }
    p->air = p->windKind;
    p->windKind = 0;
    p->airGrabs = 0;
    p->airSpin = 0;
    p->airSide = p->windSide;
    p->airBack = SWITCH != 0 ? 1 : -1;
    p->crash = 0;
    if (HEARD) {
        SAY(g_SpinVoices[rand() % 3], w->voice);
    }
}

/* He has just landed: upright, within 90 degrees as after the game's flips, the Rodeo or Cork counts for the flips or
 * half turns made, and he faces the way they leave him. Else he falls (_rider_lands) */
static void _rider_air_land(Rider *r) {
    PortSnow *p = SNOW_OF(r);
    u8 *t = TRACK;
    s32 n, s;

    if (p == NULL || p->air == 0) {
        return;
    }
    s = p->airSpin;
    if (p->air == PORT_RODEO) {
        n = (s + 0x800) >> 12;                            /* flips */
        if (s - n * 0x1000 > 0x400 || n * 0x1000 - s > 0x400) {
            p->crash = 1;                                 /* upside down */
        } else if (n > 0) {
            YAW = WRAP(YAW + (n & 1) * 0x800);            /* one and a half turns a flip */
        }
    } else {
        n = (s + 0x400) >> 11;                            /* half turns */
        if (_rider_cork_lean(s) >= 0x400) {
            p->crash = 1;                                 /* on his side or upside down */
        } else {
            YAW = WRAP(YAW + p->airSide * n * 0x800);
            if (n < 2) {
                n = 0;                                    /* less than a 360: no Cork */
            }
        }
    }
    if (p->crash == 0 && n > 0) {
        t[TRICK_PORT_AIR] = (u8)(p->air | p->airGrabs << 4);
        *(s16 *)(t + TRICK_PORT_COUNT) = (s16)n;
    }
    p->air = 0;
}

/* He lands with a Rodeo or Cork not upright: he falls. Once */
static s32 _rider_air_crash(Rider *r) {
    PortSnow *p = SNOW_OF(r);

    if (p == NULL || p->crash == 0) {
        return 0;
    }
    p->crash = 0;
    return 1;
}

/* In the crouch, with X held: Circle too prepares a Rodeo (Down, with Left or Right for the side) or a Cork (Left or
 * Right) instead of the game's spin or flip. As with those, it winds only while he rides fast enough, and the longer it
 * is held the faster he turns. Returns 0 without Circle: the game's spins and flips */
static s32 _rider_air_wind(Rider *r, RiderMoveWork *w) {
    PortSnow *p = SNOW_OF(r);
    s32 kind;

    if (p == NULL || !(w->keys & KEY_SNOW)) {
        if (p != NULL) {
            p->windKind = 0;
        }
        return 0;
    }
    SPIN = 0;
    FLIP = 0;
    kind = w->keys & KEY_DOWN ? PORT_RODEO : w->keys & (KEY_LEFT | KEY_RIGHT) ? PORT_CORK : 0;
    if (kind != p->windKind) {
        p->wind = 0;
        p->windSide = 1;
    }
    p->windKind = kind;
    if (kind != 0) {
        if (w->keys & (KEY_LEFT | KEY_RIGHT)) {
            p->windSide = w->keys & KEY_LEFT ? -1 : 1;
        }
        if (r->speeds.fast < w->speed && p->wind < 0x7FFF) {
            p->wind++;
        }
    }
    return -1;
}

/* The board's frame turned by the Rodeo or Cork, round the same place as the game's flips. Rodeo: a flip backwards,
 * upside down halfway with the board over his head, while he turns one and a half times. Cork: he turns on his own
 * upright while it leans over to one side, his head 45 degrees below his hips at 360, and back up by 720 */
static void _rider_air_draw(Rider *r) {
    PortSnow *p = SNOW_OF(r);
    MATRIX q = g_IdentityMatrix;

    if (p == NULL || p->air == 0) {
        return;
    }
    if (p->air == PORT_RODEO) {
        RotMatrixX(p->airBack * p->airSpin, &q);
        RotMatrixY(p->airSide * p->airSpin * 3 / 2, &q);
    } else {
        RotMatrixY(p->airSide * p->airSpin, &q);
        RotMatrixZ(p->airSide * _rider_cork_lean(p->airSpin), &q);
    }
    MulMatrix2(&q, &r->boardCoord.coord); /* the board's frame turned by q; its place stays */
    r->boardCoord.flag = 0;
}

#endif

#ifdef SNOW_TRICKS
/* How far the Butter 360 has turned him */
static s32 _rider_snow_turn(Rider *r) {
    PortSnow *p = SNOW_OF(r);

    return p == NULL ? 0 : p->turn * 0x1000 / SNOW_TURN;
}
#endif

/* The pose on the ground. */
static void _rider_ground_pose(Rider *r, RiderMoveWork *w) {
    s32 lean;

    if (WAS_AIR != 0) {
        w->pose = 2;
        return;
    }
    if (w->now != 2 || r->softLanding != 0) {
        if (w->turn_held != 0) {
            w->pose = w->turn_held > 0 ? 0x29 : 0x28;
            return;
        }
        if (w->edge_held != 0) {
            w->pose = w->edge_held > 0 ? 0x27 : 0x26;
            return;
        }
    }
    if (w->now == 2) {
        w->pose = FRAMES_LEFT == -1 ? 3 : 2;
        return;
    }
    if (w->now == 3 && FRAMES_LEFT != -1) {
        w->pose = 3;
        return;
    }
#ifdef SNOW_TRICKS
    if (_rider_snow_pose(r, w)) {
        return;
    }
#endif
    lean = r->lean;
    if (lean != 0) {
        w->pose = lean > 0 ? 0x2A : 0x2B;
        w->mode = 1;
    } else if (w->low >= 0 && w->high >= 0) {
        if (FRAMES_LEFT != -1 || (PLAY != 3 && w->now != 3)) {
            w->pose = w->now;
            w->mode = 3;
        }
    } else if ((u32)(RAIL - 1) >= 2) {
        switch (TURNING) { /* turning the board round */
        case 0:
        case 3:
        case 4:
            if ((w->hit & KEY_TURN_L) && TURNING != 4) {
                TURNING = 1;
            }
            if ((w->hit & KEY_TURN_R) && TURNING != 3) {
                TURNING = 2;
            }
            break;
        case 1:
            if (w->hit & KEY_TURN_R) {
                TURNING = 3;
            }
            break;
        default:
            if (w->hit & KEY_TURN_L) {
                TURNING = 4;
            }
            break;
        }
    }
}

/* Turning off the rail one is sliding along, to the left or the right. */
static void _rider_off_rail(Rider *r, RiderMoveWork *w) {
    s32 side = r->railSide, off = 0, yaw;

    if (w->hit & KEY_TURN_L) {
        POSE = 1;
        off = 1;
        if (side == 0) {
            w->pose = 0x14;
            w->to = 8;
            w->mode = 1;
            SWITCH = 0;
            TURNING = 1;
        } else {
            w->pose = 0x16;
            w->to = 0;
            w->mode = 3;
            SWITCH = 0x2A;
            Figure_Play(ANIM, 0x16, 1, r->figure.count[0x16]);
            POSE = 0x16;
            TURNING = 4;
        }
        RAIL = 1;
    }
    if (w->hit & KEY_TURN_R) {
        POSE = 1;
        off = 1;
        if (side == 0) {
            w->pose = 0x3F;
            w->to = 8;
            w->mode = 1;
            SWITCH = 0x2A;
            TURNING = 2;
        } else {
            w->pose = 0x40;
            w->to = 0;
            w->mode = 3;
            SWITCH = 0;
            Figure_Play(ANIM, 0x40, 1, r->figure.count[0x40]);
            POSE = 0x40;
            TURNING = 3;
        }
        RAIL = 2;
    }
    if (off) {
        yaw = r->railYaw;
        if ((side == 0) == (SWITCH == 0)) {
            yaw += 0x800;
        }
        YAW = WRAP(yaw);
    }
}

/* The pose while sliding along a rail. */
static void _rider_rail_pose(Rider *r, RiderMoveWork *w) {
    s32 side = r->railSide, tilt = r->railTilt;

    if (side == 0) {
        SWITCH = tilt >= 0 ? 0x2A : 0;
        w->pose = tilt >= 0 ? 0x56 : 0x57;
    } else {
        SWITCH = tilt >= 0 ? 0 : 0x2A;
        w->pose = tilt >= 0 ? 0x58 : 0x59;
    }
    if ((w->keys & (tilt >= 0 ? KEY_LEFT : KEY_RIGHT)) || r->railPose == 0) {
        if ((PLAY == 3 && FRAMES_LEFT > 0) || (PLAY == 1 && FRAMES_LEFT < 0)) {
            w->mode = 3;
        } else {
            w->mode = 1;
            r->railPose = -1;
        }
        if (w->pose != POSE) {
            FRAMES_LEFT = -1;
            w->mode = 1;
        }
    } else {
        w->mode = 0;
    }
    w->to = 0;
}

/* Is the pose one of turning the board round? */
static s32 _rider_turn_pose(s32 pose) {
    return (u32)(pose - 0x14) < 2 || (u32)(pose - 0x3E) < 2 || pose == 0x16 || pose == 0x40;
}

/* One frame of a rider: jump, move, turn, land or take off, then choose the
   pose and play it. pad and scale go to the function that moves the rider. */
s32 Rider_Move(Rider *r, s32 pad, s32 scale) {
    RiderMoveWork state;
    RiderMoveWork *w = &state;
    s32 half, off, way, n, i, x, z;
    s32 roll, pitch;            /* how the rider leans */
    s32 show_roll, show_pitch;
    s32 was_roll = r->turn.vx;
#ifdef KEEP_LEAN
    s32 was_pitch = r->turn.vz;
#endif

    w->fell = 0;
    w->mode = 1;
    w->to = 0;
    w->pose = 0x24;
    w->slot = r->grabNow;
    w->turn_held = r->speeds.turnHeld;
    w->edge_held = r->speeds.edgeHeld;
    w->demo = (s8)r->who;
    w->pad = r->sound;
    w->voice = *(&r->start->who);
    w->speed = SPEED;
    w->keys = r->now.keys;
    w->old = r->last.keys;
    w->hit = (w->keys ^ w->old) & w->keys;
#ifdef KEEP_LEAN
    if (AIR == 0 && r->slideWait != 0 && --r->slideWait == 0) {
        WAITING = 0;
        r->sliding = 0;
    }
#endif
    r->now.slope = 0;
    r->gone = 0;
    r->lastCheckpoint = r->checkpoint;
    r->lastRail = RAIL;
    r->lastFall = FALL_LEFT;
    r->turn.vx = 0;
    r->turn.vz = 0;
    World_SetTurn(&r->turn);
    w->now = POSE;
#ifdef PORT /* the new grabs: 101 on, and 42 further on when fakie (port/new_grabs.c) */
    if (w->now >= 0x2C && !IS_PORT_MOVE(w->now)) {
#else
    if (w->now >= 0x2C) {
#endif
        w->now -= 0x2A;
    }
    w->high = (w->now - 0x26) / 2;
    w->low = w->now - 0x26 - w->high * 2;
#ifdef PORT
    if (IS_PORT_MOVE(w->now)) {
        w->high = w->low = -1;
    }
#endif
    w->grab = CHOOSE_TRICK(r);
#ifdef SNOW_TRICKS
    _rider_snow_trick(r, w);
#endif
#ifdef AIR_TRICKS
    _rider_air_trick(r, w);
#endif
    r->fakie = -(SWITCH != r->startSwitched);

    _rider_jump(r, w);
#if defined(PORT) && defined(OVL_FREE)
    _endless_launch(r); /* endless_race.h: off the big kicker of ENDLESS */
#endif
    STEP_1(r);
    half = r->speeds.bothWays != 0 ? -(r->fakie != 0) : 0;
    MOVE(r, AIR, half, (w->keys ^ w->old) & KEY_JUMP, pad, scale);
    if (AIR == 0 && RAIL == 3) {
        n = r->railTilt * 0x1000 / 360;
        if ((n < 0 ? -n : n) >= 0x356) { /* too steep to slide along */
            STOP(r, 0);
            RAIL = 0;
            _rider_falls(r, 3, 0);
        }
    }
    COLLIDE(r);
#ifdef AIR_TRICKS
    if (AIR == 0 && WAS_AIR != 0) {
        _rider_air_land(r); /* before the landing below looks at the way he faces */
    }
#endif
    Rider_WindSpins(r, 0);
    if (JUMPING == 2 && (w->keys & KEY_JUMP)
#ifdef AIR_TRICKS
        && !_rider_air_wind(r, w) /* with Circle: a Rodeo or Cork */
#endif
    ) {
        _rider_wind(r, w, KEY_RIGHT, &SPIN, 1);
        _rider_wind(r, w, KEY_LEFT, &SPIN, -1);
        _rider_wind(r, w, KEY_UP, &FLIP, 1);
        _rider_wind(r, w, KEY_DOWN, &FLIP, -1);
    }
    if (FALL_LEFT != 0 || (r->softLanding == 0 && w->now == 2) || JUMPING == 2 || TURNING != 0) {
        w->turn_held = 0;
        w->edge_held = 0;
        if (AIR == 0) {
            if (w->keys & KEY_EDGE) {
                n = EDGE(r, r->speeds.turn[2], r->speeds.turn[3]);
            } else {
                n = EDGE(r, r->speeds.turn[0], r->speeds.turn[1]);
            }
            if ((SWITCH != 0) == (n != 0)) {
                r->backwards--;
            } else {
                r->backwards = 0xF;
            }
        }
    } else {
        _rider_turn(r, w);
    }

    /* frames left or right is held */
    n = r->sideHeld;
    if ((w->keys & KEY_LEFT) && n <= 0) {
        n--;
    } else if (w->keys & KEY_RIGHT) {
        n++;
    } else if (n != 0) {
        n += n > 0 ? -1 : 1;
    }
    i = *(s16 *)((u8 *)BOARD + 0xC);
    if (i < n) {
        n = i;
    } else if (n < -i) {
        n = -i;
    }
    r->sideHeld = n;

    x = r->velocity[0];
    z = r->velocity[2];
    if (SWITCH == 0) {
        x = -x;
        z = -z;
    }
    way = ratan2(x, z);
    off = WRAP(way - YAW);
    if (AIR == 0) {
        if (TURNING == 0 && (w->hit & KEY_JUMP)) {
            JUMPING = 1;
        }
        if ((u32)(off + 0x400) > 0x800) { /* riding backwards */
            if (WAS_AIR == 0) {
                r->backwards--;
            } else if (FALL_KIND != 4) {
                SWITCH = SWITCH == 0 ? 0x2A : 0;
                way -= 0x800;
                r->fakie = ~r->fakie;
            }
        } else {
            r->backwards = 0xF;
        }
        if (r->backwards <= 0 && r->speeds.fast / 2 < w->speed && PLAY != 3) {
            SWITCH = SWITCH == 0 ? 0x2A : 0;
            PLAY = 1;
        }
        if (WAS_AIR != 0) {
            _rider_lands(r, w, off, way);
        }
        if (r->outside != 0 && r->slide.slope == 0) {
            r->gone = -1;
        }
        w->slot = 0;
        r->turnsLeave = 0;
        r->airFrames = 0;
        LET_GO = 0;
        for (i = 0; i < 2; i++) {
            TRICK(i, 0) = 0;
            TRICK(i, 1) = 0;
            SECOND(i) = 0;
        }
        r->tiltYaw = YAW;
    } else {
        if (WAS_AIR == 0) {
            _rider_takes_off(r, w);
        }
#ifdef OVL_HP
        else {
            n = r->now.height - r->now.pos[1];
            if (*(s32 *)(TRACK + TRICK_FROM_X) < n) {
                *(s32 *)(TRACK + TRICK_FROM_X) = n;
            }
        }
#endif
        if (w->demo < 0 && WAITING != 0) {
            if (r->trickCount < r->trickMax && *(s32 *)&r->tricks != 0) {
                r->trickCount++;
                r->jumpPoints = 0;
                r->trickName = 0;
            }
            WAITING = 0;
        }
        if (JUMPING != 3) {
            JUMPING = 0;
        }
        if (w->now == 6) {
            SPIN_LEFT = -1;
            FLIP_LEFT = -1;
        }
        r->turnsLeave = -1;
        if (RAIL == 0) {
            r->airFrames++; /* frames in the air */
        }
    }
    if (FALL_LEFT != 0 || WOBBLE != 0) {
        JUMPING = 0;
        r->crouched = 0;
        r->spinAngle = 0;
        r->flipAngle = 0;
    }

    /* the next pose */
    if (JUMPING == 3 && AIR != 0 && w->grab != 0 && FALL_LEFT == 0 && WOBBLE == 0) {
        JUMPING = AIR == 1 ? 4 : 5;
    }
    switch (JUMPING) {
    case 1:
        w->pose = 4;
        break;
    case 2:
        w->pose = -1;
        break;
    case 3:
        w->pose = 5;
        _rider_spin_pose(r, w);
        w->mode = PLAY;
        break;
    case 0:
    case 4:
    case 5:
        if (FALL_LEFT != 0) {
            _rider_fall_pose(r, w);
        } else if (WOBBLE != 0) {
            _rider_wobble(r, w);
        } else if (AIR != 0) {
            _rider_air_pose(r, w);
        } else {
            _rider_ground_pose(r, w);
        }
        break;
    }
    if (r->lastFall == 0 && FALL_LEFT != 0 && HEARD) { /* the fall starts now */
        switch (FALL_KIND) {
        case 0:
            SAY(VOICE_FALL, w->voice);
            Speaker_Say(TUNE_FALL);
            break;
        case 1:
        case 2:
            Speaker_Say(TUNE_DIVE);
            break;
        case 3:
        case 4:
            SAY(VOICE_HIT, w->voice);
            Speaker_Say(TUNE_HIT);
            break;
        }
    }
    if ((u32)w->pose < 2) {
        w->pose = 2;
    }
    n = LEAN(r);
    roll = n >> 16;
    pitch = (s16)n;
    if (AIR == 0 && RAIL == 3) {
        _rider_off_rail(r, w);
    }
    if (TURNING != 0) {
        if (TURNING == 1) {
            w->pose = RAIL != 0 && SWITCH != 0 ? 0x40 : 0x14;
            w->mode = 1;
        } else if (TURNING == 2) {
            w->pose = RAIL != 0 && SWITCH == 0 ? 0x16 : 0x15;
            w->mode = 1;
        } else {
            w->pose = POSE;
            w->mode = 3;
        }
        roll = 0;
        Camera_ClearSlopes(r);
    }
    if (w->pose == 6) {
        w->mode = 2;
    } else if (w->pose == 0x24) {
        w->pose = 0x24 + (r->speeds.veryFast < w->speed);
        w->mode = 2;
    }
    if ((u32)(w->pose - 0x26) >= 4 && (u32)(RAIL - 1) >= 2) {
        w->to = 0;
    }
#ifdef PORT
    if (((u32)(w->pose - 2) < 0x2A || IS_PORT_MOVE(w->pose)) && !(w->mode == 3 && w->pose == 0x16)) {
#else
    if ((u32)(w->pose - 2) < 0x2A && !(w->mode == 3 && w->pose == 0x16)) {
#endif
        w->pose += SWITCH;
    }
    if (JUMPING == 0 && AIR == 0 && RAIL == 3 && FALL_LEFT == 0 && WOBBLE == 0) {
        _rider_rail_pose(r, w);
    }
    Figure_Play(ANIM, w->pose, w->mode, w->to);
    if (w->pose != -1 && w->mode != 0) {
        POSE = w->pose;
    }

#ifdef KEEP_LEAN
    if (AIR != 0) {
        roll = was_roll;
        pitch = was_pitch;
    }
    show_roll = roll;
    show_pitch = pitch;
    r->turn.vx = roll;
    r->turn.vz = pitch;
#else
    show_roll = was_roll;
    show_pitch = 0;
    if (AIR == 0) {
        show_roll = roll;
        show_pitch = pitch;
        if (RAIL == 3) {
            show_roll = r->railTilt * 0x1000 / 360;
            if (r->railSide == 0) {
                show_roll = -show_roll;
            }
        }
    }
    r->turn.vx = (s16)show_roll / 2;
    r->turn.vz = (s16)show_pitch / 2;
#endif
#ifdef SNOW_TRICKS /* Butter 360: only the body is turned round, not the way he rides */
    {
        s32 keep = YAW;
        YAW = WRAP(YAW + _rider_snow_turn(r));
        DRAW_LEAN(r);
        YAW = keep;
    }
#else
    DRAW_LEAN(r);
#endif
#ifdef AIR_TRICKS
    _rider_air_draw(r);
#endif
    r->turn.vx = show_roll;
    r->turn.vz = show_pitch;

    /* the board is being turned round: is it done? */
    if (TURNING != 0 && _rider_turn_pose(w->pose)) {
        if (FRAMES_LEFT == -1) {
            half = (u32)(TURNING - 1) < 2;
            if (half || w->pose == 0x16 || w->pose == 0x40) {
                SWITCH = SWITCH == 0 ? 0x2A : 0;
                if (half) {
                    YAW = WRAP(YAW + 0x800);
                }
                if (AIR != 0) {
                    r->tiltYaw = YAW;
                }
            }
            TURNING = 0;
            RAIL = 0;
        } else if ((u32)(RAIL - 1) < 2 && PLAY == 1 && FRAME == 7) {
            n = TURNING;
            if (w->pose == 0x14 || w->pose == 0x3F) {
                n = 0x400;
            } else if (w->pose == 0x16 || w->pose == 0x40) {
                n = -0x400;
            }
            RAIL = 3;
            TURNING = 0;
            r->railPose = 0;
            YAW = WRAP(r->railYaw + n);
        }
    } else {
        TURNING = 0;
    }

    if (AIR == 0 && FRAMES_LEFT == -1 && FALL_LEFT != 0) {
        if (FALL_KIND != 3 || FALL_LEFT < 2 || SPEED < 0x3983) {
            FALL_LEFT--;
        }
    }
    switch (JUMPING) {
    case 1:
        if (FRAMES_LEFT == -1) {
            JUMPING = 2;
            r->crouched = 1;
        } else if ((w->old ^ w->keys) & w->old & KEY_JUMP) {
            JUMPING = 4;
        }
        break;
    case 3:
        if (FRAMES_LEFT == -1 && TURNING == 0) {
            if (PLAY != 1 || w->now == 5) {
                JUMPING = 5;
            } else {
                if (SPIN_LEFT > 0) {
                    SPIN_LEFT--;
                }
                if (FLIP_LEFT > 0) {
                    FLIP_LEFT--;
                }
                if (SPIN_LEFT <= 0 && FLIP_LEFT <= 0) {
                    PLAY = 3;
                }
            }
        }
        break;
    }
    if ((w->keys & KEY_10) && (w->keys & KEY_15)) {
        g_RaceFlags = 0;
        g_UnusedFlag2 = 0;
        g_UnusedFlag4 = 0;
    }
    r->roll = roll;
    r->leanSide = pitch;
    Camera_AddPoint(r->camera, r->now.pos);
    r->grabNow = w->slot;
    r->speeds.turnHeld = w->turn_held;
    r->speeds.edgeHeld = w->edge_held;
    if (r->postWait != 0) {
        r->postWait--;
    }
#if !defined(OVL_HP) && !defined(OVL_VS)
    SnowSpray_Add(r->spray, r->now.pos[0] - r->last.pos[0], r->now.pos[1] - r->last.pos[1],
                    r->now.pos[2] - r->last.pos[2], AIR <= 0 || AIR >= 3);
#endif
    (r->frames)++;
#ifdef OVL_TM
    (r->time)++;
#else
    n = r->time;
    if (n < 0x1D4C) { /* the recording of the buttons */
        r->time = n + 1;
        *(s16 *)&r->record.keys[n] = w->keys;
    }
#endif
    /* buttons, place and so on of the last two frames */
    r->last2 = r->last;
    r->last = r->now;
    return 0;
}
#else
INCLUDE_ASM(OVL_ASM_DIR, Rider_Move);
#endif
#undef CHOOSE_TRICK
#undef PUSH
#undef JUMP
#undef STEP_1
#undef MOVE
#undef STOP
#undef COLLIDE
#undef EDGE
#undef POINTS
#undef LEAN
#undef COMBOS
#undef KEEP_LEAN
#undef DRAW_LEAN
#undef SAY
#undef VOICE
#undef VOICE_SIT
#undef TUNE_FALL
#undef TUNE_DIVE
#undef TUNE_HIT
#undef TUNE_POINTS
#undef VOICE_HIT
#undef VOICE_COMBO
#undef VOICE_FALL
#undef KEY_UP
#undef KEY_DOWN
#undef KEY_LEFT
#undef KEY_RIGHT
#undef KEY_JUMP
#undef KEY_EDGE
#undef KEY_10
#undef KEY_TURN_R
#undef KEY_TURN_L
#undef KEY_15
#undef AIR
#undef WAS_AIR
#undef YAW
#undef JUMPING
#undef ANIM
#undef FRAMES_LEFT
#undef POSE
#undef FRAME
#undef PLAY
#undef LIMITS
#undef FALL_KIND
#undef FALL_LEFT
#undef WOBBLE
#undef FLIP
#undef SPIN
#undef FLIP_LEFT
#undef SPIN_LEFT
#undef TRACK
#undef WAITING
#undef BOARD
#undef TRICK
#undef SECOND
#undef LET_GO
#undef JUST
#undef SWITCH
#undef TILT
#undef SPEED
#undef RAIL
#undef TURNING
#undef WRAP
#undef HEARD
