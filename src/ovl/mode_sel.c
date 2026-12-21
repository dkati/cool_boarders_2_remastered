#define OVL_MODE_SEL
#include "ovl/shared.h"
#define OVL_ASM_DIR "asm/ovl/mode_sel/nonmatchings/mode_sel"

/* The mode menu: the title, the choice of what to ride, the options, the records.
   Items: 0 competition, 1 big air, 2 half pipe, 3 free style, 4 board park,
   5 options; an item with two words is opened first: | 0x10 the left word, | 0x20
   the right one. | 0x8000 chosen, | 0x4000 back to the title */
extern s32 g_LinkState;         /* link cable: 1 leads, 2 follows, -1 broken */
extern u32 *g_NextPrim;        /* next free primitive */
extern u16 g_AutoSave;         /* save to the memory card without asking */
extern u8 g_LinkMyTitleState, g_LinkOtherTitleState; /* link cable: this side's state, the other's */
extern s16 g_NoPad2;         /* -1: no pad in port 2 */
extern s16 g_OptionsOpen;         /* the options are open */
typedef struct { u8 b[26]; } ModeSaved;
typedef struct { u8 b[10]; } ModeSaved2;
extern ModeSaved g_SavedProgress;   /* name and progress as they are on the card */
extern ModeSaved2 g_SavedVolumes;  /* and the volumes */
extern u32 *g_ScreenPictures[6][72]; /* the moving pictures of the items; 5: snow on the screen */
extern s16 g_ScreenPictureCounts[6];      /* pictures of each */
extern u16 g_Pad1Held, g_Pad1Repeated, g_Pad1Pressed, g_Pad2Pressed;
extern void *g_MenuPackets[2];
extern s16 g_MenuShowDebugText, g_MenuVSyncs;
extern int rand();
extern int strlen();
extern int sprintf();
extern s32 Memory_Compare();
extern void Sound_LoadFromMemory();   /* sound: load */
extern void Sound_PlayEffect();   /* sound: effect */
extern void Sound_PlayPhraseOn();   /* sound: voice */
extern void Sound_SetVolumes();   /* sound: volumes */
extern void Music_Play();   /* music: play */
extern void Music_Stop();   /* music: stop */
extern void *LoadScreen_ShowRandom(void);
extern void AutoSave_Stop(void);
extern void Link_Close();
extern s32 State_GoRaceMenu(GameState *state, s16 arg1);
#ifdef PORT
extern int port_picked_course(int take); /* port/platform.c: cb2pick.exe */
#endif
extern s32 State_GoBoardEditor(GameState *state);
s32 State_GoInit(GameState *state, s32 arg1);
extern s32 State_GoRace(GameState *state, s32 arg1);
extern void VsCounts_Clear(void);
extern s32 Image_Load(u16 *img);
extern s32 Image_LoadAt(u16 *img, s32 x, s32 y, s32 cx, s32 cy);
extern void GsDrawOt();
extern void GsSetWorkBase();
extern void FntFlush();
extern void GsSortClear();
extern void GsSwapDispBuff();
extern void GsClearOt();
#ifdef PORT
int port_skip_intro(void); /* port/disc.c */
int port_extra_clothes(void);
void port_rival_set(s32 player, s32 rival); /* port/rivals.c */
void port_other_board_set(s32 player, s32 on); /* port/killing_session.c */
#endif
void Movie_PlayNumber(s32 i);
void Menu_Init(DrawTable *ot);
void Menu_ReadPads(void);
extern s16 MenuLink_Exchange();
extern u8 MenuLink_OtherTag(void);
void *Menu_DrawTitleOrMark(DrawTable *ot, void *p);
void *Options_DrawAutoSave(DrawTable *ot, void *p, s16 sel);
void *Menu_DrawTopPicture(DrawTable *ot, void *p, s16 sel);
void *Options_DrawBigText(DrawTable *ot, void *p, char *text, s16 x, s16 y, u16 on);
void *Menu_DrawItems(DrawTable *ot, void *p, s16 sel);
void *Menu_DrawPadButton(DrawTable *ot, void *p, s32 x, s32 y, s16 button);
void Ranking_Run(s32 mark);
s16 MainMenu_Input(s16 state);
void MainMenu_BreakApart(DrawTable *ot);
void MainMenu_SetMode(s16 item, s16 word);
void *Title_DrawBackground(DrawTable *ot, void *p);
void MainMenu_EndFrame(DrawTable *ot);
void MainMenu_LoadPictures(u32 *file);
void *MainMenu_DrawItems(DrawTable *ot, void *p, s16 state);
void *MainMenu_DrawBar(DrawTable *ot, void *p, s16 state, s16 *at);
void *MainMenu_DrawCompetition(DrawTable *ot, void *p, s16 state);
void *MainMenu_DrawBigAir(DrawTable *ot, void *p, s16 state);
void *MainMenu_DrawHalfPipe(DrawTable *ot, void *p, s16 state);
void *MainMenu_DrawFreeStyle(DrawTable *ot, void *p, s16 state);
void *MainMenu_DrawWall(DrawTable *ot, void *p);
void *MainMenu_DrawBoardPark(DrawTable *ot, void *p, s16 state, s16 *at);
void *MainMenu_DrawOptions(DrawTable *ot, void *p, s16 state, s16 *at);
void *MainMenu_DrawBarParts(DrawTable *ot, void *p, s16 *at);
void *MainMenu_DrawBarPictures(DrawTable *ot, void *p, s16 state, s16 *at);
void *MainMenu_DrawLetter(DrawTable *ot, void *p, s16 letter, s16 x, s16 y, SVECTOR *turn);
void *MainMenu_DrawScreen(DrawTable *ot, void *p, s16 state);
void *MainMenu_DrawSnow(DrawTable *ot, void *p);
void *MainMenu_DrawHint(DrawTable *ot, void *p, s16 n, s16 state);
void MainMenu_LoadTimAt(u32 *tim, s16 x, s16 y, s16 cx, s16 cy);
s16 Options_Run(DrawTable *ot);
void *Options_Draw(DrawTable *ot, void *p, s16 sel);
void *Options_DrawSound(DrawTable *ot, void *p, s16 sel);
void *Options_DrawBoardEditor(DrawTable *ot, void *p, s16 sel);
void *Options_DrawRecords(DrawTable *ot, void *p, s16 sel);
s16 Options_Input(s16 sel);
void SoundOptions_Run(DrawTable *ot);
void RecordsMenu_Run(DrawTable *ot);
void NameEntry_Run(DrawTable *ot);
void *SoundOptions_DrawNames(DrawTable *ot, void *p, s16 sel);
void *SoundOptions_DrawValues(DrawTable *ot, void *p, s16 *value, s16 sel);
void *NameEntry_Draw(DrawTable *ot, void *p, u8 *name, s16 pos);
void *MainMenu_DrawText(DrawTable *ot, void *p, char *text, u16 x, u16 y);
#ifdef PORT
char *port_version_line(s32 n); /* port/version.c */
#endif
void *SaveCard_Update(DrawTable *ot, void *p, s16 *state);
void *Title_DrawPressButton(DrawTable *ot, void *p);
s32 CourseRecords_Browse(s32 closing, s32 course, s32 item, s32 *news);
void *CourseRecords_DrawBrowse(u_long *ot, void *p, s32 hit, s32 *st, s32 x, s32 y);
void BigAirRecords_Browse(s32 course, s32 mark);
void *BigAirRecords_DrawBrowse(u_long *ot, void *p, s32 hit, s32 *st, s32 x, s32 y);
void HalfPipeRecords_Browse(s32 mark);
void *HalfPipeRecords_DrawBrowse(u_long *ot, void *p, s32 hit, s32 *st, s32 x, s32 y);

#ifdef PORT
s32 port_other_menus(void); /* port/killing_session.c */
s32 port_american_menu(s32 x, s32 y, s32 w, s32 h, u16 *to); /* port/units.c */
void port_title_picture(u8 *image, s32 link);
#endif

#ifdef NON_MATCHING
/* A picture of this menu: page (with depth and blending), palette, corners in the
   page and on the screen */
typedef struct {
    s16 deep, abr, px, py, cx, cy;
    u8 u0, v0, u1, v1;
    s16 x0, y0, x1, y1;
} ModePic;

/* Draw it moved by (x, y) and grow pixels larger on each side, in list entry n */
static void *_pic(DrawTable *ot, void *p, const ModePic *c, s32 x, s32 y, s32 grow, s32 shade, s32 semi, s32 n) {
    POLY_FT4 *q = p;

    setlen(q, 9);
    setcode(q, semi ? 0x2E : 0x2C);
    q->tpage = GetTPage(c->deep, c->abr, c->px, c->py);
    q->clut = GetClut(c->cx, c->cy);
    q->r0 = q->g0 = q->b0 = shade;
    MENU_PIC(q, c->u0, c->v0, c->u1, c->v1, c->x0 + x - grow, c->y0 + y - grow, c->x1 + x + grow, c->y1 + y + grow);
    addPrim(&ot[GsGetActiveBuff()].org[n], q);
    return q + 1;
}

/* A picture as a sprite: its page follows as a primitive of its own */
static void *_sprite(DrawTable *ot, void *p, s32 deep, s32 px, s32 py, s32 cx, s32 cy, s32 u, s32 v,
                     s32 x, s32 y, s32 w, s32 h, s32 semi) {
    SPRT *s = p;
    DR_TPAGE *d = (DR_TPAGE *)(s + 1);
    u32 new_gpu = GetGraphType() == 1 || GetGraphType() == 2;

    setlen(s, 4);
    setcode(s, semi ? 0x66 : 0x64);
    s->r0 = s->g0 = s->b0 = 0x7F;
    s->clut = GetClut(cx, cy);
    s->u0 = u;
    s->v0 = v;
    s->x0 = x;
    s->y0 = y;
    s->w = w;
    s->h = h;
    addPrim(&ot[GsGetActiveBuff()].org[15], s);
    setlen(d, 1);
    d->code[0] = new_gpu ? 0xE1001000 | (GetTPage(deep, 0, px, py) & 0x27FF)
                         : 0xE1000400 | (GetTPage(deep, 0, px, py) & 0x9FF);
    addPrim(&ot[GsGetActiveBuff()].org[15], d);
    return d + 1;
}

/* Name, progress and volumes as they are now count as saved */
static void _set_saved(void) {
    g_SavedProgress = *(ModeSaved *)g_Setup->playerName;
    g_SavedVolumes = *(ModeSaved2 *)&g_SetupBlock.cdVolume;
}

static s32 _linked(void) {
    return g_LinkState == 1 || g_LinkState == 2;
}
#endif

#ifdef PORT
/* PC: COMPETITION has two rows, TIME and TRICK (a trick contest, trick_contest.h), each with NEW and LOAD: | 0x40
   is the row of TRICK. The words TIME and TRICK are put together from the menu's own yellow letters as they are in
   the video memory (CONTEST, MASTER and the 1 of 1P; K is R's stem and leg with the leg turned up as its arm), and
   put where the menu's pictures leave room, under each other, in the palette that all those words share */
#define COMP_TRICK 0x40
#define COMP_CUPS 0x80 /* the row of the cups (cups_menu.h) */
#define COMP_ENDLESS 0xC0 /* in the same row, on the right: port/endless.c */
#include "../port/endless.h"
static s32 _cups_run(DrawTable *ot);
s32 port_cup_start(s32 cup);
#define MENU_WORDS_X 0x380 /* where they are put */
#define MENU_WORDS_Y 0x120
#define MENU_WORD_W 64
#define MENU_WORD_H 20
#define MENU_WORDS 3
#define MENU_WORDS_CLUT_Y (MENU_WORDS_Y + MENU_WORDS * MENU_WORD_H) /* their own colours, at MENU_WORDS_X under them: */
#define ENDLESS_W 80 /* ENDLESS is wider: a picture of its own under the colours, so that the HD pictures of the others stay */
#define ENDLESS_Y (MENU_WORDS_CLUT_Y + 3)
#define MENU_WORDS_CLUT_X 0x310 /* those of the yellow words, made blue */
#define MENU_WORDS_CLUT_Y0 0x1C8
typedef struct {
    s16 x, y;       /* the word's place in the video memory: in 16 bit words, the first row */
    u8 w;           /* in points */
} MenuWordFrom;
static const MenuWordFrom s_word_from[3] = {
    {0x280 + 0xB8 / 4, 0x90, 72},   /* CONTEST */
    {0x200 + 0xA8 / 4, 0x1D0, 72},  /* MASTER */
    {0x240 + 0xD0 / 4, 0x130, 24},  /* 1P */
};
typedef struct {
    u8 from, y0, y1, x0, x1; /* rows and columns of the word, both ends in */
    s8 dy;                   /* moved down by */
    u8 up;                   /* turned upside down, in the colours of the top half */
    s8 dx;                   /* moved to the right by */
} MenuLetterPiece;
static const MenuLetterPiece s_pieces[] = {
    {0, 0, 4, 58, 70, 0, 0, 0}, {0, 5, 16, 61, 68, 0, 0, 0}, /* 0, 1: T */
    {2, 0, 16, 0, 7, 0, 0, 0},                           /* 2: I, the 1 */
    {1, 0, 16, 0, 15, 0, 0, 0},                          /* 3: M */
    {0, 0, 16, 42, 51, 0, 0, 0},                         /* 4: E */
    {1, 0, 16, 53, 64, 0, 0, 0},                         /* 5: R */
    {0, 0, 16, 0, 12, 0, 0, 0},                          /* 6: C */
    {1, 0, 16, 53, 58, 0, 0, 0}, {1, 9, 16, 57, 64, 0, 0, 0}, {1, 9, 16, 57, 64, -9, 1, 0}, /* 7, 8, 9: K */
    {0, 5, 16, 11, 21, 0, 0, 0}, {0, 5, 7, 11, 21, -3, 0, 0}, {0, 5, 6, 11, 21, -5, 0, 0}, /* 10, 11, 12: U, the O without its top */
    {2, 0, 16, 8, 19, 0, 0, 0},                          /* 13: P */
    {1, 0, 16, 27, 34, 0, 0, 0},                         /* 14: S */
    {0, 0, 16, 22, 34, 0, 0, 0},                         /* 15: N */
    {0, 0, 16, 42, 47, 0, 0, 0}, {0, 0, 16, 17, 22, 0, 0, 31}, /* 16, 17: D, E's stem and the O's right half */
    {0, 0, 16, 42, 46, 0, 0, 0}, {0, 11, 16, 42, 51, 0, 0, 0}, /* 18, 19: L, the E without its upper bars */
};
/* each letter: its first piece and how many */
static const u8 s_letters[MENU_WORDS + 1][8][2] = {
    {{0, 2}, {2, 1}, {3, 1}, {4, 1}},            /* TIME */
    {{0, 2}, {5, 1}, {2, 1}, {6, 1}, {7, 3}},    /* TRICK */
    {{6, 1}, {10, 3}, {13, 1}, {14, 1}},         /* CUPS */
    {{4, 1}, {15, 1}, {16, 2}, {18, 2}, {4, 1}, {14, 1}, {14, 1}}, /* ENDLESS */
};
static const u8 s_letter_count[MENU_WORDS + 1] = {4, 5, 4, 7};
static u16 s_word_points[3][17][18]; /* the menu's three words, as they are in the video memory */

/* Put word n together, wide points, into to: 4 bits a point */
static void _menu_word(s32 n, s32 wide, u16 *to) {
    static u8 out[MENU_WORD_H][ENDLESS_W];
    static const u8 up[16] = {0, 1, 2, 3, 4, 5, 6, 1, 3, 3, 7, 11, 12, 14, 14, 15}; /* bottom colours to top ones */
    const MenuLetterPiece *q;
    s32 k, i, x, y, left, right, c, at = 1;

    memset(out, 15, sizeof(out)); /* nothing */
    for (k = 0; k < s_letter_count[n]; k++) {
        q = &s_pieces[s_letters[n][k][0]];
        left = q->x0 + q->dx;
        right = 0;
        for (i = 0; i < s_letters[n][k][1]; i++) {
            left = q[i].x0 + q[i].dx < left ? q[i].x0 + q[i].dx : left;
        }
        for (i = 0; i < s_letters[n][k][1]; i++, q++) {
            for (y = q->y0; y <= q->y1; y++) {
                for (x = q->x0; x <= q->x1; x++) {
                    s32 sy = q->up ? q->y1 - (y - q->y0) : y, tx = at + x + q->dx - left;
                    c = s_word_points[q->from][sy][x / 4] >> (x % 4 * 4) & 15;
                    if (c != 15 && tx < wide) {
                        out[y + q->dy][tx] = q->up ? up[c] : c;
                    }
                }
            }
            right = q->x1 + q->dx - left > right ? q->x1 + q->dx - left : right;
        }
        at += right; /* the next one begins on its last column: the edges are shared */
    }
    for (y = 0; y < MENU_WORD_H; y++) { /* with a dark edge where a cut left a letter open */
        for (x = 0; x < wide; x++) {
            c = out[y][x];
            if (c == 15 && ((y > 0 && out[y - 1][x] < 15 && out[y - 1][x] != 11)
                            || (y < MENU_WORD_H - 1 && out[y + 1][x] < 15 && out[y + 1][x] != 11)
                            || (x > 0 && out[y][x - 1] < 15 && out[y][x - 1] != 11)
                            || (x < wide - 1 && out[y][x + 1] < 15 && out[y][x + 1] != 11))) {
                c = 11;
            }
            to[y * wide / 4 + x / 4] &= ~(15 << (x % 4 * 4));
            to[y * wide / 4 + x / 4] |= c << (x % 4 * 4);
        }
    }
}

/* Into the video memory, if it is not there (any more) */
static void _menu_upload(RECT *r, u16 *want, u16 *now) {
    s32 i;

    StoreImage(r, (u_long *)now);
    DrawSync(0);
    for (i = 0; i < r->w * r->h; i++) {
        if (now[i] != want[i]) {
            LoadImage(r, (u_long *)want);
            DrawSync(0);
            return;
        }
    }
}

/* PC: the paint on the wall: brush strokes under the words, and white paint and snow for the title that is chosen. Two
   texture pages (menu_paint.h) where the menu's pictures leave room, their colours under the first one */
#include "../port/menu_paint.h"
#define PAINT_X 0x300
#define PAINT_Y 0x100
#define PAINT_W 128 /* 16 bit words: two pages */
#define PAINT_H 192
void *port_kicker_room(s32 bytes); /* port/kickers.c: memory, zeros, never given back */

static void _menu_paint(void) {
    static u16 *want, *now;
    RECT r;
    u32 i;
    s32 k, at = 0;

    if (!want) {
        want = port_kicker_room(PAINT_W * PAINT_H * 2);
        now = port_kicker_room(PAINT_W * PAINT_H * 2);
        for (i = 0; i < sizeof(menu_paint_runs) / 2; i++) {
            for (k = menu_paint_runs[i] & 0xFFF; k >= 0; k--, at++) {
                want[at / 4] |= (menu_paint_runs[i] >> 12) << (at % 4 * 4);
            }
        }
        for (i = 0; i < 16; i++) {
            want[(PAINT_H - 1) * PAINT_W + i] = menu_paint_colours[i];
        }
    }
    r.x = PAINT_X, r.y = PAINT_Y, r.w = PAINT_W, r.h = PAINT_H;
    _menu_upload(&r, want, now);
}

/* A part of the American menu's pictures: from the video memory, or from their file when the Japanese ones are there */
static void _menu_part(RECT *r, u16 *to) {
    if (!port_other_menus() || !port_american_menu(r->x, r->y, r->w, r->h, to)) {
        StoreImage(r, (u_long *)to);
        DrawSync(0);
    }
}

static void _menu_words(void) {
    static u16 want[(MENU_WORDS * MENU_WORD_H + 1) * MENU_WORD_W / 4], now[(MENU_WORDS * MENU_WORD_H + 1) * MENU_WORD_W / 4]; /* + colours */
    static u16 want2[MENU_WORD_H * ENDLESS_W / 4], now2[MENU_WORD_H * ENDLESS_W / 4];
    static s32 made;
    u16 *colours = &want[MENU_WORDS * MENU_WORD_H * MENU_WORD_W / 4];
    RECT r;
    s32 n, i, x, y;

    if (!made) {
        r.x = MENU_WORDS_CLUT_X, r.y = MENU_WORDS_CLUT_Y0, r.w = 16, r.h = 1;
        _menu_part(&r, colours);
        for (i = 0; i < 16; i++) { /* yellow to blue: red and blue change places, less green */
            u16 c = colours[i];
            s32 red = c & 31, green = c >> 5 & 31, blue = c >> 10 & 31;
            if (c & 0x7FFF) {
                colours[i] = (c & 0x8000) | (red << 10) | (green * 3 / 4 << 5) | (blue * 2 / 3);
            }
        }
        for (i = 0; i < 3; i++) { /* rows of 18 words, however wide the word is */
            static u16 rows[17 * 18];
            r.x = s_word_from[i].x, r.y = s_word_from[i].y, r.w = s_word_from[i].w / 4, r.h = 17;
            _menu_part(&r, rows);
            for (y = 0; y < 17; y++) {
                for (x = 0; x < r.w; x++) {
                    s_word_points[i][y][x] = rows[y * r.w + x];
                }
            }
        }
        for (n = 0; n < MENU_WORDS; n++) {
            _menu_word(n, MENU_WORD_W, &want[n * MENU_WORD_H * MENU_WORD_W / 4]);
        }
        _menu_word(MENU_WORDS, ENDLESS_W, want2);
        made = 1;
    }
    r.x = MENU_WORDS_X, r.y = MENU_WORDS_Y, r.w = MENU_WORD_W / 4, r.h = MENU_WORDS * MENU_WORD_H + 1;
    _menu_upload(&r, want, now);
    r.y = ENDLESS_Y, r.w = ENDLESS_W / 4, r.h = MENU_WORD_H;
    _menu_upload(&r, want2, now2);
}
#endif

#ifdef NON_MATCHING
/* state: file the moving pictures, files[0] the menu's pictures, files[1] those with
   the link cable, files[3], files[4] sounds. Returns the next part of the game */
s16 ovl_mode_sel_entry(GameState *state) {
    DrawTable ot[2];
    RECT area;
    s16 card = 0;      /* the memory card (SaveCard_Update); -1 has loaded */
    s32 asked = 0;
    s32 link_picture = 0;
#ifdef PORT
    s32 cup = -1;      /* chosen on the cups' screen */
#endif
    s16 item;
    s32 how;           /* 1 go, 2 link cable, 3 the demonstrations, -1 nobody plays */
    s32 i, r;
    void *image;

    Sound_LoadFromMemory(FROM32(void *, state->files[3]), 2, FROM32(void *, state->files[4]), 3);
    Heap_Free(FROM32(void *, state->files[3]));
    Heap_Free(FROM32(void *, state->files[4]));
#ifdef PORT
    if (!port_skip_intro()) /* cb2.ini */
#endif
    Movie_PlayNumber(0); /* the opening movie */
    SetDispMask(0);
    Menu_Init(ot);
    MainMenu_LoadPictures(FROM32(u32 *, state->file));
    g_Setup->stages = 9;
    image = LoadScreen_ShowRandom();
    _set_saved();
    for (i = 0; i < 2; i++) {
        g_Setup->sel[i].v[0] = 0;
#ifdef PORT
        port_rival_set(i, 0);
        port_other_board_set(i, 0);
#endif
        g_Setup->sel[i].v[1] = 0;
        g_Setup->sel[i].v[2] = i;
        g_Setup->sel[i].v[3] = i;
        g_Setup->sel[i].v[4] = 0;
    }
    g_Setup->course = 0;
    g_Setup->music = 0;
    g_Setup->mode = 0;
    g_Setup->hardMode = 0;
    g_Setup->mirrorMode = 0;
    g_Setup->noRecords = 0;
#ifdef PORT
    g_Setup->trickContest = 0;
    cup = -1;
    port_endless_set(0);
    if (port_extra_clothes()) { /* cb2.ini */
        g_Setup->extraClothes = 1;
    }
#endif

    do {
        how = 0;
        item = 0;
        Sound_PlayPhraseOn(0x20000, 0);
        g_LinkMyTitleState = 0;
        g_LinkOtherTitleState = 0;
#ifdef PORT
        port_title_picture(FROM32(u8 *, state->files[0]), 0);
#endif
        Image_Load(FROM32(u16 *, state->files[0]));
        area.x = 0;
        area.y = 0;
        area.w = 0x140;
        area.h = 0x200;
        ClearImage(&area, 0, 0, 0);
        DrawSync(0);
        g_NextPrim = Title_DrawBackground(ot, g_NextPrim);
        MainMenu_EndFrame(ot);
        SetDispMask(1);

        for (i = 0;;) { /* the title */
            if (_linked()) {
                if (!link_picture) {
                    link_picture = 1;
#ifdef PORT
                    port_title_picture(FROM32(u8 *, state->files[1]), 1);
#endif
                    Image_Load(FROM32(u16 *, state->files[1]));
                    DrawSync(0);
                    VsCounts_Clear();
                }
            } else if (link_picture) {
                link_picture = 0;
#ifdef PORT
                port_title_picture(FROM32(u8 *, state->files[0]), 0);
#endif
                Image_Load(FROM32(u16 *, state->files[0]));
                DrawSync(0);
            }
            g_NextPrim = Title_DrawPressButton(ot, Title_DrawBackground(ot, g_NextPrim));
            MainMenu_EndFrame(ot);
#ifdef PORT
            if (port_picked_course(0) >= 0) { /* cb2pick.exe: no title */
                g_LinkMyTitleState = 1;
                break;
            }
#endif
            if (!_linked() && ++i >= 601) {
                how = -1;
                break;
            }
            if (g_Pad1Pressed & 0x840) {
                Sound_PlayPhraseOn(0x20000, 1);
                g_LinkMyTitleState = 1;
                break;
            }
            if (g_LinkOtherTitleState == 1) {
                g_LinkMyTitleState = 1;
                break;
            }
        }
        if (how == -1) {
            break;
        }
        if (_linked()) {
            for (i = 0; i < 15; i++) { /* until the other side has started too */
                g_NextPrim = Title_DrawBackground(ot, g_NextPrim);
                MainMenu_EndFrame(ot);
                if (g_LinkOtherTitleState == 1 && g_LinkMyTitleState == 1) {
                    break;
                }
            }
            how = 2;
            break;
        }

        Music_Play(2, 2);
        g_LinkMyTitleState = 0xFF;
        g_LinkOtherTitleState = 0xFF;
        Link_Close();
        for (;;) { /* the menu */
            if (card != 0) {
                g_NextPrim = SaveCard_Update(ot, g_NextPrim, &card);
            }
            g_NextPrim = MainMenu_DrawBar(ot, g_NextPrim, item, 0);
            g_NextPrim = MainMenu_DrawItems(ot, g_NextPrim, item);
#ifdef PORT /* bottom left: the version, and that of the HD pictures */
            for (i = 0; i < 2; i++) {
                char *line = port_version_line(i);

                if (line != NULL) {
                    g_NextPrim = MainMenu_DrawText(ot, g_NextPrim, line, 6, port_version_line(1) == NULL ? 0xE2 : 0xD6 + i * 0xC);
                }
            }
#endif
            MainMenu_EndFrame(ot);
            if (card < 0) {
                how = 1;
                break;
            }
            if (card > 0) {
                continue;
            }
#ifdef PORT
            if (port_picked_course(0) >= 0 && card == 0) { /* cb2pick.exe: free style (port/platform.c) */
                item = 0x8000 | 0x10 | 3;
            } else
#endif
            item = MainMenu_Input(item);
            if (item & 0x8000) {
#ifdef PORT
                if ((item & 0xF) == 0 && (item & COMP_ENDLESS) == COMP_ENDLESS) {
                    port_endless_set(1);
                } else if ((item & 0xF) == 0 && (item & COMP_CUPS)) {
                    if (cup < 0) {
                        cup = _cups_run(ot);
                        if (cup < 0) {
                            item &= 0xFF;
                            continue;
                        }
                    }
                    g_Setup->trickContest = port_cup_start(cup);
                    g_Setup->stages = 5;
                } else if ((item & 0xF) == 0 && (item & 0x30)) { /* the competition: for time or for trick points */
                    g_Setup->trickContest = (item & COMP_TRICK) != 0; /* the bit stays: after an auto save this is
                                                                        passed again */
                }
#endif
                if ((item & 0xBF) == 0x20) { /* go on with the saved competition */
                    card = 5;
                    item &= 0xF;
                    continue;
                }
                if ((item & 0xF) == 5) {
                    r = Options_Run(ot);
                    how = r == 1 ? 0 : r == 2 ? 3 : r; /* PC: 4 the memory card has been cleared */
                    item &= 0xF;
                    if (how != 0) {
                        break;
                    }
                    continue;
                }
                if (g_AutoSave != 0 && !asked) { /* save first */
                    card = 2;
                    item = (item & 0xFF) | 0x8000;
                    asked = 1;
                    continue;
                }
                how = 1;
                break;
            }
            if (item & 0x4000) {
                break;
            }
        }
        Music_Stop();
    } while (how == 0);

    Heap_Free(FROM32(void *, state->file));
    Heap_Free(FROM32(void *, state->files[0]));
    Heap_Free(FROM32(void *, state->files[1]));
#ifdef PORT
    if (how == 4) { /* as when the game is started: nothing won, the first records, a new save */
        r = State_GoInit(state, 1);
    } else
#else
    if (how == 3) {
        r = State_GoBoardEditor(state);
    } else
#endif
    if (how == 2) {
        g_Setup->mode = 4;
        g_Setup->course = 0;
        g_Setup->extraClothes = 0;
        State_GoRaceMenu(state, 2);
        r = 3;
    } else if (how == -1) {
        g_Setup->mode = 2;
        State_GoRace(state, 2);
        r = 3;
    } else {
        MainMenu_SetMode(item & 0xF, (item & 0x30) >> 4);
#ifdef PORT
        if (port_endless()) { /* a free ride that goes on and on */
            g_Setup->mode = 2;
        }
#endif
#ifdef PORT
        if (port_picked_course(0) >= 0 && g_Setup->mode == 2) {
            g_Setup->course = port_picked_course(1);
        }
#endif
#ifdef PORT
        if (g_Setup->mode == 0 && g_Setup->stage == 0 && cup < 0) {
#else
        if (g_Setup->mode == 0 && g_Setup->stage == 0) {
#endif
            Movie_PlayNumber(1); /* a new competition */
        } else {
            Image_LoadAt(image, 0x300, 0x1FF, 0x360, 0);
            MainMenu_BreakApart(ot);
        }
        if (g_Setup->mode == 6) {
            State_GoRace(state, 0);
            r = 6;
        } else {
            r = State_GoRaceMenu(state, 2);
        }
        if (g_Setup->mode == 0) {
            r = g_Setup->stage != 0 ? 6 : 3;
#ifdef PORT
            if (cup >= 0) {
                r = 6;
            }
#endif
        }
    }
    DrawSync(0);
    return r;
}
#else
INCLUDE_ASM(OVL_ASM_DIR, ovl_mode_sel_entry);
#endif

#ifdef NON_MATCHING
static void _cheer(void) {
    Sound_PlayPhraseOn(0x20000, rand() % 2 + 15);
}
#endif

#ifdef NON_MATCHING
/* A frame's buttons in the menu. Returns the new state. Held with the choice,
   buttons 4 and 8 switch on what has been won (hard and mirror mode) */
s16 MainMenu_Input(s16 state) {
    static const u8 up[6] = {4, 3, 1, 0, 2, 2};
    static const u8 down[6] = {3, 2, 4, 1, 0, 0};
    s32 press = g_Pad1Pressed;
    s32 held = g_Pad1Held;
    s32 heard = 0;

    if (state & 0x8000) {
        return state;
    }
    if (press & 0x840) {
        state |= state == 0 || state == 1 || state == 3 ? 0x10 : 0x8000;
        if (state & 0x8000) {
#ifdef PORT /* (a cup is as it is) */
            if ((state & 0x9F) == 0x10) {
#else
            if ((state & 0x1F) == 0x10) {
#endif
                if (g_Setup->hardWon != 0 && (held & 4)) {
                    g_Setup->hardMode = 1;
                    g_Setup->stages = 10;
                    _cheer();
                    heard = 1;
                } else if (g_Setup->mirrorWon != 0 && (held & 8)) {
                    g_Setup->mirrorMode = 1;
                    _cheer();
                    heard = 1;
                }
            } else if ((state & 0x30) && (state & 0xF) == 3) {
                if (g_Setup->mirrorWon != 0 && (held & 8)) {
                    g_Setup->mirrorMode = 1;
                    if (!heard) {
                        _cheer();
                        heard = 1;
                    }
                }
            }
        }
        if ((state & 0xF) == 3 && (state & 0x20) && g_NoPad2 != 0) { /* no second pad */
            Sound_PlayEffect(6, 0x7F);
            state &= 0x7FFF;
            heard = 1;
        }
        if (!heard) {
            Sound_PlayEffect(4, 0x7F);
        }
    } else if (press & 0x30) {
        state = state & 0xF0 ? state & 0xF : state | 0x4000;
        Sound_PlayEffect(5, 0x7F);
    } else if (press & 0x5000) {
#ifdef PORT
        if ((state & 0xF) == 0 && (state & 0x30)) { /* the competition: the other row */
            static const u8 rows[3] = {0, COMP_TRICK, COMP_CUPS};
            s32 row = state & COMP_CUPS ? 2 : state & COMP_TRICK ? 1 : 0;

            row = (row + (press & 0x1000 ? 2 : 1)) % 3;
            state = (state & ~(COMP_TRICK | COMP_CUPS)) | rows[row];
            if (row == 2) { /* it has no LOAD */
                state = (state & ~0x30) | 0x10;
            }
            Sound_PlayEffect(3, 0x7F);
        }
#endif
        if (state < 6) {
            state = press & 0x1000 ? up[state] : down[state];
            Sound_PlayEffect(0, 0x7F);
        }
    } else if (!(state & 0xF0)) {
        if ((press & 0xA000) && (state == 4 || state == 5)) {
            state = 9 - state;
            Sound_PlayEffect(0, 0x7F);
        }
    } else {
#ifdef PORT /* the competition's row stays */
#define KEEP 0x4F
        if (state & COMP_CUPS) { /* its two words are not NEW and LOAD */
            if (press & 0xA000) {
                state ^= COMP_ENDLESS ^ COMP_CUPS;
                Sound_PlayEffect(3, 0x7F);
            }
            press &= ~0xA000;
        }
#else
#define KEEP 0xF
#endif
        if (press & 0x8000) {
            state = (state & KEEP) | (state & 0x10 ? 0x20 : 0x10);
            Sound_PlayEffect(3, 0x7F);
        }
        if (press & 0x2000) {
            state = (state & KEEP) | (state & 0x10 ? 0x20 : 0x10);
            Sound_PlayEffect(3, 0x7F);
        }
#undef KEEP
    }
    return state;
}
#else
INCLUDE_ASM(OVL_ASM_DIR, MainMenu_Input);
#endif

#ifdef NON_MATCHING
/* The end of the menu: its picture breaks into pieces that fall off the loading
   picture, the bar with the last two items drops out below */
#ifdef PORT
void port_hold(s32 on); /* port/platform.c */
#endif
void MainMenu_BreakApart(DrawTable *ot) {
    s16 at[4] = {0, 0, 0, 0};
    s16 cx[9][7], cy[9][7];       /* the corners of the pieces */
    s16 x[48], y[48], vx[48], vy[48];
    s32 buf = GsGetActiveBuff();
    s32 i, j, n, r, t, left;
    RECT area;
    POLY_FT4 *q;

    area.x = 0;
    area.y = buf ? 0x100 : 0;
    area.w = 0x140;
    area.h = 0x100;
#ifdef PORT /* the menu without its bar, drawn only to be cut into pieces, is not shown for a frame */
    port_hold(1);
#endif
    GsClearOt(0, 0, &ot[buf]);
    GsSetWorkBase(g_MenuPackets[buf]);
    g_NextPrim = MainMenu_DrawItems(ot, g_NextPrim, 7);
    DrawSync(0);
    GsSortClear(0, 0, 0, &ot[buf]);
    GsDrawOt(&ot[buf]);
    MoveImage(&area, 0x140, 0);
    DrawSync(0);
    GsClearOt(0, 0, &ot[buf]);
    GsSetWorkBase(g_MenuPackets[buf]);
    for (i = 0; i < 9; i++) {
        for (j = 0; j < 7; j++) {
            cx[i][j] = i == 0 ? 0 : i == 8 ? 0x140 : rand() % 40 + 20 + (i - 1) * 40;
            cy[i][j] = j == 0 ? 0 : j == 6 ? 0xF0 : rand() % 40 + 20 + (j - 1) * 40;
        }
    }
    for (n = 0; n < 48; n++) {
        y[n] = vy[n] = -(rand() % 16);
        r = rand() % 24;
        x[n] = vx[n] = n < 24 ? -r : r;
    }
    for (t = 1;; t++) {
        buf = GsGetActiveBuff();
        for (i = 0; i < 8; i++) {
            for (j = 0; j < 6; j++) {
                n = i * 4 + j; /* (* 6 was meant: some pieces fly together) */
                q = (POLY_FT4 *)g_NextPrim;
                g_NextPrim = (u32 *)(q + 1);
                setlen(q, 9);
                setcode(q, 0x2C);
                q->r0 = q->g0 = q->b0 = 0x7F;
                left = (cx[i][j] < cx[i][j + 1] ? cx[i][j] : cx[i][j + 1]) / 64 * 64;
                q->tpage = GetTPage(2, 0, left + 0x140, 0);
                q->u0 = cx[i][j] - left;
                q->v0 = cy[i][j];
                q->u1 = cx[i + 1][j] - left;
                q->v1 = cy[i + 1][j];
                q->u2 = cx[i][j + 1] - left;
                q->v2 = cy[i][j + 1];
                q->u3 = cx[i + 1][j + 1] - left;
                q->v3 = cy[i + 1][j + 1];
                q->x0 = cx[i][j] + x[n] - 0xA0;
                q->y0 = cy[i][j] + y[n] - 0x78;
                q->x1 = cx[i + 1][j] + x[n] - 0xA0;
                q->y1 = cy[i + 1][j] + y[n] - 0x78;
                q->x2 = cx[i][j + 1] + x[n] - 0xA0;
                q->y2 = cy[i][j + 1] + y[n] - 0x78;
                q->x3 = cx[i + 1][j + 1] + x[n] - 0xA0;
                q->y3 = cy[i + 1][j + 1] + y[n] - 0x78;
                addPrim(&ot[buf].org[14], q);
            }
        }
        g_NextPrim = MainMenu_DrawBar(ot, g_NextPrim, 7, at);
        g_NextPrim = Title_DrawBackground(ot, g_NextPrim);
        MainMenu_EndFrame(ot);
#ifdef PORT /* the first swap shows the buffer with the copy, before the pieces are in it */
        if (t == 2) {
            port_hold(0);
        }
#endif
        at[1] += 4;
        if (at[1] == 0x78) {
            return;
        }
        for (n = 0; n < 48; n++) {
            vy[n] += (t / 4) * (t / 4) / 2;
            y[n] += vy[n];
            if (y[n] > 0x140) {
                y[n] = 0x140;
            }
            x[n] += vx[n];
        }
    }
}
#else
INCLUDE_ASM(OVL_ASM_DIR, MainMenu_BreakApart);
#endif

#ifdef NON_MATCHING
/* Set the game up for the chosen item and word (1 left, 2 right) */
void MainMenu_SetMode(s16 item, s16 word) {
    switch (item) {
    case 0:
        g_Setup->mode = 0;
        if (word == 1) { /* from the first course */
            g_Setup->course = 0;
        }
        break;
    case 1:
        g_Setup->mode = word == 1 ? 5 : 6;
        g_Setup->course = word == 1 ? 10 : 13;
        break;
    case 2:
        g_Setup->mode = 7;
        g_Setup->course = 14;
        break;
    case 3:
        if (word == 1) {
            g_Setup->mode = 2;
        } else if (word == 2) {
            g_Setup->mode = 3;
            g_Setup->sel[0].v[2] = 0;
            g_Setup->sel[0].v[3] = 0;
            g_Setup->sel[1].v[2] = 1;
            g_Setup->sel[1].v[3] = 1;
        } else {
            g_Setup->mode = 4;
        }
        g_Setup->course = 0;
        break;
    case 4:
        g_Setup->course = 15;
        g_Setup->mode = 8;
        break;
    }
}
#else
INCLUDE_ASM(OVL_ASM_DIR, MainMenu_SetMode);
#endif

#ifdef NON_MATCHING
/* The picture behind everything, in two halves */
void *Title_DrawBackground(DrawTable *ot, void *p) {
    p = _sprite(ot, p, 1, 0x340, 0, 0x300, 0x1FF, 0x40, 0, -0xA0, -0x78, 0xA0, 0xF0, 0);
    return _sprite(ot, p, 1, 0x380, 0, 0x300, 0x1FF, 0x60, 0, 0, -0x78, 0xA0, 0xF0, 0);
}
#else
INCLUDE_ASM(OVL_ASM_DIR, Title_DrawBackground);
#endif

#ifdef NON_MATCHING
/* Another picture behind everything, in two parts (not used) */
void *Title_DrawBackground2(DrawTable *ot, void *p) {
    static const ModePic t[2] = {
        {1, 0, 0x3C0, 0, 0x300, 0x1FE, 0, 0, 0x77, 0xEF, -0xA0, -0x78, -0x28, 0x78},
        {1, 0, 0x340, 0, 0x300, 0x1FF, 0, 0, 0xC7, 0xEF, -0x28, -0x78, 0xA0, 0x78},
    };

    p = _pic(ot, p, &t[0], 0, 0, 0, 0x7F, 0, 15);
    return _pic(ot, p, &t[1], 0, 0, 0, 0x7F, 0, 15);
}
#else
INCLUDE_ASM(OVL_ASM_DIR, Title_DrawBackground2);
#endif

#include "ovl/shared/Menu_Init.c"

#ifdef NON_MATCHING
/* The end of a frame: read the pads, show the picture, start the next one; tell the
   other side of the link cable the state */
void MainMenu_EndFrame(DrawTable *ot) {
    s32 buf = GsGetActiveBuff();

    Menu_ReadPads();
    if (g_MenuShowDebugText != 0) {
        FntFlush(-1);
    }
    DrawSync(0);
    VSync(g_MenuVSyncs);
    GsSwapDispBuff();
    GsSortClear(0, 0, 0, &ot[buf]);
    GsDrawOt(&ot[buf]);
    buf = GsGetActiveBuff();
    GsClearOt(0, 0, &ot[buf]);
    GsSetWorkBase(g_MenuPackets[buf]);
    if (g_LinkOtherTitleState != 0xFF) {
        if (g_LinkState == -1) {
            g_LinkMyTitleState = 0xFF;
            MenuLink_Exchange(0, g_Setup->sel[0].v, g_Setup->sel[1].v, 0xFF);
            Link_Close();
            return;
        }
        MenuLink_Exchange(0, g_Setup->sel[0].v, g_Setup->sel[1].v, g_LinkMyTitleState);
        g_LinkOtherTitleState = MenuLink_OtherTag();
    }
}
#else
INCLUDE_ASM(OVL_ASM_DIR, MainMenu_EndFrame);
#endif

#include "ovl/shared/Menu_ReadPads.c"

/* The four codes of the menu are not in the PC game; only the PS1's file has them */
INCLUDE_ASM(OVL_ASM_DIR, Cheat_AllCourses);
INCLUDE_ASM(OVL_ASM_DIR, Cheat_ExtraClothes);
INCLUDE_ASM(OVL_ASM_DIR, Cheat_MirrorMode);
INCLUDE_ASM(OVL_ASM_DIR, Cheat_FreeStyleSquare);

#ifdef NON_MATCHING
/* Find the pictures of the six moving pictures in their file and load the first */
void MainMenu_LoadPictures(u32 *file) {
    static const struct { s16 first, count; } part[6] = {{1, 27}, {28, 27}, {90, 72}, {55, 35}, {162, 50}, {212, 3}};
    s32 i, k;

    for (i = 0; i < 6; i++) {
        for (k = 0; k < part[i].count; k++) {
            g_ScreenPictures[i][k] = file + file[part[i].first + k];
        }
        g_ScreenPictureCounts[i] = part[i].count;
    }
    MainMenu_LoadTimAt(g_ScreenPictures[0][0], 0, 0, 0, 0);
}
#else
INCLUDE_ASM(OVL_ASM_DIR, MainMenu_LoadPictures);
#endif

extern s16 g_LastItem;         /* the item of the last frame */
extern s16 g_RunningNameX;         /* place of the running name */

#ifdef NON_MATCHING
/* The words, the screen and the running name of the item. state 6: dark, 7: none
   chosen */
void *MainMenu_DrawItems(DrawTable *ot, void *p, s16 state) {
#ifdef PORT
    static const char *const names[2][6] = {
        {"COMPETITION", "BIG AIR", "HALF PIPE", "FREE STYLE", "BOARD PARK", "OPTIONS"},
        {"SNOWBOARDING COMBINED", "ONE MAKE JUMP", "HALF PIPE", "FREE RIDE", "BOARD PARK", "OPTION"},
    };
    const char *const *name = names[port_other_menus()];
#else
    static const char *const name[6] = {"COMPETITION", "BIG AIR", "HALF PIPE", "FREE STYLE", "BOARD PARK", "OPTIONS"};
#endif
    SVECTOR turn;
    s32 item = state & 0xF;
    s32 n = 0;
    s32 i;

    turn.vx = 0;
    turn.vy = 0;
    turn.vz = -0x15C;
    if (g_LastItem != item) {
        g_RunningNameX = 0xE4;
        g_LastItem = item;
    }
    if (item < 6) {
        n = strlen(name[item]);
    }
#ifdef PORT
    _menu_paint();
#endif
    p = MainMenu_DrawCompetition(ot, p, state);
    p = MainMenu_DrawBigAir(ot, p, state);
    p = MainMenu_DrawHalfPipe(ot, p, state);
    p = MainMenu_DrawFreeStyle(ot, p, state);
    p = MainMenu_DrawWall(ot, p);
    if (item < 6) {
        p = MainMenu_DrawScreen(ot, p, state);
    }
    for (i = 0; i < n; i++) {
        if (name[item][i] != ' ') {
            p = MainMenu_DrawLetter(ot, p, name[item][i] - 'A', -8, g_RunningNameX + i * 0x18, &turn);
        }
    }
    g_RunningNameX -= 2;
    if (g_RunningNameX < 0xAA - n * 0x18) {
        g_RunningNameX = 0xE4;
    }
    return p;
}
#else
INCLUDE_ASM(OVL_ASM_DIR, MainMenu_DrawItems);
#endif

#ifdef NON_MATCHING
/* The bar below with the last two items, moved by at (0: not) */
void *MainMenu_DrawBar(DrawTable *ot, void *p, s16 state, s16 *at) {
    p = MainMenu_DrawBarParts(ot, p, at);
    p = MainMenu_DrawBarPictures(ot, p, state, at);
    p = MainMenu_DrawBoardPark(ot, p, state, at);
    return MainMenu_DrawOptions(ot, p, state, at);
}
#else
INCLUDE_ASM(OVL_ASM_DIR, MainMenu_DrawBar);
#endif

extern s16 g_CompetitionLast, g_CompetitionStep, g_CompetitionWordSteps[2]; /* competition: last state, steps of the jumps */
extern s16 g_BigAirLast, g_BigAirStep, g_BigAirWordSteps[2]; /* big air */
extern s16 g_HalfPipeLast, g_HalfPipeStep;                /* half pipe */
extern s16 g_FreeStyleLast, g_FreeStyleSteps[2], g_FreeStyleRightStep; /* free style */
extern s16 g_BoardParkLast, g_BoardParkStep;                /* board park */
extern s16 g_OptionsLast, g_OptionsStep;                /* options */

#ifdef NON_MATCHING
static const s16 s_grow[7] = {0, 32, 48, 32, 20, 12, 8};

/* An item that has just been chosen jumps forward and stays a little larger */
static s32 _jump_item(s32 on, s32 was, s16 *step) {
    if (!on || !was) {
        *step = 0;
    } else if (++*step >= 7) {
        *step = 6;
    }
    return s_grow[*step];
}

/* The same for one of its words (bit 0x10 or 0x20); the other one shrinks back */
static s32 _jump_word(s32 item_step, s32 state, s32 was, s32 bit, s16 *step) {
    if (item_step == 0 || !(state & 0xF0)) {
        *step = 0;
    } else {
        if (state == was) {
            ++*step;
        } else {
            *step = (was & (bit ^ 0x30)) || !(was & 0xF0) ? 7 : 0;
        }
        if (*step >= 14) {
            *step = state & bit ? 13 : 0;
        }
        if (*step < 7) {
            *step = 0;
        }
    }
    return s_grow[*step % 7];
}

static s32 _dark(s32 state) {
#ifdef PORT
    if (port_other_menus()) {
        return (state & 0xF) == 6 ? 0x26 : 0x4C;
    }
#endif
    return (state & 0xF) == 6 ? 0x13 : 0x3F;
}

#ifdef PORT
/* PC: how bright: a title that is not chosen, a word beside it, a word of the chosen title, the "/" */
#define MENU_DIM (g_OptionsOpen != 0 ? 0x13 : 0x58)
#define MENU_DIM_WORD (g_OptionsOpen != 0 ? 0x13 : 0x55)
#define MENU_DIM_CHOSEN 0x5C
#define MENU_SLASH (g_OptionsOpen != 0 ? 0x18 : 0x68)

typedef struct {
    s16 page, u, v, w, h; /* in menu_paint.h */
    s16 x, y;             /* on the screen; of the snow: when its title has grown */
} MenuPaint;
enum { PAINT_STROKE, PAINT_SPLASH, PAINT_SNOW };
static const MenuPaint s_paint[4][3] = { /* by item: competition, big air, half pipe, free style */
    {{0, 0, 76, 172, 56, -18, -119}, {0, 0, 132, 162, 46, -160, -110}, {1, 0, 84, 150, 22, -153, -114}},
    {{0, 0, 0, 244, 27, -121, -38}, {1, 130, 42, 112, 36, -138, -43}, {1, 134, 106, 98, 22, -129, -48}},
    {{0, 0, 50, 130, 26, -100, -15}, {1, 0, 42, 126, 36, -112, -19}, {1, 0, 128, 118, 22, -103, -24}},
    {{0, 0, 27, 178, 23, -141, -62}, {1, 0, 0, 145, 36, -158, -69}, {1, 0, 106, 131, 22, -149, -74}},
};
static const MenuPaint s_slash = {0, 200, 28, 9, 14, 0, 0};
#define GROWN 8 /* what a chosen title keeps of its jump; half of it in height, for the rows are close: not competition */

static void *_paint(DrawTable *ot, void *p, const MenuPaint *m, s32 x, s32 y, s32 w, s32 h, s32 shade, s32 semi, s32 n) {
    ModePic c;

    c.deep = 0, c.abr = 0, c.px = PAINT_X + m->page * 0x40, c.py = PAINT_Y, c.cx = PAINT_X, c.cy = PAINT_Y + PAINT_H - 1;
    c.u0 = m->u, c.v0 = m->v, c.u1 = m->u + m->w - 1, c.v1 = m->v + m->h - 1;
    c.x0 = x, c.y0 = y, c.x1 = x + w, c.y1 = y + h;
    return _pic(ot, p, &c, 0, 0, 0, shade, semi, n);
}

/* A title with its paint: the stroke always, the white paint and the snow when it is chosen. t its place when not
   chosen; it grows to the left only if left is set, where words follow it. In list entry n when chosen. The wall is put into
   entry 14 after this, so it is behind the paint there */
static void *_title(DrawTable *ot, void *p, const ModePic *t, s32 item, s32 on, s32 grow, s32 left, s32 n) {
    const MenuPaint *m = s_paint[item];
    s32 x = left ? -grow : 0;
    s32 up = item == 0 ? grow : grow / 2, up8 = item == 0 ? GROWN : GROWN / 2;
    s32 x0, y0, w, h, w8, h8;
    ModePic c = *t;

    if (on) {
        x0 = t->x0 + x - grow, y0 = t->y0 - up, w = t->x1 - t->x0 + 2 * grow, h = t->y1 - t->y0 + 2 * up;
        w8 = t->x1 - t->x0 + 2 * GROWN, h8 = t->y1 - t->y0 + 2 * up8;
        m += PAINT_SNOW; /* it lies on the letters: it grows with them. Before the title, so it is drawn after it */
        p = _paint(ot, p, m, x0 + (m->x - (t->x0 - GROWN - (left ? GROWN : 0))) * w / w8, y0 + (m->y - (t->y0 - up8)) * h / h8,
                   m->w * w / w8, m->h * h / h8, 0x7F, 0, n);
        m += PAINT_SPLASH - PAINT_SNOW;
        p = _paint(ot, p, m, m->x, m->y, m->w - 1, m->h - 1, 0x7F, 0, 14);
    }
    m = &s_paint[item][PAINT_STROKE];
    c.y0 += grow - up, c.y1 -= grow - up;
    p = _pic(ot, p, &c, x, 0, grow, on ? 0x7F : MENU_DIM, 0, on ? n : 13);
    return _paint(ot, p, m, m->x, m->y, m->w - 1, m->h - 1, 0x7F, 1, 14);
}
#endif

/* An item with two words: t its name and the words; the steps as above */
static void *_word_item(DrawTable *ot, void *p, const ModePic *t, s32 item, s32 state, s16 *was, s16 *step, s16 *left,
                        s16 *right) {
    s32 on = (state & 0xF) == item;
    s32 front = item == 3 ? 6 : 7;
    s32 i, bit, grow;

    grow = _jump_item(on, (*was & 0xF) == item, step);
#ifdef PORT
    p = _paint(ot, p, &s_slash, item == 3 ? -19 : -31, item == 3 ? -58 : -34, 8, 13, MENU_SLASH, 0, 13);
    p = _title(ot, p, &t[0], item, on, grow, 1, item == 3 && *step != 6 ? 6 : 10);
#else
    p = _pic(ot, p, &t[0], 0, 0, grow, on ? 0x7F : _dark(state), !on,
             !on ? 13 : item == 3 && *step != 6 ? 6 : 10);
#endif
    for (i = 0; i < 2; i++) {
        bit = 0x10 << i;
        grow = _jump_word(*step, state, *was, bit, i == 0 ? left : right);
#ifdef PORT /* closer together: they grow less */
        p = _pic(ot, p, &t[1 + i], 0, 0, on ? grow / 2 : 0, !on ? MENU_DIM_WORD : state & bit ? 0x7F : MENU_DIM_CHOSEN, 0,
                 !on ? 12 : !(state & 0xF0) ? 11 : state & bit ? front : 8);
        continue;
#endif
        if (on) {
            p = _pic(ot, p, &t[1 + i], 0, 0, grow, state & bit ? 0x7F : 0x3F, 0,
                     !(state & 0xF0) ? 11 : state & bit ? front : 8);
        } else {
            p = _pic(ot, p, &t[1 + i], 0, 0, grow, _dark(state), 1, 12);
        }
    }
    *was = state;
    return p;
}

#ifdef PORT
/* The same with the pictures of the other disc: t its name, the two words and what they stand
   on; a star for each of them (free style), or one balloon for both */
static void *_other_item(DrawTable *ot, void *p, const ModePic *t, s32 item, s32 state, s16 *was, s16 *step, s16 *left,
                         s16 *right) {
    s32 on = (state & 0xF) == item;
    s32 stars = item == 3;
    s32 i, word, n, grow[2], both;

    n = _jump_item(on, (*was & 0xF) == item, step);
    p = _pic(ot, p, &t[0], 0, 0, n, on ? 0x7F : _dark(state), !on, !on ? 13 : stars && *step != 6 ? 6 : 10);
    grow[0] = _jump_word(*step, state, *was, 0x10, left);
    grow[1] = _jump_word(*step, state, *was, 0x20, right);
    if (!stars) {
        both = grow[0] != grow[1] || ((*was & 0xF0) && (state & 0xF0) && grow[0] == 0) ? 8 : grow[0];
        p = _pic(ot, p, &t[3], 0, 0, on ? both : 0, on ? 0x7F : _dark(state), !on, !on ? 13 : state & 0xF0 ? 9 : 12);
    }
    for (i = 0; i < 2; i++) {
        word = on && (state & 0x10 << i) && !(item == 0 && (state & COMP_CUPS)); /* CUPS has no NEW and LOAD */
        n = !on ? 12 : !(state & 0xF0) ? 11 : word ? 7 - stars : 8;
        if (stars) {
            p = _pic(ot, p, &t[3 + i], 0, 0, on ? grow[i] : 0, word ? 0x7F : _dark(state), !on, n + 1);
        }
        p = _pic(ot, p, &t[1 + i], 0, 0, on ? grow[i] : 0, word ? 0x7F : _dark(state), !on, n);
    }
    *was = state;
    return p;
}
#endif
#endif

#ifdef PORT
/* PC: the competition with its two rows, TIME above and TRICK where NEW and LOAD were, each with the word before
   NEW and LOAD (t: the name, NEW, LOAD) */
static const s8 s_comp_y[3] = {-114, -98, -83}; /* TIME, TRICK, CUPS */
static const s16 s_comp_new[2][2] = {{50, 92}, {92, 138}}; /* NEW, LOAD: left and right */
/* The same in the Japanese menu, whose SBC has only NEW and LOAD in a balloon: when it is open, TIME, TRICK, CUPS and
   ENDLESS are on a brush stroke beside it, over ONE MAKE. The balloon is for the first two */
static void *_other_rows(DrawTable *ot, void *p, s32 state) {
    static const s16 at[4][2] = {{48, -108}, {48, -88}, {46, -68}, {96, -68}}; /* TIME, TRICK, CUPS, ENDLESS */
    s32 row = state & COMP_CUPS ? 2 + ((state & COMP_ENDLESS) == COMP_ENDLESS) : (state & COMP_TRICK) != 0;
    s32 n, i;
    ModePic c;

    _menu_words();
    if ((state & 0xF) != 0 || !(state & 0x30)) {
        return p;
    }
    for (n = 0; n < 4; n++) {
        c.deep = 0, c.abr = 0, c.px = MENU_WORDS_X, c.py = MENU_WORDS_Y & 0x100, c.cx = MENU_WORDS_X, c.cy = MENU_WORDS_CLUT_Y;
        c.u0 = 0, c.u1 = (n < 3 ? MENU_WORD_W : ENDLESS_W) - 1;
        c.v0 = n < 3 ? (MENU_WORDS_Y & 0xFF) + n * MENU_WORD_H : ENDLESS_Y & 0xFF, c.v1 = c.v0 + MENU_WORD_H - 1;
        c.x0 = at[n][0], c.x1 = c.x0 + (c.u1 + 1) * 3 / 4, c.y0 = at[n][1], c.y1 = c.y0 + 17;
        p = _pic(ot, p, &c, 0, 0, n == row ? 2 : 0, n == row ? 0x7F : 0x44, 0, n == row ? 7 : 8);
    }
    for (i = 0; i < 3; i++) { /* thick paint */
        p = _paint(ot, p, &s_paint[0][PAINT_STROKE], 14, -118, 146, 76, 0x7F, 1, 9);
    }
    return p;
}

static void *_competition_rows(DrawTable *ot, void *p, const ModePic *t, s32 state) {
    s32 on = (state & 0xF) == 0;
    s32 open = on && (state & 0x30);
    s32 row = state & COMP_CUPS ? 2 : (state & COMP_TRICK) != 0;
    s32 was = g_CompetitionLast;
    s32 i, n, bit, grow, lit, wide;
    ModePic c;

    _menu_words();
    if (((was ^ state) & COMP_ENDLESS) && (was & 0x30)) { /* another row: as if from the other word, so it jumps */
        was = (was & ~0xF0) | ((state & 0x30) ^ 0x30);
    }
    grow = _jump_item(on, (g_CompetitionLast & 0xF) == 0, &g_CompetitionStep);
    p = _title(ot, p, &t[0], 0, on, grow, 0, 10);
    for (n = 0; n < 4; n++) { /* TIME, TRICK, CUPS and beside it ENDLESS */
        wide = n < 3 ? MENU_WORD_W : ENDLESS_W;
        c.deep = 0, c.abr = 0, c.px = MENU_WORDS_X, c.py = MENU_WORDS_Y & 0x100, c.cx = MENU_WORDS_X, c.cy = MENU_WORDS_CLUT_Y;
        c.u0 = 0, c.u1 = wide - 1;
        c.v0 = n < 3 ? (MENU_WORDS_Y & 0xFF) + n * MENU_WORD_H : ENDLESS_Y & 0xFF, c.v1 = c.v0 + MENU_WORD_H - 1;
        c.x0 = n < 3 ? (n == 2 ? 2 : 4) : 50, c.x1 = c.x0 + wide * 7 / 10, c.y0 = s_comp_y[n < 3 ? n : 2], c.y1 = c.y0 + 16;
        lit = open && (n < 2 ? row == n : row == 2 && ((state & COMP_ENDLESS) == COMP_ENDLESS) == (n == 3));
        p = _pic(ot, p, &c, 0, 0, lit ? 1 : 0, !on ? MENU_DIM_WORD : lit ? 0x7F : MENU_DIM_CHOSEN, 0, !on ? 12 : !open ? 11 : lit ? 7 : 8);
        for (i = 0; i < 2 && n < 2; i++) {
            bit = 0x10 << i;
            c = t[1 + i];
            c.x0 = s_comp_new[i][0], c.x1 = s_comp_new[i][1];
            c.y0 = s_comp_y[n] - 1 - i, c.y1 = c.y0 + 26 + i;
            grow = row == n ? _jump_word(g_CompetitionStep, state, was, bit, &g_CompetitionWordSteps[i]) : 0;
            p = _pic(ot, p, &c, 0, 0, on ? grow * 3 / 8 : 0, !on ? MENU_DIM_WORD : lit && (state & bit) ? 0x7F : MENU_DIM_CHOSEN, 0,
                     !on ? 12 : !open ? 11 : lit && (state & bit) ? 7 : 8);
        }
    }
    g_CompetitionLast = state;
    return p;
}
#endif

#ifdef NON_MATCHING
/* Item 0, competition: from the start or from the memory card */
void *MainMenu_DrawCompetition(DrawTable *ot, void *p, s16 state) {
    static const ModePic t[3] = {
#ifdef PORT
        {0, 0, 0x280, 0, 0x300, 0x1C1, 0, 0, 0x97, 0x17, -141, -98, -15, -80},
#else
        {0, 0, 0x280, 0, 0x300, 0x1C1, 0, 0, 0x97, 0x17, -0x80, -0x60, 0x18, -0x48},
#endif
        {0, 0, 0x200, 0x100, 0x310, 0x1C8, 0x70, 0xD0, 0xA7, 0xEF, 0x20, -0x5B, 0x58, -0x3B},
        {0, 0, 0x280, 0x100, 0x320, 0x1C8, 0x30, 0x70, 0x67, 0x8F, 0x51, -0x5B, 0x89, -0x3B},
    };
#ifdef PORT
    static const ModePic other[4] = {
        {1, 0, 0x280, 0x0, 0x300, 0x1C1, 0x0, 0x0, 0x7F, 0x5F, -160, -115, -32, -19},
        {0, 0, 0x200, 0x100, 0x310, 0x1C8, 0x70, 0xD0, 0xA7, 0xEF, -45, -110, 11, -78},
        {0, 0, 0x280, 0x100, 0x320, 0x1C8, 0x30, 0x70, 0x67, 0x8F, -38, -89, 18, -57},
        {0, 0, 0x280, 0x0, 0x300, 0x1C8, 0xA0, 0xB8, 0xF7, 0xF7, -64, -117, 24, -53},
    };

    if (port_other_menus()) {
        p = _other_rows(ot, p, state);
        return _other_item(ot, p, other, 0, state, &g_CompetitionLast, &g_CompetitionStep, &g_CompetitionWordSteps[0], &g_CompetitionWordSteps[1]);
    }
#endif

#ifdef PORT
    return _competition_rows(ot, p, t, state);
#else
    return _word_item(ot, p, t, 0, state, &g_CompetitionLast, &g_CompetitionStep, &g_CompetitionWordSteps[0], &g_CompetitionWordSteps[1]);
#endif
}
#else
INCLUDE_ASM(OVL_ASM_DIR, MainMenu_DrawCompetition);
#endif

#ifdef NON_MATCHING
/* Item 1, big air: one jump or the contest */
void *MainMenu_DrawBigAir(DrawTable *ot, void *p, s16 state) {
    static const ModePic t[3] = {
#ifdef PORT
        {0, 0, 0x240, 0x100, 0x300, 0x1C2, 0, 0x60, 0x57, 0x77, -109, -36, -35, -16},
#else
        {0, 0, 0x240, 0x100, 0x300, 0x1C2, 0, 0x60, 0x57, 0x77, -0x80, -0x24, -0x28, -0xC},
#endif
#ifdef PORT
        {0, 0, 0x280, 0, 0x340, 0x1C8, 0xB8, 0x90, 0xFF, 0xA7, -21, -35, 39, -13},
#else
        {0, 0, 0x280, 0, 0x340, 0x1C8, 0xB8, 0x90, 0xFF, 0xA7, -0xA, -0x1F, 0x3E, -7},
#endif
#ifdef PORT
        {0, 0, 0x200, 0x100, 0x350, 0x1C8, 0xA8, 0xD0, 0xEF, 0xE7, 46, -36, 106, -13},
#else
        {0, 0, 0x200, 0x100, 0x350, 0x1C8, 0xA8, 0xD0, 0xEF, 0xE7, 0x44, -0x1F, 0x8C, -7},
#endif
    };
#ifdef PORT
    static const ModePic other[4] = {
        {1, 0, 0x240, 0x100, 0x300, 0x1C2, 0x0, 0x60, 0x77, 0x9F, 24, -113, 144, -49},
        {0, 0, 0x280, 0x0, 0x340, 0x1C8, 0xB8, 0x90, 0xF7, 0xAF, 41, -79, 105, -47},
        {0, 0, 0x200, 0x100, 0x350, 0x1C8, 0xA8, 0xD0, 0xE7, 0xEF, 60, -57, 124, -25},
        {0, 0, 0x280, 0x0, 0x330, 0x1C8, 0x0, 0x60, 0x4F, 0x9F, 39, -83, 119, -19},
    };

    if (port_other_menus()) {
        return _other_item(ot, p, other, 1, state, &g_BigAirLast, &g_BigAirStep, &g_BigAirWordSteps[0], &g_BigAirWordSteps[1]);
    }
#endif

    return _word_item(ot, p, t, 1, state, &g_BigAirLast, &g_BigAirStep, &g_BigAirWordSteps[0], &g_BigAirWordSteps[1]);
}
#else
INCLUDE_ASM(OVL_ASM_DIR, MainMenu_DrawBigAir);
#endif

#ifdef NON_MATCHING
/* Item 2, half pipe */
void *MainMenu_DrawHalfPipe(DrawTable *ot, void *p, s16 state) {
#ifdef PORT
    static const ModePic t = {0, 0, 0x200, 0, 0x300, 0x1C4, 0, 0xB0, 0x6F, 0xC7, -91, -12, 3, 9};
#else
    static const ModePic t = {0, 0, 0x200, 0, 0x300, 0x1C4, 0, 0xB0, 0x6F, 0xC7, -0x80, -6, -0x10, 0x12};
#endif
    s32 on = state == 2;
    s32 grow = _jump_item(on, g_HalfPipeLast == 2, &g_HalfPipeStep);

    g_HalfPipeLast = state;
#ifdef PORT
    if (port_other_menus()) {
        static const ModePic other = {1, 0, 0x200, 0x0, 0x300, 0x1C4, 0x0, 0xB0, 0x7F, 0xFF, -152, -36, -24, 44};

        return _pic(ot, p, &other, 0, 0, grow, on ? 0x7F : _dark(state), !on, !on ? 13 : g_HalfPipeStep != 6 ? 6 : 10);
    }
#endif
#ifdef PORT
    return _title(ot, p, &t, 2, on, grow, 0, 6);
#else
    return _pic(ot, p, &t, 0, 0, grow, on ? 0x7F : _dark(state), !on, on ? 6 : 13);
#endif
}
#else
INCLUDE_ASM(OVL_ASM_DIR, MainMenu_DrawHalfPipe);
#endif

#ifdef NON_MATCHING
/* Item 3, free style: one player or two */
void *MainMenu_DrawFreeStyle(DrawTable *ot, void *p, s16 state) {
    static const ModePic t[3] = {
#ifdef PORT
        {0, 0, 0x200, 0x100, 0x300, 0x1C3, 0, 0, 0x7F, 0x17, -129, -62, -22, -42},
#else
        {0, 0, 0x200, 0x100, 0x300, 0x1C3, 0, 0, 0x7F, 0x17, -0x80, -0x42, 0, -0x2A},
#endif
#ifdef PORT
        {0, 0, 0x240, 0x100, 0x380, 0x1C8, 0xD0, 0x30, 0xE7, 0x41, -8, -58, 9, -45},
#else
        {0, 0, 0x240, 0x100, 0x380, 0x1C8, 0xD0, 0x30, 0xE7, 0x41, 0x21, -0x3D, 0x39, -0x2B},
#endif
#ifdef PORT
        {0, 0, 0x280, 0x100, 0x390, 0x1C8, 0, 0x70, 0x17, 0x81, 13, -58, 32, -45},
#else
        {0, 0, 0x280, 0x100, 0x390, 0x1C8, 0, 0x70, 0x17, 0x81, 0x3B, -0x3D, 0x53, -0x2B},
#endif
    };
#ifdef PORT
    static const ModePic other[5] = {
        {1, 0, 0x200, 0x100, 0x300, 0x1C3, 0x0, 0x0, 0x97, 0x5F, -34, -64, 118, 32},
        {0, 0, 0x240, 0x100, 0x380, 0x1C8, 0xD0, 0x30, 0xFF, 0x4F, 104, -26, 152, 6},
        {0, 0, 0x280, 0x100, 0x390, 0x1C8, 0x0, 0x70, 0x2F, 0x8F, 106, 6, 154, 38},
        {0, 0, 0x240, 0x100, 0x360, 0x1C8, 0xD0, 0x0, 0xFF, 0x2F, 103, -36, 151, 12},
        {0, 0, 0x200, 0x100, 0x370, 0x1C8, 0x0, 0xD0, 0x3F, 0xFF, 97, -3, 161, 45},
    };

    if (port_other_menus()) {
        return _other_item(ot, p, other, 3, state, &g_FreeStyleLast, &g_FreeStyleSteps[0], &g_FreeStyleSteps[1], &g_FreeStyleRightStep);
    }
#endif

    return _word_item(ot, p, t, 3, state, &g_FreeStyleLast, &g_FreeStyleSteps[0], &g_FreeStyleSteps[1], &g_FreeStyleRightStep);
}
#else
INCLUDE_ASM(OVL_ASM_DIR, MainMenu_DrawFreeStyle);
#endif

#ifdef NON_MATCHING
/* The wall behind the words: small tiles, and one large picture around the screen */
void *MainMenu_DrawWall(DrawTable *ot, void *p) {
    static const ModePic tile = {0, 0, 0x240, 0, 0x360, 0x1C9, 0xC0, 0, 0xFF, 0x2F, -0xA0, -0x78, -0x60, -0x48};
    static const ModePic frame = {0, 0, 0x240, 0, 0x3C0, 0x1C9, 0, 0xA0, 0xBF, 0xFF, -0x60, -0x18, 0x60, 0x48};
    s32 shade = _dark(g_OptionsOpen != 0 ? 6 : 0);
    s32 i, j;

    for (j = 0; j < 4; j++) {
        for (i = 0; i < 5; i++) {
            if (j < 2 || i == 0 || i == 4) {
                p = _pic(ot, p, &tile, i * 0x40, j * 0x30, 0, shade, 0, 14);
            }
        }
    }
    return _pic(ot, p, &frame, 0, 0, 0, shade, 0, 14);
}
#else
INCLUDE_ASM(OVL_ASM_DIR, MainMenu_DrawWall);
#endif

#ifdef NON_MATCHING
/* Item 4, board park: the sign and the word, which jumps */
void *MainMenu_DrawBoardPark(DrawTable *ot, void *p, s16 state, s16 *at) {
    static const ModePic t[2] = {
        {0, 0, 0x280, 0, 0x3C0, 0x1C8, 0, 0xB8, 0x50, 0xF8, -0x8F, 0x19, -0x3F, 0x59},
        {0, 0, 0x280, 0, 0x3D0, 0x1C8, 0x50, 0xB8, 0x9F, 0xF7, -0x8F, 0x17, -0x3F, 0x57},
    };
    s32 x = at ? at[0] : 0;
    s32 y = at ? at[1] : 0;
    s32 on = state == 4;
    s32 grow = _jump_item(on, g_BoardParkLast == 4, &g_BoardParkStep);

    g_BoardParkLast = state;
    p = _pic(ot, p, &t[0], x, y, 0, on ? 0x7F : _dark(state), !on, 8);
    return _pic(ot, p, &t[1], x, y, grow, on ? 0x7F : _dark(state), !on, 7);
}
#else
INCLUDE_ASM(OVL_ASM_DIR, MainMenu_DrawBoardPark);
#endif

#ifdef NON_MATCHING
/* Item 5, options: the sign and the word, which jumps */
void *MainMenu_DrawOptions(DrawTable *ot, void *p, s16 state, s16 *at) {
    static const ModePic t[2] = {
        {0, 0, 0x280, 0x100, 0x3A0, 0x1C8, 0xC0, 0x50, 0xFF, 0x8F, 0x49, 0x19, 0x89, 0x59},
        {0, 0, 0x280, 0x100, 0x3B0, 0x1C8, 0x68, 0x70, 0xA7, 0x8F, 0x51, 0x21, 0x91, 0x41},
    };
    s32 x = at ? at[0] : 0;
    s32 y = at ? at[1] : 0;
    s32 on = state == 5;
    s32 grow = _jump_item(on, g_OptionsLast == 5, &g_OptionsStep);

    g_OptionsLast = state;
    p = _pic(ot, p, &t[0], x, y, 0, on ? 0x7F : _dark(state), !on, 8);
    return _pic(ot, p, &t[1], x, y, grow, on ? 0x7F : _dark(state), !on, 7);
}
#else
INCLUDE_ASM(OVL_ASM_DIR, MainMenu_DrawOptions);
#endif

#ifdef NON_MATCHING
/* The bar below, in three parts */
void *MainMenu_DrawBarParts(DrawTable *ot, void *p, s16 *at) {
    static const ModePic t[3] = {
        {1, 0, 0x280, 0x100, 0x300, 0x1C5, 0, 0x90, 0x7F, 0xFF, -0xA0, 8, -0x20, 0x78},
        {1, 0, 0x200, 0x100, 0x300, 0x1C6, 0, 0x60, 0x7F, 0xCF, -0x20, 8, 0x60, 0x78},
        {1, 0, 0x280, 0x100, 0x300, 0x1C7, 0, 0, 0x3F, 0x6F, 0x60, 8, 0xA0, 0x78},
    };
    s32 i;

    for (i = 0; i < 3; i++) {
        p = _pic(ot, p, &t[i], at ? at[0] : 0, at ? at[1] : 0, 0, _dark(g_OptionsOpen != 0 ? 6 : 0), 0, 9);
    }
    return p;
}
#else
INCLUDE_ASM(OVL_ASM_DIR, MainMenu_DrawBarParts);
#endif

#ifdef NON_MATCHING
/* Two pictures in the middle of the bar; solid only in state 7 */
void *MainMenu_DrawBarPictures(DrawTable *ot, void *p, s16 state, s16 *at) {
    static const ModePic t[2] = {
        {1, 3, 0x240, 0x100, 0x300, 0x1CA, 0x18, 0, 0x68, 0x50, -0x1A, 0x11, 0x36, 0x61},
        {0, 0, 0x200, 0x100, 0x3F0, 0x1C8, 0x40, 0xD0, 0x6F, 0xFF, -0x49, 0x24, -0x19, 0x54},
    };
    s32 x = at ? at[0] : 0;
    s32 y = at ? at[1] : 0;
    s32 shade = _dark(g_OptionsOpen != 0 ? 6 : 0);

    p = _pic(ot, p, &t[0], x, y, 0, shade, state != 7, 7);
    return _pic(ot, p, &t[1], x, y, 0, shade, state != 7, 8);
}
#else
INCLUDE_ASM(OVL_ASM_DIR, MainMenu_DrawBarPictures);
#endif

#ifdef NON_MATCHING
/* A large letter (0 = A) at (x, y), the whole line turned around the top left corner */
void *MainMenu_DrawLetter(DrawTable *ot, void *p, s16 letter, s16 x, s16 y, SVECTOR *turn) {
    POLY_FT4 *q = p;
    MATRIX m;
    SVECTOR at, to[4];
    s32 u = letter % 10 * 0x18;
    s32 v = letter / 10 * 0x18;
    s32 i;

    RotMatrix(turn, &m);
    for (i = 0; i < 4; i++) {
        at.vx = x + (i & 1 ? 0x18 : 0);
        at.vy = y + (i & 2 ? 0x18 : 0);
        at.vz = 0;
        ApplyMatrixSV(&m, &at, &to[i]);
    }
    setlen(q, 9);
    setcode(q, 0x2C);
    q->tpage = GetTPage(0, 0, 0x2C0, 0x100);
    q->clut = GetClut(0x3D0, 0x1C9);
    q->r0 = q->g0 = q->b0 = g_OptionsOpen != 0 ? 0x3F : 0x7F;
    q->u0 = q->u2 = u;
    q->u1 = q->u3 = u + 0x17;
    q->v0 = q->v1 = v;
    q->v2 = q->v3 = v + 0x17;
    q->x0 = to[0].vx - 0xA0;
    q->y0 = to[0].vy - 0x78;
    q->x1 = to[1].vx - 0xA0;
    q->y1 = to[1].vy - 0x78;
    q->x2 = to[2].vx - 0xA0;
    q->y2 = to[2].vy - 0x78;
    q->x3 = to[3].vx - 0xA0;
    q->y3 = to[3].vy - 0x78;
    addPrim(&ot[GsGetActiveBuff()].org[15], q);
    return q + 1;
}
#else
INCLUDE_ASM(OVL_ASM_DIR, MainMenu_DrawLetter);
#endif

extern s16 g_ScreenFrames, g_ScreenPicture; /* frames a picture has been shown, its number */
extern s16 g_ScreenItem;             /* the item it belongs to */

#ifdef NON_MATCHING
/* The screen with the moving pictures of the item, now and then with snow */
void *MainMenu_DrawScreen(DrawTable *ot, void *p, s16 state) {
    s32 item = state & 0xF;
    s32 i;

    if (g_ScreenItem != item) {
        g_ScreenFrames = 0;
        g_ScreenPicture = 0;
        g_ScreenItem = item;
        MainMenu_LoadTimAt(g_ScreenPictures[item][0], 0, 0, 0, 0);
    }
    if (++g_ScreenFrames >= 3) {
        g_ScreenFrames = 0;
        if (++g_ScreenPicture >= g_ScreenPictureCounts[item]) {
            g_ScreenPicture = 0;
        }
        MainMenu_LoadTimAt(g_ScreenPictures[item][g_ScreenPicture], 0, 0, 0, 0);
    }
    if (rand() % 15 == 0) {
        p = MainMenu_DrawSnow(ot, p);
    }
    for (i = 0; i < 3; i++) {
        p = MainMenu_DrawHint(ot, p, i, state);
    }
    return _sprite(ot, p, 0, 0x280, 0x100, 0x300, 0x1C9, 0x80, 0, -0x1C, 0xC, 0x50, 0x50, 0);
}
#else
INCLUDE_ASM(OVL_ASM_DIR, MainMenu_DrawScreen);
#endif

#ifdef NON_MATCHING
/* Snow on the screen */
void *MainMenu_DrawSnow(DrawTable *ot, void *p) {
    MainMenu_LoadTimAt(g_ScreenPictures[5][rand() % 3], 0x2C0, 0x160, 0x340, 0x1CB);
    return _sprite(ot, p, 0, 0x2C0, 0x100, 0x340, 0x1CB, 0, 0x60, -0x1C, 0xC, 0x50, 0x50, 1);
}
#else
INCLUDE_ASM(OVL_ASM_DIR, MainMenu_DrawSnow);
#endif

#ifdef NON_MATCHING
/* Line n on the screen: what else can be had there with a button held */
void *MainMenu_DrawHint(DrawTable *ot, void *p, s16 n, s16 state) {
    static const s16 v[3] = {0x60, 0x78, 0x90};
    static const s16 y[3] = {0x1A, 0x2B, 0x3C};
    s32 item = state & 0xF;
    s32 on = n == 0 ? item == 0 && g_Setup->hardWon != 0 : n == 1 && (item == 0 || item == 3) && g_Setup->mirrorWon != 0;

    if (!on) {
        return p;
    }
    return _sprite(ot, p, 0, 0x2C0, 0x100, 0x320, 0x1CB, 0x50, v[n], -0x1C, y[n], 0x50, 0x18, 1);
}
#else
INCLUDE_ASM(OVL_ASM_DIR, MainMenu_DrawHint);
#endif

#ifdef NON_MATCHING
/* Load a TIM picture; its places are used where x, y (picture) or cx, cy (palette)
   are 0 */
void MainMenu_LoadTimAt(u32 *tim, s16 x, s16 y, s16 cx, s16 cy) {
    u32 *s = tim + 2;
    RECT r;

    if (tim[1] & 8) {
        r = *(RECT *)(s + 1);
        if (cx != 0 || cy != 0) {
            r.x = cx;
            r.y = cy;
        }
        LoadImage(&r, (u_long *)(s + 3));
        s += 3 + r.w * r.h / 2;
    }
    r = *(RECT *)(s + 1);
    if (x != 0 || y != 0) {
        r.x = x;
        r.y = y;
    }
    if (r.w > 0 && r.h > 0) {
        LoadImage(&r, (u_long *)(s + 3));
    }
    DrawSync(0);
}
#else
INCLUDE_ASM(OVL_ASM_DIR, MainMenu_LoadTimAt);
#endif

#ifdef PORT
void port_card_clear(void); /* port/memcard.c */

#define OPT_CHALLENGES 8 /* those of the courses */
#define OPT_EFFECTS 7 /* the colours won with the cups */
#define OPT_CLEAR 4 /* the PC's second option, in the place of saving without asking */

/* The box of the memory card's messages (SaveCard_Update), open */
static void *_option_box(DrawTable *ot, void *p, s32 h) {
    POLY_F4 *q = p;

    setlen(q, 5);
    setcode(q, 0x2A);
    q->r0 = 0x85;
    q->g0 = 0xBF;
    q->b0 = 0xDD;
    q->x0 = q->x2 = -0x96;
    q->x1 = q->x3 = 0x96;
    q->y0 = q->y1 = -h;
    q->y2 = q->y3 = h;
    addPrim(&ot[GsGetActiveBuff()].org[1], q);
    return q + 1;
}

/* Options_DrawBigText with its letters closer together */
static void *_option_words(DrawTable *ot, void *p, const char *text, s32 x, s32 y, s32 on) {
    char one[2];

    one[1] = 0;
    for (; *text; text++, x += 12) {
        one[0] = *text;
        p = Options_DrawBigText(ot, p, one, x, y, on);
    }
    return p;
}

/* Clear the memory card? Asks first, with NO chosen. 1 = it is empty now */
static s32 _clear_card(DrawTable *ot) {
    s32 yes = 0, i;

    for (;;) {
        g_NextPrim = MainMenu_DrawText(ot, g_NextPrim, "Clear the memory card?", 0x48, 0x50);
        g_NextPrim = MainMenu_DrawText(ot, g_NextPrim, "Records, saved competitions, ghosts", 0x14, 0x64);
        g_NextPrim = MainMenu_DrawText(ot, g_NextPrim, "and all you have won will be lost.", 0x18, 0x72);
        g_NextPrim = _option_words(ot, g_NextPrim, "NO", 0x60, 0x8C, !yes);
        g_NextPrim = _option_words(ot, g_NextPrim, "YES", 0xB8, 0x8C, yes);
        g_NextPrim = _option_box(ot, g_NextPrim, 0x30);
        g_NextPrim = Menu_DrawTitleOrMark(ot, g_NextPrim);
        MainMenu_EndFrame(ot);
        if (g_Pad1Pressed & 0x30) {
            Sound_PlayEffect(5, 0x7F);
            return 0;
        }
        if (g_Pad1Pressed & 0x40) {
            Sound_PlayEffect(yes ? 4 : 5, 0x7F);
            if (!yes) {
                return 0;
            }
            break;
        }
        if (g_Pad1Pressed & 0xA000) {
            yes = !yes;
            Sound_PlayEffect(0, 0x7F);
        }
    }
    port_card_clear();
    for (i = 0; i < 60; i++) {
        g_NextPrim = MainMenu_DrawText(ot, g_NextPrim, "The memory card is empty", 0x40, 0x74);
        g_NextPrim = _option_box(ot, g_NextPrim, 0x0F);
        g_NextPrim = Menu_DrawTitleOrMark(ot, g_NextPrim);
        MainMenu_EndFrame(ot);
    }
    return 1;
}
#endif

#ifdef PORT
#include "ovl/cups_menu.h"
#endif

#ifdef NON_MATCHING
/* The options over the dark menu: 0 sound, 1 the board editor, 2 records, 3 name,
   4 saving without asking, 5 the demonstrations. Returns 2, 3 for 1 and 5, else 0, 1.
   On the PC there are the records and clearing the memory card (returns 4 then): the volumes, the board editor and the
   name are in a program of their own (editor/), and saving without asking is always on */
s16 Options_Run(DrawTable *ot) {
    s16 card = 0;
#ifdef PORT
    s16 sel = 2;
#else
    s16 sel = 0;
#endif
    s32 ret = 0;
    s32 after_movie = 0;

    g_OptionsOpen = 1;
    for (;;) {
        if (card != 0) {
            g_NextPrim = SaveCard_Update(ot, g_NextPrim, &card);
        }
        g_NextPrim = Options_Draw(ot, g_NextPrim, sel);
#ifndef PORT
        g_NextPrim = NameEntry_Draw(ot, g_NextPrim, g_Setup->playerName, 0);
#endif
        MainMenu_EndFrame(ot);
        if (card == -1) {
            break;
        }
        if (card != 0) {
            continue;
        }
        if (after_movie) {
            after_movie = 0;
            continue;
        }
        if ((g_Pad2Pressed & 0x100) && g_Setup->mirrorWon != 0) { /* select on pad 2 */
            Movie_PlayNumber(2);
            Music_Play(2, 2);
            after_movie = 1;
            continue;
        }
        if (ret != 0) {
            break;
        }
        sel = Options_Input(sel);
        if (sel & 0x4000) {
            if (g_AutoSave == 0) {
                break;
            }
            card = 2;
            ret = 1;
            continue;
        }
        if (!(sel & 0x8000)) {
            continue;
        }
        sel &= 0xF;
        switch (sel) {
#ifndef PORT
        case 0:
            SoundOptions_Run(ot);
            break;
        case 1:
            if (g_AutoSave != 0) {
                card = 2;
            }
            ret = 2;
            break;
#endif
        case 2:
            RecordsMenu_Run(ot);
            break;
#ifdef PORT
        case OPT_CHALLENGES:
            _challenges_run(ot);
            break;
        case OPT_EFFECTS:
            _effects_run(ot);
            break;
        case OPT_CLEAR:
            if (_clear_card(ot)) {
                g_OptionsOpen = 0;
                return 4;
            }
            break;
#else
        case 3:
            NameEntry_Run(ot);
            break;
        case 4:
            if (g_AutoSave != 0) {
                card = 0;
                AutoSave_Stop();
            } else {
                card = 1;
            }
            break;
#endif
        case 5:
            ret = 3;
            break;
        }
    }
    g_OptionsOpen = 0;
    return ret;
}
#else
INCLUDE_ASM(OVL_ASM_DIR, Options_Run);
#endif

#ifdef NON_MATCHING
/* The pictures of the options */
void *Options_Draw(DrawTable *ot, void *p, s16 sel) {
    p = Menu_DrawTitleOrMark(ot, p);
#ifdef PORT
    p = _option_words(ot, p, "RANKING", 0x26, 0x74, sel == 2);
    p = _option_words(ot, p, "CHALLENGES", 0x26, 0x8C, sel == OPT_CHALLENGES);
    p = _option_words(ot, p, "EFFECTS", 0x26, 0xA4, sel == OPT_EFFECTS);
    p = _option_words(ot, p, "CLEAR MEMORY CARD", 0x26, 0xBC, sel == OPT_CLEAR);
#else
    p = Options_DrawAutoSave(ot, p, sel);
    p = Options_DrawSound(ot, p, sel);
    p = Options_DrawBoardEditor(ot, p, sel);
    p = Options_DrawRecords(ot, p, sel);
    p = Menu_DrawTopPicture(ot, p, sel);
#endif
    return p;
}
#else
INCLUDE_ASM(OVL_ASM_DIR, Options_Draw);
#endif

#include "ovl/shared/Menu_DrawTitleOrMark.c"

#include "ovl/shared/Options_DrawAutoSave.c"

#ifdef NON_MATCHING
/* A title like those below (not used) */
void *Options_DrawUnused(DrawTable *ot, void *p, s16 sel) {
    static const ModePic t[2] = {
        {0, 0, 0x280, 0, 0x340, 0x1C9, 0xB8, 0x78, 0xF8, 0x90, 0x10, 0x28, 0x50, 0x40},
        {0, 0, 0x280, 0, 0x340, 0x1C9, 0xB8, 0x78, 0xF8, 0x90, -0x90, -0x68, -0x50, -0x50},
    };

    return _pic(ot, p, &t[sel == 6], 0, 0, 0, sel == 5 || sel == 6 ? 0x7F : 0x3F, 0, 1);
}
#else
INCLUDE_ASM(OVL_ASM_DIR, Options_DrawUnused);
#endif

#ifdef NON_MATCHING
/* Option 0, sound; in state 6 at the top as the title */
void *Options_DrawSound(DrawTable *ot, void *p, s16 sel) {
    static const ModePic t[2] = {
        {0, 0, 0x280, 0, 0x320, 0x1C9, 0x50, 0x78, 0xB8, 0x90, -0x80, -0x3C, -0x18, -0x24},
        {0, 0, 0x280, 0, 0x320, 0x1C9, 0x50, 0x78, 0xB8, 0x90, -0x90, -0x68, -0x28, -0x50},
    };

    return _pic(ot, p, &t[sel == 6], 0, 0, 0, sel == 0 || sel == 6 ? 0x7F : 0x26, 0, 1);
}
#else
INCLUDE_ASM(OVL_ASM_DIR, Options_DrawSound);
#endif

#ifndef PORT
#ifdef NON_MATCHING
/* Option 1 */
void *Options_DrawBoardEditor(DrawTable *ot, void *p, s16 sel) {
    static const ModePic t[2] = {
        {0, 0, 0x280, 0, 0x350, 0x1C9, 0x50, 0x60, 0xB8, 0x78, 0x10, -0x3C, 0x78, -0x24},
        {0, 0, 0x280, 0, 0x350, 0x1C9, 0x50, 0x60, 0xB8, 0x78, -0x90, -0x68, -0x28, -0x50},
    };

    return _pic(ot, p, &t[sel == 6], 0, 0, 0, sel == 1 || sel == 6 ? 0x7F : 0x26, 0, 1);
}
#else
INCLUDE_ASM(OVL_ASM_DIR, Options_DrawBoardEditor);
#endif
#endif

#ifdef NON_MATCHING
/* Option 2, records */
void *Options_DrawRecords(DrawTable *ot, void *p, s16 sel) {
    static const ModePic t[2] = {
        {0, 0, 0x280, 0, 0x330, 0x1C9, 0xB8, 0x60, 0xFF, 0x77, -0x80, -0xA, -0x38, 0xE},
        {0, 0, 0x280, 0, 0x330, 0x1C9, 0xB8, 0x60, 0xFF, 0x77, -0x90, -0x68, -0x48, -0x50},
    };

    return _pic(ot, p, &t[sel == 6], 0, 0, 0, sel == 2 || sel == 6 ? 0x7F : 0x26, 0, 1);
}
#else
INCLUDE_ASM(OVL_ASM_DIR, Options_DrawRecords);
#endif

#ifndef PORT
#include "ovl/shared/Menu_DrawTopPicture.c"
#endif

#include "ovl/shared/Options_DrawBigText.c"

#ifdef NON_MATCHING
/* A frame's buttons in the options, two beside each other, five in all. Returns the
   new one, | 0x8000 chosen, | 0x4000 back */
s16 Options_Input(s16 sel) {
    s32 press = g_Pad1Pressed;
    s32 n = sel;

    if (press & 0x40) {
        Sound_PlayEffect(4, 0x7F);
        return sel | 0x8000;
    }
#ifdef PORT /* below each other */
    if (press & 0x30) {
        Sound_PlayEffect(5, 0x7F);
        return sel | 0x4000;
    }
    if (press & 0x5000) {
        static const u8 order[] = {2, OPT_CHALLENGES, OPT_EFFECTS, OPT_CLEAR};
        s32 all = sizeof(order), at = 0;

        while (at < all - 1 && order[at] != sel) {
            at++;
        }
        n = order[(at + (press & 0x1000 ? all - 1 : 1)) % all];
        Sound_PlayEffect(0, 0x7F);
    }
    return n;
#else
    if (press & 0x1000) {
        n = sel - 2;
        if (n < 0) {
            n = sel + 4 == 5 ? 3 : sel + 4;
        }
    } else if (press & 0x4000) {
        n = sel + 2;
        if (n >= 5) {
            n = sel - 4 < 0 ? 1 : sel - 4;
        }
    } else if (press & 0xA000) {
        n = sel ^ 1;
        if (n == 5) {
            n = 4;
        }
    } else if (press & 0x30) {
        Sound_PlayEffect(5, 0x7F);
        return sel | 0x4000;
    } else {
        return sel;
    }
    Sound_PlayEffect(0, 0x7F);
    return n;
#endif
}
#else
INCLUDE_ASM(OVL_ASM_DIR, Options_Input);
#endif

#ifdef NON_MATCHING
/* The three volumes. A sound is heard when the button is let go */
void SoundOptions_Run(DrawTable *ot) {
    s16 value[3];
    s32 sel = 0;
    s32 was = 0;
    s32 move;

    value[0] = (u16)g_SetupBlock.musicVolume;
    value[1] = (u16)g_SetupBlock.phraseVolume;
    value[2] = (u16)g_SetupBlock.effectVolume;
    for (;;) {
        g_NextPrim = Options_DrawSound(ot, g_NextPrim, 6);
        g_NextPrim = SoundOptions_DrawNames(ot, g_NextPrim, sel);
        g_NextPrim = SoundOptions_DrawValues(ot, g_NextPrim, value, sel);
        g_NextPrim = MainMenu_DrawText(ot, g_NextPrim, "Exit", 0x9C, 0xC0);
        g_NextPrim = Menu_DrawPadButton(ot, g_NextPrim, 0x84, 0xBE, 0x40);
        MainMenu_EndFrame(ot);
        Sound_SetVolumes(value[2], value[1], value[0]);
        move = (g_Pad1Held & 0xA000) != 0;
        if (!move && was) {
            if (sel == 1) {
                Sound_PlayPhraseOn(0x20000, 1);
            } else if (sel == 2) {
                Sound_PlayEffect(4, 0x7F);
            }
        }
        was = move;
        if (g_Pad1Pressed & 0x40) {
            Sound_PlayEffect(4, 0x7F);
            return;
        }
        if (g_Pad1Repeated & 0x2000) {
            if (value[sel] < 0xFF) {
                value[sel]++;
            }
        } else if (g_Pad1Repeated & 0x8000) {
            if (value[sel] > 0) {
                value[sel]--;
            }
        } else if (g_Pad1Pressed & 0x1000) {
            if (sel > 0) {
                sel--;
                Sound_PlayEffect(0, 0x7F);
            }
        } else if (g_Pad1Pressed & 0x4000) {
            if (sel < 2) {
                sel++;
                Sound_PlayEffect(0, 0x7F);
            }
        }
    }
}
#else
INCLUDE_ASM(OVL_ASM_DIR, SoundOptions_Run);
#endif

#ifdef NON_MATCHING
/* The records: of the courses, the half pipe, the jumps and the board park */
void RecordsMenu_Run(DrawTable *ot) {
    s32 sel = 0;
    s32 back = 0; /* just came out of one */

    for (;;) {
        g_NextPrim = Options_DrawRecords(ot, g_NextPrim, 6);
        g_NextPrim = Menu_DrawItems(ot, g_NextPrim, sel);
        MainMenu_EndFrame(ot);
        if (back) {
            back = 0;
            continue;
        }
        if (g_Pad1Pressed & 0x40) {
            Sound_PlayEffect(4, 0x7F);
            switch (sel) {
            case 0: CourseRecords_Browse(0, 0, 0, 0); break;
            case 1: HalfPipeRecords_Browse(-1); break;
            case 2: BigAirRecords_Browse(10, -1); break;
            case 3: Ranking_Run(-1); break;
            }
            Sound_PlayEffect(5, 0x7F);
            back = 1;
            continue;
        }
        if (g_Pad1Pressed & 0x30) {
            Sound_PlayEffect(5, 0x7F);
            return;
        }
        if ((g_Pad1Pressed & 0x1000) && sel > 0) {
            sel--;
            Sound_PlayEffect(0, 0x7F);
        }
        if ((g_Pad1Pressed & 0x4000) && sel < 3) {
            sel++;
            Sound_PlayEffect(0, 0x7F);
        }
    }
}
#else
INCLUDE_ASM(OVL_ASM_DIR, RecordsMenu_Run);
#endif

extern char *g_NameLetters;       /* the 47 letters of a name; the last is '?' (none) */
#ifdef PORT
/* The name is typed in the workshop. This keeps the variable: without it others would move, and older saved states would
 * no longer fit */
static char **const g_KeepNameLetters __attribute__((used)) = &g_NameLetters;
#else

#ifdef NON_MATCHING
/* Type in the name, four letters ('?' = none; a typed '?' is kept as '@') */
void NameEntry_Run(DrawTable *ot) {
    u8 *name = g_Setup->playerName;
    u8 text[4];
    s16 no[4];
    s32 pos = 1;
    s32 i, k;

    for (i = 0; i < 4; i++) {
        no[i] = 0x2E;
        text[i] = '?';
        if (name[0] != 0) {
            text[i] = name[i] == '@' ? '?' : name[i];
            for (k = 0; k < 0x30; k++) {
                if (text[i] == (u8)g_NameLetters[k]) {
                    no[i] = k;
                    break;
                }
            }
        }
    }
    for (;;) {
        g_NextPrim = Options_Draw(ot, g_NextPrim, 5);
        g_NextPrim = NameEntry_Draw(ot, g_NextPrim, text, pos);
        MainMenu_EndFrame(ot);
        if (g_Pad1Pressed & 0x40) {
            Sound_PlayEffect(4, 0x7F);
            if (++pos > 4) {
                for (i = 0; i < 4 && text[i] == '?'; i++) {
                }
                k = i == 4; /* no letter at all: no name */
                for (i = 0; i < 4; i++) {
                    name[i] = k ? 0 : text[i] == '?' ? '@' : text[i];
                }
                return;
            }
        }
        if (g_Pad1Repeated & 0x8000) {
            Sound_PlayEffect(1, 0x7F);
            if (--no[pos - 1] < 0) {
                no[pos - 1] = 0x2E;
            }
        }
        if (g_Pad1Repeated & 0x2000) {
            Sound_PlayEffect(1, 0x7F);
            if (++no[pos - 1] >= 0x2F) {
                no[pos - 1] = 0;
            }
        }
        if (g_Pad1Pressed & 0x30) {
            Sound_PlayEffect(5, 0x7F);
            if (--pos <= 0) {
                return;
            }
        }
        for (i = 0; i < 4; i++) {
            text[i] = g_NameLetters[no[i]];
        }
    }
}
#else
INCLUDE_ASM(OVL_ASM_DIR, NameEntry_Run);
#endif
#endif

#ifdef NON_MATCHING
/* The names of the three volumes and the frames of their bars */
void *SoundOptions_DrawNames(DrawTable *ot, void *p, s16 sel) {
    static const ModePic t[3] = {
        {0, 0, 0x280, 0x100, 0x3E0, 0x1C8, 0xD0, 0x10, 0xEF, 0x1F, -0x80, -0x3C, -0x60, -0x2C},
        {0, 0, 0x280, 0x100, 0x3E0, 0x1C8, 0xD0, 0, 0xFF, 0xF, -0x80, -0x1E, -0x50, -0xE},
        {0, 0, 0x280, 0x100, 0x3E0, 0x1C8, 0xD0, 0x20, 0xEF, 0x2F, -0x80, 0, -0x60, 0x10},
    };
    static const ModePic bar = {0, 0, 0x280, 0x100, 0x3E0, 0x1C8, 0x80, 0x50, 0xB8, 0x60, -0x48, -0x3C, -0x10, -0x2C};
    s32 i;

    for (i = 0; i < 3; i++) {
        p = _pic(ot, p, &t[i], 0, 0, 0, i == sel ? 0x7F : 0x3F, 0, 1);
        p = _pic(ot, p, &bar, 0, i * 0x1E, 0, i == sel ? 0x7F : 0x3F, 0, 1);
    }
    return p;
}
#else
INCLUDE_ASM(OVL_ASM_DIR, SoundOptions_DrawNames);
#endif

#ifdef NON_MATCHING
/* The three volumes as numbers and bars */
void *SoundOptions_DrawValues(DrawTable *ot, void *p, s16 *value, s16 sel) {
    char text[8];
    POLY_F4 *q;
    s32 i;

    for (i = 0; i < 3; i++) {
        sprintf(text, "%3d", value[i]);
        q = Options_DrawBigText(ot, p, text, 0x104, i * 0x1E + 0x3E, i == sel);
        setlen(q, 5);
        setcode(q, 0x28);
        q->r0 = q->g0 = i == sel ? 0xC0 : 0x40;
        q->b0 = 0;
        q->x0 = q->x2 = -10;
        q->x1 = q->x3 = value[i] * 100 / 255 - 10;
        q->y0 = q->y1 = i * 0x1E - 0x3A;
        q->y2 = q->y3 = i * 0x1E - 0x2E;
        addPrim(&ot[GsGetActiveBuff()].org[1], q);
        p = q + 1;
    }
    return p;
}
#else
INCLUDE_ASM(OVL_ASM_DIR, SoundOptions_DrawValues);
#endif

#include "ovl/shared/Menu_DrawItems.c"

#ifndef PORT
#ifdef NON_MATCHING
/* The name, letter pos (1 to 4, 0 none) bright */
void *NameEntry_Draw(DrawTable *ot, void *p, u8 *name, s16 pos) {
    char text[2];
    s32 i;

    text[1] = 0;
    for (i = 0; i < 4; i++) {
        text[0] = name[0] == 0 || name[i] == '@' ? '?' : name[i];
        p = Options_DrawBigText(ot, p, text, i * 0x12 + 0xE0, 0x8A, name[0] != 0 && i == pos - 1);
    }
    return p;
}
#else
INCLUDE_ASM(OVL_ASM_DIR, NameEntry_Draw);
#endif
#endif

#ifdef NON_MATCHING
/* Write text in the small letters at (x, y) from the top left of the screen */
void *MainMenu_DrawText(DrawTable *ot, void *p, char *text, u16 x, u16 y) {
    s32 buf = GsGetActiveBuff();
    s32 n = strlen(text);
    SPRT *s = p;
    DR_TPAGE *d;
    s32 i, c;

    for (i = 0; i < n; i++) {
        c = (u8)text[i] - 0x20;
        if (c == 0) {
            continue;
        }
        setlen(s, 4);
        setcode(s, 0x64);
        s->r0 = s->g0 = s->b0 = 0x80;
        s->clut = GetClut(0x3E0, 0x1CC);
        s->u0 = c % 16 * 8;
        s->v0 = c / 16 * 12 + 0x30;
        s->x0 = x - 0xA0 + i * 8;
        s->y0 = y - 0x78;
        s->w = 8;
        s->h = 12;
        addPrim(&ot[buf].org[1], s);
        s++;
    }
    d = (DR_TPAGE *)s;
    setlen(d, 1);
    d->code[0] = 0xE1000000 | (GetTPage(0, 0, 0x200, 0) & (GetGraphType() == 1 || GetGraphType() == 2 ? 0x27FF : 0x9FF));
    addPrim(&ot[buf].org[1], d);
    return d + 1;
}
#else
INCLUDE_ASM(OVL_ASM_DIR, MainMenu_DrawText);
#endif

#include "ovl/shared/Menu_DrawPadButton.c"

extern s32 Card_Format(void);
extern s32 AutoSave_Start(void);
extern s32 Save_Find(void);
extern s32 Save_Write(void);
extern s32 ChampSave_Load(void);
extern s16 g_SavedFrames;         /* frames "save successful" has been on the screen */
extern s16 g_SaveAction;         /* what is being done */
extern s16 g_SaveBoxFrames;         /* frames the box has been opening (up to 5) */
extern s16 g_SaveMessageFrames;         /* frames the message has been readable */

#ifdef NON_MATCHING
/* The memory card: the message in an opening box, and what is to be done. Start it
   with *state 1 save, 2 save if something has changed, 5 load; it ends with 0, -1
   loaded. g_SaveAction: 1 look at the card, 2 and 7 save, 3 format?, 4 format, 5 load,
   6 no data, 8 write over?, 9 not saved, 10 saved; -1 no card, -2 not formatted,
   -3 full, -4 and -6 error, -7 another card */
void *SaveCard_Update(DrawTable *ot, void *p, s16 *state) {
    /* ask: 1 OK / CANCEL, 2 any button */
    static const struct { char *text; s32 ask; } message[18] = {
        /* -7 */ {"    Memory Card has been changed   ", 2},
        /* -6 */ {"            Card error!            ", 2},
        /* -5 */ {0, 0},
        /* -4 */ {"            Card error!            ", 2},
        /* -3 */ {"Not enough Memory blocks available.", 2},
        /* -2 */ {"   Memory Card is not formatted.   ", 2},
        /* -1 */ {"      No Memory Card detected.     ", 2},
        {0, 0},
        /* 1 */ {"        Checking Memory Card.      ", 0},
        /* 2 */ {"            Now saving!            ", 0},
        /* 3 */ {"       Do you wish to format?      ", 1},
        /* 4 */ {"          Now formatting!          ", 0},
        /* 5 */ {"            Now loading!           ", 0},
        /* 6 */ {"              No data!             ", 2},
        /* 7 */ {"            Now saving!            ", 0},
        /* 8 */ {"           Overwrite OK?           ", 1},
        /* 9 */ {"           Did not save!           ", 2},
        /* 10 */ {"         Save Successful!          ", 0},
    };
    s32 press = g_Pad1Pressed;
    POLY_F4 *q;
    s32 n, w, h;

    if (*state == 2 || *state == 5) {
        if (*state == 2 && Memory_Compare(&g_SavedProgress, g_Setup->playerName, 26) == 0
            && Memory_Compare(&g_SavedVolumes, &g_SetupBlock.cdVolume, 4) == 0) {
            *state = 0;
            return p;
        }
        g_SaveAction = *state;
        g_SaveBoxFrames = 0;
        *state = 1;
    } else if (g_SaveAction == 0) {
        g_SaveBoxFrames = 0;
        g_SaveAction = 1;
    }

    if (g_SaveBoxFrames < 5) {
        g_SaveBoxFrames++;
        g_SaveMessageFrames = 0;
    } else {
        n = g_SaveAction + 7;
        if (n >= 0 && n < 18 && message[n].text) {
            p = MainMenu_DrawText(ot, p, message[n].text, 0x14, 0x6B);
            if (message[n].ask == 1) {
                p = MainMenu_DrawText(ot, p, "   OK    CANCEL", 0x54, 0x79);
                p = Menu_DrawPadButton(ot, p, 0x84, 0x77, 0x40);
                p = Menu_DrawPadButton(ot, p, 0xD4, 0x77, 0x30);
            } else if (message[n].ask == 2) {
                p = MainMenu_DrawText(ot, p, "Hit any Button.", 0x64, 0x79);
            }
        }
        g_SaveMessageFrames++;
    }
    q = p;
    setlen(q, 5);
    setcode(q, 0x2A);
    q->r0 = 0x85;
    q->g0 = 0xBF;
    q->b0 = 0xDD;
    w = g_SaveBoxFrames * 30;
    h = g_SaveBoxFrames * 3;
    q->x0 = q->x2 = -w;
    q->x1 = q->x3 = w;
    q->y0 = q->y1 = -h;
    q->y2 = q->y3 = h;
    addPrim(&ot[GsGetActiveBuff()].org[1], q);
    p = q + 1;

    if (g_SaveMessageFrames >= 5) {
        switch (g_SaveAction) {
        case 1:
            g_SaveAction = Save_Find();
            if (g_SaveAction == 1) {
                g_SaveAction = 8;
            } else if (g_SaveAction == 0) {
                g_SaveAction = 7;
            }
            g_SaveMessageFrames = 0;
            *state = 1;
            break;
        case 2:
        case 7:
            g_SaveAction = g_SaveAction == 2 ? Save_Write() : AutoSave_Start();
            if (g_SaveAction == 0) {
                g_SaveAction = 10;
                g_SavedFrames = 0;
            }
            g_SaveMessageFrames = 0;
            *state = 1;
            break;
        case 4:
            g_SaveAction = Card_Format();
            if (g_SaveAction == 0) {
                g_SaveAction = 7;
            }
            g_SaveMessageFrames = 0;
            *state = 1;
            break;
        case 5:
            g_SaveAction = ChampSave_Load();
            if (g_SaveAction == 1) {
                *state = -1;
                break;
            }
            if (g_SaveAction != -1) {
                g_SaveAction = 6;
            }
            g_SaveMessageFrames = 0;
            *state = 1;
            break;
        case 3:
        case 8:
            if (press & 0x40) {
                g_SaveAction = g_SaveAction == 3 ? 4 : 7;
                g_SaveMessageFrames = 0;
                *state = 1;
            } else if (press & 0x30) {
                g_SaveAction = 0;
                *state = 0;
            }
            break;
        case 10:
            *state = ++g_SavedFrames >= 31 ? 0 : 1;
            break;
        case -7:
        case -2:
            if (press != 0) {
                g_SaveMessageFrames = 0;
                g_SaveAction = g_SaveAction == -7 ? 9 : 3;
            }
            *state = 1;
            break;
        case -6:
        case -4:
        case -3:
        case -1:
        case 6:
        case 9:
            if (press != 0) {
                g_SaveAction = 0;
                *state = 0;
            }
            break;
        }
    }
    if (*state == 0 || *state == -1) {
        g_SavedProgress = *(ModeSaved *)g_Setup->playerName;
        *(u32 *)&g_SavedVolumes = *(u32 *)&g_SetupBlock.cdVolume;
    }
    return p;
}
#else
INCLUDE_ASM(OVL_ASM_DIR, SaveCard_Update);
#endif

extern s16 g_PressButtonFrames;

#ifdef NON_MATCHING
/* "Press X Button", blinking */
void *Title_DrawPressButton(DrawTable *ot, void *p) {
    if (++g_PressButtonFrames < 21) {
        return MainMenu_DrawText(ot, p, "Press X Button or Start Button", 0x28, 0xB0);
    }
    if (g_PressButtonFrames >= 41) {
        g_PressButtonFrames = 0;
    }
    return p;
}
#else
INCLUDE_ASM(OVL_ASM_DIR, Title_DrawPressButton);
#endif

#include "ovl/shared/Movie_PlayNumber.c"

#include "ovl/shared/Movie_Play.c"

#ifndef PORT /* the PC's own player: port/movie.c */
#include "ovl/shared/Movie_Init.c"

#include "ovl/shared/Movie_StartStream.c"

#include "ovl/shared/Movie_Seek.c"

#include "ovl/shared/Movie_OnDecoded.c"

#include "ovl/shared/Movie_DecodeNext.c"

#include "ovl/shared/Movie_NextFrame.c"

#include "ovl/shared/Movie_WaitDecoded.c"
#endif

typedef struct {
    DRAWENV draw;
    DISPENV disp;
    u_long *ot;
    void *pk;
    void *cur;
} ModeBuffer;
typedef struct { TexCell c[2]; } ModeArrows;
extern TexCell g_CourseRecordsTitle;     /* "records" */
extern FontBytes g_SmallFont;  /* font cells */
extern ModeArrows g_CourseRecordsArrows;  /* arrows left and right */
extern TexCell g_BigAirRecordsTitle;
extern FontBytes g_SmallFont2;
extern ModeArrows g_BigAirRecordsArrows;
extern TexCell g_HalfPipeRankingTitle;
extern char *g_CourseNames[10];     /* the names of the courses */
extern char *g_BigAirNames[3];     /* and of the jumps */
extern s16 g_DrawBuffer;         /* the display buffer in use */
extern u16 g_FrameCount;         /* frames */
extern void Screen_InitBuffers();
extern void *Draw_Sprite();
extern void *Draw_TexturePage();
extern void *Draw_Text();
extern u32 Pad_Read(s32 port, u8 *info);
void *CourseRecords_DrawTables(u_long *ot, void *p, s32 sel, s32 a3, s32 t, s32 *news, s32 x, s32 y);
extern void *CourseRecords_DrawTimes();
extern void *CourseRecords_DrawTricks();
extern void *CourseRecords_DrawTotals();
void *Records_DrawArrows(u32 *ot, void *p, s32 x, s32 y, s32 w);
void *HalfPipeRecords_DrawTable(u_long *ot, void *p, s32 x, s32 y, s32 sel, s32 glow);
void *BigAirRecords_DrawTable(u_long *ot, void *p, s32 course, s32 x, s32 y, s32 sel, s32 glow);

#ifdef NON_MATCHING
/* Show a records screen until it sets *state below 0. Twelve colours of the palette
   at (0x330, 0x1D0) go round */
static void _records(void *(*screen)(u_long *, void *, s32, s32 *, s32, s32), s32 *st, s32 *state) {
    ModeBuffer db[2];
    u_long ot[2][3];
    u16 clut[16], turned[16];
    RECT area;
    ModeBuffer *d;
    s32 buf, i;
    s32 hold = -1;
    s32 was;

    area.x = 0x330;
    area.y = 0x1D0;
    area.w = 0x10;
    area.h = 1;
    StoreImage(&area, (u_long *)clut);
    Screen_InitBuffers(db, 0x4000);
    db[0].ot = ot[0];
    db[1].ot = ot[1];
    buf = g_DrawBuffer;
    while (*state >= 0) {
        was = hold;
        hold = Pad_Read(0, 0);
        d = &db[buf];
        d->cur = d->pk;
        ClearOTag(d->ot, 3);
        /* (the original puts this load in the drawing list) */
        for (i = 0; i < 16; i++) {
            turned[i] = i == 0 ? 0 : i < 13 ? clut[1 + (g_FrameCount + 16 - i) % 12] : clut[i];
        }
        d->cur = screen(d->ot, d->cur, hold ^ (was & hold), st, 0, 0);
        DrawSync(0);
        VSync(0);
        LoadImage(&area, (u_long *)turned);
        PutDispEnv(&d->disp);
        PutDrawEnv(&d->draw);
        DrawOTag(d->ot);
        buf = (buf + 1) % 2;
        g_FrameCount++;
    }
    DrawSync(0);
    Heap_Free(db[0].pk);
    Heap_Free(db[1].pk);
    g_DrawBuffer = buf;
}

/* The title picture and the name at its right; while the page slides the old name
   fades out */
static void *_records_title(u_long *ot, void *p, TexCell *title, FontBytes *font, char *now, char *old, s32 slide,
                            s32 x, s32 y) {
    u8 rgb[4];

    p = Draw_Sprite(ot, p, x + 0x10, y + 0x10, title, 0x80);
    p = Draw_TexturePage(ot, p, title->tpage);
    rgb[3] = 0x20;
    if (slide > 0) {
        rgb[0] = rgb[1] = rgb[2] = slide * 128 / 30;
        p = Draw_Text(ot, p, font, 0x733E, x + 0x80, y + 0x18, old, rgb, 0x81);
        rgb[0] = rgb[1] = rgb[2] = 0x80 - slide * 128 / 30;
    } else {
        rgb[0] = rgb[1] = rgb[2] = 0x80;
    }
    return Draw_Text(ot, p, font, 0x733E, x + 0x80, y + 0x18, now, rgb, 0x81);
}

/* The arrows at the sides, where there is another page */
static void *_records_arrows(u_long *ot, void *p, ModeArrows *a, s32 left, s32 right, s32 x, s32 y) {
    if (left) {
        p = Draw_Sprite(ot, p, x + 0xC, y + 0x28, &a->c[0], 0x80);
        p = Draw_TexturePage(ot, p, a->c[0].tpage);
    }
    if (right) {
        p = Draw_Sprite(ot, p, x + 0x124, y + 0x28, &a->c[1], 0x80);
        p = Draw_TexturePage(ot, p, a->c[1].tpage);
    }
    return p;
}

/* Where the pages are while they slide (30 to 0): the new one, in *from the old one */
static s32 _slide(s32 slide, s32 now, s32 old, s32 *from) {
    s32 d = slide * slide * 0x140 / 900;

    if (old < now) {
        *from = d - 0x140;
        return d;
    }
    *from = 0x140 - d;
    return -d;
}

/* One of the three tables of a course */
static void *_table(s32 item, u_long *ot, void *p, s32 course, s32 x, s32 y, s32 open, s32 *news) {
    switch (item) {
    case 0: return CourseRecords_DrawTimes(ot, p, course, x, y, open, news, 0);
    case 1: return CourseRecords_DrawTricks(ot, p, course, x, y, open, news, 0);
    case 2: return CourseRecords_DrawTotals(ot, p, course, x, y, open, news, 0);
    }
    return p;
}
#endif

#ifdef NON_MATCHING
/* The records of the courses: from course on, table item opened (closing = 1: just
   being closed). Returns the last state */
s32 CourseRecords_Browse(s32 closing, s32 course, s32 item, s32 *news) {
    s32 st[7];

    st[2] = 0;
    st[4] = 0;
    if (closing == 1) {
        Sound_PlayEffect(4, 0x80);
        st[2] = 1;
        st[4] = 20;
    }
    st[0] = st[1] = course;
    st[3] = item;
    st[5] = 0;
    st[6] = TO32(news);
    _records(CourseRecords_DrawBrowse, st, &st[2]);
    return st[2];
}
#else
INCLUDE_ASM(OVL_ASM_DIR, CourseRecords_Browse);
#endif

#ifdef NON_MATCHING
/* A frame of it. st: 0 course, 1 the one before, 2 state (0 choose, 1 closing, 2
   opening, 3 a table is open, -1 end), 3 table, 4 frames to open or close, 5 frames
   the course still slides, 6 new records */
void *CourseRecords_DrawBrowse(u_long *ot, void *p, s32 hit, s32 *st, s32 x, s32 y) {
    TexCell title = g_CourseRecordsTitle;
    FontBytes font = g_SmallFont;
    ModeArrows arrows = g_CourseRecordsArrows;
    s32 *news = FROM32(s32 *, st[6]);
    s32 courses = g_Setup->coursesOpen;
    s32 state = st[2];
    s32 course = -1, timer = -1, slide = -1;
    s32 turn = 0;
    s32 from = 0, at, i;

    switch (state) {
    case 0:
        if (hit == -1 || st[5] >= 4) {
            break;
        }
        if (hit & 0x830) {
            state = -1;
        } else if (hit & 0x40) {
            Sound_PlayEffect(4, 0x80);
            state = 2;
            timer = 20;
        } else if ((hit & 0x1000) && st[3] > 0) {
            Sound_PlayEffect(1, 0x80);
            st[5] = 0;
            st[3]--;
        } else if ((hit & 0x4000) && st[3] < 2) {
            Sound_PlayEffect(1, 0x80);
            st[5] = 0;
            st[3]++;
        } else {
            turn = 1;
        }
        break;
    case 1:
        if (st[4] == 0) {
            state = 0;
        }
        break;
    case 2:
        if (st[4] == 0) {
            state = 3;
        }
        break;
    case 3:
        if (st[5] >= 4) {
            break;
        }
        if (hit & 0x70) {
            Sound_PlayEffect(4, 0x80);
            state = 1;
            timer = 20;
            slide = 0;
        } else {
            turn = 1;
        }
        break;
    }
    if (turn) {
        if ((hit & 0x8000) && st[0] > 0) {
            course = st[0] - 1;
        } else if ((hit & 0x2000) && st[0] < courses - 1) {
            course = st[0] + 1;
        }
        if (course >= 0) {
            Sound_PlayEffect(5, 0x80);
            slide = 30;
        }
    }

    p = _records_title(ot, p, &title, &font, g_CourseNames[st[0]], g_CourseNames[st[1]], st[5], x, y);
    at = st[5] > 0 ? _slide(st[5], st[0], st[1], &from) : 0;
    switch (st[2]) {
    case 0:
        if (st[5] > 0) {
            for (i = 0; i < 3; i++) {
                p = _table(i, ot, p, st[1], from + x, y + i * 0x30, 0, news);
            }
        }
        for (i = 0; i < 3; i++) {
            p = _table(i, ot, p, st[0], at + x, y + i * 0x30, 0, news);
        }
        if (hit != -1 && st[5] == 0) {
            p = Records_DrawArrows((u32 *)ot, p, x + 0x38, y + 0x3C + st[3] * 0x30, 0x64 - ((g_FrameCount & 0xF) >> 1));
            p = _records_arrows(ot, p, &arrows, st[0] > 0, st[0] < courses - 1, x, y);
        }
        break;
    case 1:
        p = CourseRecords_DrawTables(ot, p, st[3], st[0], st[4], FROM32(s32 *, st[6]), x, y);
        break;
    case 2:
        p = CourseRecords_DrawTables(ot, p, st[3], st[0], 20 - st[4], FROM32(s32 *, st[6]), x, y);
        break;
    case 3:
        if (st[5] == 0) {
            p = _records_arrows(ot, p, &arrows, st[0] > 0, st[0] < courses - 1, x, y);
        }
        if (st[5] > 0) {
            p = _table(st[3], ot, p, st[1], from + x, y, 0x100, news);
        }
        p = _table(st[3], ot, p, st[0], at + x, y, 0x100, news);
        break;
    }

    if (course >= 0) {
        st[1] = st[0];
        st[0] = course;
    }
    if (timer >= 0) {
        st[4] = timer;
    }
    if (slide >= 0) {
        st[5] = slide;
    }
    if (st[4] > 0) {
        st[4]--;
    }
    if (st[5] > 0) {
        st[5]--;
    }
    st[2] = state;
    return p;
}
#else
INCLUDE_ASM(OVL_ASM_DIR, CourseRecords_DrawBrowse);
#endif

#include "ovl/shared/CourseRecords_DrawTables.c"

#include "ovl/shared/CourseRecords_DrawTimes.c"

#include "ovl/shared/CourseRecords_DrawTricks.c"

#include "ovl/shared/CourseRecords_DrawTotals.c"

#include "ovl/shared/Records_DrawRow.c"

#include "ovl/shared/Records_DrawTime.c"

#include "ovl/shared/Records_DrawText.c"

#include "ovl/shared/Records_DrawPoints.c"

#include "ovl/shared/Records_DrawArrows.c"

#ifdef NON_MATCHING
/* The ranking of the big air courses (10 on); mark = the line to point out, -1 none */
void BigAirRecords_Browse(s32 course, s32 mark) {
    s32 st[6];

    st[0] = st[1] = course - 10;
    st[2] = 1;
    st[3] = mark;
    st[4] = 0;
    st[5] = 0;
    _records(BigAirRecords_DrawBrowse, st, &st[2]);
}
#else
INCLUDE_ASM(OVL_ASM_DIR, BigAirRecords_Browse);
#endif

#ifdef NON_MATCHING
/* A frame of it. st: 0 course, 1 the one before, 2 state (-1 end), 3 line, 5 frames
   the course still slides */
void *BigAirRecords_DrawBrowse(u_long *ot, void *p, s32 hit, s32 *st, s32 x, s32 y) {
    TexCell title = g_BigAirRecordsTitle;
    FontBytes font = g_SmallFont2;
    ModeArrows arrows = g_BigAirRecordsArrows;
    s32 state = st[2];
    s32 course = -1;
    s32 at = 0;
    s32 from;

    if (st[5] < 4 && hit != -1) {
        if (hit & 0x870) {
            state = -1;
        } else if ((hit & 0x8000) && st[0] > 0) {
            course = st[0] - 1;
        } else if ((hit & 0x2000) && st[0] < 2) {
            course = st[0] + 1;
        }
        if (course >= 0) {
            Sound_PlayEffect(5, 0x80);
        }
    }
    p = _records_title(ot, p, &title, &font, g_BigAirNames[st[0]], g_BigAirNames[st[1]], st[5], x, y);
    if (st[5] == 0 && hit != -1) {
        p = _records_arrows(ot, p, &arrows, st[0] > 0, st[0] < 2, x, y);
    }
    if (st[5] > 0) {
        at = _slide(st[5], st[0], st[1], &from);
        p = BigAirRecords_DrawTable(ot, p, st[1], from + x, y, st[3], 0);
    }
    p = BigAirRecords_DrawTable(ot, p, st[0], at + x, y, st[3], 0);
    if (course >= 0) {
        st[1] = st[0];
        st[0] = course;
        st[5] = 30;
    }
    if (st[4] > 0) {
        st[4]--;
    }
    if (st[5] > 0) {
        st[5]--;
    }
    st[2] = state;
    return p;
}
#else
INCLUDE_ASM(OVL_ASM_DIR, BigAirRecords_DrawBrowse);
#endif

#include "ovl/shared/BigAirRecords_DrawTable.c"

#include "ovl/shared/BigAirRecords_DrawRow.c"

#include "ovl/shared/BigAirRecords_DrawText.c"

#include "ovl/shared/BigAirRecords_DrawPoints.c"

#ifdef NON_MATCHING
/* The ranking of the half pipe; mark = the line to point out, -1 none */
void HalfPipeRecords_Browse(s32 mark) {
    s32 st[4];

    st[0] = 1;
    st[1] = mark;
    st[3] = 0;
    _records(HalfPipeRecords_DrawBrowse, st, &st[0]);
}
#else
INCLUDE_ASM(OVL_ASM_DIR, HalfPipeRecords_Browse);
#endif

#ifdef NON_MATCHING
/* A frame of it. st: 0 state (-1 end), 1 line */
void *HalfPipeRecords_DrawBrowse(u_long *ot, void *p, s32 hit, s32 *st, s32 x, s32 y) {
    TexCell title = g_HalfPipeRankingTitle;
    s32 state = st[0];

    if (hit != -1 && (hit & 0x870)) {
        state = -1;
    }
    p = Draw_Sprite(ot, p, x + 0x10, y + 0x10, &title, 0x80);
    p = Draw_TexturePage(ot, p, title.tpage);
    p = HalfPipeRecords_DrawTable(ot, p, x, y, st[1], 0);
    st[0] = state;
    return p;
}
#else
INCLUDE_ASM(OVL_ASM_DIR, HalfPipeRecords_DrawBrowse);
#endif

#include "ovl/shared/HalfPipeRecords_DrawTable.c"

#include "ovl/shared/HalfPipeRecords_DrawRow.c"

#include "ovl/shared/HalfPipeRecords_DrawTrickName.c"

#include "ovl/shared/HalfPipeRecords_DrawPoints.c"

#include "ovl/shared/Ranking_Run.c"

#include "ovl/shared/Ranking_Draw.c"

#include "ovl/shared/ParkRecords_DrawTable.c"

#include "ovl/shared/ParkRecords_DrawRow.c"

#include "ovl/shared/ParkRecords_DrawTime.c"

#include "ovl/shared/ParkRecords_DrawGrade.c"

#include "ovl/shared/ParkRecords_DrawTrickCounts.c"

#include "ovl/shared/MenuLink_WaitForOther.c"

#include "ovl/shared/MenuLink_Exchange.c"

#include "ovl/shared/MenuLink_OtherTag.c"

#ifndef PORT /* the movie decoder */
#include "ovl/shared/DecDCTReset.c"

#include "ovl/shared/DecDCTGetEnv.c"

#include "ovl/shared/DecDCTPutEnv.c"

#include "ovl/shared/DecDCTBufSize.c"

#include "ovl/shared/DecDCTin.c"

#include "ovl/shared/DecDCTout.c"

#include "ovl/shared/DecDCTinSync.c"

#include "ovl/shared/DecDCToutSync.c"

#include "ovl/shared/DecDCTinCallback.c"

#include "ovl/shared/DecDCToutCallback.c"

#include "ovl/shared/MDEC_reset.c"

#include "ovl/shared/MDEC_in.c"

#include "ovl/shared/MDEC_out.c"

#include "ovl/shared/MDEC_in_sync.c"

#include "ovl/shared/MDEC_out_sync.c"

#include "ovl/shared/MDEC_status.c"

#include "ovl/shared/MDEC_timeout.c"

INCLUDE_ASM("asm/ovl/mode_sel/nonmatchings/mode_sel", s_mode_sel_8006F704);

INCLUDE_ASM("asm/ovl/mode_sel/nonmatchings/mode_sel", DecDCTvlc);

#include "ovl/shared/DecDCTvlcBuild.c"
#endif
