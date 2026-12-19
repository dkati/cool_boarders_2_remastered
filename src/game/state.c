/* Going from one part of the game to the next: each function clears the state, names the
   program to run (state->mode) and loads its files. Part of src/game.c. */

void State_Clear(s32 *arg0) {
    s32 i;

    for (i = 15; i >= 0; i--) {
        arg0[i] = 0;
    }
}

s32 State_GoInit(GameState *state, s32 arg1) {
    s32 i;

    for (i = 15; i >= 0; i--) {
        ((s32 *)state)[i] = 0;
    }
    state->mode = 0;
    state->memory = 0;
    if (arg1 != 0) {
        state->file = -1;
    } else {
        state->file = 0;
    }
    return 3;
}

#ifdef PORT
extern s32 port_cup_of(s32 contest); /* port/cups.c: a cup, or -1 */
extern s32 port_cup_course(s32 contest, s32 n); /* its course in race n; n in any other competition */
extern int port_test_ending(void); /* port/platform.c: CB2_ENDING, for tests */
s32 State_GoEnding(GameState *state, s16 *choice);
#endif

s32 State_GoMainMenu(GameState *state, s16 arg1) {
    s32 i;

#ifdef PORT
    if (port_test_ending()) { /* the first three of a competition instead */
        static s16 three[3] = {0, 1, 2};
        return State_GoEnding(state, three);
    }
#endif
    for (i = 15; i >= 0; i--) {
        ((s32 *)state)[i] = 0;
    }
    state->mode = 1;
    File_Read(0x5B, 0, NULL, 0x104);
    File_Read(0x5C, 0, &state->file, 1);
    File_Read(0x13, 0, &state->files[0], 1);
    File_Read(0x14, 0, &state->files[1], 1);
    state->files[2] = arg1;
    File_Read(0x17, 0, &state->files[3], 1);
    File_Read(0x18, 0, &state->files[4], 1);
    return 6;
}

/* Init game mode 2: load the mode's files and the course for g_Setup->mode/course */
s32 State_GoRaceMenu(GameState *state, s16 arg1) {
    FileIds10 ids = g_RaceMenuCourseFiles;
    s32 i;
    s32 id;
    s32 *mode;

    for (i = 15; i >= 0; i--) {
        ((s32 *)state)[i] = 0;
    }
    state->mode = 2;
    mode = &g_SetupBlock.mode;
    state->memory = 0x4000;
    if (*mode == 0) {
#ifdef PORT
        g_SetupBlock.course = port_cup_course(g_SetupBlock.trickContest, g_SetupBlock.stage);
#else
        g_SetupBlock.course = g_SetupBlock.stage;
#endif
    }
    File_Read(0x5D, 0, NULL, 0x104);
    id = 0x5E;
#ifndef PORT /* the menu has both, see port/suits.c */
    if (g_SetupBlock.extraClothes != 0 && *mode != 0) {
        id = 0x5F;
    }
#endif
    File_Read(id, 0, &state->file, 1);
    switch (g_SetupBlock.mode) {
        case 0:
            File_Read(ids.v[g_SetupBlock.course], 0, &state->files[0], 1);
            break;
        case 2:
        case 3:
        case 4:
            File_Read(0x60, 0, &state->files[0], 1);
            break;
        case 7:
            File_Read(0x62, 0, &state->files[0], 1);
            break;
        case 8:
            File_Read(0x63, 0, &state->files[0], 1);
            break;
        case 5:
            File_Read(0x61, 0, &state->files[0], 1);
            break;
    }
    state->files[1] = arg1;
    return 6;
}

/* Init game mode 13: load its files, picked by g_SetupBlock[0] and the 3 choices */
#ifdef PORT
#define RIDER_LOOK(who) port_rival_look(who)
extern s32 port_guest_board(void); /* port/rival_guests.h */
#else
#define RIDER_LOOK(who) (who)
#endif

s32 State_GoEnding(GameState *state, s16 *choice) {
    FileIds8 a = g_EndingFilesA;
    FileIds8 b = g_EndingFilesB;
    FileIds8 c = g_EndingFilesC;
    FileIds8 d = g_EndingFilesD;
    s32 i;

    for (i = 15; i >= 0; i--) {
        ((s32 *)state)[i] = 0;
    }
    state->mode = 13;
    File_Read(0x6E, 0, NULL, 0x104);
    File_Read(0x6F, 0, &state->file, 1);
    File_Read(a.v[g_SetupBlock.sel[0].v[0]], 0, &state->files[0], 1);
    File_Read(b.v[RIDER_LOOK(choice[0])], 0, &state->files[1], 1);
    File_Read(c.v[RIDER_LOOK(choice[1])], 0, &state->files[2], 1);
    File_Read(d.v[RIDER_LOOK(choice[2])], 0, &state->files[3], 1);
    File_Read(0x3E, 0, &state->files[4], 1);
    File_Read(0x3F, 0, &state->files[5], 1);
    return 6;
}

#ifndef PORT /* on the PC the board editor is a program of its own (editor/) */
s32 State_GoBoardEditor(GameState *state) {
    s32 i;

    for (i = 15; i >= 0; i--) {
        ((s32 *)state)[i] = 0;
    }
    state->mode = 3;
    state->memory = 0;
    File_Read(0x56, 0, &state->file, 1);
    return 3;
}
#endif

/* (arg1 is passed on to State_SetUpRace unchanged) */
s32 State_GoRace(GameState *state, s32 arg1) {
    s32 i;

    if (g_SetupBlock.mode == 6) {
#ifdef PORT
        port_rival_set(0, 0);
        port_other_board_set(0, 0);
#endif
        g_SetupBlock.sel[0].v[0] = 0;
        g_SetupBlock.sel[0].v[1] = 0;
        g_SetupBlock.sel[0].v[2] = 0;
        g_SetupBlock.sel[0].v[3] = 0;
        g_SetupBlock.sel[0].v[4] = 0;
    }
    for (i = 15; i >= 0; i--) {
        ((s32 *)state)[i] = 0;
    }
    return State_SetUpRace(state, arg1);
}

/* GameSetup, RiderRec and g_Setup are in include/game.h */

extern s16 g_StageEvents[];   /* the big air of each stage of the competition */
extern s16 g_PlacePoints[];   /* points per result; from [1] on: also the rank thresholds */
extern s16 g_StageGoals[][10]; /* points needed after each stage, [1] in hard mode */
extern void RaceFiles_LoadChamp();
extern void RaceFiles_LoadTwo();
extern void RaceFiles_Load();
extern s32 GhostRun_UseSetup();
extern s16 Demo_LoadNext();
#ifdef PORT
static void RaceFiles_LoadingPictures(s32 stage, s32 rider);

/* A trick contest has no big air, whose results set who starts when (sum, in ms). As there, each starts 2 to 4
   seconds after the one before: in the first round the player 4th, the others in their order; then by the points
   of the competition so far, the most first, the same: by the place in the last race */
static void State_ContestStarts(GameSetup *g) {
    s32 order[8], have[8], i, j, n, k, gap = 0, me = g->sel[0].v[0];

    for (i = 0; i < 8; i++) {
        have[i] = 0;
        for (k = 0; k < g->stage; k++) {
            if (g->rec[i].places[k] >= 0) {
                have[i] += g_PlacePoints[g->rec[i].places[k]] * 16 + (8 - g->rec[i].places[k]);
            }
        }
    }
    if (g->stage == 0) {
        for (i = 0, n = 0; i < 8; i++) {
            if (i == 3) {
                order[i] = me;
                continue;
            }
            n += n == me;
            order[i] = n++;
        }
    } else {
        for (i = 0; i < 8; i++) {
            n = i;
            for (j = i; j > 0 && have[order[j - 1]] < have[n]; j--) {
                order[j] = order[j - 1];
            }
            order[j] = n;
        }
    }
    for (i = 0; i < 8; i++) {
        g->rec[order[i]].sum = gap * 10;
        gap += 200 + rand() % 201;
    }
}
#endif

typedef struct {
    s16 v[10];
} S16x10;

#ifdef NON_MATCHING
/* NON_MATCHING: works like the original (used by the PC build) but not yet
   checked byte for byte: its switch needs a jump table in game.c's .rodata,
   and the data between that and State_GoRaceMenu's table (0x80010C94-0x80010D54:
   file id tables, demo file names, g_StageEvents) would have to move into C first. */
/* Set up the next race or event for the current game mode (g_Setup->mode): load
   its files, pick the overlay to run next, then work out the competition
   standing (points so far, points needed, rank reached) */
s32 State_SetUpRace(GameState *state, s32 arg1) {
    S16x10 tbl;
    GameSetup *g;
    RiderRec *rec;
    s32 ret;
    s32 two;
    s32 i;
    s32 k;
    s32 sum;
    s32 left;
    s16 v;

    tbl = *(S16x10 *)g_StageEvents;
    ret = 6;
    g = g_Setup;
    state->memory = 4;
    two = g_SetupBlock.hardMode != 0;
    switch (g->mode) {
        case 0:
            g->run = 0;
            rec = g_SetupBlock.rec;
            for (i = 0; i < 8; i++, rec++) {
                rec->board = g->sel[0].v[1];
#ifdef PORT /* Gray and Snowman have their own boards */
                if (port_guest_board() >= 0) {
                    rec->board = port_guest_board();
                }
#endif
                for (k = 0; k < 2; k++) {
                    rec->score[k] = -1;
                    rec->trickName[k][0][0] = 0;
                    rec->trickName[k][1][0] = 0;
                    rec->points = 0;
                    rec->sum = 0;
                }
                if (g->stage == 0) {
                    g->place = 7;
                    for (k = 9; k >= 0; k--) {
                        rec->places[k] = -1;
                    }
                }
            }
#ifdef PORT
            if (g_SetupBlock.trickContest != 0) { /* a trick contest (trick_contest.h): no big air, the race at once,
                                                     with the pictures of its loading screen that the big air loads */
                RaceFiles_LoadingPictures(port_cup_course(g->trickContest, g->stage), g->sel[0].v[0]);
                State_ContestStarts(g);
                g->mode = 1;
                arg1 = 2;
                goto race;
            }
#endif
            v = tbl.v[g->stage] + 10;
            if (g->stage == 1) {
                g->course = 16;
            } else if (g->stage == 6) {
                g->course = 17;
            } else {
                g->course = v;
            }
            ret = 7;
            RaceFiles_LoadChamp(state, g, g->stage, arg1);
            g->course = v;
            state->mode = 5;
            state->memory = 0x6BA70;
            break;
        case 1:
#ifdef PORT
        race:
#endif
            ret = 7;
#ifdef PORT
            g->course = port_cup_course(g->trickContest, g->stage);
            RaceFiles_LoadChamp(state, g, g->course, arg1);
#else
            g->course = g->stage;
            RaceFiles_LoadChamp(state, g, g->stage, arg1);
#endif
            state->mode = 6;
            state->memory = 0x5CA70;
            break;
        case 5:
            RaceFiles_Load(state, g, g->course);
            state->mode = 9;
            state->memory = 0x4000;
            break;
        case 6:
            RaceFiles_Load(state, g, g->course);
            state->mode = 10;
            state->memory = 0x4000;
            break;
        case 7:
            RaceFiles_Load(state, g, g->course);
            state->mode = 11;
            state->memory = 0xBE00;
            break;
        case 8:
            RaceFiles_Load(state, g, g->course);
            state->mode = 12;
            state->memory = 0x4000;
            break;
        case 4:
            state->files[8] = 0;
            RaceFiles_LoadTwo(state, g);
            if (g_LinkState == 1 || g_LinkState == 2) {
                state->mode = 8;
            } else {
                g->mode = 2;
                state->mode = 7;
            }
            state->memory = 0x4000;
            break;
        case 3:
            state->files[8] = 0;
            RaceFiles_LoadTwo(state, g);
            state->mode = 4;
            state->memory = 0xBE00;
            break;
        default:
            state->memory = 0x4000;
            state->mode = 7;
            state->files[8] = arg1;
            v = GhostRun_UseSetup(FROM32(void *, 0x801F1E00 - state->memory));
            switch (arg1) {
                case 1:
                    g->sel[0] = g->sel[1];
#ifdef PORT
                    port_rival_set(0, port_rival(1));
#endif
                    g->course = v;
                    break;
                case 2:
                    state->files[8] = ~Demo_LoadNext(state);
                    g->sel[1] = g->sel[0];
#ifdef PORT
                    port_rival_set(0, 0);
                    port_rival_set(1, 0);
#endif
                    break;
            }
            RaceFiles_LoadTwo(state, g);
            break;
    }
    if (state->mode != 8) {
        Link_Close();
    }
    if ((u32)g->mode < 2) {
        sum = 0;
        rec = &g->rec[g->sel[0].v[0]];
        for (i = 0; i < g->stage; i++) {
            if (rec->places[i] >= 0) {
                sum += g_PlacePoints[rec->places[i]];
            }
        }
        left = g_StageGoals[two][g->stage];
#ifdef PORT
        if (port_cup_of(g->trickContest) >= 0) { /* a cup goes on whatever the place */
            left = 0;
        }
#endif
        g_RoundInfo[0] = g->stage;
        g_RoundInfo[3] = sum;
        g_RoundInfo[2] = left;
        left -= sum;
        g_RoundInfo[4] = g->place;
        for (i = 0; i < 7; i++) {
            if (g_PlacePoints[i + 1] < left) {
                left = i;
                break;
            }
        }
        if (i >= 7) {
            left = -1;
        }
        g_RoundInfo[5] = left;
        if (g->mode == 0) {
            g_RoundInfo[1] = 0;
        } else {
            g_RoundInfo[1] = 1;
        }
    }
    return ret;
}
#else
INCLUDE_ASM("asm/nonmatchings/game", State_SetUpRace);
#endif
