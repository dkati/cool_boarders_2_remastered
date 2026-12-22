#ifndef GAME_H
#define GAME_H

/* Types and functions of the main program that the overlays use too */

#include "common.h"

/* Shared state passed from main() to every overlay entry */
typedef struct {
    s32 mode;    /* overlay/mode to run next (see docs/overlays.md) */
    s32 memory;  /* kept above the heap for a recorded run: its size, then its address */
    s32 file;    /* the first file of that mode; -1 on the first boot (INIT shows the warning, sets up files) */
    s32 files[13]; /* the others (files[8]: which demo or ghost) */
} GameState;

/* ---- the setup and records block at g_SetupBlock (saved on the memory card) ---- */

/* The 5 selections (rider, ...) kept in the game setup */
typedef struct {
    s16 v[5];
} Sel5;

/* A rider in the competition (0xA8 bytes, 8 of them in g_SetupBlock.rec): ShContestRider of
   src/ovl/shared.h */
typedef struct {
    s16 board;
    s16 score[2];               /* big air: of each run, -1 = not yet */
    char trickName[2][2][0x22]; /* 0x06 of each run, in two lines */
    s16 points;                 /* 0x8E for the place */
    s32 sum;                    /* 0x90 big air: points * 10; championship: time of the race */
    s16 places[10];             /* 0x94 in each stage, 0 = first, -1 = none */
} RiderRec;

/* One best score or time */
typedef struct {
    s32 value;
    u8 name[4];
    u8 style;    /* of the board */
    u8 type;
    u8 padA[2];  /* PC: 'R' and the rival who made it (port/rivals.c) */
} Record;

/* Records of one course (0xC0 bytes) */
typedef struct {
    s32 splits[3];        /* best time of each section */
    Record table[3][3];   /* 0x0C the 3 best times, trick points and totals */
    s32 trickPoints;      /* 0x78 the best trick, */
    char trickName[0x22]; /* 0x7C its name in two lines */
    char trickName2[0x22];
} CourseRecords;

/* Records of one big air (0x68 bytes) */
typedef struct {
    Record best[3];
    char trickName[0x22]; /* 0x24 of the best one */
    char trickName2[0x22];
} EventRecords;

/* A record of the board park */
typedef struct {
    u8 name[4];
    s16 grade;
    s16 made;    /* tricks */
    s16 missed;
    s16 padA;
    s32 time;
} ParkRecord;

/* How a player's two-player races ended, counted for each kind */
typedef struct {
    s32 wins[4]; /* for each kind of game (g_MatchRule) */
} VsCounts;

/* Analog calibration: two sticks (x/y centre, dead zone, range), then negCon */
typedef struct {
    u16 center[2];
    u16 dead;
    s16 range;
} StickCal;
typedef struct {
    u16 min;
    s16 range;
} TwistCal;

/* PC: a bit of ridersOpen. The trick contest won in mirror mode: every rider has gold clothes (port/own_clothes.c) */
#define GOLD_WON 0x100
/* The same: more than SKELETON_POINTS for a jump in big air. The skeleton suit for Boss */
#define SKELETON_WON 0x200
#define SKELETON_POINTS 2600

/* Game setup block at g_SetupBlock */
typedef struct {
    Sel5 sel[2];      /* 0x000 rider, board type (4 * style + type), jacket, trousers, board:
                         current [0] and saved [1]; with two players one for each */
    s16 course;       /* 0x014 0-9 races, 10-13 big air, 14 half pipe, 15 board park */
    s16 music;
    s32 mode;         /* 0x018 0 competition, 2 free style, 3 two players, 4 link cable, 5 big air,
                         6 big air contest, 7 half pipe, 8 board park */
    s16 rules;        /* 0x01C boost, time, trick, total */
    s16 handicap;
    s16 ghost;        /* 0x020 race against the ghost */
    s16 extraClothes; /* the code for them has been given */
    s16 hardMode;     /* 0x024 */
    s16 mirrorMode;
    s16 noRecords;    /* square four times on free style: no records */
    s16 stages;       /* 0x02A of the competition: 9, in hard mode 10 */
    u8 playerName[4]; /* 0x02C saved from here on (SaveBody.progress) */
    s16 trickDebugWon; /* 0x030 for hitting five spectators in a free run: switches for */
    s16 trickNamesWon; /* the debug display and the names of the tricks */
    s16 coursesOpen;  /* 0x034 how many, */
    s16 mirrorCoursesOpen; /* and in mirror mode */
    s16 ridersOpen;   /* 0x038 one bit each; PC: 0x80 the three rivals (port/rivals.c), GOLD_WON */
    s16 signBoards;   /* boards with a sign that have been won, one bit each style */
    s16 mirrorWon;    /* 0x03C the modes that may be chosen */
    s16 hardWon;
    s16 ownTimes;     /* 0x040 courses whose record is the player's, one bit each */
    s16 ownTricks;
    s16 ownTotals;
    s16 showTrickNames; /* 0x046 those two switches in use */
    s16 showTrickDebug;
    s16 ownBoardStyle; /* 0x04A the board from the board editor, -1 = none */
    s16 ownBoardType;
    s16 trickContest; /* 0x04E PC: the competition is won by trick points, without the big airs
                         (port/trick_contest.c); kept in the upper half of the saved hardMode */
    s32 stage;        /* 0x050 of the competition */
    s32 run;          /* of the contest */
    s32 place;        /* 0x058 in the competition, 0 = first */
    RiderRec rec[8];               /* 0x05C */
    CourseRecords courseRec[10];  /* 0x59C */
    EventRecords eventRec[3];     /* 0xD1C */
    Record pipeRec[3];             /* 0xE54 */
    s32 pipeTrickPoints;           /* 0xE78 */
    char pipeTrickName[0x22];      /* 0xE7C */
    char pipeTrickName2[0x22];     /* 0xE9E */
    ParkRecord parkRec[3];         /* 0xEC0 */
    s16 cdVolume;                  /* 0xEF0 volumes, also saved: CD audio, */
    s16 phraseVolume;              /* voices, */
    s16 effectVolume;
    s16 musicVolume;
    u16 phrasePitch;
    StickCal sticks[2];            /* 0xEFA settings of the analog controllers, saved */
    u16 twistCenter;               /* 0xF0A negCon: the twist's centre, */
    u16 twistDead;                 /* dead zone */
    s16 twistRange;                /* and range */
    TwistCal twistButtons;         /* 0xF10 negCon: buttons I, II, L */
    s32 vsCount1;                  /* 0xF14 two-player results (VsCounts_Add) */
    VsCounts vsResults1[2];
    s32 vsCount2;                  /* 0xF38 */
    VsCounts vsResults2[2];
} GameSetup; /* 0xF5C */
extern GameSetup g_SetupBlock;
#ifdef PORT
/* PC: a trick contest is saved apart from the race for time, in the same file "SAVE0": at 0x1000 this mark, the
   checksum of the championship (0xC4 bytes, ContestSave of src/ovl/sbc2.c) and the championship */
#define CHAMP_TRICK_AT 0x1000
#define CHAMP_TRICK_MARK 0x314B5254 /* "TRK1" */
#endif
#define g_Setup (&g_SetupBlock)

/* Sound data in the sound memory: [0] = effects, [1] = voices */
typedef struct {
    s16 id;
    s32 addr;
    s32 size;
    s32 *offsets;
    s32 count;
} SoundBank;
extern SoundBank g_SoundBanks[2];

/* The start of a recorded run, also in memory (a ghost or a replay) */
typedef struct {
    s32 active;      /* 0 = nothing has been recorded */
    s32 rule;
    s8 mirror;
    u8 course;
    s16 rider;
    s16 boardType;   /* 4 * style + type */
    s16 finish;      /* frame he was through */
} GhostInfo;

extern void File_InitTable(char **names, s32 count);
extern s32 Save_Load(void);
extern s32 State_GoMainMenu(GameState *state, s16 arg1);
extern s32 Image_LoadFile(char *name);  /* load a file into VRAM */
extern void *Heap_Alloc(u32 size);  /* heap alloc */
extern s32 Heap_Free(void *ptr);   /* heap free */

#endif /* GAME_H */
