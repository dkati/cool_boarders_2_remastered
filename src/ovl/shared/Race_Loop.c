/* for: bp free hp omt sbc1 sbc2 tm */
#ifdef PORT
extern void *port_packets(s32 buf); /* port/vars.c */
#endif
/* what differs between the overlays */
#if defined(OVL_FREE) || defined(OVL_HP)
#define OFF_COURSE Rider_OffCourse
#define PUT_BACK Rider_PutBack
#else
#define OFF_COURSE Rider_OffCourse2
#define PUT_BACK Rider_PutBack2
#endif
#ifdef OVL_FREE
#define LEAVE_COURSE Rider_LeaveCourse
#define BOARD_SOUND Rider_UpdateBoardSound
#define SET_PLACES Race_SetPlaces
#else
#define LEAVE_COURSE Rider_LeaveCourse2
#define BOARD_SOUND Rider_UpdateBoardSound2
#define SET_PLACES Race_SetPlaces2
#endif
#if defined(OVL_FREE) || defined(OVL_SBC2)
#define DRAW_PANEL(mode) Race_MeasureSpeeds(mode, -1)
#define RIDER2 g_Riders[1]
#else
#define DRAW_PANEL(mode) Race_MeasureSpeeds2(mode, 0)
#define RIDER2 0
#endif
#if defined(OVL_OMT) || defined(OVL_SBC1)
#define SOUND_ON RaceSound_ResumeMusic
#else
#define SOUND_ON RaceSound_Resume
#endif
#if defined(OVL_TM) || defined(OVL_SBC2)
#define COUNTDOWN /* the riders stand at the start until it ends */
#endif
#if defined(OVL_OMT) || defined(OVL_SBC1)
#define ENDS_BY_ITSELF
#endif
/* voices: going too slowly for too long, ten seconds left (-1 = none) */
#if defined(OVL_BP) || defined(OVL_FREE)
#define SAY_SLOW 0x10
#define SAY_TEN 0x11
#elif defined(OVL_HP)
#define SAY_SLOW -1
#define SAY_TEN 0x38
#elif defined(OVL_TM)
#define SAY_SLOW -1
#define SAY_TEN 0xB
#elif defined(OVL_SBC2)
#define SAY_SLOW 7
#define SAY_TEN 8
#else
#define SAY_SLOW -1
#define SAY_TEN -1
#endif
/* size of a packet buffer */
#if RIDERS > 1
#define PACKETS 0x11940
#else
#define PACKETS 0x1D4C0
#endif
extern s32 g_RaceStage;   /* what is running: 2 = the race, 6 to 9 = watching */
extern s32 g_RaceEnd;    /* why the loop ends, 0 = it goes on */
extern ShSet12 *g_SectionTimes;
extern u32 g_TimeLimit;  /* time limit */
extern u8 *g_PacketBuffers[2]; /* packet buffers */
extern void *g_Camera;
extern u8 g_ScreenDarkness;   /* how far faded out, 0..0xFF */
extern ShTile g_FadeTile;
extern ShPrim3 g_FadeMode;
extern s16 *g_DebugSwitches2;
extern s32 g_ShowTrickDebug;
extern s16 g_ShowTrickNames;
extern s32 g_PadUnplugged;  /* the controller was pulled out */
extern s32 g_StartR1Switch;
extern s32 g_BigTextFont;
extern char g_PauseText[], g_PauseHintText[];
extern s16 g_PauseX, g_PauseY; /* place of the pause menu */
extern u8 *g_PauseLines[6];
extern s16 *g_CourseTalk; /* 10 spots: cross section, voice, still to say */
extern s16 g_WindPieces[][2];
extern s32 g_RaceClock;  /* screen refreshes since the last frame */
extern s32 g_LinkState;
extern Rider *g_Riders[RIDERS];
extern s32 GsGetActiveBuff();
extern void ClearOTagR(u32 *ot, int n);
extern void GsSetWorkBase();
extern void Sound_PlayEffectOn();
extern void Sound_SetVoiceVolume();
extern void Sound_ClearPaused();
extern void SoundQueue_AddEffect();
extern void Music_Play();
extern void Music_Stop();
extern void Music_FadeOut();
extern s32 Link_SwapByte();
extern void VsCounts_Clear();
extern void *Heap_Alloc();
extern s32 Heap_Free(void *ptr);
extern void BoardSound_Start();
extern void BoardSound_Stop();
extern void Race_ShowStart();
extern void Camera_SetView();
extern u32 RacePads_Read(void);
extern s32 RacePads_Swap(u32 pad);
extern void Draw_AddMode();
extern void RaceSound_Pause();
extern void SOUND_ON(void);
extern void OFF_COURSE();
extern void PUT_BACK();
extern s32 Rider_Move();
extern void LEAVE_COURSE();
extern void BOARD_SOUND();
extern void SET_PLACES(void);
extern void Font_SetColorMode(s32 i, s32 on, u8 r, u8 g, u8 b);
extern void Text_DrawInGrid();
extern s32 TextMenu_Run();
extern void TextMenu_Reset(void);
extern void Speaker_Say();
extern s32 Rider_PassCheckpoint2();
extern void Hud_DrawDemoPicture();
extern void Race_DrawFrame();
extern s32 Rider_PoseAtFinish();
extern void Rider_PoseAtEnd();
extern void Trick_Clear();
#if defined(OVL_FREE) || defined(OVL_SBC2)
extern void Race_MeasureSpeeds();
#else
extern void Race_MeasureSpeeds2();
#endif
#if defined(OVL_SBC1)
extern void Contest_Clear(void);
#elif !defined(OVL_OMT) && !defined(OVL_SBC2)
extern s32 Run_NotFinished();
#endif
#if defined(OVL_HP) || defined(OVL_FREE) || defined(OVL_OMT) || defined(OVL_SBC1)
extern s32 Run_Finished(Rider *r);
#endif
#ifdef OVL_FREE
extern void Run_PlayTune();
#endif
#ifdef OVL_BP
extern s32 g_TrickPanelOn;
#endif
#ifdef OVL_SBC1
extern ShContest *g_Contest;
extern s32 g_ContestOrder[8];
extern void Contest_LetOthersJump();
extern s32 Contest_ShowResults();
#endif
#ifdef COUNTDOWN
extern s32 Rider_PushOff();
extern void Rider_PutAtStart();
extern void SnowSpray_Clear();
#endif
#ifdef OVL_TM
extern void Park_ShowFirst();
#endif
#ifdef OVL_SBC2
extern ShContest *g_Contest; /* the championship's courses */
extern s16 g_RacerSkills[];      /* skill of each rider, in quarters */
extern RiderStart g_Racers[8];
extern s32 g_PlaceNeeded;
extern s32 g_Mirrored;
extern s32 Computer_PressButtons(s32 who, s16 node, s32 x, s32 z, s32 a4, s16 ang, s32 speed, s32 top, u16 air, s32 a9,
                           s32 side, s16 mirror);
extern void Race_BumpRiders(void);
extern void Racers_Move();
extern s32 Champ_AfterRace();
#endif


#ifdef PORT
#include "../port/state.h"
extern s32 port_state_loading(void); /* port/state.c */
extern s32 port_state_point(StateVar *v, s32 count, s32 paused);
extern void *port_weather_state(void); /* port/weather.c */
extern void *port_hour_state(void);
extern void port_tracks_clear(void); /* port/tracks.c */
extern void port_pause_lines(u8 **from, u8 **to);
extern s32 port_pause_choice(s32 line);
extern s32 g_BoardSurface;
#define PAUSE_LINES lines
#define PAUSE_COUNT 8
#if defined(OVL_SBC1) || defined(OVL_SBC2)
#include "ovl/shared/to_snow_ruins.h"
#endif
#ifdef OVL_SBC2
#include "ovl/shared/trick_contest.h"
#endif
#ifdef OVL_FREE
#include "ovl/shared/endless_kicker.h"
#endif
#else
#define PAUSE_LINES g_PauseLines
#define PAUSE_COUNT 6
#endif

#ifdef NON_MATCHING
/* Point the drawing at the buffers of this frame */
static void _race_buffers(void) {
    s32 buf = GsGetActiveBuff();
    s32 i;

#ifdef PORT
    GsSetWorkBase(port_packets(buf));
#else
    GsSetWorkBase(g_PacketBuffers[buf]);
#endif
    for (i = 0; i < 1; i++) {
        g_DrawTable[i] = &g_DrawTables[i][buf];
        ClearOTagR(g_DrawTable[i]->org, 0x800);
    }
}

/* Darken the whole screen by v */
static void _race_darken(s32 v) {
    u32 *entry = g_DrawTable[0]->org + 3;
    ShTile *pk = (ShTile *)g_NextPrim;

    g_FadeTile.r = v;
    g_FadeTile.g = v;
    g_FadeTile.b = v;
    *pk = g_FadeTile;
    addPrim(entry, pk);
    g_NextPrim = (u32 *)(pk + 1);
    Draw_AddMode(entry, &g_FadeMode);
}

/* How close rider i is to each of the others: for each one 3 = same cross
   section, 7 = one ahead, 30 = neither; the count starts when one is close */
static void _race_distances(void) {
#if OVL_RIDER == 0 || OVL_RIDER == 2
    s32 i, j, k, near, node, other;
    RiderNear *e;

    for (i = 0; i < RIDERS; i++) {
        node = g_Riders[i]->last.piece;
        for (j = 0; j < RIDERS; j++) {
            if (i == j) {
                continue;
            }
            k = i < j ? j - 1 : j;
            e = &g_Riders[i]->near[k];
            other = g_Riders[j]->last.piece;
            near = node == other ? 3 : node == other + 1 ? 7 : 30;
            if (near < 30) {
                e->who = j;
            }
            e->distance = near;
            if (near >= 30) {
                e->frames = -1;
            } else if (e->frames < 0) {
                e->frames = 0;
            }
        }
    }
#endif
}

/* Move and draw rider i for this frame */
static void _race_rider(Rider *r, s32 i) {
    Camera *view = r->camera;
    s32 saved = 0;
    s32 pose;

    if (i != 0) {
        saved = g_StartR1Switch;
        g_StartR1Switch = 0;
    }
    pose = r->countFalls;
    if (view->view == 3) {
        r->countFalls = 0;
        OFF_COURSE(r, 0);
        view->viewAway = -1;
    } else if (view->view == 4 && r->who <= 0) {
        r->countFalls = 0;
        PUT_BACK(r, 0, -1);
    } else {
        if (view->viewAway != 0) {
            Camera_SetView(r, view->lastView);
            view->viewAway = 0;
        }
        view->lastView = view->view;
        Rider_Move(r, 0, 0);
        if (r->gone != 0) {
            LEAVE_COURSE(r, 0x3C, r->now.pos);
        }
    }
    if (i != 0) {
        g_StartR1Switch = saved;
    }
    r->countFalls = pose;
    /* keep the angles within -0x800..0x7FF */
    r->turn.vy = (s32)((u32)r->turn.vy << 20) >> 20;
    r->tilt = (s32)((u32)r->tilt << 20) >> 20;
}

#if defined(OVL_FREE) && defined(PORT)
#include "ovl/shared/endless_race.h"
#endif

/* The main loop of a race. mode: 2 = the race itself, 6 = replay, 7, 8 and 9
   = replay, demo and ending pictures; these last `time` frames and the
   buttons come from the recording. Returns the next mode for the caller.
   state: 0 = racing, 1 = pause without the menu, 2 = pause menu, 3 =
   watching. */
s32 Race_Loop(s32 mode, s32 time) {
    Rider *r = g_Riders[0];
    ShRace *race = g_Race;
    s16 late[2];           /* frames left to run once the time is up */
    s32 state, resume;     /* resume: the state a pause goes back to */
    s32 playing;
    s32 choice = -1;       /* of the pause menu */
    s32 who = -1;          /* which controller drives it: -1 = first, 0 = second */
    u32 pad = 0, old_pad, hit;
    u32 pad2 = 0, old_pad2, hit2;
    s32 last_left = 0;
    s32 slow = 150;
    s32 fade = 5;          /* a frame, at the end of watching */
    s32 fade_at;
    s16 wind = 0;
    s32 res = 0;
    s32 i, j;
#ifdef PORT
    u8 *lines[PAUSE_COUNT]; /* of the pause menu, with those of port/state.c */
#endif
#ifdef COUNTDOWN
    s16 music = 0;
#endif
#ifdef ENDS_BY_ITSELF
    s16 faded = 0;
#endif
#ifdef OVL_FREE
    s16 ghost = -(*(s16 *)((u8 *)race + 0x20) != 0);
#endif
#ifdef OVL_SBC2
    s32 board_a[16], board_b[16];
#endif

#ifdef PORT
    port_tracks_clear();
#endif
    late[0] = late[1] = 150;
    fade_at = time - 51;
    g_RaceStage = mode;
#if defined(OVL_FREE) && defined(PORT)
    _challenges_begin();
#endif
    Sound_PlayEffectOn(0x5CE, 0x100000, 0x21, 0);
    BoardSound_Start(4, 0);
    g_TimeLimit = r->record.splits[0] + *(s32 *)g_SectionTimes;
#if defined(OVL_FREE) && defined(PORT)
    if (port_endless()) {
        _endless_begin(r);
    }
#endif
#ifdef OVL_SBC2
    {
        u32 more = *(s32 *)((u8 *)((u8 *)g_Contest + race->rider * 0xA8) + 0x9C);
        s32 round = *(s16 *)g_Contest;

        if (g_TimeLimit < ~more) {
            g_TimeLimit += more;
        }
        if (round >= *(s16 *)((u8 *)race + 0x2A) - 1) {
            Speaker_Say(0x11);
        } else if (round == 0 || round == 2 || round == 8) {
            Speaker_Say(0xD);
        } else if (round == 1 || round == 3 || round == 6) {
            Speaker_Say(0xE);
        } else if (round == 4 || round == 5) {
            Speaker_Say(0xF);
        } else {
            Speaker_Say(0x10);
        }
    }
#elif defined(OVL_TM)
    Speaker_Say(0);
#elif defined(ENDS_BY_ITSELF)
    Music_Play(0xE, 2);
#endif
#ifdef OVL_SBC1
    Contest_LetOthersJump(-1);
    Contest_ShowResults(1, g_Contest, g_ContestOrder, race->rider);
#endif
    g_PacketBuffers[0] = Heap_Alloc(PACKETS);
    if (g_PacketBuffers[0] != 0) {
        g_PacketBuffers[1] = Heap_Alloc(PACKETS);
    }
    Link_SwapByte(-1, 2);
    if (time == 0) {
        g_RaceStage = 2;
    }
    if (g_RaceStage == 2) {
        state = 0;
#if defined(OVL_FREE) || defined(OVL_HP) || defined(ENDS_BY_ITSELF)
#ifdef PORT
#ifdef OVL_FREE
        if (port_endless_carry()) {
            _endless_go(r);
        } else
#endif
        if (!port_state_loading())
#endif
        Race_ShowStart(r, RIDER2, 4);
#endif
        for (i = 0; i < RIDERS; i++) {
            Rider *o = g_Riders[i];

            /* past the start: first time limit */
            o->checkpoint++;
            o->record.splits[o->checkpoint] = 0;
        }
    } else {
#ifdef OVL_FREE
        if (g_RaceStage == 6) {
            Run_PlayTune(r);
        }
#endif
        state = 3;
        if (g_RaceStage != 8) {
            Camera_SetView(r, 5);
        }
#ifndef COUNTDOWN
        Race_ShowStart(r, RIDER2, 3);
#endif
        fade = 0xFF / (time - fade_at);
    }
    for (i = 0; i < RIDERS; i++) {
        for (j = 2; j >= 0; j--) {
            (&g_Riders[i]->now)[j].keys = 0;
        }
    }
    resume = state;
    ((s16 *)g_Camera)[1] = ((s16 *)g_Camera)[0];
    playing = state != 3;
#if !defined(COUNTDOWN) && !defined(ENDS_BY_ITSELF)
    if (race->pad16 >= 0
#if defined(OVL_FREE) && defined(PORT)
        && !port_endless_carry() /* it has been playing since the course before */
#endif
    ) {
        Music_Play(race->pad16, 2);
    }
#if defined(OVL_FREE) && defined(PORT)
    port_endless_carried();
#endif
#endif

    while (g_RaceEnd == 0) {
#ifdef PORT
        {
            s32 rider = sizeof(Rider), camera = sizeof(Camera), setup = sizeof(ShRace);
            StateVar vars[] = {
                {"Rider", &rider, 4, STATE_SIZE}, {"Camera", &camera, 4, STATE_SIZE}, {"ShRace", &setup, 4, STATE_SIZE},
                STATE_VAR(late), STATE_VAR(state), STATE_VAR(resume), STATE_VAR(playing), STATE_VAR(who),
                STATE_VAR(last_left), STATE_VAR(slow), STATE_VAR(fade), STATE_VAR(fade_at), STATE_VAR(wind),
                {"weather", port_weather_state(), 4, STATE_VALUE}, {"hour", port_hour_state(), 4, STATE_VALUE},
#ifdef OVL_SBC2
                {"falls", g_ContestFalls, sizeof(g_ContestFalls), STATE_VALUE},
#endif
#ifdef COUNTDOWN
                STATE_VAR(music),
#endif
#ifdef ENDS_BY_ITSELF
                STATE_VAR(faded),
#endif
#ifdef OVL_FREE
                STATE_VAR(ghost),
#endif
            };

            if (port_state_loading()) {
                RaceSound_Pause(); /* of the race that has just begun */
            }
            if (port_state_point(vars, sizeof vars / sizeof vars[0], state == 1 || state == 2)) {
                race = g_Race;
                r = g_Riders[0];
                pad = pad2 = -1; /* what is held now has not just been pressed */
                g_BoardSurface = -1; /* its sound begins again */
                TextMenu_Reset();
            }
        }
#endif
#if defined(PORT) && (defined(OVL_SBC1) || defined(OVL_SBC2))
        i = port_snow_ruins_key();
        if (g_RaceStage == 2 && state == 0) {
            _snow_ruins_key(r, i);
        }
#endif
#if defined(PORT) && defined(OVL_SBC2) /* F4 in the trick contest: a kicker here (shared/kickers.h) */
        if (port_kicker_key() && CONTEST_ON && g_RaceStage == 2) {
            _kick_mark(r);
        }
#endif
        _race_buffers();
        old_pad = pad;
        pad = RacePads_Read();
        old_pad2 = pad2;
        pad2 = RacePads_Swap(pad);
        hit = (pad ^ old_pad) & pad;
        hit2 = (pad2 ^ old_pad2) & pad2;

        for (i = 0; i < RIDERS; i++) {
            Rider *o = g_Riders[i];
            s32 recorded = o->record.keys[o->time];

            if (g_RaceStage >= 6 && g_RaceStage < 9) {
                o->now.keys = recorded;
            } else if (i == 0) {
                o->now.keys = pad;
            } else {
#ifdef OVL_SBC2
                /* the computer presses the buttons */
                s32 back = o->startSwitched;
                s32 ang = o->turn.vy;
                s32 rank = o->start->who;
                s32 good = -(g_RacerSkills[rank] / 4 >= 2);

                if (back != 0) {
                    ang = (s32)((u32)(ang + 0x800) << 20) >> 20;
                }
                if (o->speeds.bothWays == 0 && good == 0 && o->switched != back) {
                    ang = (s32)((u32)(ang + 0x800) << 20) >> 20;
                }
                o->now.keys = Computer_PressButtons(rank, o->last.piece, o->last.pos[0], o->last.pos[2], o->snowNow, ang,
                                               o->speed, o->speeds.topSpeed, o->now.air, good, o->wobble,
                                               *(s16 *)&g_Mirrored);
#ifdef PORT
                if (CONTEST_ON) { /* the trick contest: grabs in the air */
                    o->now.keys = _contest_keys(o, i, o->now.keys);
                }
#endif
#else
                o->now.keys = o->record.active != 0 ? (u32)recorded : (u32)pad;
#endif
            }
        }

        if (g_ScreenDarkness != 0) {
            _race_darken(g_ScreenDarkness);
        }
        if (r->dark != 0) {
            _race_darken(r->dark);
        }

        if (g_RaceStage == 2) {
            if (pad & 0x20) {
                if (g_DebugSwitches2[1] != 0 && (hit & 1)) {
                    g_ShowTrickDebug = -(g_ShowTrickDebug == 0);
                }
                if (g_DebugSwitches2[0] != 0 && (hit & 2)) {
                    g_ShowTrickNames = -(g_ShowTrickNames != -1);
                }
            }
        } else {
            s32 skip = 0;

            if (g_ScreenDarkness == 0) {
                if (g_RaceStage == 8) {
                    skip = (hit & 0x8F0) != 0;
                } else {
                    skip = ((hit | hit2) & 0x800) != 0;
                }
            }
            if (skip) {
                s32 end = r->record.finish;

                fade_at = r->time;
                if (end < fade_at + 0xFF / fade && end != fade_at) {
                    fade = 0xFF / (end - fade_at);
                }
            }
            if (r->time >= fade_at) {
                s32 v;

                if (r->time == fade_at) {
                    Music_FadeOut(4, 0xFF);
                }
                v = g_ScreenDarkness + fade;
                if (v >= 0x100) {
                    v = 0xFF;
                }
                g_ScreenDarkness = v;
                if (v == 0xFF) {
                    g_RaceEnd = 3;
                }
            }
        }

        if (g_PadUnplugged != 0 && state == 0 && *(s16 *)g_Camera != 3
#ifdef COUNTDOWN
            && r->start->delay < 0
#endif
        ) {
            state = 2;
            resume = 0;
            choice = -1;
            who = -1;
            RaceSound_Pause();
        }
#if defined(OVL_BP)
        if (hit & g_Buttons[10]) {
            g_TrickPanelOn = -(g_TrickPanelOn == 0);
        }
#elif defined(OVL_FREE)
        if (hit & g_Buttons[10]) {
            ghost = -(ghost == 0);
        }
#endif

        switch (state) {
        case 0:
        case 3:
            if (playing && *(s16 *)g_Camera != 3) {
                if ((hit & 0x800)
#ifdef COUNTDOWN
                    && r->waiting == 0
#endif
                ) {
                    resume = state;
                    state = 2;
                    choice = -1;
                    who = -1;
                }
                if (state == 1 || state == 2) {
                    SoundQueue_AddEffect(0x16, 0x80);
                    RaceSound_Pause();
                }
            }
#ifdef OVL_SBC2
            if (r->start->delay < 0) {
                Race_BumpRiders();
            }
#endif
            for (i = 0; i < RIDERS; i++) {
                Rider *o = g_Riders[i];
#ifdef COUNTDOWN
                RiderStart *rec = o->start;
                s32 count = rec->delay;

                if (count >= 0) {
                    s32 t = o->pushOff;

                    if (i != 0) {
                        g_StartR1Switch = 0;
                    }
                    if (count > 60) {
                        o->pushOff = Rider_PushOff(o, t, -1);
                    } else {
                        if (count == 60) {
                            Rider_PutAtStart(o, race->course, rec->place % 2 != 0 ? -1 : 1);
                            SnowSpray_Clear(o->spray);
                            t = -2;
                        }
                        o->pushOff = Rider_PushOff(o, t, 0);
                        if (o->pushOff == 0) {
                            o->waiting = 0;
                        }
                    }
#ifdef OVL_TM
                    if (count == 0) {
                        Park_ShowFirst();
                    }
#endif
                    continue;
                }
                o->waiting = 0;
                if (i == 0 && music == 0) {
                    /* off they go */
                    Music_Stop();
                    if (race->pad16 >= 0) {
                        Music_Play(race->pad16, 2);
                    }
                    music = -1;
                }
#endif
                _race_rider(o, i);
            }
#if !defined(OVL_BP) && !defined(ENDS_BY_ITSELF)
            if (g_RaceClock >= 0) {
                g_RaceClock++;
            }
#endif
            break;
        case 1:
            if ((hit | hit2) & 0x800) {
                state = resume;
                SOUND_ON();
                who = -1;
            }
            if ((hit | hit2) & 0x100) {
                state = 2;
                who = -((hit & 0x100) != 0);
            }
            break;
        case 2:
#ifdef PORT
            port_pause_lines(g_PauseLines, lines);
#endif
            Font_SetColorMode(g_BigTextFont, 0, 0x80, 0x80, 0x80);
            Text_DrawInGrid(g_DrawTable[0]->org + 3, g_BigTextFont, g_PauseText, -1, 0xD, 0);
            if (who == -1) {
                choice = TextMenu_Run(g_DrawTable[0], PAUSE_LINES, PAUSE_COUNT, g_PauseX,
                                         g_PauseY, pad, old_pad);
            } else if (who == 0) {
                choice = TextMenu_Run(0, PAUSE_LINES, PAUSE_COUNT, g_PauseX, g_PauseY, pad2, old_pad2);
            }
#ifdef PORT
            choice = port_pause_choice(choice);
#endif
            switch (choice) {
            case -1:
                break;
            case 3:
#ifdef OVL_SBC2
                g_RaceEnd = (hit & 0x40) ? 6 : 7;
#else
                g_RaceEnd = 1;
#endif
                break;
            case 4:
                g_RaceEnd = 2;
                break;
            case 5:
                g_RaceEnd = 3;
                break;
            default:
                TextMenu_Reset();
                state = resume;
                choice = -1;
                who = -1;
                SOUND_ON();
                break;
            }
            break;
        }

        DRAW_PANEL(g_RaceStage);
        BOARD_SOUND(r, r->moved);
        SET_PLACES();
        _race_distances();
#ifdef OVL_SBC2
        Racers_Move(-(state != resume), 0);
#ifdef PORT
        if (state == resume) {
            _contest_frame();
        }
#endif
#endif

        switch (g_RaceStage) {
        case 2:
            if (r->speed * 36 / 10 * 17 / 11 < r->speeds.topSpeed >> 1) {
                if (state == resume && r->start->delay <= 0) {
                    slow--;
                }
            } else {
                slow = 150;
            }
            if (slow == 0) {
                Speaker_Say(SAY_SLOW);
                slow = 150;
            }
            if (g_RaceClock >= 0) {
                g_TimeLimit = Rider_PassCheckpoint2(g_TimeLimit, g_RaceClock * 33);
#if defined(OVL_FREE) && defined(PORT)
                if (port_endless() && state == resume) {
                    _endless_frame(r);
                    _endless_air(r);
                }
#endif
            }
            for (i = 0; i < 1; i++) {
                Rider *o = g_Riders[i];
                s32 n = o->checkpoint;
                s32 left;

                if (n <= 0) {
                    continue;
                }
                left = g_TimeLimit - o->record.splits[n < 4 ? n : 3];
                if (left >= 0) {
                    o->timeLeft = left;
                    if (left / 1000 == 10 && last_left / 1000 != 10) {
                        Speaker_Say(SAY_TEN);
                    }
                    late[i] = 30;
                } else {
#ifdef OVL_TM
                    g_RaceEnd = 5;
#endif
                    if (state == resume) {
                        u16 how = *(u16 *)&o->camera->view;

                        if (how != 3 && how != 4) {
                            if (late[i] > 0) {
                                o->velocity[0] /= 2;
                                o->velocity[2] /= 2;
                            } else {
                                g_RaceEnd = 4;
                            }
#ifdef ENDS_BY_ITSELF
                            g_RaceEnd = 5;
#endif
                        }
                        late[i]--;
                    }
                    o->timeLeft = 0;
                }
                if (i == 0) {
                    last_left = left;
                }
            }
            for (i = 0; i < 10; i++) {
                s16 *spot = &g_CourseTalk[i * 3];
                s16 say;

                if (spot[2] != 0 && r->last.piece == spot[0] && r->last2.piece != r->last.piece) {
                    say = spot[1];
                    spot[2] = 0;
#if defined(OVL_BP)
                    if (say != 4) {
                        Speaker_Say(say);
                    }
#elif defined(OVL_SBC2)
                    if (say != -1) {
                        Speaker_Say(say);
                    }
#elif defined(OVL_FREE)
                    if (say == 4 || say == 0xD) {
                        r->sign = 0;
                    }
                    Speaker_Say(say);
#else
                    if (say == -1) {
                        r->sign = 0;
                    }
                    Speaker_Say(say);
#endif
                }
            }
            /* a background sound along part of two courses */
            if (race->course == 2 || race->course == 9) {
                s32 at = r->now.piece;
                s16 *part = g_WindPieces[race->course];

                if (at >= part[0] && at <= part[1]) {
                    wind++;
                } else {
                    wind -= 5;
                }
            }
            if (wind > 0x80) {
                wind = 0x80;
            }
            if (wind < 0) {
                wind = 0;
            }
            Sound_SetVoiceVolume(0x100000, state == resume ? wind : 0);
            break;
        case 6:
        case 7:
        case 9:
            if (r->time >= time) {
                g_RaceEnd = 3;
            }
            break;
        case 8:
            if (r->time >= time) {
                g_RaceEnd = 3;
            }
            Font_SetColorMode(g_BigTextFont, 0, 0x40, 0x40, 0x80);
            Font_SetColorMode(g_BigTextFont, 0, 0x80, 0x80, 0x80);
            if (r->time & 0x30) {
                Font_SetColorMode(g_BigTextFont, 0, 0x40, 0x40, 0x80);
                Hud_DrawDemoPicture(g_DrawTable[0]);
                Text_DrawInGrid(g_DrawTable[0]->org + 3, g_BigTextFont, g_PauseHintText, -1, 0xE, 0);
                Font_SetColorMode(g_BigTextFont, 0, 0x80, 0x80, 0x80);
            }
            break;
        }

#ifdef OVL_FREE
        Race_DrawFrame(state, resume, g_RaceStage != 8 ? ghost : 0);
#else
        Race_DrawFrame(state, resume, -1);
#endif
#ifdef ENDS_BY_ITSELF
        if (resume == 0 && r->jumpPoints >= 0) {
            g_RaceEnd = 5;
        }
        if (faded == 0 && resume == 0 && r->inJump == -1) {
            Music_FadeOut(0x20);
            faded = -1;
        }
#endif
#if defined(OVL_BP) || defined(OVL_HP) || defined(ENDS_BY_ITSELF)
        if (r->start->time == 0) {
            g_RaceEnd = 5;
        }
#endif
        if (g_LinkState == -1) {
            g_RaceEnd = 3;
            VsCounts_Clear();
        }
    }

    if (g_RaceStage == 6) {
        g_RaceEnd = 8;
    }
#if defined(OVL_FREE) && defined(PORT)
    if (!port_endless() || g_RaceEnd != 5) /* in ENDLESS the music goes on to the next course */
#endif
    Music_FadeOut(4);
    SpuSetKey(0, 0x1880FF);
#if defined(OVL_FREE) && defined(PORT)
    if (port_endless()) {
        res = _endless_end(r);
    } else
#endif
    switch (g_RaceEnd) {
    case 5: /* finished */
        r->record.finish = r->time;
#if defined(OVL_FREE) && defined(PORT)
        _challenges_finish(r);
#endif
#if defined(OVL_FREE)
        {
            s32 place = 1;

            for (i = 1; i < RIDERS; i++) {
                if (g_Riders[i]->checkpoint >= 4) {
                    place++;
                }
            }
            r->place = place;
        }
#elif defined(OVL_SBC2)
        {
            RiderStart *rec = r->start;
            s32 mine = rec->time;
            s32 place = 1;

            for (i = 1; i < 8; i++) {
                s32 t = g_Racers[i].time;

                if (t > 0 && t < mine) {
                    place++;
                }
            }
            r->place = place;
            rec->place = place;
        }
#endif
        res = Rider_PoseAtFinish(r, RIDER2);
        break;
    case 4: /* out of time */
    case 6:
    case 7: /* given up */
        BoardSound_Stop(0);
#if defined(OVL_FREE)
        Rider_PoseAtEnd(r, RIDER2, g_RaceEnd == 6 ? -1 : g_RaceEnd == 7 ? -2 : 0);
#elif defined(OVL_SBC2)
        Rider_PoseAtEnd(r, RIDER2, g_RaceEnd == 7 ? -2 : 0);
#else
        Rider_PoseAtEnd(r, 0, 0);
#endif
        _race_buffers();
        res = -2;
        break;
    case 8:
        res = -1;
        break;
    case 1:
        res = 2;
        break;
    case 2:
        res = 1;
        break;
    }
    if (g_RaceStage == 2) {
        Trick_Clear((u8 *)r->tricks + r->trickCount * TRICK_SIZE);
    }
    DrawSync(0);
    Heap_Free(g_PacketBuffers[0]);
    Heap_Free(g_PacketBuffers[1]);
#if defined(OVL_FREE) && defined(PORT)
    if (!port_endless_carry())
#endif
    Music_Stop();
    SpuSetKey(0, 0x7F0000);
#ifdef OVL_FREE
    *(s16 *)((u8 *)g_Race + 0x20) = ghost;
#endif
    if (g_RaceEnd == 5) {
        for (i = 0; i < RIDERS; i++) {
            g_Riders[i]->record.frames = g_Riders[i]->time;
        }
    }
    res = (s16)res;
#if defined(OVL_BP)
    if (res == -1) {
        res = Run_NotFinished(r);
    }
#elif defined(OVL_HP) || defined(OVL_FREE)
    if (res == -1) {
        res = Run_Finished(r);
    } else if (res == -2) {
        res = Run_NotFinished(r);
    }
#elif defined(OVL_OMT)
    if (res == -1) {
        res = Run_Finished(r);
    }
#elif defined(OVL_SBC1)
#ifdef PORT
    if (g_RaceEnd == TO_SNOW_RUINS) {
        res = 1;
    } else
#endif
    if (res != 0) {
        res = Run_Finished(r);
    } else {
        Contest_Clear();
    }
#elif defined(OVL_TM)
    if (res != 0 && g_RaceEnd != 1) {
        res = Run_NotFinished(r->record.splits[1] - r->record.splits[0]);
    }
#else
#ifdef PORT
    if (g_RaceEnd == TO_SNOW_RUINS) {
        res = 1;
    } else
#endif
    res = Champ_AfterRace(g_PlaceNeeded, board_a, board_b);
#endif
#if defined(OVL_FREE) && defined(PORT)
    if (!port_endless_carry())
#endif
    Music_Stop();
    Sound_ClearPaused();
    SpuSetKey(0, 0x7F80FF);
    return (s16)res;
}
#else
INCLUDE_ASM(OVL_ASM_DIR, Race_Loop);
#endif
#undef OFF_COURSE
#undef PUT_BACK
#undef LEAVE_COURSE
#undef BOARD_SOUND
#undef SET_PLACES
#undef DRAW_PANEL
#undef RIDER2
#undef SOUND_ON
#undef COUNTDOWN
#undef ENDS_BY_ITSELF
#undef SAY_SLOW
#undef SAY_TEN
#undef PACKETS
#undef PAUSE_LINES
#undef PAUSE_COUNT
