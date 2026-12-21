/* The entry of a race overlay; RACE_ENTRY is its name. */
#if defined(OVL_SBC1) || defined(OVL_SBC2)
#define RACE_OPENING /* the opening mode (0) has a block of its own */
#define RACE_CHAMP ShContest
#else
#define RACE_CHAMP void /* not used there */
#endif
#if defined(OVL_FREE) || defined(OVL_HP) || defined(OVL_OMT) || defined(OVL_TM) || defined(OVL_SBC2)
#define RACE_SAVES   /* the memory card is checked at the end */
#endif
#if defined(OVL_COMB) || defined(OVL_VS)
#define RACE_NAMES g_DebugSwitches
#else
#define RACE_NAMES g_DebugSwitches2
#endif
#if OVL_RIDER == 0
#define RACE_RUN g_GhostRun
#else
#define RACE_RUN g_GhostRun2
#endif
#ifdef PORT
void port_rival_set(s32 player, s32 rival); /* port/rivals.c */
#endif

extern u8 *g_Progress;
extern s16 *RACE_NAMES;
extern RACE_CHAMP *g_Contest; /* the championship */
extern s32 *g_BestSplits;         /* best split times of the course */
extern ShRace *g_Race;
extern RunRecord *RACE_RUN;       /* the saved run to race against */
extern s32 g_SaveNeeded;              /* save data changed */
extern s16 g_RandomTunes[];            /* music of each course */
extern void SpuSetKey();
extern s32 DrawSync();
extern void Link_Close();
extern void Screen_SetSize();
extern void Sound_PlayEffectOn();
extern s32 Image_LoadTim();
extern s32 State_GoRace();
extern s32 State_GoRaceMenu();
extern s32 Race_Run();
#if defined(PORT) && defined(OVL_FREE)
#include "../port/endless.h"
extern void State_FreeFiles(u32 *h);
#endif
#if defined(PORT) && defined(RACE_OPENING)
extern s32 port_snow_ruins_trip(s32 on); /* port/platform.c, see to_snow_ruins.h */
extern char *g_ChampRaceLoadFiles[];
extern s32 File_LoadTo();
extern void State_FreeFiles(u32 *h);
#endif
#ifdef RACE_SAVES
extern void AutoSave_Run();
#endif
#ifdef RACE_OPENING
extern u8 Pack_Open(u8 *h);
#endif
#ifdef OVL_SBC2
extern s32 State_GoEnding();
extern s16 g_ChampFirstThree[];
#endif

/* Set the pointers into the setup block, run the race with its music and load
   the files of what comes next, by the mode and by how the race ended (2 next
   race, 3, 4 stop, 5 nothing to load, else back to the title).
   Returns the overlay to run next. */
s32 RACE_ENTRY(GameState *state) {
    u32 *head = 0;
    s32 demo = 0;
    s32 end, ret;
    s16 keep;

    Link_Close();
    g_Progress = (u8 *)g_SetupBlock.playerName;
    RACE_NAMES = &g_SetupBlock.showTrickNames;
    g_Race = (ShRace *)&g_SetupBlock;
    g_Contest = (RACE_CHAMP *)&g_SetupBlock.stage;
    g_BestSplits = (s32 *)&g_SetupBlock.courseRec[g_SetupBlock.course];
#if defined(OVL_SBC2)
    if (g_SetupBlock.stage == 0) {
        g_SaveNeeded = 0;
    }
#elif defined(RACE_SAVES)
    g_SaveNeeded = 0;
#endif
    SpuSetKey(0, 0x800000);
    if (g_SetupBlock.mode == 0) {
#ifdef RACE_OPENING
        head = FROM32(u32 *, state->files[4]);
        Pack_Open((u8 *)head);
#endif
        state->file = 0;
    }
    Screen_SetSize(320, 240);
    RACE_RUN = FROM32(RunRecord *, state->memory);
#ifdef OVL_FREE
    if (state->files[8] == 1 || state->files[8] < 0) {
        demo = state->files[8];
    }
#endif

    /* the race runs with its own music number */
    keep = g_SetupBlock.music;
    switch (g_SetupBlock.mode) {
    case 0:
    case 5:
        g_SetupBlock.music = 14;
        break;
    case 1:
        g_SetupBlock.music = g_RandomTunes[g_SetupBlock.course];
        break;
    case 2:
    case 3:
    case 4: /* chosen in the menu, 10 = none */
        g_SetupBlock.music = keep != 10 ? g_RandomTunes[keep] : 0;
#ifdef PORT /* the other discs' songs: port/killing_session.c. 100: this song and not one in its place */
        if (keep != 10) {
            g_SetupBlock.music = 100 + (keep >= 14 ? keep + 8 : g_RandomTunes[keep]);
        }
#endif
        break;
    case 7:
        g_SetupBlock.music = 15;
        break;
    case 8:
        g_SetupBlock.music = 20;
        break;
    default:
        g_SetupBlock.music = 0;
        break;
    }
#if defined(PORT) && defined(OVL_FREE)
    if (port_endless()) { /* all the songs one after the other, through the whole run */
        g_SetupBlock.music = 0;
    }
#endif
#ifdef OVL_FREE
    if (state->files[8] < 0) {
        g_SetupBlock.music = g_RandomTunes[g_SetupBlock.course];
    }
#endif
    end = Race_Run(state, demo);
    g_SetupBlock.music = keep;
#ifdef OVL_FREE
    if (demo == 1 || demo < 0) {
#ifdef PORT
        port_rival_set(0, 0);
#endif
        g_SetupBlock.sel[0].v[0] = 0;
        g_SetupBlock.sel[0].v[1] = 0;
        g_SetupBlock.sel[0].v[4] = 0;
        g_SetupBlock.course = 0;
    }
#endif

#if defined(PORT) && defined(RACE_OPENING)
    if (port_snow_ruins_trip(0)) {
        port_snow_ruins_trip(1); /* until the race there begins */
        g_SetupBlock.mode = 1;
        State_FreeFiles((u32 *)state);
        /* the pictures of the stage for the loading screen, which the jump before it would have loaded */
        head = FROM32(u32 *, 0x80195394 - 0xF000);
        File_LoadTo(g_ChampRaceLoadFiles[8], head);
        Image_LoadTim(head + head[3]);
        DrawSync(0);
        Image_LoadTim(head + head[4]);
        DrawSync(0);
        return State_GoRace(state, 2);
    }
#endif
#if defined(PORT) && defined(OVL_FREE)
    if (port_endless()) {
        if (port_endless_save(0)) { /* Gray */
            g_SaveNeeded = 1;
        }
        if (end == 3) { /* on to the next course */
            AutoSave_Run();
            g_SetupBlock.mode = 1; /* so that the files go */
            State_FreeFiles((u32 *)state);
            g_SetupBlock.mode = 2;
            g_SetupBlock.course = port_endless_course();
            return State_GoRace(state, 0);
        }
    }
#endif
    if (end < 2 || end > 5) {
        Link_Close();
        State_GoMainMenu(state, 1);
    } else if (end == 5) {
#ifdef OVL_SBC2
        State_GoEnding(state, g_ChampFirstThree);
        return 6;
#endif
    } else if (g_SetupBlock.mode == 0) {
        g_SetupBlock.mode = 1;
        Sound_PlayEffectOn(0xDC9, 0x800000, 12, 0xC0);
        if (head != 0) { /* the original always does this, also without a block */
            Image_LoadTim(FROM32(void *, head[3]));
            DrawSync(0);
            Image_LoadTim(FROM32(void *, head[4]));
            DrawSync(0);
        }
        State_FreeFiles((u32 *)state);
        return State_GoRace(state, 2);
    } else if (g_SetupBlock.mode == 1) {
        Sound_PlayEffectOn(0xDC9, 0x800000, 12, 0xC0);
        g_SetupBlock.mode = 0;
        g_SetupBlock.stage++;
        if (end == 2) {
            State_FreeFiles((u32 *)state);
            ret = State_GoRace(state, 1);
            state->file = 0;
            return ret;
        }
        State_GoRaceMenu(state, end == 4);
        return 6;
    } else {
        State_GoRaceMenu(state, 0);
    }
#ifdef RACE_SAVES
    AutoSave_Run();
#endif
    return 3;
}
#undef RACE_OPENING
#undef RACE_CHAMP
#undef RACE_SAVES
#undef RACE_NAMES
#undef RACE_RUN
