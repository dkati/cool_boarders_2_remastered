/* for: bp comb free hp omt sbc1 sbc2 tm vs */
#if OVL_RIDER == 0
#define RA_BLOCKS g_Cameras
#define RA_BUFS g_DrawTableMemory
#else
#define RA_BLOCKS g_Cameras2
#define RA_BUFS g_DrawTableMemory2
#endif
#ifdef OVL_SBC1
#define RA_SPRAY_COL g_DarkSprayColour2
#else
#define RA_SPRAY_COL g_DarkSprayColour
#endif
#if defined(OVL_FREE) || defined(OVL_HP) || defined(OVL_OMT)
#define RA_SKY_COL g_BackColours2
#else
#define RA_SKY_COL g_BackColours
#endif
#if defined(OVL_SBC1)
#define RA_SKY_TURN g_SkyTurns2
#elif defined(OVL_SBC2)
#define RA_SKY_TURN g_SkyTurns3
#else
#define RA_SKY_TURN g_SkyTurns
#endif
#if defined(OVL_SBC1) || defined(OVL_SBC2)
#ifdef PORT
extern s32 port_cup_course(s32 contest, s32 n); /* port/cups.c */
#define RA_COURSE port_cup_course(g_SetupBlock.trickContest, g_SetupBlock.stage)
#else
#define RA_COURSE g_SetupBlock.stage
#endif
#else
#define RA_COURSE g_Race->course
#endif
#if defined(OVL_HP) || defined(OVL_VS)
#define RA_LIST 1
#else
#define RA_LIST 8
#endif
#ifdef OVL_VS
extern void *g_ScreenTableMemory, *g_ScreenTableMemoryB;
#endif
#if defined(OVL_COMB) || defined(OVL_VS)
extern s32 g_MatchRule, g_MatchWinner;
#endif
typedef struct {
    s16 a, el;
} SkyTurn;
extern CVECTOR RA_SPRAY_COL;       /* colour of the snow spray on course 6 */
extern void *RA_BLOCKS[RIDERS];       /* the riders' cameras */
#ifdef OVL_SBC2
extern RiderStart g_Racers[8];
#define RA_STARTS g_Racers
#else
extern RiderStart g_RiderStarts[];
#define RA_STARTS g_RiderStarts
#endif
extern void *RA_BUFS[VIEWS][2];   /* per view: two 0x20C0-byte buffers */
extern SkyColours RA_SKY_COL[]; /* per course: what the screen is cleared with, colour of the sky */
extern SkyTurn RA_SKY_TURN[]; /* per course: which way the sky is turned */
extern Rider *g_Riders[RIDERS];     /* the riders */
extern void *g_PiecesDrawn;
extern s16 g_BackCourse;
extern void *Heap_Alloc();
extern void *SnowSpray_Create();
extern void SnowSpray_Clear();
extern void Figure_Init();
#if defined(PORT) && defined(OVL_SBC1)
extern u8 *g_Animations2nd;
#define SNOWMAN_MOVES(i) -((i) == 0 && g_Animations2nd != NULL)
#elif defined(PORT) && defined(OVL_SBC2)
static s32 *g_RacerAnimations2nd; /* Course_Load2__sbc2.c */
#define SNOWMAN_MOVES(i) -((i) == 0 && g_RacerAnimations2nd != NULL)
#else
#define SNOWMAN_MOVES(i) 0
#endif

#ifdef NON_MATCHING
/* Allocate the race: the rider and its blocks and buffers, its list, the
   work area, then make the sky. 0 when memory runs out, else -1. */
s32 Race_Alloc(void) {
    s16 mode MAYBE_UNUSED = g_Race->rider;
    s16 course = RA_COURSE;
    CVECTOR col = RA_SPRAY_COL;
    Rider *r;
    s32 i;

    for (i = 0; i < RIDERS; i++) {
        g_Riders[i] = Heap_Alloc(sizeof(Rider));
        RA_BLOCKS[i] = Heap_Alloc(sizeof(Camera));
        if (g_Riders[i] == NULL || RA_BLOCKS[i] == NULL) {
            return 0;
        }
        r = g_Riders[i];
        r->spray = SnowSpray_Create(RA_LIST, g_Race->course == 6 ? &col : NULL);
        SnowSpray_Clear(g_Riders[i]->spray);
        g_Riders[i]->figure.items = RA_STARTS[i].parts;
        g_Riders[i]->figure.data = RA_STARTS[i].coords;
        g_Riders[i]->figure.params = RA_STARTS[i].params;
        r = g_Riders[i];
#if defined(OVL_SBC2)
        Figure_Init(&r->figure, &r->boardCoord, i == 0 ? mode + 1 : i == 1 ? 8 : 7, SNOWMAN_MOVES(i));
#elif defined(OVL_SBC1)
        Figure_Init(&r->figure, &r->boardCoord, i != 0, SNOWMAN_MOVES(i));
#else
        Figure_Init(&r->figure, &r->boardCoord, i != 0,
                        -((i == 0 ? mode : *(s16 *)((u8 *)g_Race + 0xA)) == 6));
#endif
    }
    for (i = 0; i < VIEWS; i++) {
        RA_BUFS[i][0] = Heap_Alloc(0x20C0);
        if (RA_BUFS[i][0] == NULL) {
            return 0;
        }
        RA_BUFS[i][1] = Heap_Alloc(0x20C0);
        if (RA_BUFS[i][1] == NULL) {
            return 0;
        }
    }
#ifdef OVL_VS
    g_ScreenTableMemory = Heap_Alloc(0x40);
    if (g_ScreenTableMemory == NULL) {
        return 0;
    }
    g_ScreenTableMemoryB = Heap_Alloc(0x40);
    if (g_ScreenTableMemoryB == NULL) {
        return 0;
    }
#endif
    g_PiecesDrawn = Heap_Alloc(0x50);
    if (g_PiecesDrawn == NULL) {
        return 0;
    }
    g_BackCourse = course;
    Sky_Create(RA_SKY_COL[course].r, RA_SKY_COL[course].g, RA_SKY_COL[course].b,
                    RA_SKY_TURN[course].a, RA_SKY_TURN[course].el);
#if defined(OVL_COMB) || defined(OVL_VS)
    g_MatchWinner = 0;
    g_MatchRule = *(s16 *)((u8 *)g_Race + 0x1C);
#endif
    return -1;
}
#else
INCLUDE_ASM(OVL_ASM_DIR, Race_Alloc);
#endif
#undef RA_BLOCKS
#undef RA_BUFS
#undef RA_SPRAY_COL
#undef RA_STRIPS
#undef RA_SKY_COL
#undef RA_SKY_TURN
#undef RA_COURSE
#undef RA_LIST
#undef SNOWMAN_MOVES
