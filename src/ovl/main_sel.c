#define OVL_MAIN_SEL
#include "ovl/shared.h"
#define OVL_ASM_DIR "asm/ovl/main_sel/nonmatchings/main_sel"

extern u32 g_MenuBlendMode[3];      /* DR_MODE before the semi-transparent parts */
extern u8 g_LinkMyMenuState;          /* link cable: this side's state */
extern u8 g_LinkOtherMenuState;          /* the other side's, 0xFF = it is gone */
extern s32 g_LinkState;         /* link state: 1 leads, 2 follows, -1 broken */
extern s16 g_MenuPlayer;         /* who pressed the button: 0 pad 1, 1 pad 2 */
extern u32 *g_GhostData;        /* the ghost: first word 0 = there is none */
extern u32 *g_NextPrim;        /* next free primitive */
extern void Sound_PlayEffect();   /* sound: effect */
extern void Sound_PlayEffectOn();   /* sound */
extern void Sound_PlayPhraseOn();   /* sound: voice */
extern void Sound_PrepareLoad(void);
extern void Sound_StartLoad();
extern s16 Sound_IsLoading(void);
extern void Music_Stop();   /* music: stop */
extern void Music_Play();   /* music: play */
extern s32 State_GoRace(GameState *state, s32 arg1); /* load the next part */
extern u8 Link_SwapByte(s32 timeout, u8 value);
s16 RaceMenu_Input(s16 item, s16 *ask);
void Menu_Init(DrawTable *ot);
void RaceMenu_EndFrame(DrawTable *ot);
void *RaceMenu_Draw(DrawTable *ot, void *p, s16 state);
void *RaceMenu_DrawQuestion(DrawTable *ot, void *p, s16 n);
void Menu_LoadTim();
void FlyingWord_ResetAll(void);
void *RaceMenu_DrawText(DrawTable *ot, void *p, char *s, s32 x, s32 y, s16 colour, s16 font);
void RiderSelect_Run(DrawTable *ot, s16 player);
void RiderSelect_Load(u32 *file);
void CourseSelect_Run(DrawTable *ot);
void CourseSelect_Load(u32 *file);
void BoardSelect_Run(DrawTable *ot, s16 player);
void BoardSelect_Load(u32 *file);
s16 OptionWindow_Run(DrawTable *ot);
void MusicSelect_Run(DrawTable *ot);
void *CourseRecords_Draw(u_long *ot, void *p, s32 hit, s32 *st, s32 x, s32 y);
void *BigAirRecords_Draw(u_long *ot, void *p, s32 keys, s32 *st, s32 x, s32 y);
void *Ranking_Draw(u_long *ot, void *p, s32 keys, s32 *st, s32 x, s32 y);

#ifdef NON_MATCHING
static void _area(RECT *r, s32 x, s32 y, s32 w, s32 h) {
    r->x = x;
    r->y = y;
    r->w = w;
    r->h = h;
}

#ifndef PORT
#define OTHER_BOARD 0
#define RIDER_BASE(who) (who)
#define RIDER_CHOSEN(player) g_Setup->sel[player].v[0]
#define OWN_BOARD(player) (g_Setup->sel[player].v[0] >= 5) /* Gray and Snowman */
#endif
#ifdef PORT
#include "../port/endless.h"
/* port/own_boards.c: the boards of the board editor (editor/), files in the folder boards */
s32 port_own_boards_find(void);
/* port/own_clothes.c: jackets and trousers of the player's own, 6 and more of each rider */
void port_own_clothes_find(s16 *sel);
void port_own_clothes_gold(s32 won);
int port_unlock_gold(void); /* port/settings.c */
int port_unlock_skeleton(void);
s32 port_own_clothes_of(s32 who, s32 kind); /* 0 jackets, 1 trousers */
void port_own_clothes_show(s32 who, s32 jacket, s32 trousers);
void port_own_clothes_menu(s16 k, s32 suit);
#define IS_SUIT(jacket) ((jacket) >= 3 && (jacket) < 6)
#define OWN_CLOTHES(who, kind) port_own_clothes_of(who, kind)
#define ANY_OWN(who) (OWN_CLOTHES(who, 0) + OWN_CLOTHES(who, 1) != 0)
s32 port_own_boards(void);
s32 port_own_board_now(s32 player);
s32 port_own_board_kind(s32 player);
s32 port_own_board_use(s32 player, s32 n);
s32 port_own_boards_of(s32 style);
s32 port_own_boards_first(s32 style);
s32 port_own_board_style(s32 player, s32 style);
void port_own_board_load(s32 player, s32 cx, s32 cy, s32 x, s32 y);
void port_own_board_word(s32 x, s32 y);
s32 port_own_ring_show(s32 player, const u32 *over[3], s32 *style);
void port_own_ring_hide(void);
/* port/killing_session.c: the other disc's boards, 6 more of each style, and the other discs' songs. g_OtherBoard: the
   board being chosen is one of them */
s32 port_other_boards(void);
s32 port_other_menus(void);
s32 port_metres(void); /* port/units.c */
void port_unit_labels(void);
s32 port_other_board(s32 player);
void port_other_board_set(s32 player, s32 on);
void port_other_board_show(s32 place, s32 n, s32 other);
s32 port_other_tune(s32 n, u32 *start, u32 *end);
s32 port_europe_music(void);
extern s16 g_RandomTunes[]; /* the tune of each piece */
static s32 g_OtherBoard;

/* The ring with the boards of both discs, 12 of each style: the board he is at in front. Returns 0 = there is
   only the game's own ring of 6 */
static s32 OtherBoard_DrawRing(DrawTable *ot, s16 player, s32 board, s32 shade, s16 *spin, s16 *tilt);

/* The other discs' songs are pieces 14 to 29 of the music choice, between the game's own ten and RANDOM (10).
   step: 1 the next piece, -1 the one before. With only European music there are its nine, at the places of the
   game's own, and RANDOM */
static s32 Music_Step(s32 piece, s32 step) {
    u32 start, end;
    s32 i;

    if (port_europe_music()) {
        i = (piece > 9 ? 9 : piece) + step;
        return i < 0 || i > 9 ? piece : i == 9 ? 10 : i;
    }
    i = piece == 10 ? 26 : piece >= 14 ? piece - 4 : piece; /* the place in the row */

    do {
        i += step;
    } while (i >= 10 && i < 26 && !port_other_tune(i - 10, &start, &end));
    return i < 0 || i > 26 ? piece : i == 26 ? 10 : i >= 10 ? i + 4 : i;
}

/* port/rivals.c: the rivals 4 to 6 of the competition as riders to choose. In this menu they
   are riders 7 to 9; in the setup each is one of the first riders, with port_rival(player) */
s32 port_rival(s32 player);
void port_rival_set(s32 player, s32 rival);
s32 port_rival_base(s32 rival);
u8 *port_rival_show(s32 rival);
void port_rival_portrait(s32 rival);
s32 port_rival_names(s32 x, s32 y, s32 cx, s32 cy);
void port_rival_dress(s32 rival, s32 jacket, s32 trousers); /* each 0 to 3 */
void port_guest_dress(s32 who, s32 jacket); /* port/rival_guests.h: 4 to 6; jacket of Boss: 0 his skin, 1 the skeleton of the competition */

int port_unlock_all(void); /* cb2.ini: all riders and boards */
int port_picked_course(int take); /* port/platform.c: cb2pick.exe */

static s32 g_RivalsThere;   /* the disc has their files */
static u8 *g_RivalModel;    /* the one shown */
static u8 *g_SuitModel;     /* the rider shown wears an extra suit */

/* port/suits.c: the extra clothes of riders 2 and 3, three suits each: jackets 3 to 5 */
s32 port_suit(s32 who, s32 n, u32 **upper, u32 **lower, u8 **shape);

static s32 Suits_For(s32 who) {
    u32 *upper, *lower;
    u8 *shape;

    return g_Setup->extraClothes != 0 && port_suit(who, 0, &upper, &lower, &shape);
}

static s32 Rival_Base(s32 who) {
    return who < 7 ? who : port_rival_base(who - 3);
}

static s32 Rival_Chosen(s32 player) {
    s32 rival = port_rival(player);

    if (rival >= 7) { /* Boss, Gray and Snowman in the competition: port/rival_guests.h */
        return rival - 3;
    }
    return rival != 0 && g_RivalsThere ? rival + 3 : g_Setup->sel[player].v[0];
}

static void Rival_Choose(s32 player, s32 who) {
    port_rival_set(player, who < 7 ? 0 : who - 3);
    g_Setup->sel[player].v[0] = Rival_Base(who);
    if (g_Setup->mode == 0 && who >= 4 && who < 7) {
        port_rival_set(player, who + 3);
        g_Setup->sel[player].v[0] = port_rival_base(who + 3);
    }
}

/* Boss: two clothes, each a whole suit, but the trousers of the player's own go with both */
#define IS_BOSS(who) ((who) == 4)
#define WHOLE_BOSS(who) (IS_BOSS(who) && !ANY_OWN(who))
/* the second is the skeleton, which must be won */
#define HAS_SKELETON ((g_Setup->ridersOpen & SKELETON_WON) != 0 || port_unlock_skeleton())
/* Gray and Snowman have no others; their numbers 0 to 2 are the same */
#define HAS_CLOTHES(who) ((who) < 4 || (IS_BOSS(who) && HAS_SKELETON) || (who) >= 7 || ANY_OWN(who))

/* Ordinary clothes for a player whose rider has no suits here. A rival has four jackets and trousers */
static void Suit_Check(s32 player) {
    s16 *v = g_Setup->sel[player].v;
    s32 who = Rival_Chosen(player);

    if (v[2] >= 6 && v[2] - 6 >= OWN_CLOTHES(who, 0)) {
        v[2] = 0;
    }
    if (v[3] >= 6 && v[3] - 6 >= OWN_CLOTHES(who, 1)) {
        v[3] = 0;
    }
    if (IS_BOSS(who)) {
        v[2] = v[2] >= 6 ? v[2] : v[2] == 1 && HAS_SKELETON;
        v[3] = v[3] >= 6 ? v[3] : 0;
        return;
    }
    if ((v[2] > 3 && v[2] < 6) || (v[2] == 3 && who < 7)) {
        if (!Suits_For(who)) {
            v[2] -= 3;
            v[3] = v[2];
        }
    }
    if (v[3] >= 3 && v[3] < 6 && who < 7) {
        v[3] = 0;
    }
}

/* The next jacket (kind 0) or trousers (1) after n, or the one before: the game's, the suits, then the player's own */
static s32 Clothes_Step(s32 who, s32 kind, s32 n, s32 way) {
    s32 all = 6 + OWN_CLOTHES(who, kind);
    s32 first = who >= 7 ? 4 : IS_BOSS(who) && kind == 0 && HAS_SKELETON ? 2 : who >= 4 ? 1 : 3;

    do {
        n += way;
        n = n < 0 ? all - 1 : n >= all ? 0 : n;
    } while (n >= first && n < 6 && (kind != 0 || who >= 4 || !Suits_For(who)));
    return n;
}
#define OTHER_BOARD g_OtherBoard
#define RIDER_BASE(who) Rival_Base(who)
#define RIDER_CHOSEN(player) Rival_Chosen(player)
#define OWN_BOARD(player) (Rival_Chosen(player) == 5 || Rival_Chosen(player) == 6)

extern u16 g_Pad1Pressed, g_Pad1Repeated;
static u32 *g_OwnBoardCourses; /* the menu's file: words 5 to 7 are the model's pictures */

/* The own boards in the style of the one the player has */
static s32 OwnBoard_Others(s32 player) {
    return port_own_boards_of(port_own_board_kind(player) >> 2);
}

/* Show the player's own board: the model's picture of its style, then its colours and picture */
static void OwnBoard_LoadPicture(s32 player) {
    if (port_own_boards() != 0) {
        Menu_LoadTim(g_OwnBoardCourses + g_OwnBoardCourses[(port_own_board_kind(player) >> 2) + 5]);
        port_own_board_load(player, 0x300, 0x1EA, 0x340, 0x140);
    }
}

/* The player takes own board n */
static void OwnBoard_Use(s32 player, s32 n) {
    port_own_board_use(player, n);
    OwnBoard_LoadPicture(player);
}

/* And one of this style */
static void OwnBoard_Style(s32 player, s32 style) {
    port_own_board_style(player, style);
    OwnBoard_LoadPicture(player);
}

/* And the one after it (way 1) or before it (-1) in its style, all around */
static s32 g_OwnRingWay, g_OwnRingSteps; /* the ring is on its way to the next board */

static void OwnBoard_Turn(s32 player, s32 way) {
    s32 n = OwnBoard_Others(player), first = port_own_boards_first(port_own_board_kind(player) >> 2);

    g_OwnRingWay = way;
    g_OwnRingSteps = 8;
    OwnBoard_Use(player, first + (port_own_board_now(player) - first + way + n) % n);
}

/* Left -1, right 1, with more than one board to choose from. Held down, every fifth picture */
static s32 OwnBoard_Way(s32 boards) {
    static s32 wait;
    s32 keys = g_Pad1Pressed & 0xA000;

    if (keys != 0) {
        wait = 0;
    } else if ((g_Pad1Repeated & 0xA000) && ++wait % 5 == 0) {
        keys = g_Pad1Repeated & 0xA000;
    }
    return keys == 0 || boards < 2 ? 0 : keys & 0x8000 ? -1 : 1;
}
#else
/* The modes in which the player may ride the board he has made */
static s32 _own_board_mode(void) {
    s32 mode = g_Setup->mode;

    return mode == 2 || mode == 5 || mode == 7 || mode == 8;
}
#endif

#endif

#ifdef NON_MATCHING
/* The menu before a race. state: memory ghost, file and files[0] files, files[1] what
   to do with the ghost (2: forget it). Returns the next part of the game */
s16 ovl_main_sel_entry(GameState *state) {
    DrawTable ot[2];
    u32 *boarders = FROM32(u32 *, state->file);
    u32 *courses = FROM32(u32 *, state->files[0]);
    u32 *ghost = FROM32(u32 *, state->memory);
    s16 keep = state->files[1];
    s16 ask = 0;   /* the question on the screen; 2: ending without a race */
    s32 item = 0, last = 0;
    s32 replay = 0;
#ifndef PORT
    s32 signs = 0;
#endif
    void *saved = NULL;
    s32 mode, i, r;
    RECT area;
    void *p;
    u_long *org;
    s32 st[8];

    Sound_PrepareLoad();
    VSync(3);
    Sound_StartLoad(g_Setup->mode == 0 ? 4 : 2, 3, -1);
    while (Sound_IsLoading() != 0) {
    }
    Music_Play(3, 2);
    Menu_Init(ot);
#ifdef PORT
    port_other_board_show(-1, 0, 0);
#endif
    RiderSelect_Load(boarders);
    CourseSelect_Load(courses);
    BoardSelect_Load(courses);
    FlyingWord_ResetAll();
    SetDrawMode((DR_MODE *)g_MenuBlendMode, 0, 0, GetTPage(0, 1, 0x140, 0xF0) & 0xFFFF, 0);
    g_MenuPlayer = 0;
    g_Setup->music = g_Setup->course;
#ifdef PORT
    if (port_endless()) {
        g_Setup->music = 10; /* RANDOM: that of each course */
    }
#endif
    if (g_Setup->mode == 3) {
        g_Setup->sel[0].v[1] = 2;
        g_Setup->sel[1].v[1] = 2;
    }
    g_GhostData = ghost;
    if (keep == 2) {
        keep = 0;
        *ghost = 0;
    }
    if (keep == 0 && g_Setup->mode == 0 && g_Setup->course != 0) {
        _area(&area, 0, 0, 0x140, 0x100);
        saved = Heap_Alloc(0x50000);
        StoreImage(&area, saved);
        DrawSync(0);
    }
#ifndef PORT
    if (g_Setup->mode == 0) { /* no boards with a sign in the competition */
        signs = g_Setup->signBoards;
        g_Setup->signBoards = 0;
    }
#endif
#ifdef PORT
    g_RivalsThere = port_rival_names(0x3C0, 0x140, 0x300, 0x1D0);
    port_unit_labels();
    g_OwnBoardCourses = courses;
    port_own_clothes_gold((g_Setup->ridersOpen & GOLD_WON) != 0 || port_unlock_gold());
    port_own_clothes_find(g_Setup->sel[0].v);
    r = port_own_boards_find(); /* the files may be others than last time */
    for (i = 0; i < 2; i++) {
        if (g_Setup->sel[i].v[4] == 23) {
            if (r != 0 && g_Setup->mode == 7 && port_own_board_kind(i) >> 2 != 0) { /* half pipe: free style only */
                g_Setup->sel[i].v[1] = 0;
                r = port_own_board_style(i, 0) ? r : 0;
            }
            if (r != 0) {
                g_Setup->sel[i].v[1] = port_own_board_kind(i);
            } else { /* none left: the first one of the game's */
                g_Setup->sel[i].v[4] = (g_Setup->sel[i].v[1] >> 2) * 6;
            }
        }
    }
    if (r != 0) {
        OwnBoard_LoadPicture(0);
        port_own_board_word(0x1A0, 0xF0);
    }
#endif
    mode = g_Setup->mode;
#ifndef PORT
    if ((mode == 2 || mode == 5 || mode == 7 || mode == 8) && g_Setup->ownBoardStyle != -1) {
        /* the player's own board: the model's picture, his colours and picture */
        Menu_LoadTim(courses + courses[g_Setup->ownBoardStyle + 5]);
        _area(&area, 0x300, 0x1EA, 0x100, 1);
        LoadImage(&area, (u_long *)0x801F1E00);
        _area(&area, 0x340, 0x140, 0x40, 0x40);
        LoadImage(&area, (u_long *)0x801F2000);
    }
#endif
    g_LinkMyMenuState = 5;
    g_LinkOtherMenuState = 5;
    if (mode == 4 && Link_SwapByte(-1, 5) != 5) {
        g_LinkMyMenuState = 0xFF;
    }

    for (;;) {
        if (g_Setup->mode == 4 && ((g_LinkOtherMenuState & 0xF) >= 5 ? g_LinkMyMenuState == 0xFF : 1)) {
            ask = 2;
            break;
        }
        if (ask != 0) {
            p = RaceMenu_Draw(ot, g_NextPrim, 11);
            p = RaceMenu_DrawQuestion(ot, p, ask);
        } else {
            p = RaceMenu_Draw(ot, g_NextPrim, item);
        }
        g_NextPrim = (u32 *)p;
        RaceMenu_EndFrame(ot);
#ifdef PORT
        if (port_picked_course(3) >= 0) { /* cb2pick.exe: START at once (port/platform.c) */
            item = 0x8000 | 4;
        } else
#endif
        item = RaceMenu_Input(item, &ask);
        if (last != (item & 0xF) && ask == 0) {
            Sound_PlayEffect(0, 0x7F, 0);
            last = item;
        }
        if (item & 0x4000) { /* back */
            if (ask != 0) {
                ask = 0;
            } else if ((g_Setup->mode != 0 || g_Setup->course == 0) && g_Setup->mode != 4) {
                ask = 1;
            }
            item &= 0xF;
            continue;
        }
        if (item & 0x8000) {
            item &= 0xF;
            if (ask == 2) {
                break;
            }
            if (ask == 1) {
                ask = 0;
                continue;
            }
            if (item == 4) {
                Sound_PlayPhraseOn(0x20000, 2);
                break;
            }
#ifdef PORT
            if (port_endless() && (item == 1 || item == 2 || item == 5)) { /* the courses come by themselves, with their music */
                Sound_PlayEffect(6, 0x7F, 0);
                continue;
            }
#endif
            switch (item) {
            case 0:
#ifdef PORT /* during a competition only the clothes can change, if there are any */
                if (g_Setup->mode == 0 && g_Setup->course != 0 && !HAS_CLOTHES(RIDER_CHOSEN(0))) {
                    Sound_PlayEffect(6, 0x7F, 0);
                    break;
                }
#endif
                Sound_PlayEffect(4, 0x7F, 0);
                RiderSelect_Run(ot, g_MenuPlayer);
                break;
            case 1:
                if (g_LinkState == 2) {
                    Sound_PlayEffect(6, 0x7F, 0);
                } else {
                    Sound_PlayEffect(4, 0x7F, 0);
                    replay = OptionWindow_Run(ot);
                }
                break;
            case 2:
                if (g_LinkState == 2) {
                    Sound_PlayEffect(6, 0x7F, 0);
                } else {
                    Sound_PlayEffect(4, 0x7F, 0);
                    CourseSelect_Run(ot);
                }
                break;
            case 3:
                if (OWN_BOARD(g_MenuPlayer)) {
                    Sound_PlayEffect(6, 0x7F, 0);
                } else {
                    Sound_PlayEffect(4, 0x7F, 0);
                    BoardSelect_Run(ot, g_MenuPlayer);
                }
                break;
            case 5:
                mode = g_Setup->mode;
                Sound_PlayEffect(mode >= 2 && mode <= 4 ? 4 : 6, 0x7F, 0);
                MusicSelect_Run(ot);
                break;
            }
        }
        if (replay != 0) {
            break;
        }
    }

    if (replay != 0) {
        DrawSync(0);
        Music_Stop();
        if (keep == 0 && g_Setup->mode == 0 && g_Setup->course != 0) {
            Heap_Free(saved);
        }
        Heap_Free(boarders);
        Heap_Free(courses);
        g_Setup->mode = 2;
        State_GoRace(state, 1);
        return 3;
    }

    if (g_LinkMyMenuState != 0xFF) {
        g_LinkMyMenuState = 6;
    }
    if (g_LinkState == 1) {
        g_LinkMyMenuState |= (g_Setup->handicap << 4) | (g_Setup->rules << 6);
    }
    for (i = 0;;) {
        g_NextPrim = (u32 *)RaceMenu_Draw(ot, g_NextPrim, 11);
        RaceMenu_EndFrame(ot);
        if (g_Setup->mode == 4) { /* until the other side is ready too */
            if (g_LinkMyMenuState == 0xFF) {
                ask = 2;
                break;
            }
            if ((g_LinkOtherMenuState & 0xF) == 6) {
                break;
            }
        } else if (++i >= 16) {
            break;
        }
    }
    if (g_LinkState == 2) {
        g_Setup->handicap = (g_LinkOtherMenuState >> 4) & 1;
        g_Setup->rules = g_LinkOtherMenuState >> 6;
    }
    mode = g_Setup->mode;
#ifdef PORT
    if (ask == 0 && port_endless()) {
        port_endless_begin();
        g_Setup->course = port_endless_course();
        ask = 3; /* no records */
    }
#endif
    if (ask == 0 && mode != 0 && mode != 8) { /* the records while loading */
        for (i = 0; i < 11; i++) {
            org = (u_long *)ot[GsGetActiveBuff()].org;
            p = RaceMenu_DrawText(ot, g_NextPrim, "NOW LOADING...", 0xC0, 0x38, 1, 1);
            if (mode >= 2 && mode <= 4) {
                st[0] = st[1] = g_Setup->course;
                st[2] = st[3] = st[4] = st[5] = st[6] = 0;
                p = CourseRecords_Draw(org, p, -1, st, -0xA0, -0x78);
            } else if (mode == 5) {
                st[0] = st[1] = g_Setup->course - 10;
                st[2] = 1;
                st[3] = -1;
                st[4] = st[5] = 0;
                p = BigAirRecords_Draw(org, p, -1, st, -0xA0, -0x78);
            } else if (mode == 7) {
                st[0] = 1;
                st[1] = -1;
                st[2] = st[3] = 0;
                p = Ranking_Draw(org, p, -1, st, -0xA0, -0x78);
            }
            g_NextPrim = (u32 *)p;
            RaceMenu_EndFrame(ot);
        }
    }
    if (g_Setup->mode == 0) {
        Menu_LoadTim(courses + courses[12]);
        Menu_LoadTim(courses + courses[13]);
        DrawSync(0);
#ifndef PORT
        g_Setup->signBoards = signs;
#endif
    }
    DrawSync(0);
    Music_Stop();
    if (keep == 0 && g_Setup->mode == 0 && g_Setup->course != 0) {
        Heap_Free(saved);
    }
    Heap_Free(boarders);
    Heap_Free(courses);
    if (ask == 2) {
        State_GoMainMenu(state, 1);
        return 3;
    }
    if (g_Setup->mode == 0) {
        Sound_PlayEffectOn(0xDC9, 0x800000, 8, 0xC0);
    }
    r = State_GoRace(state, 0);
    return g_Setup->mode == 0 ? r : g_Setup->mode == 8 ? 3 : 6;
}
#else
INCLUDE_ASM(OVL_ASM_DIR, ovl_main_sel_entry);
#endif

extern u16 g_Pad1Held, g_Pad2Held;   /* held, ports 1 and 2 */
extern u16 g_Pad1Pressed, g_Pad2Pressed;   /* new presses */
extern s16 g_MenuPlayer;         /* who pressed the button: 0 pad 1, 1 pad 2 */
extern void Sound_PlayEffect();

#ifdef NON_MATCHING
/* The buttons of the menu before a race, two columns and three rows: 0 boarder,
   1 boarder of player 2, 2 course, 3 board, 4 start, 5 music. Returns the
   item, | 0x8000 chosen, | 0x4000 back; 0x8004 = start. *ask: 1 or 2 while the
   question "ok? yes / no" is on the screen */
s16 RaceMenu_Input(s16 item, s16 *ask) {
    s32 two = 0;
    s32 press = g_Pad1Pressed;
    s32 held = g_Pad1Held;
    s32 i = item;

    if (g_Setup->mode == 3) {
        two = 1;
        press |= g_Pad2Pressed;
        held |= g_Pad2Held;
    }
    if (g_Setup->mode != 4 && *ask != 0) {
        if (press & 0x40) {
            Sound_PlayEffect(4, 0x7F, two);
            return i | 0x8000;
        }
        if (press & 0x30) {
            Sound_PlayEffect(5, 0x7F, two);
            return i | 0x4000;
        }
        if (press & 0x8000) {
            if (*ask == 1) {
                Sound_PlayEffect(0, 0x7F, two);
                *ask = 2;
            }
            return i;
        }
        if (press & 0x2000) {
            if (*ask == 2) {
                Sound_PlayEffect(0, 0x7F, two);
                *ask = 1;
            }
            return i;
        }
        return i & 0xF;
    }
    if (press & 0x30) {
        if (g_Setup->mode != 0) {
            Sound_PlayEffect(5, 0x7F, two);
        }
        return i | 0x4000;
    }
    if (press & 0x800) {
        return 0x8004;
    }
    if (held & 8) {
        return i;
    }
    if (press & 0x40) {
        if (two && (i == 0 || i == 3)) {
            Sound_PlayEffect(4, 0x7F, two);
            g_MenuPlayer = g_Pad1Pressed & 0x40 ? 0 : 1;
        }
        return i | 0x8000;
    }
    /* player 2's boarder is only there with two players */
    two = g_Setup->mode >= 2 && g_Setup->mode <= 4;
    if (press & 0x1000) {
        i -= 2;
        if (i < 0) {
            i += 6;
        }
        if (i == 1 && !two) {
            i = 5;
        }
    } else if (press & 0x4000) {
        i += 2;
        if (i >= 6) {
            i -= 6;
        }
        if (i == 1 && !two) {
            i = 3;
        }
    } else if (press & 0xA000) { /* left, right: the other column */
        i ^= 1;
        if (i == 1 && !two) {
            i = 0;
        }
    }
    return i;
}
#else
INCLUDE_ASM(OVL_ASM_DIR, RaceMenu_Input);
#endif

#include "ovl/shared/Menu_Init.c"

extern u32 g_MenuBlendMode[3];      /* DR_MODE before the semi-transparent parts */
extern u8 g_LinkMyMenuState;          /* link cable: this side's state */
extern u8 g_LinkOtherMenuState;          /* the other side's, 0xFF = it is gone */
extern void GsDrawOt();
extern void GsSetWorkBase();
extern void Link_Close();
extern void FntFlush();
extern void GsSortClear();
extern void GsSwapDispBuff();
extern void GsClearOt();
extern s16 MenuLink_Exchange();
extern u8 MenuLink_OtherTag(void);
extern s32 g_LinkState;         /* link state: 1 leads, 2 follows, -1 broken */
void Menu_ReadPads(void);

#ifdef NON_MATCHING
/* The end of a frame of the menus: read the pads, show the picture, start the
   next one; with the link cable also exchange the choices */
void RaceMenu_EndFrame(DrawTable *ot) {
    DrawTable *o = &ot[GsGetActiveBuff()];
    s32 buf;

    addPrim(&o->org[14], g_MenuBlendMode);
    Menu_ReadPads();
    if (g_MenuShowDebugText != 0) {
        FntFlush(-1);
    }
    DrawSync(0);
    VSync(g_MenuVSyncs);
    GsSwapDispBuff();
    GsSortClear(0, 0, 0, o);
    GsDrawOt(o);
    buf = GsGetActiveBuff();
    GsClearOt(0, 0, &ot[buf]);
    GsSetWorkBase(g_MenuPackets[buf]);
    if (g_Setup->mode == 4 && g_LinkOtherMenuState != 0xFF) {
        if (g_LinkState == -1) {
            g_LinkMyMenuState = 0xFF;
            MenuLink_Exchange(0, g_Setup->sel[0].v, g_Setup->sel[1].v, 0xFF);
            Link_Close();
        } else {
            g_Setup->course = MenuLink_Exchange(g_Setup->course, g_Setup->sel[0].v, g_Setup->sel[1].v, g_LinkMyMenuState);
            g_LinkOtherMenuState = MenuLink_OtherTag();
        }
    }
}
#else
INCLUDE_ASM(OVL_ASM_DIR, RaceMenu_EndFrame);
#endif

#include "ovl/shared/Menu_ReadPads.c"

void *RaceMenu_DrawBackground(DrawTable *ot, void *p, s16 on);
void *RiderSelect_DrawMenuPart(DrawTable *ot, void *p, s16 state);
void *CourseSelect_DrawMenuPart(DrawTable *ot, void *p, s16 state);
void *BoardSelect_DrawMenuPart(DrawTable *ot, void *p, s16 state);
void *MusicSelect_DrawMenuPart(DrawTable *ot, void *p, s16 state);

#ifdef NON_MATCHING
/* Draw the menu: state 0 to 5 the chosen item, 6 to 9 one part alone (the others
   get 11 = dark), 12 the background only */
void *RaceMenu_Draw(DrawTable *ot, void *p, s16 state) {
    s32 n = state & 0xF;
    s32 all = n <= 5 || n == 10 || n == 11 || n == 13;

    if (n == 12) {
        return RaceMenu_DrawBackground(ot, p, 0);
    }
    if (n >= 14) {
        return p;
    }
    p = RaceMenu_DrawBackground(ot, p, 1);
    p = MusicSelect_DrawMenuPart(ot, p, all || n == 9 ? state : 11);
    p = RiderSelect_DrawMenuPart(ot, p, all || n == 6 ? state : 11);
    p = CourseSelect_DrawMenuPart(ot, p, all || n == 7 ? state : 11);
    return BoardSelect_DrawMenuPart(ot, p, all || n == 8 ? state : 11);
}
#else
INCLUDE_ASM(OVL_ASM_DIR, RaceMenu_Draw);
#endif

extern POLY_FT4 *g_RaceMenuPicture;   /* the picture being made */
extern POLY_F4 *g_GaugePart;

#ifdef NON_MATCHING
/* Start a picture: texture page (tx, ty), palette (cx, cy), brightness */
static POLY_FT4 *_menu_pic(POLY_FT4 **cur, void *p, s32 deep, s32 tx, s32 ty, s32 cx, s32 cy, s32 shade) {
    POLY_FT4 *q = p;

    *cur = q;
    setlen(q, 9);
    setcode(q, 0x2C);
    q->tpage = GetTPage(deep, 0, tx, ty);
    q->clut = GetClut(cx, cy);
    q->r0 = q->g0 = q->b0 = shade;
    return q;
}

/* and put it into the list, at entry n (high = behind) */
static void *_menu_add(DrawTable *ot, POLY_FT4 *q, s32 n) {
    addPrim(&ot[GsGetActiveBuff()].org[n], q);
    return q + 1;
}
#endif

#ifdef NON_MATCHING
/* A small symbol, 16 x 16: two of them */
void *RaceMenu_DrawArrow(DrawTable *ot, void *p, s32 x, s32 y, s16 first) {
    POLY_FT4 *q = _menu_pic(&g_RaceMenuPicture, p, 0, 0x240, 0x100, 0x3D0, 0x1C7, 0x7F);
    s32 v = first ? 0 : 0x10;

    MENU_PIC(q, 0xF0, v, 0xFF, v + 0xF, x - 0xA0, y - 0x78, x - 0x90, y - 0x68);
    return _menu_add(ot, q, 10);
}
#else
INCLUDE_ASM(OVL_ASM_DIR, RaceMenu_DrawArrow);
#endif

extern s16 g_GaugeHeights[10];     /* heights of the gauge's parts */

#ifdef NON_MATCHING
/* A gauge: up to ten parts of 9 pixels, higher and higher, from the colour
   rgb[0..2] to rgb[4..6]. way 0: it grows to the left */
void *RaceMenu_DrawGauge(DrawTable *ot, void *p, s32 x, s32 y, s16 value, s16 way, u8 *rgb) {
    POLY_F4 *q = p;
    u32 *entry = &ot[GsGetActiveBuff()].org[14];
    s32 dir = way ? 1 : -1;
    s32 dr = (rgb[4] - rgb[0]) / 10;
    s32 dg = (rgb[5] - rgb[1]) / 10;
    s32 db = (rgb[6] - rgb[2]) / 10;
    s32 n = value / 9;
    s32 i, w, x0;

    for (i = 0; i <= n; i++) {
        w = i < n ? 8 : value % 9;
        if (i == n && w == 0) {
            break;
        }
        g_GaugePart = q;
        setlen(q, 5);
        setcode(q, 0x2A);
        q->r0 = rgb[0] + i * dr;
        q->g0 = rgb[1] + i * dg;
        q->b0 = rgb[2] + i * db;
        x0 = x - 0xA0 + i * dir * 9 - (way ? 0 : w);
        q->x0 = q->x2 = x0;
        q->x1 = q->x3 = x0 + w;
        q->y0 = q->y1 = y - (g_GaugeHeights[i] + 0x78);
        q->y2 = q->y3 = y - 0x78;
        addPrim(entry, q);
        q++;
    }
    return q;
}
#else
INCLUDE_ASM(OVL_ASM_DIR, RaceMenu_DrawGauge);
#endif

#ifdef NON_MATCHING
/* One of eight labels, 80 x 12 */
void *RaceMenu_DrawLabel(DrawTable *ot, void *p, s32 x, s32 y, s16 n) {
    static const u8 v[8] = {0, 0xC, 0x18, 0x24, 0x30, 0x3C, 0xE8, 0xF4};
    POLY_FT4 *q = _menu_pic(&g_RaceMenuPicture, p, 0, 0x240, 0x100, 0x3F0, 0x1C7, 0x7F);
    s32 u = n < 6 ? 0xA0 : 0x70;

    MENU_PIC(q, u, v[n], u + 0x4F, v[n] + 0xB, x - 0xA0, y - 0x78, x - 0x50, y - 0x6C);
    return _menu_add(ot, q, 13);
}
#else
INCLUDE_ASM(OVL_ASM_DIR, RaceMenu_DrawLabel);
#endif

extern s16 g_PlayerSignFrames;         /* frames the sign has been in front */
extern s16 g_PlayerSignGrow[4];      /* how much larger it is then */

#ifdef NON_MATCHING
/* A sign of two pictures (n: 0 or 1), it grows while it is in front. state: 10
   bright, 11 dark */
void *RaceMenu_DrawPlayerSign(DrawTable *ot, void *p, s32 x, s32 y, s16 state, s16 n, s16 front) {
    POLY_FT4 *q;
    s32 shade = state == 10 ? 0x7F : state == 11 ? 0x32 : 0x4C;
    s32 d, u, v;

    if (front) {
        if (++g_PlayerSignFrames >= 4) {
            g_PlayerSignFrames = 3;
        }
    } else {
        g_PlayerSignFrames = 0;
    }
    d = g_PlayerSignGrow[g_PlayerSignFrames];

    q = _menu_pic(&g_RaceMenuPicture, p, 0, 0x240, 0x100, 0x380, 0x1CF, shade);
    v = n ? 0xB0 : 0x80;
    MENU_PIC(q, 0xE0, v, 0xFF, v + 0x2F, x - (d + 0xA0), y - (d + 0x78), x + d - 0x80, y + d - 0x48);
    p = _menu_add(ot, q, front ? 2 : 0x1FFB);

    q = _menu_pic(&g_RaceMenuPicture, p, 0, 0x240, 0x100, 0x390, 0x1CF, shade);
    u = n ? 0xE0 : 0xD0;
    v = n ? 0xE0 : 0x48;
    y -= n ? 0 : 1;
    MENU_PIC(q, u, v, u + 0x1F, v + 0x1F, x - (d + 0xA0), y - (d + 0x70), x + d - 0x80, y + d - 0x50);
    return _menu_add(ot, q, front ? 1 : 0x1FFA);
}
#else
INCLUDE_ASM(OVL_ASM_DIR, RaceMenu_DrawPlayerSign);
#endif

#ifdef NON_MATCHING
/* The question "ok?" with yes and no; the one that is not chosen (n: 1 or 2) is
   darker */
void *RaceMenu_DrawQuestion(DrawTable *ot, void *p, s16 n) {
    static const struct {
        s16 cx, u, v, w, h, x, y;
    } t[3] = {{0x3E0, 0xC8, 0xC0, 0x38, 0x40, -0x1C, -0x20},
              {0x3F0, 0x88, 0xD0, 0x20, 0x20, -0x20, 0},
              {0x3F0, 0xA8, 0xD0, 0x20, 0x20, 0, 0}};
    POLY_FT4 *q;
    s32 i;

    for (i = 0; i < 3; i++) {
        q = _menu_pic(&g_RaceMenuPicture, p, 0, 0x180, 0, t[i].cx, 0x1D0, i == n ? 0x4C : 0x7F);
        MENU_PIC(q, t[i].u, t[i].v, t[i].u + t[i].w - 1, t[i].v + t[i].h - 1, t[i].x, t[i].y, t[i].x + t[i].w,
                 t[i].y + t[i].h);
        p = _menu_add(ot, q, i != 0 ? 1 : 2);
    }
    return p;
}
#else
INCLUDE_ASM(OVL_ASM_DIR, RaceMenu_DrawQuestion);
#endif

extern u32 g_CycledColour[];

#ifdef NON_MATCHING
/* Turn the colours of the palette of RaceMenu_DrawArrow's symbols by one */
void RaceMenu_CycleColours(void) {
    RECT r;

    r.x = 0x3DC;
    r.y = 0x1C7;
    r.w = 1;
    r.h = 1;
    StoreImage(&r, (u_long *)g_CycledColour);
    r.x = 0x3D1;
    r.w = 0xB;
    MoveImage(&r, 0x3D2, 0x1C7);
    r.x = 0x3D1;
    r.w = 1;
    LoadImage(&r, (u_long *)g_CycledColour);
    DrawSync(0);
}
#else
INCLUDE_ASM(OVL_ASM_DIR, RaceMenu_CycleColours);
#endif

#include "ovl/shared/Menu_LoadTim.c"

#include "ovl/shared/RaceMenu_ShakeScreen.c"

/* Up to six words that fly through the picture: */
extern s16 g_FlyX[6];      /* place, */
extern s16 g_FlyY[6];
extern s16 g_FlyStepX[6];      /* step per frame to the middle of the screen, */
extern s16 g_FlyStepY[6];
extern s16 g_FlyWidth[6];      /* size, */
extern s16 g_FlyHeight[6];
extern s16 g_FlyGrow[6];      /* how much larger at each side, */
extern SVECTOR g_FlyTurn[6];  /* rotation; g_FlyFrame: frame, 10 = none is on its way */
extern s16 g_FlyFrame[];

#ifdef NON_MATCHING
/* Word n (its picture is q) flies from its box {x, y, w, h} to the middle of the
   screen and turns and grows, or comes back (back 1), in ten frames. Returns 1
   in the last one */
s16 FlyingWord_Move(DrawTable *ot, s16 *box, s16 back, s16 n, POLY_FT4 *q) {
    MATRIX m;
    SVECTOR in, out[4];
    s32 i, w, h, x, y, k, g;

    if (g_FlyFrame[n] == 10) {
        g_FlyFrame[n] = 0;
        g_FlyTurn[n].vx = 0;
        g_FlyTurn[n].vy = 0;
        g_FlyTurn[n].vz = 0;
        g_FlyWidth[n] = box[2];
        g_FlyHeight[n] = box[3];
        g_FlyX[n] = box[0] + 0xA0;
        g_FlyY[n] = box[1] + 0x78;
        g_FlyStepX[n] = (0xA0 - (g_FlyX[n] + g_FlyWidth[n] / 2)) / 10;
        g_FlyStepY[n] = (0x78 - (g_FlyY[n] + g_FlyHeight[n] / 2)) / 10;
        g_FlyGrow[n] = back ? 140 : 0;
    }
    if (back == 0) {
        g_FlyTurn[n].vz += 410;
        g_FlyGrow[n] += 14;
        k = g_FlyFrame[n];
    } else {
        g_FlyTurn[n].vz -= 410;
        g_FlyGrow[n] -= 14;
        k = 10 - g_FlyFrame[n];
    }
    RotMatrix(&g_FlyTurn[n], &m);
    w = g_FlyWidth[n] / 2;
    h = g_FlyHeight[n] / 2;
    g = g_FlyGrow[n];
    for (i = 0; i < 4; i++) {
        in.vx = i & 1 ? w + g : -w - g;
        in.vy = i & 2 ? h + g : -h - g;
        in.vz = 0;
        ApplyMatrixSV(&m, &in, &out[i]);
    }
    x = g_FlyX[n] - 0xA0 + w + k * g_FlyStepX[n];
    y = g_FlyY[n] - 0x78 + h + k * g_FlyStepY[n];
    q->r0 = q->g0 = q->b0 = 0x7F;
    q->x0 = out[0].vx + x;
    q->y0 = out[0].vy + y;
    q->x1 = out[1].vx + x;
    q->y1 = out[1].vy + y;
    q->x2 = out[2].vx + x;
    q->y2 = out[2].vy + y;
    q->x3 = out[3].vx + x;
    q->y3 = out[3].vy + y;
    addPrim(&ot[GsGetActiveBuff()].org[1], q);
    if (++g_FlyFrame[n] != 10) {
        return 0;
    }
    if (back == 1 && n < 4) {
        Sound_PlayEffect(7, 0x7F, 0);
    }
    return 1;
}
#else
INCLUDE_ASM(OVL_ASM_DIR, FlyingWord_Move);
#endif

extern s16 g_FlyFrame[];

#ifdef NON_MATCHING
void FlyingWord_ResetAll(void) {
    s32 i;

    for (i = 0; i < 6; i++) {
        g_FlyFrame[i] = 10;
    }
}
#else
INCLUDE_ASM(OVL_ASM_DIR, FlyingWord_ResetAll);
#endif

extern POLY_FT4 *g_TextLetter;

#ifdef NON_MATCHING
/* Draw a text at (x, y). colour: 0 normal, 1 bright, 2 dark, 3 red, 4 green,
   5 blue, 6 yellow, 7 violet, 8 light blue; font: 0 to 2 */
void *RaceMenu_DrawText(DrawTable *ot, void *p, char *s, s32 x, s32 y, s16 colour, s16 font) {
    static const struct {
        s16 tx, ty, cx, cy, u, v, w, h;
    } t[3] = {{0x140, 0, 0x3E0, 0x1C7, 0x80, 0, 8, 12},
              {0x180, 0x100, 0x3A0, 0x1CF, 0x80, 0xB0, 8, 12},
              {0x140, 0, 0x310, 0x1D4, 0x60, 0x80, 8, 8}};
    static const u8 rgb[9][3] = {{0x4C, 0x4C, 0x4C}, {0x7F, 0x7F, 0x7F}, {0x32, 0x32, 0x32},
                                 {0xC0, 0x60, 0x60}, {0x60, 0xC0, 0x60}, {0x60, 0x60, 0xC0},
                                 {0xC0, 0xC0, 0x60}, {0xC0, 0x60, 0xC0}, {0x60, 0xC0, 0xC0}};
    s32 w = t[font].w, h = t[font].h;
    s32 len = strlen(s);
    s32 i, c, u, v, e;
    POLY_FT4 *q;

    e = font < 2 ? 1 : 0;
    for (i = 0; i < len; i++) {
        c = (u8)s[i] - ' ';
        if (c == 0) {
            continue;
        }
        q = _menu_pic(&g_TextLetter, p, 0, t[font].tx, t[font].ty, t[font].cx, t[font].cy, 0);
        u = c % 16 * w + t[font].u;
        v = c / 16 * h + t[font].v;
        MENU_PIC(q, u, v, u + w - e, v + h - e, x + i * w - 0xA0, y - 0x78, x + i * w + w - 0xA0, y + h - 0x78);
        if (colour >= 0 && colour < 9) {
            setRGB0(q, rgb[colour][0], rgb[colour][1], rgb[colour][2]);
        }
        p = _menu_add(ot, q, 5);
    }
    return p;
}
#else
INCLUDE_ASM(OVL_ASM_DIR, RaceMenu_DrawText);
#endif

void *Menu_DrawTopPicture(DrawTable *ot, void *p, s16 on);
void *RaceMenu_DrawWall(DrawTable *ot, void *p, s16 on);
void *RaceMenu_DrawStreet(DrawTable *ot, void *p, s16 on);
void *RaceMenu_DrawFire(DrawTable *ot, void *p, s16 on);

#ifdef NON_MATCHING
/* The background of the menus, darker when not on */
void *RaceMenu_DrawBackground(DrawTable *ot, void *p, s16 on) {
    p = Menu_DrawTopPicture(ot, p, on);
    p = RaceMenu_DrawWall(ot, p, on);
    p = RaceMenu_DrawStreet(ot, p, on);
    return RaceMenu_DrawFire(ot, p, on);
}
#else
INCLUDE_ASM(OVL_ASM_DIR, RaceMenu_DrawBackground);
#endif

extern POLY_FT4 *g_BackgroundPicture;

#ifdef NON_MATCHING
/* The wall, 64 x 64 again and again */
void *RaceMenu_DrawWall(DrawTable *ot, void *p, s16 on) {
    POLY_FT4 *q;
    s32 i, k, x, y;

    for (i = 0; i < 5; i++) {
        for (k = 0; k < 4; k++) {
            q = _menu_pic(&g_BackgroundPicture, p, 0, 0x1C0, 0x100, 0x320, 0x1C7, on ? 0x4C : 0x32);
            x = i * 64 - 0xA0;
            y = k * 64 - 0x78;
            MENU_PIC(q, 0xC0, 0xC0, 0xFF, 0xFF, x, y, x + 64, y + 64);
            p = _menu_add(ot, q, 0x1FFF);
        }
    }
    return p;
}
#else
INCLUDE_ASM(OVL_ASM_DIR, RaceMenu_DrawWall);
#endif

#include "ovl/shared/Menu_DrawTopPicture.c"

#ifdef NON_MATCHING
/* The street in front of it, in three parts */
void *RaceMenu_DrawStreet(DrawTable *ot, void *p, s16 on) {
    static const struct {
        s16 tx, ty, v, x, y, w, h;
    } t[3] = {{0x180, 0x100, 0, -0xA0, 0x18, 0x80, 0x60},
              {0x180, 0x100, 0x60, 0x20, 0x28, 0x80, 0x50},
              {0x140, 0, 0, -0x20, 0x38, 0x40, 0x40}};
    POLY_FT4 *q;
    s32 i;

    for (i = 0; i < 3; i++) {
        q = _menu_pic(&g_BackgroundPicture, p, 1, t[i].tx, t[i].ty, 0x300, 0x1C1, on ? 0x4C : 0x32);
        MENU_PIC(q, 0, t[i].v, t[i].w, t[i].v + t[i].h, t[i].x, t[i].y, t[i].x + t[i].w, t[i].y + t[i].h);
        p = _menu_add(ot, q, 0x1FFD);
    }
    return p;
}
#else
INCLUDE_ASM(OVL_ASM_DIR, RaceMenu_DrawStreet);
#endif

extern s16 g_FireFrame;

#ifdef NON_MATCHING
/* The fire in the barrel: six pictures of 64 x 16, two frames each */
void *RaceMenu_DrawFire(DrawTable *ot, void *p, s16 on) {
    static const s16 x[6] = {-0x8C, -0x89, -0x8B, -0x8C, -0x8A, -0x8B};
    POLY_FT4 *q;
    s32 i, u, v;

    if (++g_FireFrame >= 12) {
        g_FireFrame = 0;
    }
    i = g_FireFrame / 2;
    q = _menu_pic(&g_BackgroundPicture, p, 0, 0x140, 0, 0x310 + i * 0x10, 0x1CF, on ? 0x4C : 0x32);
    u = i % 2 * 0x40;
    v = i / 2 * 0x10 + 0x40;
    MENU_PIC(q, u, v, u + 0x40, v + 0x10, x[i], 0x1A, x[i] + 0x40, 0x2A);
    return _menu_add(ot, q, 0x1FFA);
}
#else
INCLUDE_ASM(OVL_ASM_DIR, RaceMenu_DrawFire);
#endif

s16 RiderSelect_Next(s16 who, s16 way);
void *RiderSelect_DrawPortrait(DrawTable *ot, void *p, s32 x, s32 y, s16 state, s16 who);
void *RiderSelect_DrawName(DrawTable *ot, void *p, s32 x, s32 y, s16 state, s16 who);
void *RiderSelect_DrawSpot(DrawTable *ot, void *p, s16 state);
void *RiderSelect_DrawWord(DrawTable *ot, void *p, s32 x, s32 y, s16 state);

#ifdef NON_MATCHING
/* With L1 held, left and right change the boarder in the menu itself */
static void _quick_boarder(s16 player, s32 press) {
#ifndef PORT
    s16 *who = &g_Setup->sel[player].v[0];
#endif

    if (press & 0x2000) {
        Sound_PlayEffect(3, 0x7F, 0);
#ifdef PORT
        Rival_Choose(player, RiderSelect_Next(Rival_Chosen(player), -1));
#else
        *who = RiderSelect_Next(*who, -1);
#endif
    } else if (press & 0x8000) {
        Sound_PlayEffect(3, 0x7F, 0);
#ifdef PORT
        Rival_Choose(player, RiderSelect_Next(Rival_Chosen(player), 1));
#else
        *who = RiderSelect_Next(*who, 1);
#endif
    }
#ifdef PORT
    Suit_Check(player);
#endif
}

/* Both players the same boarder in the same clothes */
static s32 _same_boarder(void) {
    s16 *a = g_Setup->sel[0].v, *b = g_Setup->sel[1].v;

    return a[0] == b[0] && a[2] == b[2] && a[3] == b[3];
}

#ifdef PORT
static void _next_jacket(s16 *v, s32 who) {
    if (IS_BOSS(who)) {
        *v = *v != 1 && HAS_SKELETON;
        return;
    }
    if (who >= 7) {
        *v = *v >= 3 ? 0 : *v + 1;
        return;
    }
#else
static void _next_jacket(s16 *v) {
#endif
#ifdef PORT
    if (IS_SUIT(*v)) { /* the next suit */
        *v = 3 + (*v - 2) % 3;
        return;
    }
#endif
    if (++*v >= 3) {
        *v = 0;
    }
}
#endif

#ifdef NON_MATCHING
/* The boarder part of the menu. State: 0 chosen, | 0x3000 chosen but bright
   without a jump, 6 alone in front, 10 bright, 11 dark */
void *RiderSelect_DrawMenuPart(DrawTable *ot, void *p, s16 state) {
    Sel5 *sel = g_Setup->sel;
    s32 mode = g_Setup->mode;
    s32 word = state;
    s32 on;

    if (mode == 3) {
        if (((g_Pad1Held | g_Pad2Held) & 8) && (state & 0xF) == 0) {
            _quick_boarder(0, g_Pad1Pressed);
            _quick_boarder(1, g_Pad2Pressed);
#ifdef PORT
            if (RIDER_CHOSEN(0) == RIDER_CHOSEN(1) && sel[0].v[2] == sel[1].v[2] &&
                ((IS_SUIT(sel[0].v[2]) && RIDER_CHOSEN(0) < 7) || sel[0].v[3] == sel[1].v[3])) {
                _next_jacket(&sel[1].v[2], RIDER_CHOSEN(1));
#else
            if (sel[0].v[0] == sel[1].v[0] && sel[0].v[2] == sel[1].v[2] && sel[0].v[3] == sel[0].v[2]) {
                _next_jacket(&sel[1].v[2]);
#endif
            }
        }
    } else if ((mode != 0 || g_Setup->course == 0) && (g_Pad1Held & 8) && state == 0) {
        _quick_boarder(0, g_Pad1Pressed);
    }
#ifdef PORT
    Suit_Check(0);
    Suit_Check(1);
#else
    /* boarders 2 and 3 have only whole suits */
    if (g_Setup->extraClothes != 0 && mode != 0) {
        if (sel[0].v[0] == 2 || sel[0].v[0] == 3) {
            sel[0].v[3] = sel[0].v[2];
        }
        if (sel[1].v[0] == 2 || sel[1].v[0] == 3) {
            sel[1].v[3] = sel[1].v[2];
        }
    }
#endif
    if (state & 0x3000) {
        if ((state & 0xF) == 0) {
            word = 10;
        }
    } else if (state == 6) {
        word = 10;
        state = 11;
    }
    p = RiderSelect_DrawWord(ot, p, 4, 0x10, word);
    if (mode == 3) {
        on = (state & 0xF) == 0;
        p = RiderSelect_DrawName(ot, p, 0x98, 0x10, on ? 10 : 11, RIDER_CHOSEN(0));
        p = RiderSelect_DrawName(ot, p, 0x98, 0x33, on ? 10 : 11, RIDER_CHOSEN(1));
        p = RaceMenu_DrawPlayerSign(ot, p, 0x77, 7, on ? 10 : 11, 0, on);
        p = RaceMenu_DrawPlayerSign(ot, p, 0x77, 0x2A, on ? 10 : 11, 1, on);
    } else {
        p = RiderSelect_DrawPortrait(ot, p, 0x7A, 0xC, state, RIDER_CHOSEN(0));
        p = RiderSelect_DrawName(ot, p, 0x40, 0x36, state, RIDER_CHOSEN(0));
    }
    p = RiderSelect_DrawSpot(ot, p, state & 0xF);
    /* link cable: the second console gives way */
    if (mode == 4 && _same_boarder() && g_LinkState == 2) {
#ifdef PORT
        _next_jacket(&sel[0].v[2], RIDER_CHOSEN(0));
#else
        _next_jacket(&sel[0].v[2]);
#endif
    }
    return p;
}
#else
INCLUDE_ASM(OVL_ASM_DIR, RiderSelect_DrawMenuPart);
#endif

extern POLY_FT4 *g_RiderPicture;
extern s16 g_RiderShown[];       /* the boarder each player is choosing, */
extern s16 g_RiderClothes[2][2];   /* his jacket and trousers */
extern s16 g_RiderWordBox[4];      /* box of a flying word */
extern s32 g_RiderModelPlace[];       /* the boarder's place */
extern s16 g_RiderModelTurn[];       /* and rotation */
s32 RaceMenu_ShakeScreen(void);
void RiderSelect_Dress(s16 *sel, s16 k);
void RiderSelect_SetLight(void);
void RiderModel_Make(s16 who);
s16 RiderSelect_ChooseRider(DrawTable *ot, s16 player);
s16 RiderSelect_ChooseClothes(DrawTable *ot, s16 player);

#ifdef NON_MATCHING
#ifndef PORT
#define HAS_CLOTHES(who) ((who) < 4)
#endif

static void _set_box(s16 *box, s32 x, s32 y, s32 w, s32 h) {
    box[0] = x;
    box[1] = y;
    box[2] = w;
    box[3] = h;
}

#ifdef PORT
/* The words BOARDER and BOARD are larger in the pictures of the other disc */
#define OTHER_MENUS port_other_menus()
#define METRES(feet) (port_metres() ? ((feet) * 3 + 5) / 10 : (feet))
#else
#define OTHER_MENUS 0
#define METRES(feet) (feet)
#endif

/* The picture of a word that flies (FlyingWord_Move places it), palette (0x300, cy).
   The packet pointer g_NextPrim goes on behind it */
static POLY_FT4 *_fly_title(POLY_FT4 **cur, void *p, s32 cy, s32 v0, s32 u1, s32 v1) {
    POLY_FT4 *q = _menu_pic(cur, p, 1, 0x1C0, 0x100, 0x300, cy, 0x7F);

    q->u0 = q->u2 = 0;
    q->u1 = q->u3 = u1;
    q->v0 = q->v1 = v0;
    q->v2 = q->v3 = v1;
    g_NextPrim = (u32 *)(q + 1);
    return q;
}

static POLY_FT4 *_boarder_word(void *p) {
    if (OTHER_MENUS) {
        _set_box(g_RiderWordBox, -0x9C, -0x78, 0x78, 0x60);
        return _fly_title(&g_RiderPicture, p, 0x1C2, 0, 0x77, 0x5F);
    }
    _set_box(g_RiderWordBox, -0x9C, -0x68, 0x78, 0x20);
    return _fly_title(&g_RiderPicture, p, 0x1C2, 0, 0x77, 0x1F);
}
#endif

#ifdef NON_MATCHING
/* The boarder window from the menu and back: choose the boarder (RiderSelect_ChooseRider),
   then, for the first four, the clothes (RiderSelect_ChooseClothes) */
void RiderSelect_Run(DrawTable *ot, s16 player) {
    s16 none[2];
    s32 i, k, r, state, end;
    s32 free = g_Setup->mode != 0 || g_Setup->course == 0; /* not during a competition */
    POLY_FT4 *q;

    g_RiderModelPlace[0] = 0;
    g_RiderModelPlace[1] = -0x400;
    g_RiderModelPlace[2] = 0x2400;
    g_RiderModelTurn[0] = g_RiderModelTurn[1] = g_RiderModelTurn[2] = 0;
    for (k = 0; k < 2; k++) {
        g_RiderShown[k] = RIDER_CHOSEN(k);
        g_RiderClothes[k][0] = g_Setup->sel[k].v[2];
        g_RiderClothes[k][1] = g_Setup->sel[k].v[3];
    }
    RiderSelect_SetLight();
    RiderModel_Make(g_RiderShown[player]);
    none[0] = none[1] = 0;
    for (i = 0; i < 4; i++) {
        RiderSelect_Dress(none, i);
    }
    if (HAS_CLOTHES(g_RiderShown[player])) {
        RiderSelect_Dress(g_RiderClothes[player], g_RiderShown[player]);
    }
#ifdef PORT
    RiderModel_Make(g_RiderShown[player]); /* a rival's clothes go where those above are, a suit has a model */
#endif
    do {
        q = _boarder_word(RaceMenu_Draw(ot, g_NextPrim, 11));
        end = FlyingWord_Move(ot, g_RiderWordBox, 0, 0, q);
        RaceMenu_EndFrame(ot);
    } while (!end);

    for (;;) {
        if (free) {
            r = RiderSelect_ChooseRider(ot, player);
            if (r == 0 || !HAS_CLOTHES(g_RiderShown[player])) {
                break;
            }
        }
        r = RiderSelect_ChooseClothes(ot, player);
        if (!free || r == 1) {
            break;
        }
        RiderSelect_Dress(g_RiderClothes[player], g_RiderShown[player]);
#ifdef PORT
        RiderModel_Make(g_RiderShown[player]);
#endif
    }
    if (r != 0) {
        for (k = 0; k < 2; k++) {
#ifdef PORT
            if (g_RiderShown[k] < 7 && IS_SUIT(g_RiderClothes[k][0]) && !Suits_For(g_RiderShown[k])) { /* no clothes to choose */
                g_RiderClothes[k][0] = 0;
                g_RiderClothes[k][1] = 0;
            }
            Rival_Choose(k, g_RiderShown[k]);
#else
            g_Setup->sel[k].v[0] = g_RiderShown[k];
#endif
            g_Setup->sel[k].v[2] = g_RiderClothes[k][0];
            g_Setup->sel[k].v[3] = g_RiderClothes[k][1];
        }
    }

    state = 11;
    for (end = 0;;) {
        q = _boarder_word(RaceMenu_Draw(ot, g_NextPrim, state));
        if (!end) {
            end = FlyingWord_Move(ot, g_RiderWordBox, 1, 0, q);
        } else if (RaceMenu_ShakeScreen()) {
            RaceMenu_EndFrame(ot);
            return;
        }
        RaceMenu_EndFrame(ot);
        if (end) {
            state = 6;
        }
    }
}
#else
INCLUDE_ASM(OVL_ASM_DIR, RiderSelect_Run);
#endif

/* A 3D object (GsCOORDINATE2, GsDOBJ2) */

extern u32 *g_JacketTims[4][3];  /* clothes of the first four boarders: jackets */
extern u32 *g_TrousersTims[4][3];  /* and trousers */
void Menu_LoadTim();

extern Coord2 g_RiderModelCoord;     /* the boarder: where he is */
extern s16 g_RiderMoveLengths[7][2];   /* of each boarder two movements: length, */
extern s16 g_RiderMoveStarts[7][2];   /* first frame, */
extern u8 *g_RiderMoveData[7][2];   /* data */
extern u8 *g_RiderModels[7];      /* and his models */
extern s16 g_RiderLabels[6];      /* the boarder window: the six labels, */
extern s16 g_RiderGauges[7][6];   /* the gauges of the seven boarders, */
extern s16 g_RiderGaugePlaces[6][2];   /* where they are */
extern u8 g_RiderGaugeColours[3][8];    /* and their colours */
extern void GsMapModelingData();
extern void GsInitCoordinate2();

#ifdef NON_MATCHING
/* Get everything for the boarder window. The file starts with a table of where
   things are: for each of the first four boarders three pairs of clothes, for
   all of them two movements and the models */
void RiderSelect_Load(u32 *file) {
    static const s16 value[7][6] = {{6, 8, 4, 4, 6, 2},   {4, 4, 8, 1, 2, 10},   {4, 6, 4, 2, 6, 6},
                                    {5, 6, 2, 10, 10, 2}, {8, 8, 8, 7, 10, 8},   {8, 10, 2, 10, 10, 1},
                                    {4, 2, 10, 0, 10, 10}};
    static const s16 place[6][2] = {{20, 112}, {20, 158}, {20, 204}, {220, 112}, {220, 158}, {220, 204}};
    static const s16 label[6] = {3, 4, 5, 6, 7, 0};
    static const u8 colour[3][2][3] = {{{0x40, 0x7F, 0x7F}, {0, 0, 0x7F}},
                                       {{0x60, 0x7F, 0x60}, {0, 0x7F, 0}},
                                       {{0xC0, 0x40, 0x40}, {0x7F, 0, 0}}};
    u32 *t = file + 1;
    s32 i, k;

    for (i = 0; i < 3; i++) {
        for (k = 0; k < 3; k++) {
            g_RiderGaugeColours[i][k] = colour[i][0][k];
            g_RiderGaugeColours[i][4 + k] = colour[i][1][k];
        }
    }
    for (i = 0; i < 6; i++) {
        for (k = 0; k < 7; k++) {
            g_RiderGauges[k][i] = value[k][i];
        }
        g_RiderGaugePlaces[i][0] = place[i][0];
        g_RiderGaugePlaces[i][1] = place[i][1];
        g_RiderLabels[i] = label[i];
    }
    for (i = 0; i < 7; i++) {
        if (i < 4) {
            for (k = 0; k < 3; k++) {
                g_JacketTims[i][k] = file + *t++;
                g_TrousersTims[i][k] = file + *t++;
            }
        }
        for (k = 0; k < 2; k++) {
            g_RiderMoveData[i][k] = (u8 *)(file + *t++);
            g_RiderMoveLengths[i][k] = ((u32 *)g_RiderMoveData[i][k])[1];
            g_RiderMoveStarts[i][k] = ((u32 *)g_RiderMoveData[i][k])[3];
        }
        g_RiderModels[i] = (u8 *)(file + *t++);
        GsMapModelingData(g_RiderModels[i] + 4);
    }
    GsInitCoordinate2(0, &g_RiderModelCoord);
}
#else
INCLUDE_ASM(OVL_ASM_DIR, RiderSelect_Load);
#endif

extern u16 g_Pad1Repeated, g_Pad2Repeated; /* released, ports 1 and 2 */
void *RiderSelect_DrawWindowGauges(DrawTable *ot, void *p, s16 player, s16 *value, s16 title);
void *RiderSelect_DrawWindow(DrawTable *ot, void *p, s16 player, s16 title);
void RiderSelect_ShowChosen(DrawTable *ot, s16 player);

#ifdef NON_MATCHING
/* The gauges grow to the boarder's values */
#ifdef PORT
/* The rivals', by the same measure as the others' from their abilities in port/rivals.c */
static s16 *Rival_Gauges(s32 who) {
    static s16 value[3][6] = {{6, 6, 6, 6, 6, 8}, {4, 4, 10, 4, 6, 10}, {8, 10, 4, 8, 6, 2}};

    return who < 7 ? g_RiderGauges[who] : value[who - 7];
}
#define RIDER_GAUGES(who) Rival_Gauges(who)
#else
#define RIDER_GAUGES(who) g_RiderGauges[who]
#endif

static void _grow_gauges(s16 player, s16 *value) {
    s32 i, max;

    for (i = 0; i < 6; i++) {
        max = RIDER_GAUGES(g_RiderShown[player])[i] * 9;
        value[i] += 8;
        if (value[i] > max) {
            value[i] = max;
        }
    }
}

/* Player 2 has his own pad */
static void _use_pad(s16 player) {
    if (g_Setup->mode == 3 && player == 1) {
        g_Pad1Pressed = g_Pad2Pressed;
        g_Pad1Held = g_Pad2Held;
        g_Pad1Repeated = g_Pad2Repeated;
    }
}

/* The window belongs to both players */
static void _use_both_pads(void) {
    if (g_Setup->mode == 3) {
        g_Pad1Pressed |= g_Pad2Pressed;
        g_Pad1Held |= g_Pad2Held;
        g_Pad1Repeated |= g_Pad2Repeated;
    }
}
#endif

#ifdef NON_MATCHING
/* Choose the boarder: left and right push him out of the picture and the next one
   in. Returns 1 chosen, 0 back */
s16 RiderSelect_ChooseRider(DrawTable *ot, s16 player) {
    static const s16 speed[10] = {768, 1024, 1024, 1280, 1280, 1024, 768, 512, 256, 256};
    s16 value[6];
    s32 free = g_Setup->mode != 0 || g_Setup->course == 0;
    s32 i, end, chosen;
    s32 way = 0, step = 0;
    void *p;
    POLY_FT4 *q;

    for (i = 0; i < 6; i++) {
        value[i] = 0;
    }
    for (end = 0;;) {
        p = RaceMenu_Draw(ot, g_NextPrim, 12);
        q = _boarder_word(RiderSelect_DrawWindowGauges(ot, p, player, value, end));
        if (!end) {
            end = FlyingWord_Move(ot, g_RiderWordBox, 1, 0, q);
        } else if (RaceMenu_ShakeScreen()) {
            RaceMenu_EndFrame(ot);
            break;
        }
        RaceMenu_EndFrame(ot);
        g_RiderModelTurn[1] += 0x40;
        _grow_gauges(player, value);
    }

    for (;;) {
        RaceMenu_CycleColours();
        p = RaceMenu_Draw(ot, g_NextPrim, 12);
        p = RiderSelect_DrawWindowGauges(ot, p, player, value, 1);
        if (g_Setup->mode == 3) {
            p = RaceMenu_DrawPlayerSign(ot, p, 0x10, 0x20, 10, player, 1);
        }
        if (way == 0 && free) {
            p = RaceMenu_DrawArrow(ot, p, 0xC8, 0x68, 1);
            p = RaceMenu_DrawArrow(ot, p, 0x68, 0x68, 0);
        }
        g_NextPrim = (u32 *)p;
        RaceMenu_EndFrame(ot);
        g_RiderModelTurn[1] += 0x40;
        _grow_gauges(player, value);
        if (way != 0) {
            g_RiderModelPlace[0] += way * speed[step++];
            if (step == 4) {
                g_RiderModelPlace[0] = way < 0 ? 0x1000 : -0x1000;
                g_RiderShown[player] = RiderSelect_Next(g_RiderShown[player], way);
#ifdef PORT
                if (HAS_CLOTHES(g_RiderShown[player])) { /* a rival and rider 0 have theirs in the same place */
                    Sel5 *sel = &g_Setup->sel[player];
                    s32 own = g_RiderShown[player] == Rival_Chosen(player);
                    s16 *wear = g_RiderClothes[player];

                    wear[0] = own ? sel->v[2] : 0;
                    wear[1] = own ? sel->v[3] : 0;
                    RiderSelect_Dress(wear, g_RiderShown[player]);
                }
#endif
                RiderModel_Make(g_RiderShown[player]);
                for (i = 0; i < 6; i++) {
                    value[i] = 0;
                }
            }
            if (step == 10) {
                way = 0;
                step = 0;
            }
            continue;
        }
        _use_pad(player);
        if (g_Pad1Pressed & 0x40) {
            Sound_PlayEffect(4, 0x7F, 0);
            chosen = 1;
            break;
        }
        if (g_Pad1Pressed & 0x30) {
            Sound_PlayEffect(5, 0x7F, 0);
            chosen = 0;
            break;
        }
        if (free) {
            if (g_Pad1Pressed & 0x8000) {
                Sound_PlayEffect(3, 0x7F, 0);
                way = 1;
            } else if (g_Pad1Pressed & 0x2000) {
                Sound_PlayEffect(3, 0x7F, 0);
                way = -1;
            }
        }
    }

    if (chosen && !HAS_CLOTHES(g_RiderShown[player])) {
        RiderSelect_ShowChosen(ot, player);
    }
    for (;;) {
        p = RaceMenu_Draw(ot, g_NextPrim, 12);
        q = _boarder_word(RiderSelect_DrawWindowGauges(ot, p, player, value, 0));
        end = FlyingWord_Move(ot, g_RiderWordBox, 0, 0, q);
        RaceMenu_EndFrame(ot);
        if (end) {
            return chosen;
        }
        if (HAS_CLOTHES(g_RiderShown[player])) {
            g_RiderModelTurn[1] += 0x40;
        }
        _grow_gauges(player, value);
    }
}
#else
INCLUDE_ASM(OVL_ASM_DIR, RiderSelect_ChooseRider);
#endif

void *RiderSelect_DrawLabels(DrawTable *ot, void *p, s16 second);

#ifdef NON_MATCHING
/* The second word of the title (the clothes), flying as word 4 */
static void *_clothes_word(DrawTable *ot, void *p, s16 back) {
    POLY_FT4 *q = _menu_pic(&g_RiderPicture, p, 0, 0x240, 0x100, 0x3F0, 0x1CF, 0x7F);

    q->u0 = q->u2 = 0x50;
    q->u1 = q->u3 = 0xA0;
    q->v0 = q->v1 = 0x18;
    q->v2 = q->v3 = 0x30;
    _set_box(g_RiderWordBox, -0x50, -0x60, 0x78, 0x20);
    FlyingWord_Move(ot, g_RiderWordBox, back, 4, q);
    return q + 1;
}
#endif

#ifdef NON_MATCHING
/* Choose jacket (row 0) and trousers (row 1) of the boarder. Returns 1 chosen,
   0 back */
s16 RiderSelect_ChooseClothes(DrawTable *ot, s16 player) {
    s32 who = g_RiderShown[player];
    s16 *wear = g_RiderClothes[player];
    Sel5 *sel = &g_Setup->sel[player];
#ifdef PORT /* both: the suits come after the last jacket, then clothes of the player's own */
    s32 suit = WHOLE_BOSS(who) || (IS_SUIT(wear[0]) && who < 7);
#else
    s32 jackets = 3, trousers = 3;
    s32 suit = g_Setup->extraClothes != 0 && g_Setup->mode != 0 && (who == 2 || who == 3);
#endif
    s32 row = 0;
    s32 end, chosen, way, y;
    s16 *w;
    void *p;

    if (who != RIDER_CHOSEN(player)) {
        wear[0] = 0;
        wear[1] = 0;
#ifdef PORT
        suit = WHOLE_BOSS(who);
#endif
    }
    for (end = 0;;) {
        p = RaceMenu_Draw(ot, g_NextPrim, 12);
        p = RiderSelect_DrawWindow(ot, p, player, end);
        g_NextPrim = (u32 *)p;
        if (!end) {
            p = _boarder_word(_clothes_word(ot, p, 1));
            end = FlyingWord_Move(ot, g_RiderWordBox, 1, 0, p);
        } else if (RaceMenu_ShakeScreen()) {
            RaceMenu_EndFrame(ot);
            break;
        }
        RaceMenu_EndFrame(ot);
        g_RiderModelTurn[1] += 0x40;
    }

    for (;;) {
        RaceMenu_CycleColours();
        p = RaceMenu_Draw(ot, g_NextPrim, 12);
        p = RiderSelect_DrawWindow(ot, p, player, 1);
        if (!suit) {
            p = RiderSelect_DrawLabels(ot, p, row);
        }
        if (g_Setup->mode == 3) {
            p = RaceMenu_DrawPlayerSign(ot, p, 0x10, 0x20, 10, player, 1);
        }
        y = suit ? 0x68 : row == 0 ? 0x58 : 0x88;
        p = RaceMenu_DrawArrow(ot, p, 0xC8, y, 1);
        p = RaceMenu_DrawArrow(ot, p, 0x68, y, 0);
        g_NextPrim = (u32 *)p;
        RaceMenu_EndFrame(ot);
        g_RiderModelTurn[1] += 0x40;
        _use_pad(player);
        if (g_Pad1Pressed & 0x40) {
            if (g_Setup->mode == 3 && g_RiderClothes[0][0] == g_RiderClothes[1][0] && g_RiderClothes[0][1] == g_RiderClothes[1][1] &&
                g_RiderShown[0] == g_RiderShown[1]) {
                Sound_PlayEffect(6, 0x7F, 0); /* not the same for both */
            } else {
                Sound_PlayEffect(4, 0x7F, 0);
                chosen = 1;
                break;
            }
        }
        if (g_Pad1Pressed & 0x30) {
            Sound_PlayEffect(5, 0x7F, 0);
            chosen = 0;
            break;
        }
        way = g_Pad1Pressed & 0x8000 ? 1 : g_Pad1Pressed & 0x2000 ? -1 : 0;
        if (way != 0) {
            Sound_PlayEffect(3, 0x7F, 0);
            w = &wear[suit ? 0 : row];
#ifdef PORT
            *w = Clothes_Step(who, suit ? 0 : row, *w, way);
#else
            *w += way;
            if (*w >= (row == 0 ? jackets : trousers)) {
                *w = 0;
            } else if (*w < 0) {
                *w = (row == 0 ? jackets : trousers) - 1;
            }
#endif
#ifdef PORT
            if (!IS_BOSS(who) && (IS_SUIT(wear[0]) && who < 7) != suit) { /* another model */
                suit = !suit;
                wear[1] = 0;
                RiderSelect_Dress(wear, who);
                RiderModel_Make(who);
                continue;
            }
#else
            if (suit) {
                wear[1] = wear[0];
            }
#endif
            RiderSelect_Dress(wear, who);
        } else if (!suit) {
            if (g_Pad1Pressed & 0x1000) {
                if (row != 0) {
                    Sound_PlayEffect(3, 0x7F, 0);
                    row = 0;
                }
            } else if ((g_Pad1Pressed & 0x4000) && row == 0) {
                Sound_PlayEffect(3, 0x7F, 0);
                row = 1;
            }
        }
    }

    if (!chosen) {
        wear[0] = who != RIDER_CHOSEN(player) ? 0 : sel->v[2];
        wear[1] = who != RIDER_CHOSEN(player) ? 0 : sel->v[3];
    } else if (HAS_CLOTHES(who)) {
        RiderSelect_ShowChosen(ot, player);
    }
    do {
        p = RaceMenu_Draw(ot, g_NextPrim, 12);
        p = RiderSelect_DrawWindow(ot, p, player, 0);
        p = _boarder_word(_clothes_word(ot, p, 0));
        end = FlyingWord_Move(ot, g_RiderWordBox, 0, 0, p);
        RaceMenu_EndFrame(ot);
    } while (!end);
    return chosen;
}
#else
INCLUDE_ASM(OVL_ASM_DIR, RiderSelect_ChooseClothes);
#endif

extern POLY_FT4 *g_RiderPicture;
extern s16 g_RiderShown[];       /* the boarder each player has chosen */
extern s16 g_RiderLabels[6];      /* the boarder window: the six labels, */
extern s16 g_RiderGauges[7][6];   /* the gauges of the seven boarders, */
extern s16 g_RiderGaugePlaces[6][2];   /* where they are */
extern u8 g_RiderGaugeColours[3][8];    /* and their colours */
extern s32 g_RiderModelPlace[];
extern s16 g_RiderModelTurn[];
void *RiderSelect_DrawWord(DrawTable *ot, void *p, s32 x, s32 y, s16 state);
void *RiderSelect_DrawClothesWord(DrawTable *ot, void *p);
void *RiderSelect_DrawPortrait(DrawTable *ot, void *p, s32 x, s32 y, s16 state, s16 who);
void *RiderSelect_DrawName(DrawTable *ot, void *p, s32 x, s32 y, s16 state, s16 who);
s16 RiderModel_Draw(DrawTable *ot, s16 who, s16 k, s16 still, s32 *pos, s16 *rot);

#ifdef NON_MATCHING
/* The boarder window: portrait, name and six gauges (values in pixels) */
static void *_boarder_parts(DrawTable *ot, void *p, s32 who, s16 *value, s32 unit) {
    s32 i, right;

    p = RiderSelect_DrawPortrait(ot, p, 0xDC, 0x10, 10, who);
    p = RiderSelect_DrawName(ot, p, 0x101, 0x3A, 10, who);
    for (i = 0; i < 6; i++) {
        p = RaceMenu_DrawLabel(ot, p, g_RiderGaugePlaces[i][0], g_RiderGaugePlaces[i][1], g_RiderLabels[i]);
        /* the first three gauges start behind their label and grow to the left */
        right = i >= 3;
        p = RaceMenu_DrawGauge(ot, p, g_RiderGaugePlaces[i][0] + (right ? 0 : 0x50), g_RiderGaugePlaces[i][1], value[i] * unit, right,
                          g_RiderGaugeColours[i % 3]);
    }
    return p;
}

/* and the boarder himself in 3D */
static void *_boarder_window(DrawTable *ot, void *p, s32 who, s16 *value, s32 unit) {
    p = _boarder_parts(ot, p, who, value, unit);
    g_NextPrim = (u32 *)p;
    RiderModel_Draw(ot, who, 0, 1, g_RiderModelPlace, g_RiderModelTurn);
    return g_NextPrim;
}
#endif

#ifdef NON_MATCHING
/* The boarder window while the gauges move: value[] has their lengths */
void *RiderSelect_DrawWindowGauges(DrawTable *ot, void *p, s16 player, s16 *value, s16 title) {
    if (title) {
        p = RiderSelect_DrawWord(ot, p, 4, 0x10, 10);
    }
    return _boarder_window(ot, p, g_RiderShown[player], value, 1);
}
#else
INCLUDE_ASM(OVL_ASM_DIR, RiderSelect_DrawWindowGauges);
#endif

#ifdef NON_MATCHING
/* The same with the boarder's own values */
void *RiderSelect_DrawWindow(DrawTable *ot, void *p, s16 player, s16 title) {
    if (title) {
        p = RiderSelect_DrawWord(ot, p, 4, 0x10, 10);
        p = RiderSelect_DrawClothesWord(ot, p);
    }
    return _boarder_window(ot, p, g_RiderShown[player], RIDER_GAUGES(g_RiderShown[player]), 9);
}
#else
INCLUDE_ASM(OVL_ASM_DIR, RiderSelect_DrawWindow);
#endif

#ifdef NON_MATCHING
/* The blue spot behind the boarder: bright when chosen, else half transparent */
void *RiderSelect_DrawSpot(DrawTable *ot, void *p, s16 state) {
    s32 on = state == 0 || state == 10;
    POLY_FT4 *q = _menu_pic(&g_RiderPicture, p, 0, 0x200, 0x100, 0x330, 0x1C7, on ? 0x7F : state == 11 ? 0x32 : 0x4C);

    MENU_PIC(q, 0, 0x40, 0xD0, 0xA0, -0x9C, -0x76, 0x34, -0x16);
    if (!on) {
        setSemiTrans(q, 1);
    }
    return _menu_add(ot, q, 0x1FFE);
}
#else
INCLUDE_ASM(OVL_ASM_DIR, RiderSelect_DrawSpot);
#endif

extern s16 g_RiderWordStep;         /* the word BOARDER: step of the jump, */
extern s16 g_RiderWordWait;         /* frames since the last one */

#ifdef NON_MATCHING
/* The word BOARDER. While chosen (state 0) it jumps forward every 31 frames */
void *RiderSelect_DrawWord(DrawTable *ot, void *p, s32 x, s32 y, s16 state) {
    static const s16 grow[7] = {0, 0x14, 0x28, 0x14, 0x10, 0xC, 8};
    POLY_FT4 *q;
    s32 on = state == 0 || state == 10;
    s32 d;

    if (state == 0) {
        if (++g_RiderWordStep >= 7) {
            g_RiderWordStep = 6;
        }
        if (++g_RiderWordWait >= 31) {
            g_RiderWordWait = 0;
            g_RiderWordStep = 0;
        }
    } else {
        g_RiderWordStep = 0;
        g_RiderWordWait = 0;
    }
    d = grow[g_RiderWordStep];
    q = _menu_pic(&g_RiderPicture, p, 1, 0x1C0, 0x100, 0x300, 0x1C2, on ? 0x7F : state == 11 ? 0x32 : 0x4C);
    MENU_PIC(q, 0, 0, 0x77, 0x1F, x - (d + 0xA0), y - (d + 0x78), x + d - 0x28, y + d - 0x58);
    if (OTHER_MENUS) {
        MENU_PIC(q, 0, 0, 0x77, 0x5F, x - (d + 0xA0), y - (d + 0x88), x + d - 0x28, y + d - 0x28);
    }
    return _menu_add(ot, q, on ? 0x1FF9 : 0x1FFB);
}
#else
INCLUDE_ASM(OVL_ASM_DIR, RiderSelect_DrawWord);
#endif

#ifdef NON_MATCHING
/* The second word of the boarder window's title */
void *RiderSelect_DrawClothesWord(DrawTable *ot, void *p) {
    POLY_FT4 *q = _menu_pic(&g_RiderPicture, p, 0, 0x240, 0x100, 0x3F0, 0x1CF, 0x7F);

    MENU_PIC(q, 0x50, 0x18, 0xA0, 0x30, -0x50, -0x60, 0, -0x48);
    return _menu_add(ot, q, 0x1FF8);
}
#else
INCLUDE_ASM(OVL_ASM_DIR, RiderSelect_DrawClothesWord);
#endif

#ifdef NON_MATCHING
/* The portrait of a boarder (0 to 6), 64 x 80 */
void *RiderSelect_DrawPortrait(DrawTable *ot, void *p, s32 x, s32 y, s16 state, s16 who) {
    static const struct {
        s16 tx, u, v, cy;
    } t[7] = {{0x140, 0, 0x50, 0x1C8},    {0x140, 0x40, 0x50, 0x1C9}, {0x140, 0x40, 0xA0, 0x1CB},
              {0x140, 0, 0xA0, 0x1CA},    {0x140, 0x40, 0, 0x1CD},    {0x140, 0, 0, 0x1CC},
              {0x180, 0, 0xB0, 0x1CE}};
#ifdef PORT
    if (who >= 7) {
        POLY_FT4 *r = _menu_pic(&g_RiderPicture, p, 1, 0x240, 0, 0x300, 0x1DE,
                                state == 0 || state == 10 ? 0x7F : state == 11 ? 0x32 : 0x4C);

        port_rival_portrait(who - 3);
        MENU_PIC(r, 0, 0, 0x40, 0x50, x - 0xA0, y - 0x78, x - 0x60, y - 0x28);
        return _menu_add(ot, r, state == 0 || state == 10 ? 0x1FF8 : 0x1FFC);
    }
#endif
    s32 on = state == 0 || state == 10;
    s32 e = who == 6 ? 1 : 0;
    s32 u = t[who].u, v = t[who].v;
    POLY_FT4 *q = _menu_pic(&g_RiderPicture, p, 1, t[who].tx, 0x100, 0x300, t[who].cy,
                            on ? 0x7F : state == 11 ? 0x32 : 0x4C);

    MENU_PIC(q, u, v, u + 0x40 - e, v + 0x50 - e, x - 0xA0, y - 0x78, x - 0x60, y - 0x28);
    return _menu_add(ot, q, on ? 0x1FF8 : 0x1FFC);
}
#else
INCLUDE_ASM(OVL_ASM_DIR, RiderSelect_DrawPortrait);
#endif

#ifdef NON_MATCHING
/* The name of a boarder, 48 x 32 */
void *RiderSelect_DrawName(DrawTable *ot, void *p, s32 x, s32 y, s16 state, s16 who) {
    static const u8 uv[7][2] = {{0x50, 0xA0}, {0xB0, 0xA0}, {0x80, 0xA0}, {0x50, 0xC0},
                                {0x80, 0xC0}, {0xB0, 0xC0}, {0x80, 0xE0}};
#ifdef PORT
    if (who >= 7) {
        s32 at = (who - 7) * 0x30;
        POLY_FT4 *r = _menu_pic(&g_RiderPicture, p, 0, 0x3C0, 0x100, 0x300, 0x1D0, state == 0 || state == 10 ? 0x7F : 0x4C);

        MENU_PIC(r, at, 0x40, at + 0x30, 0x60, x - 0xA0, y - 0x78, x - 0x70, y - 0x58);
        return _menu_add(ot, r, 0x1FF7);
    }
#endif
    s32 e = who == 6 ? 1 : 0;
    s32 u = uv[who][0], v = uv[who][1];
    POLY_FT4 *q = _menu_pic(&g_RiderPicture, p, 0, 0x140, 0, 0x300, 0x1D0, state == 0 || state == 10 ? 0x7F : 0x4C);

    MENU_PIC(q, u, v, u + 0x30 - e, v + 0x20 - e, x - 0xA0, y - 0x78, x - 0x70, y - 0x58);
    return _menu_add(ot, q, 0x1FF7);
}
#else
INCLUDE_ASM(OVL_ASM_DIR, RiderSelect_DrawName);
#endif

#ifdef NON_MATCHING
/* Two labels and their symbol; the other way round in the second case */
void *RiderSelect_DrawLabels(DrawTable *ot, void *p, s16 second) {
    static const struct {
        s16 cx, cy, u, v, w, x, y;
    } t[2][3] = {{{0x3B0, 0x1CF, 0, 0x90, 0x30, -0x18, 0x10},
                  {0x3B0, 0x1CF, 0x30, 0x90, 0x30, 0, -0x60},
                  {0x310, 0x1D0, 0x40, 0xD0, 0x10, 0x30, -0x60}},
                 {{0x3B0, 0x1CF, 0, 0x90, 0x30, 0, -0x60},
                  {0x3B0, 0x1CF, 0x30, 0x90, 0x30, -0x18, -0x20},
                  {0x310, 0x1D0, 0x40, 0xE0, 0x10, 0x30, -0x60}}};
    POLY_FT4 *q;
    s32 i, k = second ? 1 : 0;

    for (i = 0; i < 3; i++) {
        q = _menu_pic(&g_RiderPicture, p, 0, 0x140, 0, t[k][i].cx, t[k][i].cy, 0x7F);
        MENU_PIC(q, t[k][i].u, t[k][i].v, t[k][i].u + t[k][i].w, t[k][i].v + 0x10, t[k][i].x, t[k][i].y,
                 t[k][i].x + t[k][i].w, t[k][i].y + 0x10);
        p = _menu_add(ot, q, 1);
    }
    return p;
}
#else
INCLUDE_ASM(OVL_ASM_DIR, RiderSelect_DrawLabels);
#endif

#ifdef NON_MATCHING
/* The boarder after (way < 0) or before who. Modes 2 to 5
   and 8 have everybody who is free (g_Setup->ridersOpen), mode 7 all but the last,
   the others only the first four */
#ifdef PORT
s16 RiderSelect_Next(s16 who, s16 way) {
    s16 list[10];
    s32 mode = g_Setup->mode;
    s32 all = (mode >= 2 && mode <= 5) || mode == 8 || mode == 0; /* 0: the competition has only four on the PS1 */
    s32 open = g_Setup->ridersOpen | (port_unlock_all() ? 0xF0 : 0); /* not into the save */
    s32 n = 0;
    s32 i;

    for (i = 0; i < 7; i++) {
        if ((open >> i) & 1 && (all || i < 4 || (mode == 7 && i != 6))) {
            list[n++] = i;
        }
    }
    for (i = 7; i < 10 && g_RivalsThere && (open & 0x80); i++) {
        list[n++] = i;
    }
    for (i = 0; i < n - 1 && list[i] != who; i++) {
    }
    return list[(i + (way < 0 ? 1 : n - 1)) % n];
}
#else
s16 RiderSelect_Next(s16 who, s16 way) {
    s16 list[8];
    s32 mode = g_Setup->mode;
    s32 all = (mode >= 2 && mode <= 5) || mode == 8;
    s32 n = 0;
    s32 i;

    for (i = 0; i < 8; i++) {
        list[i] = -1;
    }
    for (i = 0; i < 7; i++) {
        if ((g_Setup->ridersOpen >> i) & 1) {
            list[n++] = i;
        }
    }
    for (i = 0; i < 7 && list[i] != who; i++) {
    }
    if (way < 0) {
        i++;
        if (all || mode == 7) {
            if (i >= 7 || list[i] < 0 || (mode == 7 && list[i] == 6)) {
                i = 0;
            }
        } else if (i >= 4) {
            i = 0;
        }
    } else if (--i < 0) {
        if (all || mode == 7) {
            i = n > 1 ? n - 1 : 0;
            if (mode == 7 && list[i] == 6) {
                i--;
            }
        } else {
            i = 3;
        }
    }
    return list[i];
}
#endif
#else
INCLUDE_ASM(OVL_ASM_DIR, RiderSelect_Next);
#endif

#ifdef NON_MATCHING
/* Dress boarder k: jacket sel[0], trousers sel[1]; the three small pictures of the
   jackets turn until the one worn is on top */
void RiderSelect_Dress(s16 *sel, s16 k) {
    u32 strip[0x600];
    RECT area;
    s32 i, x;
#ifdef PORT
    u32 *upper, *lower;

    g_SuitModel = NULL;
    if (k >= 4 && k < 7) {
        port_guest_dress(k, sel[0]);
        port_own_clothes_show(k, sel[0], sel[1]);
        return;
    }
    if (k >= 7) {
        port_rival_dress(k - 3, sel[0], sel[1]);
        return;
    }
    if (IS_SUIT(sel[0])) {
        if (port_suit(k, sel[0] - 3, &upper, &lower, &g_SuitModel)) {
            Menu_LoadTim(upper);
            Menu_LoadTim(lower);
            DrawSync(0);
            port_own_clothes_menu(k, 1); /* HD pictures */
        }
        return;
    }
    if (sel[0] >= 6 || sel[1] >= 6) { /* the originals first */
        s16 under[2];

        under[0] = sel[0] >= 6 ? 0 : sel[0];
        under[1] = sel[1] >= 6 ? 0 : sel[1];
        RiderSelect_Dress(under, k);
        port_own_clothes_show(k, sel[0], sel[1]);
        return;
    }
#endif

    Menu_LoadTim(g_JacketTims[k][sel[0]]);
    Menu_LoadTim(g_TrousersTims[k][sel[1]]);
#ifdef PORT
    port_own_clothes_menu(k, 0); /* HD pictures */
#else
    if (g_Setup->extraClothes != 0 && g_Setup->mode != 0 && (k == 2 || k == 3)) {
        return;
    }
#endif
    x = k * 64 + 0x200;
    area.x = x;
    area.w = 0x30;
    area.h = 0x20;
    for (i = 0; i < sel[0]; i++) {
        area.y = 0xA0;
        StoreImage(&area, (u_long *)strip);
        area.y = 0xC0;
        MoveImage(&area, x, 0xA0);
        area.y = 0xE0;
        MoveImage(&area, x, 0xC0);
        LoadImage(&area, (u_long *)strip);
    }
}
#else
INCLUDE_ASM(OVL_ASM_DIR, RiderSelect_Dress);
#endif

#ifdef NON_MATCHING
/* The light of the boarder window: three grey lights */
void RiderSelect_SetLight(void) {
    struct {
        s32 vx, vy, vz;
        u8 r, g, b, pad;
    } light[3];
    s32 i;

    for (i = 0; i < 3; i++) {
        light[i].vx = 0;
        light[i].vy = 1 - i;
        light[i].vz = 1;
        light[i].r = light[i].g = light[i].b = 0x60 - i * 0x20;
        GsSetFlatLight(i, &light[i]);
    }
    GsSetAmbient(0x800, 0x800, 0x800);
}
#else
INCLUDE_ASM(OVL_ASM_DIR, RiderSelect_SetLight);
#endif

extern void Sound_SetVolumes();   /* sound: volume */
extern void Sound_PlayPhraseOn();   /* sound: voice */
void RiderModel_StartMove(s16 who, s16 k);

#ifdef NON_MATCHING
static void _chosen_frame(DrawTable *ot, s16 player) {
    s32 who = g_RiderShown[player];
    void *p = RaceMenu_Draw(ot, g_NextPrim, 12);

    p = RiderSelect_DrawWord(ot, p, 4, 0x10, 10);
    if (HAS_CLOTHES(who)) {
        p = RiderSelect_DrawClothesWord(ot, p);
    }
    p = _boarder_parts(ot, p, who, RIDER_GAUGES(who), 9);
    if (g_Setup->mode == 3) {
        p = RaceMenu_DrawPlayerSign(ot, p, 0x10, 0x20, 10, player, 1);
    }
    g_NextPrim = (u32 *)p;
}
#endif

#ifdef NON_MATCHING
/* The boarder has been chosen: he turns to the front, says his word and moves */
void RiderSelect_ShowChosen(DrawTable *ot, s16 player) {
    s32 who = g_RiderShown[player];
    s32 volume, n;

    for (;;) {
        _chosen_frame(ot, player);
        RiderModel_Draw(ot, who, 0, 1, g_RiderModelPlace, g_RiderModelTurn);
        RaceMenu_EndFrame(ot);
        if ((g_RiderModelTurn[1] & 0xFFF) == 0) {
            break;
        }
        g_RiderModelTurn[1] += g_RiderModelTurn[1] & 0x7F ? 0x40 : 0x80;
    }
    RiderModel_StartMove(who, 1);
    volume = g_SetupBlock.phraseVolume;
    if (volume != 0) {
        Sound_SetVolumes(-1, volume + 50 >= 0x100 ? 0xFF : volume + 50, -1);
    }
    Sound_PlayPhraseOn(0x10000, RIDER_BASE(who) + 8);
    /* until the movement is over and ten frames more */
    for (n = 0; n != 10;) {
        _chosen_frame(ot, player);
        if (RiderModel_Draw(ot, who, 1, n, g_RiderModelPlace, g_RiderModelTurn) == 0) {
            n++;
        }
        RaceMenu_EndFrame(ot);
    }
    Sound_SetVolumes(-1, volume, -1);
}
#else
INCLUDE_ASM(OVL_ASM_DIR, RiderSelect_ShowChosen);
#endif

extern Coord2 g_RiderModelCoord;     /* the boarder: where he is, */
extern SceneList g_RiderModelParts;      /* list of his parts, */
extern SceneObject g_RiderPartObjects[30];   /* the parts */
extern Coord2 g_RiderPartCoords[30];
extern s32 g_RiderPartParams[];
extern s16 g_RiderMoveLengths[7][2];   /* of each boarder two movements: length, */
extern s16 g_RiderMoveStarts[7][2];   /* first frame, */
extern u8 *g_RiderMoveData[7][2];   /* data */
extern u8 *g_RiderModels[7];      /* and his models */
extern void *g_RiderMove;       /* the movement under way */
extern s16 g_RiderMoveFrame;         /* and its frame */
extern s32 g_RiderPartNumbers[];
void Parts_Init2();
void *Anim_PlayFrame();

#ifdef PORT
#define RIDER_MODEL(who) (g_RivalModel != NULL ? g_RivalModel : g_SuitModel != NULL && (who) < 4 ? g_SuitModel : g_RiderModels[Rival_Base(who)])
#else
#define RIDER_MODEL(who) g_RiderModels[who]
#endif

#ifdef NON_MATCHING
/* Make the boarder who ready and start his first movement */
void RiderModel_Make(s16 who) {
    s32 i, first = 0;

#ifdef PORT
    g_RivalModel = who < 7 ? NULL : port_rival_show(who - 3);
#endif
    Parts_Init2(&g_RiderModelParts, g_RiderPartObjects, g_RiderPartCoords, g_RiderPartParams, 30);
    Anim_PlayFrame(0, g_RiderMoveData[RIDER_BASE(who)][0] + 8, &g_RiderModelParts, g_RiderPartNumbers, RIDER_MODEL(who) + 4, 0);
    /* the part that hangs on no other one */
    for (i = 0; i < 30; i++) {
        if (g_RiderPartObjects[i].id != -1 && FROM32(Coord2 *, g_RiderPartObjects[i].coord)->super == 0) {
            first = i;
            break;
        }
    }
    FROM32(Coord2 *, g_RiderPartObjects[first].coord)->super = TO32(&g_RiderModelCoord);
    RiderModel_StartMove(who, 0);
}
#else
INCLUDE_ASM(OVL_ASM_DIR, RiderModel_Make);
#endif

#ifdef NON_MATCHING
/* Start movement k (0 waiting, 1 chosen) of the boarder who */
void RiderModel_StartMove(s16 who, s16 k) {
    g_RiderMove = g_RiderMoveData[RIDER_BASE(who)][k] + 8;
    g_RiderMoveFrame = g_RiderMoveStarts[RIDER_BASE(who)][k];
}
#else
INCLUDE_ASM(OVL_ASM_DIR, RiderModel_StartMove);
#endif

extern MATRIX g_IdentityMatrix;      /* no rotation */
extern void GsGetLs();
extern void GsSetLsMatrix();
extern void GsSetLightMatrix();
extern void GsSortObject4();

#ifdef NON_MATCHING
#ifdef PORT
/* A rival's parts end inside each other: how much further away this one counts as, so that the jacket is
   drawn over the trousers, a leg over its boot */
static s32 _rival_depth(SceneObject *part) {
    static const u8 depth[13] = {0, 0, 20, 0, 20, 0, 20, 40, 60, 80, 40, 60, 80};

    return depth[(FROM32(u8 *, part->model) - g_RivalModel - 12) / 28];
}
#endif

/* Draw the boarder who at pos, turned by rot, and go on in movement k unless
   still. Returns 0 when it is over */
s16 RiderModel_Draw(DrawTable *ot, s16 who, s16 k, s16 still, s32 *pos, s16 *rot) {
    SceneObject *part;
    MATRIX m;
    s32 i;

    if (!still) {
        g_RiderMove = Anim_PlayFrame(g_RiderMoveFrame, g_RiderMove, &g_RiderModelParts, g_RiderPartNumbers, RIDER_MODEL(who) + 4, 2);
    }
    m = g_IdentityMatrix;
    RotMatrix((SVECTOR *)rot, &m);
    g_RiderModelCoord.coord = m;
    g_RiderModelCoord.coord.t[0] = pos[0];
    g_RiderModelCoord.coord.t[1] = pos[1];
    g_RiderModelCoord.coord.t[2] = pos[2];
    g_RiderModelCoord.flag = 0;
    for (i = 0, part = g_RiderPartObjects; i < 30; i++, part++) {
        FROM32(Coord2 *, part->coord)->flag = 0;
        if (part->id != -1 && part->model != 0) {
            GsGetLs(FROM32(Coord2 *, part->coord), &m);
            GsSetLsMatrix(&m);
            GsSetLightMatrix(&m);
#ifdef PORT
            ot[GsGetActiveBuff()].offset = who < 7 ? 0 : -_rival_depth(part);
#endif
            GsSortObject4(part, &ot[GsGetActiveBuff()], 1, 0x1F800000);
        }
    }
#ifdef PORT
    ot[GsGetActiveBuff()].offset = 0;
#endif
    if (still) {
        return 0;
    }
    if (++g_RiderMoveFrame == g_RiderMoveStarts[RIDER_BASE(who)][k] + g_RiderMoveLengths[RIDER_BASE(who)][k]) {
        g_RiderMoveFrame--;
        return 0;
    }
    return 1;
}
#else
INCLUDE_ASM(OVL_ASM_DIR, RiderModel_Draw);
#endif

#include "ovl/shared/CourseSelect_DrawMenuPart.c"

extern POLY_FT4 *g_MenuPicture;
extern u32 *g_CourseTims[10];        /* the courses' pictures (TIM) */
extern s16 g_CourseShown;             /* the course shown, */
extern s16 g_CoursesOpen;             /* how many can be chosen */
extern s16 g_FirstCourse;             /* and the first of them */
extern s32 g_CourseModelPlace[];           /* the model's place */
extern s16 g_CourseModelTurn[];           /* and rotation */
extern u16 g_FrameCount;             /* random numbers: counts while the player waits */
void *CourseSelect_DrawWindow(DrawTable *ot, void *p, s16 y, s16 mode, s16 title);
s16 CourseSelect_FadePalette(s16 way);
void *CourseRecords_Draw(u_long *ot, void *p, s32 hit, s32 *st, s32 x, s32 y);
void *BigAirRecords_Draw(u_long *ot, void *p, s32 keys, s32 *st, s32 x, s32 y);
void *Ranking_Draw(u_long *ot, void *p, s32 keys, s32 *st, s32 x, s32 y);

#ifdef NON_MATCHING
static POLY_FT4 *_course_word(void *p) {
    return _fly_title(&g_MenuPicture, p, 0x1C4, 0xC0, 0x5F, 0xFF);
}

static void _course_picture(s32 course) {
    Menu_LoadTim(g_CourseTims[course - g_FirstCourse]);
}
#endif

#ifdef NON_MATCHING
/* The course window from the menu and back. Left and right: the next course; down:
   the window moves up (scroll) and the records come in from below */
void CourseSelect_Run(DrawTable *ot) {
    static const s16 speed[8] = {128, 256, 484, 788, 788, 484, 256, 128};
    s32 mode = g_Setup->mode;
    s16 box[4];
    s32 race[8], air[6], pipe[4]; /* states of the three kinds of records */
    s32 way = 0, step = 0;        /* to another course */
    s32 scroll = 0, y = 0;
    s32 fade = 0;
    s32 end, chosen, state, keys;
    void *p;
    POLY_FT4 *q;
    u_long *org;

    g_CourseModelTurn[0] = 0x180;
    g_CourseModelTurn[1] = 0;
    g_CourseModelTurn[2] = 0;
    g_CourseModelPlace[0] = -0x100;
    g_CourseModelPlace[1] = 0x100;
    g_CourseModelPlace[2] = 0x640;
    race[2] = 1;
    air[2] = 1;
    pipe[0] = 1;
    g_CourseShown = g_Setup->course;
    _set_box(box, -0x94, -0x26, 0x60, 0x40);
    do {
        q = _course_word(RaceMenu_Draw(ot, g_NextPrim, 11));
        end = FlyingWord_Move(ot, box, 0, 1, q);
        RaceMenu_EndFrame(ot);
    } while (!end);
    _set_box(box, -0x98, -0x68, 0x60, 0x40);
    for (end = 0;;) {
        p = RaceMenu_Draw(ot, g_NextPrim, 12);
        q = _course_word(CourseSelect_DrawWindow(ot, p, 0, mode, end));
        if (!end) {
            end = FlyingWord_Move(ot, box, 1, 1, q);
        } else if (RaceMenu_ShakeScreen()) {
            RaceMenu_EndFrame(ot);
            break;
        }
        RaceMenu_EndFrame(ot);
        g_CourseModelTurn[1] -= 0x10;
    }

    for (;;) {
        _use_both_pads();
        RaceMenu_CycleColours();
        p = RaceMenu_Draw(ot, g_NextPrim, 12);
        if (way == 0 && scroll == 0 && y != -0xF0) {
            if (g_CourseShown != g_FirstCourse) {
                p = RaceMenu_DrawArrow(ot, p, 0x18, 0x88, 0);
            }
            if (g_CourseShown != g_FirstCourse + g_CoursesOpen - 1) {
                p = RaceMenu_DrawArrow(ot, p, 0xAC, 0x88, 1);
            }
        }
        if (y != -0xF0) {
            p = CourseSelect_DrawWindow(ot, p, y, mode, 1);
        }
        if (y != 0) {
            org = (u_long *)ot[GsGetActiveBuff()].org;
            keys = g_MenuVSyncs != 0 ? -1 : g_Pad1Pressed;
            if (mode >= 2 && mode <= 4) {
                p = CourseRecords_Draw(org, p, keys, race, -0xA0, y + 0x78);
            } else if (mode == 5) {
                p = BigAirRecords_Draw(org, p, keys, air, -0xA0, y + 0x78);
            } else if (mode == 7) {
                p = Ranking_Draw(org, p, keys, pipe, -0xA0, y + 0x78);
            }
        }
        g_NextPrim = (u32 *)p;
        RaceMenu_EndFrame(ot);
        _use_both_pads();
        g_CourseModelTurn[1] -= 0x10;
        if (fade != 0) {
            fade = CourseSelect_FadePalette(fade);
        }
        if (way != 0) {
            g_CourseModelPlace[0] += way * speed[step++];
            if (step == 4) {
                if (way > 0) {
                    g_CourseModelPlace[0] = -0x778;
                    g_CourseShown--;
                } else {
                    g_CourseModelPlace[0] = 0x578;
                    g_CourseShown++;
                }
                _course_picture(g_CourseShown);
                fade = CourseSelect_FadePalette(1);
            } else if (step == 8) {
                step = 0;
                way = 0;
            }
            continue;
        }
        if (scroll < 0) {
            y -= 20;
            g_CourseModelPlace[1] -= 100;
            if (y == -0xF0) {
                g_MenuVSyncs = 0;
                scroll = 0;
            }
            continue;
        }
        if (scroll > 0) {
            y += 20;
            g_CourseModelPlace[1] += 100;
            if (y == 0) {
                scroll = 0;
            }
            continue;
        }
        g_FrameCount++;
        if (y == -0xF0) { /* the records are there */
            if ((race[2] == 0 && (g_Pad1Pressed & 0x830)) || air[2] == -1 || pipe[0] == -1) {
                Sound_PlayEffect(5, 0x7F, 0);
                g_MenuVSyncs = 2;
                scroll = 1;
            }
            continue;
        }
        if (g_Pad1Pressed & 0x40) {
            Sound_PlayEffect(4, 0x7F, 0);
            chosen = 1;
            break;
        }
        if (g_Pad1Pressed & 0x30) {
            Sound_PlayEffect(5, 0x7F, 0);
            chosen = 0;
            break;
        }
        if (g_Pad1Pressed & 0x8000) {
            if (g_CourseShown != g_FirstCourse) {
                Sound_PlayEffect(3, 0x7F, 0);
                way = 1;
                fade = CourseSelect_FadePalette(2);
            }
        } else if (g_Pad1Pressed & 0x2000) {
            if (g_CourseShown != g_FirstCourse + g_CoursesOpen - 1) {
                Sound_PlayEffect(3, 0x7F, 0);
                way = -1;
                fade = CourseSelect_FadePalette(2);
            }
        } else if ((g_Pad1Pressed & 0x4000) && g_Setup->mirrorMode == 0 && mode != 0 && mode != 8) {
            scroll = -1;
            Sound_PlayEffect(0, 0x7F, 0);
            if (mode >= 2 && mode <= 4) {
                race[0] = race[1] = g_CourseShown;
                race[2] = race[3] = race[4] = race[5] = race[6] = 0;
            } else if (mode == 5) {
                air[0] = air[1] = g_CourseShown - 10;
                air[2] = 1;
                air[4] = air[5] = 0;
            } else if (mode == 7) {
                pipe[0] = 1;
                pipe[1] = -1;
                pipe[2] = pipe[3] = 0;
            }
        }
    }

    for (;;) {
        p = RaceMenu_Draw(ot, g_NextPrim, 12);
        q = _course_word(CourseSelect_DrawWindow(ot, p, y, mode, 0));
        if (FlyingWord_Move(ot, box, 0, 1, q)) {
            break;
        }
        RaceMenu_EndFrame(ot);
        g_CourseModelTurn[1] -= 0x10;
    }
    if (mode != 0 && chosen) {
        g_Setup->course = g_CourseShown;
        if (mode >= 2 && mode <= 4) {
            g_Setup->music = g_CourseShown; /* its music */
        }
    } else {
        _course_picture(g_Setup->course);
    }

    state = 11;
    _set_box(box, -0x94, -0x26, 0x60, 0x40);
    for (end = 0;;) {
        q = _course_word(RaceMenu_Draw(ot, g_NextPrim, state));
        if (!end) {
            end = FlyingWord_Move(ot, box, 1, 1, q);
        } else if (RaceMenu_ShakeScreen()) {
            RaceMenu_EndFrame(ot);
            return;
        }
        RaceMenu_EndFrame(ot);
        if (end) {
            state = 7;
        }
    }
}
#else
INCLUDE_ASM(OVL_ASM_DIR, CourseSelect_Run);
#endif

/* GsF_LIGHT */
typedef struct {
    s32 vx, vy, vz;
    u8 r, g, b, pad;
} MsLight;

extern u32 *g_CourseTims[10];        /* the courses' pictures (TIM) */
extern s16 g_CourseShown;             /* the course shown, */
extern s16 g_CourseCounted;             /* the one the numbers were reset for, */
extern s16 g_CoursesOpen;             /* how many can be chosen */
extern s16 g_FirstCourse;             /* and the first of them */
extern SceneObject *g_CourseModels;
extern Coord2 *g_CourseModelCoords;
extern MsLight g_CourseModelLights[10][3];
void Menu_LoadTim();
extern void *Heap_Alloc();
extern void GsMapModelingData();
extern void GsInitCoordinate2();
extern void GsLinkObject4();

#ifdef NON_MATCHING
/* Get the courses of this mode out of the file: from word 8 on, for each course
   where its model and where its picture is */
void CourseSelect_Load(u32 *file) {
    static const u8 light[16][3] = {{0x60, 0x60, 0x60}, {0x70, 0x60, 0x60}, {0x60, 0x60, 0x60}, {0x60, 0x60, 0x60},
                                    {0x60, 0x60, 0x60}, {0x60, 0x60, 0x60}, {0x40, 0x40, 0x50}, {0x60, 0x60, 0x60},
                                    {0x60, 0x60, 0x60}, {0x60, 0x60, 0x60}, {0x60, 0x60, 0x60}, {0x60, 0x60, 0x60},
                                    {0x60, 0x60, 0x60}, {0x60, 0x60, 0x60}, {0x60, 0x60, 0x60}, {0x60, 0x60, 0x60}};
    u32 *model[10];
    const u8 *c;
    s32 n = 0;      /* courses in the file */
    s32 i, k;

    switch (g_Setup->mode) {
    case 0: /* competition: the race and the big air of this round */
        g_FirstCourse = g_Setup->course;
        g_CoursesOpen = n = 2;
#ifdef PORT /* a trick contest has no big air (shared/trick_contest.h): only the race */
        if (g_Setup->trickContest != 0) {
            g_CoursesOpen = 1;
        }
#endif
        break;
    case 2:
    case 3:
    case 4:
        n = 10;
        g_CoursesOpen = g_Setup->mirrorMode ? g_Setup->mirrorCoursesOpen : g_Setup->coursesOpen;
#ifdef PORT
        if (port_picked_course(2) > 0) { /* cb2pick.exe: all ten, only in this run */
            g_CoursesOpen = 10;
        }
#endif
        g_FirstCourse = 0;
        break;
    case 5: /* big air */
        g_CoursesOpen = n = 3;
        g_FirstCourse = 10;
        break;
    case 7: /* half-pipe */
        g_CoursesOpen = n = 1;
        g_FirstCourse = 14;
        break;
    case 8: /* board park */
        g_CoursesOpen = n = 1;
        g_FirstCourse = 15;
        break;
    }
    for (i = 0; i < 10; i++) {
        model[i] = file + file[8 + (i < n ? i : 0) * 2];
        if (i < n) {
            g_CourseTims[i] = file + file[9 + i * 2];
        }
    }
    Menu_LoadTim(g_CourseTims[g_Setup->course - g_FirstCourse]);
    g_CourseModels = Heap_Alloc(g_CoursesOpen * sizeof(SceneObject));
    g_CourseModelCoords = Heap_Alloc(g_CoursesOpen * sizeof(Coord2));
    for (i = 0; i < g_CoursesOpen; i++) {
        c = light[g_Setup->mode == 0 && i == 1 ? 10 : g_FirstCourse + i];
        for (k = 0; k < 3; k++) {
            MsLight *l = &g_CourseModelLights[i][k];

            l->vx = 0;
            l->vy = 0;
            l->vz = 1;
            l->r = c[0];
            l->g = c[1];
            l->b = c[2];
        }
        GsMapModelingData(model[i] + 1);
        GsInitCoordinate2(0, &g_CourseModelCoords[i]);
        GsLinkObject4(model[i] + 3, &g_CourseModels[i], 0);
        g_CourseModels[i].coord = TO32(&g_CourseModelCoords[i]);
        g_CourseModels[i].attribute = 0;
    }
}
#else
INCLUDE_ASM(OVL_ASM_DIR, CourseSelect_Load);
#endif

extern char *g_MenuCourseNames[16];         /* names of the courses */
extern s16 g_StageBigAirs[];           /* the big air of each round of the competition */
extern s32 g_CourseModelPlace[];           /* the model's place */
extern s16 g_CourseModelTurn[];           /* and rotation */
void *CourseSelect_DrawPicture(DrawTable *ot, void *p, s32 x, s32 y, s16 sel);
void *CourseSelect_DrawPanel(DrawTable *ot, void *p, s32 x, s32 y, s16 sel);
void *CourseSelect_DrawMap(DrawTable *ot, void *p, s32 x, s32 y, s16 sel);
void *CourseInfo_DrawRankWord(DrawTable *ot, void *p, s32 y);
void *CourseInfo_DrawRace(DrawTable *ot, void *p, s32 y);
void *CourseInfo_DrawRaceLabels(DrawTable *ot, void *p, s32 y);
void *CourseInfo_DrawBigAir(DrawTable *ot, void *p, s32 y);
void *CourseInfo_DrawBigAirLabels(DrawTable *ot, void *p, s32 y);
void *CourseInfo_DrawHalfPipe(DrawTable *ot, void *p, s32 y);
void *CourseInfo_DrawHalfPipeLabels(DrawTable *ot, void *p, s32 y);
void *CourseInfo_DrawPark(DrawTable *ot, void *p, s32 y);
void *CourseInfo_DrawParkLabels(DrawTable *ot, void *p, s32 y);
void CourseSelect_DrawModel(DrawTable *ot, s32 *pos, s16 *rot);

#ifdef NON_MATCHING
/* The course window at height y: name, figures and records, and the model */
void *CourseSelect_DrawWindow(DrawTable *ot, void *p, s16 y, s16 mode, s16 title) {
    if (title) {
        p = CourseSelect_DrawPicture(ot, p, 8, y + 0x10, 10);
    }
    p = CourseSelect_DrawPanel(ot, p, 3, y + 0xF, 10);
    p = CourseSelect_DrawMap(ot, p, 0x53, y + 0x17, 10);
    if (mode == 0 && g_CourseShown != g_FirstCourse) { /* the big air of the competition */
        p = RaceMenu_DrawText(ot, p, g_MenuCourseNames[g_StageBigAirs[g_FirstCourse]], 0x10, y + 0x50, 1, 1);
        p = CourseInfo_DrawBigAir(ot, p, y);
        p = CourseInfo_DrawBigAirLabels(ot, p, y);
    } else if (mode == 0 || (mode >= 2 && mode <= 5) || mode == 7 || mode == 8) {
        p = RaceMenu_DrawText(ot, p, g_MenuCourseNames[g_CourseShown], 0x10, y + 0x50, 1, 1);
        switch (mode) {
        case 5:
            p = CourseInfo_DrawBigAir(ot, p, y);
            p = CourseInfo_DrawBigAirLabels(ot, p, y);
            p = CourseInfo_DrawRankWord(ot, p, y);
            break;
        case 7:
            p = CourseInfo_DrawHalfPipe(ot, p, y);
            p = CourseInfo_DrawHalfPipeLabels(ot, p, y);
            p = CourseInfo_DrawRankWord(ot, p, y);
            break;
        case 8:
            p = CourseInfo_DrawPark(ot, p, y);
            p = CourseInfo_DrawParkLabels(ot, p, y);
            break;
        default:
            p = CourseInfo_DrawRace(ot, p, y);
            p = CourseInfo_DrawRaceLabels(ot, p, y);
            if (mode != 0 && g_Setup->mirrorMode == 0) {
                p = CourseInfo_DrawRankWord(ot, p, y);
            }
            break;
        }
    }
    g_NextPrim = (u32 *)p;
    CourseSelect_DrawModel(ot, g_CourseModelPlace, g_CourseModelTurn);
    return g_NextPrim;
}
#else
INCLUDE_ASM(OVL_ASM_DIR, CourseSelect_DrawWindow);
#endif

#include "ovl/shared/CourseSelect_DrawPanel.c"

#include "ovl/shared/CourseSelect_DrawPicture.c"

#include "ovl/shared/CourseSelect_DrawMap.c"

#ifdef NON_MATCHING
/* Pictures of one texture page, all of them y lower */
typedef struct {
    s16 cx, cy, u, v, w, h, x, y;
} MsPic;

static void *_info_pics(DrawTable *ot, void *p, s32 y, const MsPic *t, s32 n) {
    POLY_FT4 *q;

    for (; n > 0; n--, t++) {
        q = _menu_pic(&g_MenuPicture, p, 0, 0x180, 0, t->cx, t->cy, 0x7F);
        MENU_PIC(q, t->u, t->v, t->u + t->w, t->v + t->h, t->x, y + t->y, t->x + t->w, y + t->y + t->h);
        p = _menu_add(ot, q, 0x1FFC);
    }
    return p;
}

/* A number on its way up: n, but not over max */
static s32 _up_to(u32 n, s32 max) {
    return (u32)max < n ? max : (s32)n;
}

/* and one step further */
static void _count_on(u32 *n) {
    *n += 0x100;
    if (*n > 360000) {
        *n = 360000;
    }
}

/* A text of the list on the right */
static void *_info_text(DrawTable *ot, void *p, char *s, s32 x, s32 y) {
    return RaceMenu_DrawText(ot, p, s, x, (s16)y, 1, 1);
}

static void *_info_int(DrawTable *ot, void *p, char *format, s32 v, s32 x, s32 y) {
    char s[16];

    sprintf(s, format, (s16)v);
    return _info_text(ot, p, s, x, y);
}

/* v in tenths */
static void *_info_tenths(DrawTable *ot, void *p, s32 v, s32 x, s32 y) {
    char s[16];

    v = (s16)v;
    sprintf(s, "%2d.%1d", v / 10, v % 10);
    return _info_text(ot, p, s, x, y);
}

/* v in 1/1000 seconds */
static void *_info_time(DrawTable *ot, void *p, u32 v, s32 x, s32 y) {
    char s[16];

    sprintf(s, "%1d'%02d'%03d", (s16)(v / 60000), (s16)(v / 1000 % 60), (s16)(v % 1000));
    return _info_text(ot, p, s, x, y);
}
#endif

#ifdef NON_MATCHING
/* The word RANK below the figures */
void *CourseInfo_DrawRankWord(DrawTable *ot, void *p, s32 y) {
    static const MsPic t[1] = {{0x360, 0x1D2, 0xD0, 0x64, 0x28, 0x10, 0x5A, 0x58}};

    return _info_pics(ot, p, y, t, 1);
}
#else
INCLUDE_ASM(OVL_ASM_DIR, CourseInfo_DrawRankWord);
#endif

extern u32 g_RaceInfoCount;             /* the figures count up: races, */
extern u32 g_BigAirInfoCount;             /* big air, */
extern u32 g_HalfPipeInfoCount;             /* half-pipe, */
extern u32 g_ParkInfoCount;             /* board park */
void *Menu_DrawTitleOrMark(DrawTable *ot, void *p, s32 y);

#ifdef NON_MATCHING
/* The figures of a race course: length, largest and average slope, the
   records for time, tricks and total (marked when they are the player's) and the
   official time */
void *CourseInfo_DrawRace(DrawTable *ot, void *p, s32 y) {
    static const s16 length[10] = {8869, 9863, 10400, 9233, 5580, 12833, 12246, 9833, 8880, 4316};
    static const s16 max_slope[10] = {284, 322, 496, 340, 349, 413, 498, 347, 627, 585};
    static const s16 slope[10] = {168, 231, 294, 235, 226, 308, 401, 296, 462, 302};
    static const s16 target[10][3] = {{1, 55, 0}, {2, 0, 0},  {1, 53, 0}, {2, 14, 0}, {1, 11, 0},
                                      {2, 30, 0}, {2, 8, 0}, {1, 55, 0}, {2, 6, 0},  {1, 5, 0}};
    s32 k = g_CourseShown;
    CourseRecords *rec = &g_Setup->courseRec[k];
    u32 n;

    if (g_CourseCounted != k) {
        g_RaceInfoCount = 0;
        g_CourseCounted = k;
    }
    n = g_RaceInfoCount;
    p = _info_int(ot, p, "%5d", _up_to(n * 3, METRES(length[k])), 0x100, y + 0x17);
    p = _info_tenths(ot, p, _up_to(n >> 3, max_slope[k]), 0x108, y + 0x2B);
    p = _info_tenths(ot, p, _up_to(n / 9, slope[k]), 0x108, y + 0x3F);
    p = _info_time(ot, p, _up_to(n * 70, rec->table[0][0].value), 0xF5, y + 0x6F);
    if (((u16)g_Setup->ownTimes >> k) & 1) {
        p = Menu_DrawTitleOrMark(ot, p, (s16)(y + 0x6F));
    }
    p = _info_int(ot, p, "%5d", _up_to(n * 2, (s16)rec->table[1][0].value), 0xFB, y + 0x80);
    if (((u16)g_Setup->ownTricks >> k) & 1) {
        p = Menu_DrawTitleOrMark(ot, p, (s16)(y + 0x80));
    }
    p = _info_int(ot, p, "%5d", _up_to(n * 2, (s16)rec->table[2][0].value), 0xFB, y + 0x92);
    if (((u16)g_Setup->ownTotals >> k) & 1) {
        p = Menu_DrawTitleOrMark(ot, p, (s16)(y + 0x92));
    }
    n = _up_to(n * 70, target[k][0] * 60000 + target[k][1] * 1000 + target[k][2]);
    p = _info_time(ot, p, n, 0xE3, y + 0xB8);
    _count_on(&g_RaceInfoCount);
    return p;
}
#else
INCLUDE_ASM(OVL_ASM_DIR, CourseInfo_DrawRace);
#endif

#ifdef NON_MATCHING
/* The labels of these figures */
void *CourseInfo_DrawRaceLabels(DrawTable *ot, void *p, s32 y) {
    static const MsPic t[3] = {{0x300, 0x1D4, 0, 0, 0x68, 0x46, 0x30, -0x68},
                               {0x320, 0x1D4, 0, 0x46, 0x68, 0x50, 0x30, -0x22},
                               {0x330, 0x1D4, 0, 0x96, 0x68, 0x22, 0x30, 0x2E}};

    return _info_pics(ot, p, y, t, 3);
}
#else
INCLUDE_ASM(OVL_ASM_DIR, CourseInfo_DrawRaceLabels);
#endif

#ifdef NON_MATCHING
/* The figures of a big air: length, largest slope, no average, and the record */
void *CourseInfo_DrawBigAir(DrawTable *ot, void *p, s32 y) {
    static const s16 length[3] = {333, 666, 500};
    static const s16 max_slope[3] = {200, 370, 480};
    s32 k = g_Setup->mode == 0 ? g_StageBigAirs[g_FirstCourse] - 10 : g_CourseShown - g_FirstCourse;
    u32 n;

    if (g_CourseCounted != g_CourseShown) {
        g_BigAirInfoCount = 0;
        g_CourseCounted = g_CourseShown;
    }
    n = g_BigAirInfoCount;
    p = _info_int(ot, p, "%5d", _up_to(n >> 3, METRES(length[k])), 0x100, y + 0x17);
    p = _info_tenths(ot, p, _up_to(n / 12, max_slope[k]), 0x108, y + 0x2B);
    p = _info_text(ot, p, "____", 0x108, y + 0x3F);
    p = _info_int(ot, p, "%5d", _up_to(n / 6, g_Setup->eventRec[k].best[0].value), 0xF8, y + 0x65);
    _count_on(&g_BigAirInfoCount);
    return p;
}
#else
INCLUDE_ASM(OVL_ASM_DIR, CourseInfo_DrawBigAir);
#endif

#ifdef NON_MATCHING
/* The labels of these */
void *CourseInfo_DrawBigAirLabels(DrawTable *ot, void *p, s32 y) {
    static const MsPic t[2] = {{0x300, 0x1D4, 0, 0, 0x68, 0x46, 0x30, -0x68},
                               {0x340, 0x1D0, 0x68, 0x96, 0x68, 0x22, 0x30, -0x22}};

    return _info_pics(ot, p, y, t, 2);
}
#else
INCLUDE_ASM(OVL_ASM_DIR, CourseInfo_DrawBigAirLabels);
#endif

#ifdef NON_MATCHING
/* The figures of the half-pipe and its record */
void *CourseInfo_DrawHalfPipe(DrawTable *ot, void *p, s32 y) {
    u32 n = g_HalfPipeInfoCount;

    p = _info_int(ot, p, "%3d", _up_to(n / 10, METRES(800)), 0x10A, y + 0x1A);
    p = _info_int(ot, p, "%2d", _up_to(n / 120, METRES(20)), 0x112, y + 0x32);
    p = _info_int(ot, p, "%2d", _up_to(n / 33, METRES(83)), 0x112, y + 0x4A);
    p = _info_int(ot, p, "%2d", _up_to(n / 120, METRES(20)), 0x115, y + 0x62);
    p = _info_int(ot, p, "%2d", _up_to(n / 100, METRES(26)), 0x112, y + 0x7C);
    p = _info_int(ot, p, "0.%1d", _up_to(n / 350, 7), 0xF6, y + 0x93);
    p = _info_int(ot, p, "%2d", _up_to(n / 36, 85), 0x120, y + 0x93);
    p = _info_tenths(ot, p, _up_to(n / 6, g_Setup->pipeRec[0].value), 0xF8, y + 0xB5);
    _count_on(&g_HalfPipeInfoCount);
    return p;
}
#else
INCLUDE_ASM(OVL_ASM_DIR, CourseInfo_DrawHalfPipe);
#endif

#ifdef NON_MATCHING
/* The labels of these */
void *CourseInfo_DrawHalfPipeLabels(DrawTable *ot, void *p, s32 y) {
    static const MsPic t[2] = {{0x330, 0x1D0, 0x68, 0, 0x68, 0x96, 0x30, -0x68},
                               {0x340, 0x1D0, 0x68, 0x96, 0x68, 0x22, 0x30, 0x2E}};

    return _info_pics(ot, p, y, t, 2);
}
#else
INCLUDE_ASM(OVL_ASM_DIR, CourseInfo_DrawHalfPipeLabels);
#endif

#ifdef NON_MATCHING
/* The figures of the board park */
void *CourseInfo_DrawPark(DrawTable *ot, void *p, s32 y) {
    u32 n = g_ParkInfoCount;

    p = _info_int(ot, p, "%4d", _up_to(n * 3, METRES(7833)), 0x108, y + 0x17);
    p = _info_tenths(ot, p, _up_to(n >> 3, 360), 0x108, y + 0x2B);
    p = _info_tenths(ot, p, _up_to(n / 9, 124), 0x108, y + 0x3F);
    _count_on(&g_ParkInfoCount);
    return p;
}
#else
INCLUDE_ASM(OVL_ASM_DIR, CourseInfo_DrawPark);
#endif

#ifdef NON_MATCHING
/* The labels of these */
void *CourseInfo_DrawParkLabels(DrawTable *ot, void *p, s32 y) {
    static const MsPic t[1] = {{0x300, 0x1D4, 0, 0, 0x68, 0x46, 0x30, -0x68}};

    return _info_pics(ot, p, y, t, 1);
}
#else
INCLUDE_ASM(OVL_ASM_DIR, CourseInfo_DrawParkLabels);
#endif

#include "ovl/shared/Menu_DrawTitleOrMark.c"

extern MATRIX *TransMatrix();
struct MenuLight;
void Menu_SetLights(struct MenuLight *lights, s16 n);
extern MATRIX g_IdentityMatrix;          /* no rotation */
extern void GsGetLs();
extern void GsSetLsMatrix();
extern void GsSetLightMatrix();
extern void GsSortObject4();

#ifdef NON_MATCHING
/* Draw the model of the course shown */
void CourseSelect_DrawModel(DrawTable *ot, s32 *pos, s16 *rot) {
    s32 k = g_CourseShown - g_FirstCourse;
    MATRIX m;

    Menu_SetLights((struct MenuLight *)g_CourseModelLights[k], 4);
    m = g_IdentityMatrix;
    RotMatrix((SVECTOR *)rot, &m);
    TransMatrix(&m, (VECTOR *)pos);
    g_CourseModelCoords[k].coord = m;
    g_CourseModelCoords[k].flag = 0;
    GsGetLs(&g_CourseModelCoords[k], &m);
    GsSetLsMatrix(&m);
    GsSetLightMatrix(&m);
    GsSortObject4(&g_CourseModels[k], &ot[GsGetActiveBuff()], 1, 0x1F800000);
}
#else
INCLUDE_ASM(OVL_ASM_DIR, CourseSelect_DrawModel);
#endif

extern s16 g_PaletteFadeStep;             /* step of the fade, 5 = over */
extern u16 g_PaletteFadeFrom[512];        /* the palette as it is */
extern u16 g_PaletteFadeNow[512];        /* and on its way */

#ifdef NON_MATCHING
/* Fade the palette at (0x300, 0x1C6) from its own colours to a dark green, or
   back (way 1), in five calls. Returns way, 0 at the end */
s16 CourseSelect_FadePalette(s16 way) {
    RECT area;
    s32 n, i, c;

    area.x = 0x300;
    area.y = 0x1C6;
    area.w = 0x100;
    area.h = 1;
    if (g_PaletteFadeStep == 5) {
        StoreImage(&area, (u_long *)g_PaletteFadeFrom);
        DrawSync(0);
        g_PaletteFadeStep = 0;
    }
    n = way == 1 ? 4 - g_PaletteFadeStep : g_PaletteFadeStep;
    for (i = 0; i < 512; i++) {
        c = g_PaletteFadeFrom[i];
        if (c != 0) {
            c = ((c & 0x1F) * (4 - n) / 4) | (((c >> 5 & 0x1F) * (4 - n) + 16 * n) / 4 << 5) |
                ((c >> 10 & 0x1F) * (4 - n) / 4 << 10);
        }
        g_PaletteFadeNow[i] = c;
    }
    if (++g_PaletteFadeStep >= 5) {
        LoadImage(&area, (u_long *)g_PaletteFadeFrom);
        return 0;
    }
    LoadImage(&area, (u_long *)g_PaletteFadeNow);
    return way;
}
#else
INCLUDE_ASM(OVL_ASM_DIR, CourseSelect_FadePalette);
#endif

#include "ovl/shared/Menu_SetLights.c"

extern s16 g_BoardBeforeSign[2];      /* the number (+ 1) to go back to from a board with a sign */
extern s16 g_MenuBoardTurn[4];      /* how far the board in the menu has turned */
void *Menu_DrawItems(DrawTable *ot, void *p, s16 sel);
void *BoardSelect_DrawWord(DrawTable *ot, void *p, s32 x, s32 y, s16 state);
void *BoardSelect_DrawMenuStyle(DrawTable *ot, void *p, s16 player, s32 x, s32 y, s16 state, s16 kind);
void *BoardSelect_DrawOwnWord(DrawTable *ot, void *p, s32 x, s32 y, s16 state);
void *BoardSelect_DrawMenuType(DrawTable *ot, void *p, s16 player, s32 x, s32 y, s16 state, s16 type);
void BoardModel_Draw(DrawTable *ot, s16 shade, s16 n, s16 player, s32 *pos, s16 *spin, s16 *tilt);

#ifdef NON_MATCHING
/* A choice of board is 4 * style + TYPE (3: the board with a sign, when it has
   been won). The board itself: 6 * style + number, 18 + style with a sign, 23 the
   player's own */
static s32 _no_sign(s32 k) {
#ifdef PORT
    if (port_unlock_all()) {
        return 0;
    }
#endif
    return (k & 3) == 3 && !((g_Setup->signBoards >> (k >> 2)) & 1);
}

#ifdef PORT
static s16 g_BoardBeforeOwn[2]; /* the game's board each player had before an own one */
#endif

/* With L1 held, left and right change the board in the menu itself */
static void _quick_board(s16 player, s32 press) {
    s16 *v = g_Setup->sel[player].v;
    s16 *before = &g_BoardBeforeSign[player];
    s32 n = g_Setup->mode == 7 ? 4 : 12; /* half pipe: only the first style */
    s32 k = v[1];
    s32 style;

    if (OWN_BOARD(player)) {
        return; /* he has his own */
    }
#ifdef PORT /* the own boards come after the last of the game's */
    if (port_own_boards() != 0 && (press & 0xA000)) {
        s32 all = g_Setup->mode == 7 ? port_own_boards_of(0) : port_own_boards();
        s32 way = press & 0x8000 ? -1 : 1;
        s32 at = v[4] == 23 ? port_own_board_now(player) + way : -1;

        if (v[4] != 23 && (way < 0 ? k == 0 : k == n - 1 || (k == n - 2 && _no_sign(n - 1)))) {
            g_BoardBeforeOwn[player] = v[4];
            at = way < 0 ? all - 1 : 0;
        }
        if (at >= 0 && at < all) {
            Sound_PlayEffect(3, 0x7F, 0);
            OwnBoard_Use(player, at);
            v[4] = 23;
            v[1] = port_own_board_kind(player);
            return;
        }
        if (v[4] == 23) { /* past the last or the first own board: back to the game's */
            v[4] = g_BoardBeforeOwn[player];
            k = way < 0 ? 0 : n - 1;
        }
    }
#endif
    if (press & 0x8000) {
        Sound_PlayEffect(3, 0x7F, 0);
        if (--k < 0) {
            k += n;
        }
        if (_no_sign(k)) {
            k--;
        }
    } else if (press & 0x2000) {
        Sound_PlayEffect(3, 0x7F, 0);
        if (++k >= n) {
            k -= n;
        }
        if (_no_sign(k) && ++k >= n) {
            k = 0;
        }
    }
    style = k >> 2;
    if ((k & 3) == 3) {
        if (*before == 0) {
            *before = v[4] % 6 + 1;
        }
        v[4] = style + 18;
    } else if (*before != 0) {
        v[4] = *before + style * 6 - 1;
        *before = 0;
    } else {
        v[4] = v[4] % 6 + style * 6;
    }
    v[1] = k;
}
#endif

#ifdef NON_MATCHING
/* The board part of the menu (item 3). State: 8 alone in front, 10 bright, 11 dark,
   | 0x3000 bright without a jump */
void *BoardSelect_DrawMenuPart(DrawTable *ot, void *p, s16 state) {
    Sel5 *sel = g_Setup->sel;
    s32 word = state;
    s32 pos[3];
    s16 tilt[4];
    s32 on;

    if (g_Setup->mode == 3) {
        if (((g_Pad1Held | g_Pad2Held) & 8) && (state & 0xF) == 3) {
            _quick_board(0, g_Pad1Pressed);
            _quick_board(1, g_Pad2Pressed);
        }
    } else if ((g_Pad1Held & 8) && state == 3 && (g_Pad1Pressed & 0xA000)) {
        _quick_board(0, g_Pad1Pressed);
    }
    pos[0] = 0x900;
    pos[1] = 0x140;
    pos[2] = 0x31A0;
    tilt[0] = tilt[1] = 0;
    tilt[2] = 0x200;

    if (state & 0x3000) {
        if ((state & 0xF) == 3) {
            word = 10;
        }
    } else if (state == 8) {
        word = 10;
        state = 11;
    }
    p = BoardSelect_DrawWord(ot, p, 0xC6, 0x43, word);
    if (g_Setup->mode == 3) {
        on = (state & 0xF) == 3;
        p = BoardSelect_DrawMenuStyle(ot, p, 0, 0x114, 0x6B, on ? 10 : 11, sel[0].v[1] & 3);
        p = BoardSelect_DrawMenuStyle(ot, p, 1, 0x114, 0x8B, on ? 10 : 11, sel[1].v[1] & 3);
        p = BoardSelect_DrawMenuType(ot, p, 0, 0xF3, 0x6C, on ? 10 : 11, sel[0].v[1] >> 2);
        p = BoardSelect_DrawMenuType(ot, p, 1, 0xF3, 0x8B, on ? 10 : 11, sel[1].v[1] >> 2);
        p = RaceMenu_DrawPlayerSign(ot, p, 0xD2, 0x5E, on ? 10 : 11, 0, on);
        p = RaceMenu_DrawPlayerSign(ot, p, 0xD2, 0x78, on ? 10 : 11, 1, on);
    } else {
        p = BoardSelect_DrawMenuStyle(ot, p, 0, 0x114, 0x8B, state, sel[0].v[1] & 3);
        p = BoardSelect_DrawMenuType(ot, p, 0, 0xD2, 0x6C, state, sel[0].v[1] >> 2);
#ifdef PORT
        if (sel[0].v[4] < 18) {
            g_OtherBoard = port_other_board(0);
            port_other_board_show(sel[0].v[4], sel[0].v[4], g_OtherBoard);
        }
#endif
        BoardModel_Draw(ot, state == 3 ? 0x7F : state == 11 ? 0x32 : 0x4C, sel[0].v[4], 0, pos, g_MenuBoardTurn, tilt);
        if (state == 3) {
            g_MenuBoardTurn[1] += 0x60;
        } else {
            g_MenuBoardTurn[1] = 0;
        }
    }
    return Menu_DrawItems(ot, p, state);
}
#else
INCLUDE_ASM(OVL_ASM_DIR, BoardSelect_DrawMenuPart);
#endif

extern s16 g_BoardWordBox[4];      /* box of the word BOARD */
extern s16 g_BoardKindShown[2];      /* the boards being chosen: kind of both players, */
extern s16 g_BoardShown[2];      /* type */
extern POLY_FT4 *g_BoardPicture;
s32 RaceMenu_ShakeScreen(void);
s16 BoardSelect_ChooseType(DrawTable *ot, s16 player);
s16 BoardSelect_ChooseBoard(DrawTable *ot, s16 player);

#ifdef NON_MATCHING
/* One frame's menu, and the word BOARD to fly over it */
static POLY_FT4 *_board_word(DrawTable *ot, s16 state) {
    POLY_FT4 *q = RaceMenu_Draw(ot, g_NextPrim, state);

    g_NextPrim = (u32 *)(q + 1);
    _menu_pic(&g_BoardPicture, q, 1, 0x1C0, 0x100, 0x300, 0x1C3, 0x7F);
    q->u0 = q->u2 = 0;
    q->u1 = q->u3 = 0x77;
    q->v0 = q->v1 = 0x28;
    q->v2 = q->v3 = 0x47;
    if (OTHER_MENUS) {
        q->v0 = q->v1 = 0x60;
        q->v2 = q->v3 = 0x8F;
    }
    return q;
}

static void _board_box(void) {
    g_BoardWordBox[0] = 0x26;
    g_BoardWordBox[1] = -0x35;
    g_BoardWordBox[2] = 0x78;
    g_BoardWordBox[3] = 0x20;
    if (OTHER_MENUS) {
        g_BoardWordBox[1] = -0x3D;
        g_BoardWordBox[3] = 0x30;
    }
}
#endif

#ifdef NON_MATCHING
/* The board window from the menu and back: choose the kind (BoardSelect_ChooseType), then
   the board (BoardSelect_ChooseBoard) */
void BoardSelect_Run(DrawTable *ot, s16 player) {
    s32 state, end;

    _board_box();
    g_BoardKindShown[0] = g_Setup->sel[0].v[1];
    g_BoardShown[0] = g_Setup->sel[0].v[4];
    g_BoardKindShown[1] = g_Setup->sel[1].v[1];
    g_BoardShown[1] = g_Setup->sel[1].v[4];
    do {
        end = FlyingWord_Move(ot, g_BoardWordBox, 0, 2, _board_word(ot, 11));
        RaceMenu_EndFrame(ot);
    } while (!end);

#ifdef PORT
    end = port_own_board_now(player);
    g_OtherBoard = port_other_board(player);
#endif
    while (BoardSelect_ChooseType(ot, player) != 0) {
        if (BoardSelect_ChooseBoard(ot, player) == 1) {
#ifdef PORT
            end = port_own_board_now(player);
            port_other_board_set(player, g_OtherBoard);
#endif
            g_Setup->sel[0].v[1] = g_BoardKindShown[0];
            g_Setup->sel[0].v[4] = g_BoardShown[0];
            g_Setup->sel[1].v[1] = g_BoardKindShown[1];
            g_Setup->sel[1].v[4] = g_BoardShown[1];
            break;
        }
    }
#ifdef PORT
    port_own_ring_hide();
    if (end != port_own_board_now(player)) { /* back: the one he had */
        OwnBoard_Use(player, end);
    }
#endif

    state = 11;
    end = 0;
    _board_box();
    for (;;) {
        POLY_FT4 *q = _board_word(ot, state);

        if (!end) {
            end = FlyingWord_Move(ot, g_BoardWordBox, 1, 2, q);
        } else if (RaceMenu_ShakeScreen()) {
            RaceMenu_EndFrame(ot);
            return;
        }
        RaceMenu_EndFrame(ot);
        if (end) {
            state = 8;
        }
    }
}
#else
INCLUDE_ASM(OVL_ASM_DIR, BoardSelect_Run);
#endif

extern void *g_BoardFaces[24];   /* models of the boards (21, 22 the sign, 23 the own one) */
extern s16 g_BoardFaceCounts[24];     /* and how many faces they have */
extern s16 g_BoardLabels[3];
extern s16 g_BoardGauges[3][4][3]; /* boards of each kind and type: number and two gauges */
extern s16 g_BoardGaugePlaces[3][2];   /* where the gauges are, */
extern u8 g_BoardGaugeColours[3][8];    /* their colours */
extern s16 g_BoardRingPlaces[6][3];   /* places on the ring of the boards */
s16 BoardModel_MakeFaces(void *tmd, void *faces, s16 n);
s16 BoardModel_MakeSignFaces(void *tmd, void *faces, s16 n);
s16 BoardModel_MakeOwnFaces(void *tmd, void *faces);

#ifdef NON_MATCHING
/* Get everything for the board window; file: words 1 to 4 say where the models
   are */
void BoardSelect_Load(u32 *file) {
    static const s16 ring[6][3] = {{0, 640, 10880}, {2048, 320, 12160},  {2048, 320, 13440},
                                   {0, 0, 14720},   {-2048, 320, 13440}, {-2048, 320, 12160}};
    static const s16 boards[3][4][3] = {{{1, 10, 10}, {1, 9, 9}, {2, 8, 8}, {4, 10, 10}},
                                        {{3, 6, 5}, {4, 5, 4}, {5, 4, 4}, {7, 6, 5}},
                                        {{6, 3, 2}, {7, 2, 2}, {8, 1, 1}, {9, 3, 2}}};
    static const s16 place[3][2] = {{220, 112}, {220, 158}, {220, 204}};
    static const u8 colour[3][2][3] = {{{0x40, 0x7F, 0x7F}, {0, 0, 0x7F}},
                                       {{0x60, 0x7F, 0x60}, {0, 0x7F, 0}},
                                       {{0xC0, 0x40, 0x40}, {0x7F, 0, 0}}};
    s32 i, k, n;

    for (i = 0; i < 6; i++) {
        for (n = 0; n < 3; n++) {
            g_BoardRingPlaces[i][n] = ring[i][n];
        }
    }
    for (i = 0; i < 3; i++) {
        for (n = 0; n < 3; n++) {
            g_BoardGaugeColours[i][n] = colour[i][0][n];
            g_BoardGaugeColours[i][4 + n] = colour[i][1][n];
        }
        for (k = 0; k < 4; k++) {
            for (n = 0; n < 3; n++) {
                g_BoardGauges[i][k][n] = boards[i][k][n];
            }
        }
        g_BoardGaugePlaces[i][0] = place[i][0];
        g_BoardGaugePlaces[i][1] = place[i][1];
        g_BoardLabels[i] = i;
    }
    for (i = 0; i < 22; i++) {
        g_BoardFaces[i] = Heap_Alloc(0x2300);
        g_BoardFaceCounts[i] = BoardModel_MakeFaces(file + file[1], g_BoardFaces[i], i);
    }
    g_BoardFaces[21] = Heap_Alloc(0x1B80);
    g_BoardFaceCounts[21] = BoardModel_MakeSignFaces(file + file[2], g_BoardFaces[21], 21);
    g_BoardFaces[22] = Heap_Alloc(0x1B80);
    g_BoardFaceCounts[22] = BoardModel_MakeSignFaces(file + file[3], g_BoardFaces[22], 22);
#ifdef PORT /* in every mode, so not from the heap: the competition needs all of it */
    {
        static u32 faces[0x2300 / 4];

        g_BoardFaces[23] = faces;
        g_BoardFaceCounts[23] = BoardModel_MakeOwnFaces(file + file[4], faces);
    }
#else
    i = g_Setup->mode;
    if ((i == 2 || i == 5 || i == 7 || i == 8) && g_Setup->ownBoardStyle != -1) {
        g_BoardFaces[23] = Heap_Alloc(0x2300);
        g_BoardFaceCounts[23] = BoardModel_MakeOwnFaces(file + file[4], g_BoardFaces[23]);
    }
#endif
}
#else
INCLUDE_ASM(OVL_ASM_DIR, BoardSelect_Load);
#endif

void *BoardSelect_DrawDesignWord(DrawTable *ot, void *p);
void *BoardSelect_DrawType(DrawTable *ot, void *p, s32 x, s32 y, s16 state, s16 n);
void *BoardSelect_DrawStyle(DrawTable *ot, void *p, s32 x, s32 y, s16 state, s16 n);
void *BoardSelect_DrawOwnWord(DrawTable *ot, void *p, s32 x, s32 y, s16 state);
void *BoardSelect_DrawFrame(DrawTable *ot, void *p, s16 state);

#ifdef NON_MATCHING
/* The three gauges of board k */
static void *_board_gauges(DrawTable *ot, void *p, s16 *value) {
    s32 i;

    for (i = 0; i < 3; i++) {
        p = RaceMenu_DrawLabel(ot, p, g_BoardGaugePlaces[i][0], g_BoardGaugePlaces[i][1], g_BoardLabels[i]);
        p = RaceMenu_DrawGauge(ot, p, g_BoardGaugePlaces[i][0], g_BoardGaugePlaces[i][1], value[i], 1, g_BoardGaugeColours[i]);
    }
    return p;
}

/* The word BOARD flying to its place over the window (back) or away */
static s32 _fly_board(DrawTable *ot, void *p, s16 back) {
    POLY_FT4 *q = _fly_title(&g_BoardPicture, p, 0x1C3, 0x28, 0x77, 0x47);

    _set_box(g_BoardWordBox, -0x90, -0x60, 0x78, 0x20);
    if (OTHER_MENUS) {
        q->v0 = q->v1 = 0x60;
        q->v2 = q->v3 = 0x8F;
        _set_box(g_BoardWordBox, -0x90, -0x68, 0x78, 0x30);
    }
    return FlyingWord_Move(ot, g_BoardWordBox, back, 2, q);
}

#ifdef PORT
static void OwnBoard_DrawRing(DrawTable *ot, s16 player, s32 shade, s16 *spin, s16 *tilt);
#endif

/* The list of TYPEs, the style (sliding: at x), the gauges and the boards */
static void *_type_list(DrawTable *ot, void *p, s16 player, s32 x, s16 *value, s16 *spin, s16 *tilt) {
    s32 k = g_BoardKindShown[player], board = g_BoardShown[player];
    s32 style = k >> 2;
    s32 own = board == 23;
    s32 pos[3];
    s32 i, n;

#ifndef PORT
    if (_own_board_mode() && g_Setup->ownBoardStyle == style) {
        p = BoardSelect_DrawOwnWord(ot, p, 0x80, 0x5C, own ? 10 : 11);
    }
#endif
    for (i = 0; i < 4 && !_no_sign(style * 4 + i); i++) {
        p = BoardSelect_DrawType(ot, p, 0x80, i * 0x16 + 0x72, i == (k & 3) && !own ? 10 : 11, i);
    }
#ifdef PORT /* CUSTOM, under the last TYPE, when there are own boards of this style */
    if (port_own_boards_of(style) != 0) {
        p = BoardSelect_DrawOwnWord(ot, p, 0x80, i * 0x16 + 0x72, own ? 10 : 11);
    }
#endif
    p = BoardSelect_DrawStyle(ot, p, x, 0x40, 10, style);
#ifdef PORT
    if (own) { /* no gauges: each of these boards has its own */
        OwnBoard_DrawRing(ot, player, 0x32, spin, tilt);
        return p;
    }
    port_own_ring_hide();
#endif
    p = _board_gauges(ot, p, value);
#ifdef PORT
    if ((k & 3) != 3 && OtherBoard_DrawRing(ot, player, board % 6 + style * 6, 0x32, spin, tilt)) {
        return p;
    }
#endif
    for (i = 0; i < 6; i++) {
        pos[0] = g_BoardRingPlaces[i][0];
        pos[1] = g_BoardRingPlaces[i][1];
        pos[2] = g_BoardRingPlaces[i][2];
        n = own ? 23 : (k & 3) == 3 ? style + 18 : (board + i) % 6 + style * 6;
        BoardModel_Draw(ot, 0x32, n, player, pos, spin, tilt);
        if (n >= 18) {
            break; /* only one of these */
        }
    }
    return p;
}

/* One frame further: the boards turn, the gauges grow */
static void _type_step(s16 player, s16 *value, s16 *spin) {
    s32 k = g_BoardKindShown[player];
    s32 i, max;

    spin[1] += 0x60;
    for (i = 0; i < 3; i++) {
        max = g_BoardGauges[k >> 2][k & 3][i] * 9;
        value[i] += 4;
        if (value[i] > max) {
            value[i] = max;
        }
    }
}
#endif

#ifdef NON_MATCHING
/* Choose the style (left and right) and the TYPE (up and down) of the board.
   Returns 1 chosen, 0 back */
s16 BoardSelect_ChooseType(DrawTable *ot, s16 player) {
    static const s16 speed[10] = {40, 60, 60, 80, 80, 60, 40, 30, 20, 10};
    s16 *kind = &g_BoardKindShown[player], *board = &g_BoardShown[player];
    s16 value[3] = {0, 0, 0};
    s16 spin[4] = {0, 0, 0}, tilt[4] = {0, 0, 0x100};
    s32 x = 0x68, way = 0, step = 0;
    s32 end, chosen, moved, press, k;
    void *p;
#ifdef PORT
    s32 typeKind = *kind, typeBoard = *board; /* the board of the TYPEs when CUSTOM is chosen */

    OwnBoard_LoadPicture(player);
    if (typeBoard == 23) {
        typeKind &= ~3;
        typeBoard = (typeKind >> 2) * 6;
    }
#endif

    for (end = 0;;) {
        p = RaceMenu_Draw(ot, g_NextPrim, 12);
        p = _type_list(ot, p, player, x, value, spin, tilt);
        if (!end) {
            end = _fly_board(ot, p, 1);
        } else {
            g_NextPrim = (u32 *)BoardSelect_DrawWord(ot, p, 0x10, 0x18, 10);
            if (RaceMenu_ShakeScreen()) {
                RaceMenu_EndFrame(ot);
                break;
            }
        }
        RaceMenu_EndFrame(ot);
        _type_step(player, value, spin);
    }

    for (;;) {
        RaceMenu_CycleColours();
        p = RaceMenu_Draw(ot, g_NextPrim, 12);
        p = BoardSelect_DrawWord(ot, p, 0x10, 0x18, 10);
        if (way == 0 && g_Setup->mode != 7) {
            p = RaceMenu_DrawArrow(ot, p, 0x50, 0x44, 0);
            p = RaceMenu_DrawArrow(ot, p, 0xE0, 0x44, 1);
        }
        if (g_Setup->mode == 3) {
            p = RaceMenu_DrawPlayerSign(ot, p, 0x10, 0x20, 10, player, 1);
        }
        g_NextPrim = (u32 *)_type_list(ot, p, player, x, value, spin, tilt);
        RaceMenu_EndFrame(ot);
        _type_step(player, value, spin);
        if (way != 0) {
            x += way * speed[step++];
            if (step == 4) { /* out of sight: the next style from the other side */
                k = *kind + (x > 0 ? -4 : 4);
                k = k < 0 ? k + 12 : k >= 12 ? k - 12 : k;
                if (_no_sign(k)) {
                    k--;
                }
#ifdef PORT /* from CUSTOM to the next style's, or to its first TYPE */
                if (*board == 23) {
                    typeKind = k & ~3;
                    typeBoard = (k >> 2) * 6;
                    if (port_own_boards_of(k >> 2) != 0) {
                        OwnBoard_Style(player, k >> 2);
                        k = port_own_board_kind(player);
                    } else {
                        k = typeKind;
                        *board = typeBoard;
                    }
                }
#else
                if (*board == 23 && g_Setup->ownBoardStyle != k >> 2) {
                    k &= ~3;
                    *board = (k >> 2) * 6;
                }
#endif
                *kind = k;
                x = x > 0 ? -0x88 : 0x158;
                value[0] = value[1] = value[2] = 0;
            }
            if (step != 10) {
                continue;
            }
            way = 0;
            step = 0;
        }

        _use_pad(player);
        press = g_Pad1Pressed;
        k = *kind;
        if (press & 0x40) {
            Sound_PlayEffect(4, 0x7F, 0);
            if (*board == 23) {
#ifndef PORT
                *kind = g_Setup->ownBoardType + g_Setup->ownBoardStyle * 4;
#endif
            } else if ((k & 3) == 3) {
                *board = (k >> 2) + 18;
            } else {
                *board = *board % 6 + (k >> 2) * 6;
            }
            chosen = 1;
            break;
        }
        if (press & 0x30) {
            Sound_PlayEffect(5, 0x7F, 0);
            chosen = 0;
            break;
        }
        moved = 0;
#ifdef PORT
        if (*board == 23 && (press & 0x5000)) { /* CUSTOM is the last line; up to the last TYPE */
            if (press & 0x1000) {
                k = typeKind | 3;
                *kind = _no_sign(k) ? k - 1 : k;
                *board = typeBoard;
                moved = 1;
            }
        } else if ((press & 0x4000) && port_own_boards_of(k >> 2) != 0 && ((k & 3) == 3 || _no_sign(k + 1))) {
            typeKind = k;
            typeBoard = *board;
            OwnBoard_Style(player, k >> 2);
            *kind = port_own_board_kind(player);
            *board = 23;
            moved = 1;
        } else
#endif
        if (g_Setup->mode != 7 && (press & 0xA000)) {
            Sound_PlayEffect(2, 0x7F, 0);
            way = press & 0x2000 ? -1 : 1;
        } else if (press & 0x4000) {
#ifndef PORT
            if (*board == 23) { /* from the own board to the first TYPE */
                *kind = g_Setup->ownBoardStyle * 4;
                *board = g_Setup->ownBoardStyle * 6;
                moved = 1;
            } else
#endif
            if ((k & 3) != 3 && !_no_sign(k + 1)) {
                *kind = k + 1;
                moved = 1;
            }
        } else if (press & 0x1000) {
#ifndef PORT
            if (k >> 2 == g_Setup->ownBoardStyle && (k & 3) == 0 && _own_board_mode()) {
                *kind = g_Setup->ownBoardType + g_Setup->ownBoardStyle * 4;
                *board = 23;
                moved = 1;
            } else
#endif
            if ((k & 3) != 0) {
                *kind = k - 1;
                moved = 1;
            }
        }
        if (moved) {
            Sound_PlayEffect(1, 0x7F, 0);
            value[0] = value[1] = value[2] = 0;
        }
    }

    for (;;) {
        p = RaceMenu_Draw(ot, g_NextPrim, 12);
        p = _type_list(ot, p, player, x, value, spin, tilt);
        end = _fly_board(ot, p, 0);
        RaceMenu_EndFrame(ot);
        if (end) {
            return chosen;
        }
        _type_step(player, value, spin);
    }
}
#else
INCLUDE_ASM(OVL_ASM_DIR, BoardSelect_ChooseType);
#endif

#ifdef NON_MATCHING
/* The chosen style and TYPE with its gauges, and the ring of boards (place[n]: board
   n of the style); the one in front has brightness shade */
static void *_board_ring(DrawTable *ot, void *p, s16 player, s16 place[6][3], s32 shade, s16 *spin, s16 *tilt) {
    s32 k = g_BoardKindShown[player], board = g_BoardShown[player];
    s32 style = k >> 2;
    s16 value[3];
    s16 *at;
    s32 pos[3];
    s32 i, n;

    if (board == 23) {
        p = BoardSelect_DrawOwnWord(ot, p, 0x20, 0x58, 10);
    } else {
        p = BoardSelect_DrawType(ot, p, 0x20, 0x58, 10, k & 3);
    }
    p = BoardSelect_DrawStyle(ot, p, 0x20, 0x40, 10, style);
    for (i = 0; i < 3; i++) {
        value[i] = g_BoardGauges[style][k & 3][i] * 9;
    }
    p = _board_gauges(ot, p, value);
#ifdef PORT
    if (board == 23) {
        OwnBoard_DrawRing(ot, player, shade, spin, tilt);
        return p;
    }
    port_own_ring_hide();
    if (board < 18 && OtherBoard_DrawRing(ot, player, board, shade, spin, tilt)) {
        return p;
    }
#endif
    for (i = 0; i < 6; i++) {
        if (board >= 18) {
            n = board == 23 ? 23 : style + 18;
            at = g_BoardRingPlaces[0];
        } else {
            n = (board + i) % 6;
            at = place[n];
            n += style * 6;
        }
        pos[0] = at[0];
        pos[1] = at[1];
        pos[2] = at[2];
        BoardModel_Draw(ot, i == 0 ? shade : 0x32, n, player, pos, spin, tilt);
        if (n >= 18) {
            break;
        }
    }
    return p;
}

/* The second word of the title, flying as word 5 */
static void *_design_word(DrawTable *ot, void *p, s16 back) {
    POLY_FT4 *q = _menu_pic(&g_BoardPicture, p, 0, 0x240, 0x100, 0x360, 0x1C7, 0x7F);

    q->u0 = q->u2 = 0x50;
    q->u1 = q->u3 = 0xA0;
    q->v0 = q->v1 = 0;
    q->v2 = q->v3 = 0x18;
    _set_box(g_BoardWordBox, -0x50, -0x58, 0x78, 0x20);
    FlyingWord_Move(ot, g_BoardWordBox, back, 5, q);
    return q + 1;
}
#endif

#ifdef NON_MATCHING
/* Choose the board out of the six of a style: left and right turn the ring. Returns
   1 chosen, 0 back */
s16 BoardSelect_ChooseBoard(DrawTable *ot, s16 player) {
    static const s16 speed[10] = {6, 8, 10, 10, 13, 6, 4, 4, 2, 1};
    static const s16 to[2][6][3] = {
        {{-1, -1, 1}, {-1, 1, -1}, {0, 0, -1}, {1, 1, -1}, {1, -1, 1}, {0, 0, 1}},
        {{1, -1, 1}, {0, 0, 1}, {-1, -1, 1}, {-1, 1, -1}, {0, 0, -1}, {1, 1, -1}},
    };
    s16 *kind = &g_BoardKindShown[player], *board = &g_BoardShown[player];
    s16 place[6][3];
    s16 spin[4] = {0, 0, 0}, tilt[4] = {0, 0, 0x100};
    s32 way = 0, step = 0; /* way: 1 to the next board, 2 to the one before */
    s32 first = *board % 6;
    s32 i, k, end, chosen, style;
    void *p;

    for (i = 0; i < 6; i++) {
        for (k = 0; k < 3; k++) {
            place[(*board + i) % 6][k] = g_BoardRingPlaces[i][k];
        }
    }
    for (end = 0;;) {
        p = RaceMenu_Draw(ot, g_NextPrim, 12);
        if (*board < 18 && !OTHER_BOARD) { /* the maker: the other disc's have none */
            p = BoardSelect_DrawFrame(ot, p, 10);
        }
        p = _board_ring(ot, p, player, place, 0x32, spin, tilt);
        if (!end) {
            end = _fly_board(ot, _design_word(ot, p, 1), 1);
        } else {
            p = BoardSelect_DrawWord(ot, p, 0x10, 0x18, 10);
            g_NextPrim = (u32 *)BoardSelect_DrawDesignWord(ot, p);
            if (RaceMenu_ShakeScreen()) {
                RaceMenu_EndFrame(ot);
                break;
            }
        }
        RaceMenu_EndFrame(ot);
        spin[1] += 0x60;
    }

    for (;;) {
        RaceMenu_CycleColours();
        p = g_NextPrim;
        if (*board < 18 && !OTHER_BOARD) { /* the maker: the other disc's have none */
            p = BoardSelect_DrawFrame(ot, p, 10);
        }
        p = RaceMenu_Draw(ot, p, 12);
        p = BoardSelect_DrawWord(ot, p, 0x10, 0x18, 10);
        p = BoardSelect_DrawDesignWord(ot, p);
#ifdef PORT
        if (*board == 23 ? OwnBoard_Others(player) > 1 : way == 0 && *board < 18) {
#else
        if (way == 0 && *board < 18) {
#endif
            p = RaceMenu_DrawArrow(ot, p, 0x78, 0x8C, 0);
            p = RaceMenu_DrawArrow(ot, p, 0xB8, 0x8C, 1);
        }
        if (g_Setup->mode == 3) {
            p = RaceMenu_DrawPlayerSign(ot, p, 0x10, 0x20, 10, player, 1);
        }
        g_NextPrim = (u32 *)_board_ring(ot, p, player, place, way == 0 ? 0x7F : 0x32, spin, tilt);
        RaceMenu_EndFrame(ot);
        spin[1] += 0x60;
        if (way != 0) {
            for (i = 0; i < 6; i++) {
                s16 *at = place[(first + i) % 6];

                at[0] += speed[step] * to[way - 1][i][0] * 32;
                at[1] += speed[step] * to[way - 1][i][1] * 5;
                at[2] += speed[step] * to[way - 1][i][2] * 20;
            }
            if (++step == 10) {
                style = *kind >> 2;
                if (way == 1) {
                    if (++*board > style * 6 + 5) {
                        *board = style * 6;
                    }
                    first = (first + 1) % 6;
                } else {
                    if (--*board < style * 6) {
                        *board = style * 6 + 5;
                    }
                    first = (first + 5) % 6;
                }
                way = 0;
                step = 0;
            }
            continue;
        }
        _use_pad(player);
        if (g_Pad1Pressed & 0x40) {
            Sound_PlayEffect(4, 0x7F, 0);
            chosen = 1;
            break;
        }
        if (g_Pad1Pressed & 0x30) {
            Sound_PlayEffect(5, 0x7F, 0);
            chosen = 0;
            break;
        }
#ifdef PORT
        if (*board == 23) {
            s32 turn = OwnBoard_Way(OwnBoard_Others(player));

            if (turn != 0) {
                Sound_PlayEffect(3, 0x7F, 0);
                OwnBoard_Turn(player, turn);
                *kind = port_own_board_kind(player);
            }
        } else if (*board < 18 && port_other_boards()) { /* all 12 go round, as the own ones do */
            s32 turn = OwnBoard_Way(12);

            if (turn != 0) {
                s32 n = (*board % 6 + g_OtherBoard * 6 + turn + 12) % 12;

                Sound_PlayEffect(3, 0x7F, 0);
                g_OwnRingWay = turn;
                g_OwnRingSteps = 8;
                *board = *board / 6 * 6 + n % 6;
                g_OtherBoard = n / 6;
            }
            continue;
        }
#endif
        if (*board < 18 && (g_Pad1Pressed & 0xA000)) {
            Sound_PlayEffect(3, 0x7F, 0);
            way = g_Pad1Pressed & 0x8000 ? 2 : 1;
        }
    }

    for (;;) {
        p = RaceMenu_Draw(ot, g_NextPrim, 12);
        if (*board < 18 && !OTHER_BOARD) { /* the maker: the other disc's have none */
            p = BoardSelect_DrawFrame(ot, p, 10);
        }
        p = _board_ring(ot, p, player, place, 0x32, spin, tilt);
        end = _fly_board(ot, _design_word(ot, p, 0), 0);
        RaceMenu_EndFrame(ot);
        if (end) {
            return chosen;
        }
        spin[1] += 0x60;
    }
}
#else
INCLUDE_ASM(OVL_ASM_DIR, BoardSelect_ChooseBoard);
#endif

#include "ovl/shared/Menu_DrawItems.c"

extern s16 g_BoardWordStep;         /* the word BOARD: step of the jump, */
extern s16 g_BoardWordWait;         /* frames since the last one */

#ifdef NON_MATCHING
/* The word BOARD. While chosen (state 3) it jumps forward every 31 frames */
void *BoardSelect_DrawWord(DrawTable *ot, void *p, s32 x, s32 y, s16 state) {
    static const s16 grow[7] = {0, 0x14, 0x28, 0x14, 0x10, 0xC, 8};
    s32 on = state == 3 || state == 10;
    POLY_FT4 *q;
    s32 d;

    if (state == 3) {
        if (++g_BoardWordStep >= 7) {
            g_BoardWordStep = 6;
        }
        if (++g_BoardWordWait >= 31) {
            g_BoardWordWait = 0;
            g_BoardWordStep = 0;
        }
    } else {
        g_BoardWordStep = 0;
        g_BoardWordWait = 0;
    }
    d = grow[g_BoardWordStep];
    q = _menu_pic(&g_BoardPicture, p, 1, 0x1C0, 0x100, 0x300, 0x1C3, on ? 0x7F : state == 11 ? 0x32 : 0x4C);
    MENU_PIC(q, 0, 0x28, 0x77, 0x47, x - (d + 0xA0), y - (d + 0x78), x + d - 0x28, y + d - 0x58);
    if (OTHER_MENUS) {
        MENU_PIC(q, 0, 0x60, 0x77, 0x8F, x - (d + 0xA0), y - (d + 0x80), x + d - 0x28, y + d - 0x50);
    }
    return _menu_add(ot, q, on ? 0x1FF9 : 0x1FFB);
}
#else
INCLUDE_ASM(OVL_ASM_DIR, BoardSelect_DrawWord);
#endif

#ifdef NON_MATCHING
/* The second word of the board window's title */
void *BoardSelect_DrawDesignWord(DrawTable *ot, void *p) {
    POLY_FT4 *q = _menu_pic(&g_BoardPicture, p, 0, 0x240, 0x100, 0x360, 0x1C7, 0x7F);

    MENU_PIC(q, 0x50, 0, 0xA0, 0x18, -0x50, -0x58, 0, -0x40);
    return _menu_add(ot, q, 0x1FF8);
}
#else
INCLUDE_ASM(OVL_ASM_DIR, BoardSelect_DrawDesignWord);
#endif

#ifdef NON_MATCHING
/* Faces ready to draw, with a packet for each of the two pictures */
typedef struct {
    POLY_FT4 q[2];
    SVECTOR v[4];
} MsQuad;
typedef struct {
    POLY_FT3 q[2];
    SVECTOR v[3];
} MsTri;

extern void RotTransSV();
extern void SetRotMatrix();
extern void SetTransMatrix();
extern s32 RotAverageNclip3();
extern s32 RotAverageNclip4();
extern MATRIX *RotMatrix();
extern MATRIX *TransMatrix();
extern void GsSetLsMatrix();
#endif

#ifdef NON_MATCHING
/* Draw board n at pos: turned by spin around itself, then by tilt. Boarders 5 and 6
   hold up a sign instead. shade in percent of 0x7F (0x7F itself: 0x75) */
void BoardModel_Draw(DrawTable *ot, s16 shade, s16 n, s16 player, s32 *pos, s16 *spin, s16 *tilt) {
    s32 buf = GsGetActiveBuff();
    s32 who = RIDER_CHOSEN(player);
    s32 light = (shade == 0x7F ? 0x75 : shade) * 0x7F / 100;
    s32 zero[3] = {0, 0, 0};
    MATRIX turn, place;
    SVECTOR v[4];
    s32 flag, depth, z, seen, i, j;

    if (who == 5) {
        n = 21;
    }
    if (who == 6) {
        n = 22;
    }
    RotMatrix((SVECTOR *)spin, &turn);
    TransMatrix(&turn, zero);
    RotMatrix((SVECTOR *)tilt, &place);
    TransMatrix(&place, pos);
    for (i = 0; i < g_BoardFaceCounts[n]; i++) {
        MsQuad *quad = (MsQuad *)g_BoardFaces[n] + i;
        MsTri *tri = (MsTri *)g_BoardFaces[n] + i;
        POLY_FT4 *q = &quad->q[buf];
        POLY_FT3 *t = &tri->q[buf];
        s32 three = who == 5 || who == 6;

        GsSetLsMatrix(&turn);
        for (j = 0; j < (three ? 3 : 4); j++) {
            RotTransSV(three ? &tri->v[j] : &quad->v[j], &v[j], &flag);
        }
        SetRotMatrix(&place);
        SetTransMatrix(&place);
        if (three) {
            seen = RotAverageNclip3(&v[0], &v[1], &v[2], &t->x0, &t->x1, &t->x2, &depth, &z, &flag);
        } else {
            seen = RotAverageNclip4(&v[0], &v[1], &v[2], &v[3], &q->x0, &q->x1, &q->x2, &q->x3, &depth, &z, &flag);
        }
        if (seen > 0 && z > 0) {
            if (three) {
                t->r0 = t->g0 = t->b0 = light;
                addPrim(&ot[buf].org[z >> 1], t);
            } else {
                q->r0 = q->g0 = q->b0 = light;
                addPrim(&ot[buf].org[z >> 1], q);
            }
        }
    }
}
#else
INCLUDE_ASM(OVL_ASM_DIR, BoardModel_Draw);
#endif

#ifdef NON_MATCHING
/* Brightness of a part of the board window */
static s32 _board_shade(s32 state) {
    return state == 3 || state == 10 ? 0x7F : state == 11 ? 0x32 : 0x4C;
}
#endif

#ifdef NON_MATCHING
/* The kind of the player's board in the menu, 32 x 16 */
void *BoardSelect_DrawMenuStyle(DrawTable *ot, void *p, s16 player, s32 x, s32 y, s16 state, s16 kind) {
    static const u8 uv[4][2] = {{0x60, 0x70}, {0, 0x80}, {0x20, 0x80}, {0x40, 0x80}};
    POLY_FT4 *q;
    s32 u, v;

    if (OWN_BOARD(player)) {
        kind = 3;
    }
#ifdef PORT /* CUSTOM, as wide as the TYPEs here */
    else if (g_Setup->sel[player].v[4] == 23) {
        q = _menu_pic(&g_BoardPicture, p, 0, 0x180, 0, 0x340, 0x1D2, state == 3 || state == 10 ? 0x7F : 0x4C);
        MENU_PIC(q, 0x80, 0xF0, 0xBF, 0xFF, x - 0xA0, y - 0x78, x - 0x80, y - 0x68);
        return _menu_add(ot, q, 0x1FFA);
    }
#endif
    u = uv[kind][0];
    v = uv[kind][1];
    q = _menu_pic(&g_BoardPicture, p, 0, 0x140, 0, 0x370, 0x1CF, state == 3 || state == 10 ? 0x7F : 0x4C);
    MENU_PIC(q, u, v, u + 0x20, v + 0x10, x - 0xA0, y - 0x78, x - 0x80, y - 0x68);
    return _menu_add(ot, q, 0x1FFA);
}
#else
INCLUDE_ASM(OVL_ASM_DIR, BoardSelect_DrawMenuStyle);
#endif

#ifdef NON_MATCHING
/* And its type, 32 x 16 */
void *BoardSelect_DrawMenuType(DrawTable *ot, void *p, s16 player, s32 x, s32 y, s16 state, s16 type) {
    static const u8 uv[5][2] = {{0, 0x70}, {0x40, 0x70}, {0x20, 0x70}, {0xE0, 0xB0}, {0xE0, 0xC0}};
    POLY_FT4 *q;
    s32 u, v;

    if (RIDER_CHOSEN(player) == 5) {
        type = 3;
    }
    if (RIDER_CHOSEN(player) == 6) {
        type = 4;
    }
    u = uv[type][0];
    v = uv[type][1];
    q = _menu_pic(&g_BoardPicture, p, 0, 0x140, 0, 0x370, 0x1CF, _board_shade(state));
    MENU_PIC(q, u, v, u + 0x1F, v + 0xF, x - 0xA0, y - 0x78, x - 0x80, y - 0x68);
    return _menu_add(ot, q, 15);
}
#else
INCLUDE_ASM(OVL_ASM_DIR, BoardSelect_DrawMenuType);
#endif

#ifdef NON_MATCHING
/* TYPE-1 to TYPE-3, 64 x 16 */
void *BoardSelect_DrawType(DrawTable *ot, void *p, s32 x, s32 y, s16 state, s16 n) {
    POLY_FT4 *q = _menu_pic(&g_BoardPicture, p, 0, 0x140, 0x100, 0x3C0, 0x1C7, _board_shade(state));

    MENU_PIC(q, n * 64, 0xF0, n * 64 + 0x3F, 0xFF, x - 0xA0, y - 0x78, x - 0x60, y - 0x68);
    return _menu_add(ot, q, 5);
}
#else
INCLUDE_ASM(OVL_ASM_DIR, BoardSelect_DrawType);
#endif

#ifdef NON_MATCHING
/* FREESTYLE and the other two kinds of board, 112 x 24 */
void *BoardSelect_DrawStyle(DrawTable *ot, void *p, s32 x, s32 y, s16 state, s16 n) {
    static const s16 t[3][3] = {{0x380, 0, 0xD0}, {0x3A0, 0, 0xE8}, {0x390, 0x70, 0xD0}};
    s32 u = t[n][1], v = t[n][2];
    POLY_FT4 *q = _menu_pic(&g_BoardPicture, p, 0, 0x240, 0x100, t[n][0], 0x1C7, _board_shade(state));

    MENU_PIC(q, u, v, u + 0x6F, v + 0x17, x - 0xA0, y - 0x78, x - 0x30, y - 0x60);
    return _menu_add(ot, q, 5);
}
#else
INCLUDE_ASM(OVL_ASM_DIR, BoardSelect_DrawStyle);
#endif

#ifdef NON_MATCHING
/* The word for the player's own board, 64 x 16 */
void *BoardSelect_DrawOwnWord(DrawTable *ot, void *p, s32 x, s32 y, s16 state) {
    POLY_FT4 *q = _menu_pic(&g_BoardPicture, p, 0, 0x180, 0, 0x340, 0x1D2, _board_shade(state));

    MENU_PIC(q, 0x80, 0xF0, 0xBF, 0xFF, x - 0xA0, y - 0x78, x - 0x60, y - 0x68);
    return _menu_add(ot, q, 5);
}
#else
INCLUDE_ASM(OVL_ASM_DIR, BoardSelect_DrawOwnWord);
#endif

#ifdef NON_MATCHING
/* What ReadTMD gives of a model's face */
typedef struct {
    u32 id;
    u8 rgb[4][4];
    u16 tpage, clut;       /* 0x14 */
    u8 uv[4][2];           /* 0x18 */
    SVECTOR v[4];          /* 0x20 */
    SVECTOR n[4];
    u8 rest[0x20];
} MsTmdPrim;

extern s32 OpenTMD();
extern s32 ReadTMD();

static void _quad(MsQuad *f, MsTmdPrim *t, s32 code, s32 tpage, s32 clut, s32 du, s32 dv) {
    s32 i;
    POLY_FT4 *q;

    for (i = 0; i < 2; i++) {
        q = &f->q[i];
        setlen(q, 9);
        setcode(q, code);
        q->tpage = tpage;
        q->clut = clut;
        q->u0 = t->uv[0][0] + du;
        q->v0 = t->uv[0][1] + dv;
        q->u1 = t->uv[1][0] + du;
        q->v1 = t->uv[1][1] + dv;
        q->u2 = t->uv[2][0] + du;
        q->v2 = t->uv[2][1] + dv;
        q->u3 = t->uv[3][0] + du;
        q->v3 = t->uv[3][1] + dv;
    }
    for (i = 0; i < 4; i++) {
        f->v[i].vx = t->v[i].vx;
        f->v[i].vy = t->v[i].vy;
        f->v[i].vz = t->v[i].vz;
    }
}

static s32 _open_model(void *tmd) {
    s32 n = OpenTMD(tmd, 0);

    return n > 80 ? 80 : n;
}
#endif

#ifdef NON_MATCHING
/* The faces of a board from its model (at most 80) with the picture of board n.
   Returns how many */
s16 BoardModel_MakeFaces(void *tmd, void *faces, s16 n) {
    MsTmdPrim t;
    MsQuad *f = faces;
    s32 count = _open_model(tmd);
    s32 tpage = GetTPage(1, 0, n % 4 >= 2 ? 0x380 : 0x300, n < 16 ? 0 : 0x100);
    s32 clut = GetClut(0x300, n + 0x1EB);
    s32 i;

    for (i = 0; i < count && ReadTMD(&t) != 0; i++, f++) {
        _quad(f, &t, 0x2C, tpage, clut, n % 2 * 128, n % 16 / 4 * 64);
    }
    return count;
}
#else
INCLUDE_ASM(OVL_ASM_DIR, BoardModel_MakeFaces);
#endif

#ifdef NON_MATCHING
/* The same for a model of triangles with its own pictures */
s16 BoardModel_MakeSignFaces(void *tmd, void *faces, s16 n) {
    MsTmdPrim t;
    MsTri *f = faces;
    POLY_FT3 *q;
    s32 count = _open_model(tmd);
    s32 i, k;

    for (i = 0; i < count && ReadTMD(&t) != 0; i++, f++) {
        for (k = 0; k < 2; k++) {
            q = &f->q[k];
            setlen(q, 7);
            setcode(q, 0x24);
            q->tpage = t.tpage;
            q->clut = t.clut;
            q->u0 = t.uv[0][0];
            q->v0 = t.uv[0][1];
            q->u1 = t.uv[1][0];
            q->v1 = t.uv[1][1];
            q->u2 = t.uv[2][0];
            q->v2 = t.uv[2][1];
        }
        for (k = 0; k < 3; k++) {
            f->v[k].vx = t.v[k].vx;
            f->v[k].vy = t.v[k].vy;
            f->v[k].vz = t.v[k].vz;
        }
    }
    return count;
}
#else
INCLUDE_ASM(OVL_ASM_DIR, BoardModel_MakeSignFaces);
#endif

#ifdef NON_MATCHING
/* And for the player's own board: its first 12 faces are half transparent */
s16 BoardModel_MakeOwnFaces(void *tmd, void *faces) {
    MsTmdPrim t;
    MsQuad *f = faces;
    s32 count = _open_model(tmd);
    s32 i;

    for (i = 0; i < count && ReadTMD(&t) != 0; i++, f++) {
        _quad(f, &t, i < 12 ? 0x2E : 0x2C, t.tpage, t.clut, 0, 0);
    }
    return count;
}
#else
INCLUDE_ASM(OVL_ASM_DIR, BoardModel_MakeOwnFaces);
#endif

#ifdef PORT
enum { OWN_RING = 12 }; /* the most boards on the ring; also in port/own_boards.c */

/* Place i of a ring of n boards. Up to six stand where the game's do, more on a wider ring */
static void OwnRing_Place(s32 n, s32 i, s32 *pos) {
    static const u8 places[6][6] = {{0}, {0, 5}, {0, 1, 5}, {0, 1, 3, 5}, {0, 1, 2, 4, 5}, {0, 1, 2, 3, 4, 5}};
    s32 k, angle;

    if (n <= 6) {
        for (k = 0; k < 3; k++) {
            pos[k] = g_BoardRingPlaces[places[n - 1][i]][k];
        }
        return;
    }
    angle = i * 4096 / n;
    pos[0] = rsin(angle) * 3100 / 4096;
    pos[1] = 320 + rcos(angle) * 320 / 4096;
    pos[2] = 13600 - rcos(angle) * 2720 / 4096; /* 10880 in front */
}

static s32 OtherBoard_DrawRing(DrawTable *ot, s16 player, s32 board, s32 shade, s16 *spin, s16 *tilt) {
    s32 style = board / 6, at = board % 6 + g_OtherBoard * 6;
    s32 pos[3], before[3];
    s32 i, k, n, place;

    if (!port_other_boards() || OWN_BOARD(player)) { /* these two have signs */
        return 0;
    }
    for (i = 0; i < OWN_RING; i++) {
        OwnRing_Place(OWN_RING, i, pos);
        if (g_OwnRingSteps > 0) {
            OwnRing_Place(OWN_RING, (i + g_OwnRingWay + OWN_RING) % OWN_RING, before);
            for (k = 0; k < 3; k++) {
                pos[k] += (before[k] - pos[k]) * g_OwnRingSteps / 8;
            }
        }
        /* the other disc's six are at the places of the next style's boards, which are not on the screen */
        n = (at + i) % OWN_RING;
        place = (n < 6 ? style : (style + 1) % 3) * 6 + n % 6;
        port_other_board_show(place, style * 6 + n % 6, n >= 6);
        BoardModel_Draw(ot, i == 0 ? shade : 0x32, place, player, pos, spin, tilt);
    }
    if (g_OwnRingSteps > 0) {
        g_OwnRingSteps--;
    }
    return 1;
}

/* The player's own boards of one style: the one he is at in front, the others behind it. shade: of the one in front */
static void OwnBoard_DrawRing(DrawTable *ot, s16 player, s32 shade, s16 *spin, s16 *tilt) {
    static MsQuad faces[OWN_RING][24];
    const u32 *over[3];
    MsQuad *own = g_BoardFaces[23], *f;
    s32 style[OWN_RING], pos[3], before[3];
    s32 i, j, k, n, all, from;

    for (i = 0; i < 3; i++) {
        over[i] = g_OwnBoardCourses + g_OwnBoardCourses[i + 5];
    }
    all = port_own_ring_show(player, over, style);
    for (i = 0; i < all; i++) {
        if (style[i] < 0) {
            continue;
        }
        OwnRing_Place(all, i, pos);
        from = i + g_OwnRingWay;
        if (g_OwnRingSteps > 0 && (all == OwnBoard_Others(player) || (from >= 0 && from < all))) {
            OwnRing_Place(all, (from + all) % all, before);
            for (k = 0; k < 3; k++) {
                pos[k] += (before[k] - pos[k]) * g_OwnRingSteps / 8;
            }
        }
        /* its faces are those of the one own board in the menu, with the pictures of the ring: the first
           12 have what the style has over it */
        for (j = 0; j < 24; j++) {
            f = &faces[i][j];
            *f = own[j];
            n = j < 12 ? OWN_RING + style[i] : i;
            for (k = 0; k < 2; k++) {
                POLY_FT4 *q = &f->q[k];
                s32 du = n % 2 * 128, dv = n / 4 * 64 - 64;

                q->tpage = GetTPage(1, q->tpage >> 5 & 3, n % 4 >= 2 ? 0x380 : 0x300, 0);
                q->clut = GetClut(0x300, 0x1EB + n);
                q->u0 += du;
                q->u1 += du;
                q->u2 += du;
                q->u3 += du;
                q->v0 += dv;
                q->v1 += dv;
                q->v2 += dv;
                q->v3 += dv;
            }
        }
        g_BoardFaces[23] = faces[i];
        BoardModel_Draw(ot, i == 0 ? shade : 0x32, 23, player, pos, spin, tilt);
        g_BoardFaces[23] = own;
    }
    if (g_OwnRingSteps > 0) {
        g_OwnRingSteps--;
    }
}
#endif

void *BoardSelect_DrawFrame(DrawTable *ot, void *p, s16 state);

#ifdef NON_MATCHING
/* The boards' maker: a logo at the top right, 128 x 64 */
void *BoardSelect_DrawFrame(DrawTable *ot, void *p, s16 state) {
    POLY_FT4 *q;

    if (OTHER_MENUS) { /* those pictures have no such logo */
        return p;
    }
    q = _menu_pic(&g_BoardPicture, p, 1, 0x1C0, 0x100, 0x300, 0x1D5, _board_shade(state));
    MENU_PIC(q, 0, 0x48, 0x7F, 0x87, 0x10, -0x68, 0x90, -0x28);
    return _menu_add(ot, q, 5);
}
#else
INCLUDE_ASM(OVL_ASM_DIR, BoardSelect_DrawFrame);
#endif

extern POLY_FT4 *g_OptionPicture;
extern s16 g_OptionWordBox[4];      /* box of the word OPTION */
extern s16 g_GhostAction;         /* GHOST in the options: 0 load, 1 save, 2 replay */
void *OptionWindow_DrawWord(DrawTable *ot, void *p, s16 state, s32 x, s32 y);
void *OptionWindow_DrawTexts(DrawTable *ot, void *p, s16 state);
s16 OptionWindow_Input(s16 state);
void GhostCard_Run(DrawTable *ot, s16 save);

#ifdef NON_MATCHING
/* The word OPTION flying from the menu to the window (to = 1) or back to its place */
static s32 _fly_option(DrawTable *ot, void *p, s16 back) {
    POLY_FT4 *q = _menu_pic(&g_OptionPicture, p, 0, 0x1C0, 0x100, 0x310, 0x1C7, 0x7F);

    q->u0 = q->u2 = 0x90;
    q->u1 = q->u3 = 0xFF;
    q->v0 = q->v1 = 0x90;
    q->v2 = q->v3 = 0xBF;
    g_NextPrim = (u32 *)(q + 1);
    return FlyingWord_Move(ot, g_OptionWordBox, back, 3, q);
}
#endif

#ifdef NON_MATCHING
/* The option window from the menu and back. Returns 1 to show the ghost's race
   (replay), 0 back to the menu */
s16 OptionWindow_Run(DrawTable *ot) {
    static const s16 arrow[4][2] = {{8, 62}, {168, 62}, {8, 118}, {168, 118}};
    s32 state = 0, menu, end;
    void *p;

    _set_box(g_OptionWordBox, 0x2D, -0x70, 0x70, 0x30);
    do {
        end = _fly_option(ot, RaceMenu_Draw(ot, g_NextPrim, 11), 0);
        RaceMenu_EndFrame(ot);
    } while (!end);
    _set_box(g_OptionWordBox, -0x98, -0x70, 0x70, 0x30);
    for (end = 0;;) {
        p = OptionWindow_DrawTexts(ot, g_NextPrim, 4);
        if (!end) {
            end = _fly_option(ot, p, 1);
        } else {
            g_NextPrim = (u32 *)OptionWindow_DrawWord(ot, p, 9, 8, 8);
            if (RaceMenu_ShakeScreen()) {
                RaceMenu_EndFrame(ot);
                break;
            }
        }
        RaceMenu_EndFrame(ot);
    }

    do {
        RaceMenu_CycleColours();
        p = OptionWindow_DrawWord(ot, g_NextPrim, 9, 8, 8);
        p = OptionWindow_DrawTexts(ot, p, state);
        if (!(state & 0x100)) {
            p = RaceMenu_DrawArrow(ot, p, arrow[state][0], arrow[state][1], 1);
        }
        g_NextPrim = (u32 *)p;
        RaceMenu_EndFrame(ot);
        _use_both_pads();
        state = OptionWindow_Input(state);
        if (state == -3) {
            GhostCard_Run(ot, g_GhostAction);
            state = 0x102;
        }
        if (state == -2) {
            return 1;
        }
    } while (state != -1);

    do {
        end = _fly_option(ot, OptionWindow_DrawTexts(ot, g_NextPrim, 4), 0);
        RaceMenu_EndFrame(ot);
    } while (!end);
    menu = 11;
    _set_box(g_OptionWordBox, 0x2D, -0x70, 0x70, 0x30);
    for (end = 0;;) {
        p = RaceMenu_Draw(ot, g_NextPrim, menu);
        if (!end) {
            end = _fly_option(ot, p, 1);
        } else {
            g_NextPrim = (u32 *)p;
            if (RaceMenu_ShakeScreen()) {
                RaceMenu_EndFrame(ot);
                return 0;
            }
        }
        RaceMenu_EndFrame(ot);
        if (end) {
            menu = 9;
        }
    }
}
#else
INCLUDE_ASM(OVL_ASM_DIR, OptionWindow_Run);
#endif

void *RaceMenu_DrawStart(DrawTable *ot, void *p, s16 state);
void *OptionWindow_DrawWord(DrawTable *ot, void *p, s16 state, s32 x, s32 y);
void *MusicSelect_Draw(DrawTable *ot, void *p, s16 state);

#ifdef NON_MATCHING
/* The music part of the menu (item 5; state 13: its window is open). With L1 held,
   left and right change the piece */
void *MusicSelect_DrawMenuPart(DrawTable *ot, void *p, s16 state) {
    s32 mode = g_Setup->mode;
    s32 press = g_Pad1Pressed;
    s32 held = g_Pad1Held;

    if (mode == 3) {
        press |= g_Pad2Pressed;
        held |= g_Pad2Held;
    }
    if (mode >= 2 && mode <= 4 && (held & 8) && (state & 0xF) == 5) {
#ifdef PORT
        if (press & 0xA000) {
            s32 piece = Music_Step(g_Setup->music, press & 0x2000 ? 1 : -1);

            if (piece != g_Setup->music) {
                g_Setup->music = piece;
                Sound_PlayEffect(3, 0x7F, 0);
            }
            press = 0;
        }
#endif
        if (press & 0x2000) {
            if (g_Setup->music < 10) {
                g_Setup->music++;
                Sound_PlayEffect(3, 0x7F, 0);
            }
        } else if (press & 0x8000) {
            if (g_Setup->music > 0) {
                g_Setup->music--;
                Sound_PlayEffect(3, 0x7F, 0);
            }
        }
    }
    if ((state & 0xF) == 13) {
        state = 5;
    }
    p = RaceMenu_DrawStart(ot, p, state);
    p = OptionWindow_DrawWord(ot, p, state, 0xCD, 8);
    return MusicSelect_Draw(ot, p, state);
}
#else
INCLUDE_ASM(OVL_ASM_DIR, MusicSelect_DrawMenuPart);
#endif

extern void Music_Stop();       /* music: stop */
extern void Music_Play();       /* music: play */

#ifdef NON_MATCHING
/* Choose the music: left and right, the first cross plays it, the second one (or
   cross on the last entry) takes it, back leaves the old one */
void MusicSelect_Run(DrawTable *ot) {
    s16 *piece = &g_Setup->music;
    s32 old = *piece;
    s32 heard = 0;
    s32 mode = g_Setup->mode;
    void *p;

    if (mode < 2 || mode > 4) {
        return;
    }
    Music_Stop();
    for (;;) {
        RaceMenu_CycleColours();
        p = RaceMenu_Draw(ot, g_NextPrim, 13);
        if (*piece != 10) {
            p = RaceMenu_DrawArrow(ot, p, 0xEC, 0xBC, 1);
        }
        if (*piece != 0) {
            p = RaceMenu_DrawArrow(ot, p, 0x4C, 0xBC, 0);
        }
        g_NextPrim = (u32 *)p;
        RaceMenu_EndFrame(ot);
        _use_both_pads();
        if (g_Pad1Pressed & 0x30) {
            Sound_PlayEffect(5, 0x7F, 0);
            *piece = old;
            break;
        }
        if (g_Pad1Pressed & 0x40) {
            Sound_PlayEffect(4, 0x7F, 0);
            if (heard || *piece == 10) {
                break;
            }
            heard = 1;
#ifdef PORT
            Music_Play(100 + (*piece >= 14 ? *piece + 8 : g_RandomTunes[*piece]), 2); /* 100: just this one */
        }
        if (g_Pad1Pressed & 0xA000) {
            s32 next = Music_Step(*piece, g_Pad1Pressed & 0x8000 ? -1 : 1);

            if (next != *piece) {
                *piece = next;
                Sound_PlayEffect(3, 0x7F, 0);
            }
            heard = 0;
        }
        if (0) {
#else
            Music_Play(*piece + 4, 2);
        }
        if (g_Pad1Pressed & 0x8000) {
#endif
            if (*piece != 0) {
                --*piece;
                Sound_PlayEffect(3, 0x7F, 0);
            }
            heard = 0;
        } else if (g_Pad1Pressed & 0x2000) {
            if (*piece != 10) {
                ++*piece;
                Sound_PlayEffect(3, 0x7F, 0);
            }
            heard = 0;
        }
    }
    Music_Play(3, 2);
}
#else
INCLUDE_ASM(OVL_ASM_DIR, MusicSelect_Run);
#endif

extern s16 g_StartWordStep, g_StartWordWait; /* START: step of the jump, frames since the last */
extern s16 g_OptionWordStep, g_OptionWordWait; /* the same of OPTION */
extern s16 g_MusicStep, g_MusicWait; /* and of the music */
extern char g_MusicNames[][2][13];   /* names of the pieces of music, two lines */

#ifdef NON_MATCHING
/* The part of the menu that is chosen jumps forward every 31 frames. Returns how
   far its edges are out */
static s32 _jump(s32 on, s16 *step, s16 *wait) {
    static const s16 grow[8] = {0, 15, 30, 20, 16, 12, 8, 0};

    if (on) {
        if (++*step >= 8) {
            *step = 7;
        }
        if (++*wait >= 31) {
            *wait = 0;
            *step = 0;
        }
    } else {
        *step = 0;
        *wait = 0;
    }
    return grow[*step];
}
#endif

#ifdef NON_MATCHING
/* The START part of the menu (item 4): the word over its sign */
void *RaceMenu_DrawStart(DrawTable *ot, void *p, s16 state) {
    s32 on = state == 4;
    s32 shade = on ? 0x7F : state == 11 ? 0x32 : 0x4C;
    s32 d = _jump(on, &g_StartWordStep, &g_StartWordWait);
    POLY_FT4 *q = _menu_pic(&g_OptionPicture, p, 0, 0x240, 0x100, 0x300, 0x1CF, shade);

    setSemiTrans(q, !on);
    MENU_PIC(q, 0x90, 0x48, 0xCF, 0x77, -0x8C - d, 0x26 - d, d - 0x4C, d + 0x56);
    q = _menu_pic(&g_OptionPicture, _menu_add(ot, q, on ? 0x1FFB : 0x1FFC), 0, 0x240, 0x100, 0x370, 0x1C7, shade);
    setSemiTrans(q, !on);
    MENU_PIC(q, 0x50, 0x48, 0x90, 0x78, -0x8C, 0x26, -0x4C, 0x56);
    return _menu_add(ot, q, on ? 0x1FFB : 0x1FFC);
}
#else
INCLUDE_ASM(OVL_ASM_DIR, RaceMenu_DrawStart);
#endif

#ifdef NON_MATCHING
/* The word OPTION (item 1; state 9: in its window); only the races have one */
void *OptionWindow_DrawWord(DrawTable *ot, void *p, s16 state, s32 x, s32 y) {
    s32 on = state == 1 || state == 9;
    s32 mode = g_Setup->mode;
    POLY_FT4 *q;
    s32 d;

    if (mode < 2 || mode > 4) {
        return p;
    }
    d = _jump(state == 1, &g_OptionWordStep, &g_OptionWordWait);
    q = _menu_pic(&g_OptionPicture, p, 0, 0x1C0, 0x100, 0x310, 0x1C7, on ? 0x7F : state == 11 ? 0x32 : 0x4C);
    MENU_PIC(q, 0x90, 0x90, 0xFF, 0xBF, x - d - 0xA0, y - d - 0x78, x + d - 0x30, y + d - 0x48);
    return _menu_add(ot, q, on ? 0x1FFA : 0x1FFE);
}
#else
INCLUDE_ASM(OVL_ASM_DIR, OptionWindow_DrawWord);
#endif

#ifdef NON_MATCHING
/* The music part of the menu with the name of the piece. Where there is nothing to
   choose the piece is set here */
void *MusicSelect_Draw(DrawTable *ot, void *p, s16 state) {
    s32 on = state == 5;
    POLY_FT4 *q;
    char (*name)[13];
    s32 d;

    switch (g_Setup->mode) {
    case 0: g_Setup->music = g_Setup->course; break;
    case 5: g_Setup->music = 11; break;
    case 7: g_Setup->music = 13; break;
    case 8: g_Setup->music = 12; break;
    }
    d = _jump(on, &g_MusicStep, &g_MusicWait);
    q = _menu_pic(&g_OptionPicture, p, 0, 0x1C0, 0x100, 0x300, 0x1C7, on ? 0x7F : state == 11 ? 0x32 : 0x4C);
    MENU_PIC(q, 0, 0x90, 0x8F, 0xBF, -0x3C - d, 0x34 - d, d + 0x54, d + 0x64);
    p = _menu_add(ot, q, on ? 0x1FFB : 0x1FFC);
    name = g_MusicNames[g_Setup->music];
#ifdef PORT
    if (g_Setup->music >= 14 || (port_europe_music() && (g_Setup->music < 10 || g_Setup->music == 13))) {
        s32 piece = g_Setup->music;
        static char other[16][2][13] = { /* port/killing_session.c has them in this order */
            {" MAIN MENU  ", "   EUROPE   "}, {" RACE MENU  ", "   EUROPE   "}, {"  KILLING   ", "  SESSION 3 "},
            {"  KILLING   ", "  SESSION 4 "}, {" The Siren  "}, {"Two Point   ", "        Five"},
            {"Infinity    ", "     Suckers"}, {" PowerDrive "}, {"  Windfall  "}, {"  Soho 555  "},
            {"Poor        ", "   relations"}, {" AntBChrisC "}, {"  Red Tape  "}, {"  Emmaism   "},
            {" GO TEKE GO ", "   EUROPE   "}, {"   EUROPE   ", "   REPLAY   "}};

        name = piece == 9   ? g_MusicNames[10]
               : piece < 9  ? other[g_RandomTunes[piece]]
               : piece < 14 ? other[13]
                            : other[piece - 14];
    }
#endif
    if (name[1][0] == 0) {
        return RaceMenu_DrawText(ot, p, name[0], 0x70, 0xBE, on, 0);
    }
    p = RaceMenu_DrawText(ot, p, name[0], 0x70, 0xB6, on, 0);
    return RaceMenu_DrawText(ot, p, name[1], 0x70, 0xC6, on, 0);
}
#else
INCLUDE_ASM(OVL_ASM_DIR, MusicSelect_Draw);
#endif

#ifdef NON_MATCHING
/* Options 0 ghost car, 1 rules, 2 ghost data, 3 handicap: a race alone has no 1
   and 3, one against somebody no 0 and 2 */
static s32 _no_option(s32 n) {
    s32 two = g_Setup->mode == 3 || g_Setup->mode == 4;

    return two ? n == 0 || n == 2 : n == 1 || n == 3;
}
#endif

#ifdef NON_MATCHING
/* The texts of the option window. state: the option (0-3), | 0x100 being changed,
   | 0x400 choosing the place on the memory card (0x1000 DATA1, 0x2000 DATA2); 4:
   none. The other options are then dark */
void *OptionWindow_DrawTexts(DrawTable *ot, void *p, s16 state) {
    static const char name[4][9] = {"GHOST", "RULES", "GHOST", "HANDICAP"};
    static const char choice[4][4][7] = {
        {"OFF", "ON"}, {"BOOST", "TIME", "TRICK", "TOTAL"}, {"LOAD", "SAVE", "REPLAY"}, {"OFF", "ON"}};
    static const s16 count[4] = {2, 4, 3, 2};
    static const s16 at[4][2] = {{32, 64}, {192, 64}, {32, 120}, {192, 120}};
    static const s16 to[4][4][2] = {{{12, 16}, {76, 16}},
                                    {{12, 16}, {76, 16}, {12, 32}, {76, 32}},
                                    {{0, 16}, {48, 16}, {96, 16}},
                                    {{12, 16}, {76, 16}}};
    s32 now[4];
    s32 i, k, away;

    if (g_GhostAction < 0 || g_GhostAction >= 3) {
        g_GhostAction = 0;
    }
    now[0] = g_Setup->ghost != 0;
    now[1] = g_Setup->rules;
    now[2] = g_GhostAction;
    now[3] = g_Setup->handicap != 0;
    for (i = 0; i < 4; i++) {
        away = (state & 0x500) && i != (state & 0xF);
        p = RaceMenu_DrawText(ot, p, (char *)name[i], at[i][0], at[i][1], away ? 2 : _no_option(i) ? 0 : 1, 1);
        for (k = 0; k < count[i]; k++) {
            p = RaceMenu_DrawText(ot, p, (char *)choice[i][k], at[i][0] + to[i][k][0], at[i][1] + to[i][k][1],
                              away ? 2 : k != now[i] || _no_option(i) ? 0 : 1, 1);
        }
    }
    if (state & 0x400) {
        p = RaceMenu_DrawText(ot, p, "DATA1", at[2][0], at[2][1] + 40, state & 0x1000 ? 3 : 0, 1);
        p = RaceMenu_DrawText(ot, p, "DATA2", at[2][0], at[2][1] + 64, state & 0x1000 ? 0 : 5, 1);
    }
    return p;
}
#else
INCLUDE_ASM(OVL_ASM_DIR, OptionWindow_DrawTexts);
#endif

#ifdef NON_MATCHING
/* A frame's buttons in the option window. Returns the new state (OptionWindow_DrawTexts), -1
   back to the menu, -2 show the ghost's race, -3 to the memory card */
s16 OptionWindow_Input(s16 state) {
    s32 press = g_Pad1Pressed;
    s32 open = state & 0x100;
    s32 n = state & 0xF;
    s16 *v;

    if (press & 0x30) {
        Sound_PlayEffect(open ? 4 : 5, 0x7F, 0);
        return open ? n : state & 0x400 ? n | 0x100 : -1;
    }
    if (press & 0x40) {
        if (!open) {
            if (_no_option(state)) {
                Sound_PlayEffect(6, 0x7F, 0);
                return state;
            }
            Sound_PlayEffect(4, 0x7F, 0);
            return state | 0x100;
        }
        if (n != 2) {
            Sound_PlayEffect(4, 0x7F, 0);
            return n;
        }
        if (g_GhostAction == 0 || g_GhostAction == 1) {
            return -3;
        }
        if (g_GhostAction != 2) {
            return n;
        }
        if (*g_GhostData == 0) {
            Sound_PlayEffect(6, 0x7F, 0);
            return n | 0x100;
        }
        Sound_PlayEffect(4, 0x7F, 0);
        return -2;
    }
    if (press & 0x5000) { /* up and down */
        s32 down = !(press & 0x1000);

        if (open) {
            if (n == 1 && (g_Setup->rules >= 2) != down) {
                Sound_PlayEffect(3, 0x7F, 0);
                g_Setup->rules += down ? 2 : -2;
            }
        } else if (state & 0x400) {
            if (state & (down ? 0x1000 : 0x2000)) {
                Sound_PlayEffect(3, 0x7F, 0);
                state = (state & 0xFFF) | (down ? 0x2000 : 0x1000);
            }
        } else if ((state >= 2) != down) {
            Sound_PlayEffect(3, 0x7F, 0);
            state += down ? 2 : -2;
        }
        return state;
    }
    if (press & 0xA000) { /* left and right */
        s32 right = !(press & 0x8000);
        s32 ok = 0;

        if (!open) {
            if (!(state & 0x400) && (state & 1) != right) {
                Sound_PlayEffect(3, 0x7F, 0);
                state += right ? 1 : -1;
            }
            return state;
        }
        switch (n) {
        case 0:
            v = &g_Setup->ghost;
            ok = (*v != 0) != right;
            break;
        case 1:
            v = &g_Setup->rules;
            ok = (*v & 1) != right;
            break;
        case 2:
            v = &g_GhostAction;
            ok = right ? *v < 2 : *v > 0;
            break;
        case 3:
            v = &g_Setup->handicap;
            ok = (*v != 0) != right;
            break;
        }
        if (ok) {
            Sound_PlayEffect(3, 0x7F, 0);
            *v += right ? 1 : -1;
        }
    }
    return state;
}
#else
INCLUDE_ASM(OVL_ASM_DIR, OptionWindow_Input);
#endif

extern u16 g_GhostsOnCard;         /* which of the two ghosts are on the card */
extern s16 g_GhostSavedFrames;         /* frames "save successful" has been on the screen */
extern s16 g_GhostMessageFrames;         /* frames the message has been readable (up to 3) */
extern s16 g_GhostBoxFrames;         /* frames its box has been opening (up to 5) */
extern GhostInfo g_GhostInfo[2]; /* what the card says of the ghosts */
void *GhostCard_Update(DrawTable *ot, void *p, s16 *state, s16 slot);
void *GhostCard_DrawSlot(DrawTable *ot, void *p, s16 slot);

#ifdef NON_MATCHING
/* Load (save 0) or save (1) the ghost: choose one of the two places on the card */
void GhostCard_Run(DrawTable *ot, s16 save) {
    static const s16 arrow[2][2] = {{8, 158}, {8, 182}};
    s16 state = 2; /* of the memory card (GhostCard_Update): 0 ready, 1 end */
    s32 text = 0x1102;
    s32 slot = 0;
    s32 second;
    void *p;

    if (save == 1 && *g_GhostData == 0) {
        state = 8;
    }
    do {
        RaceMenu_CycleColours();
        p = g_NextPrim;
        if (state != 0) {
            p = GhostCard_Update(ot, p, &state, slot);
        }
        p = OptionWindow_DrawWord(ot, p, 9, 8, 8);
        p = OptionWindow_DrawTexts(ot, p, text);
        if (text & 0x400) {
            second = !(text & 0x1000);
            p = RaceMenu_DrawArrow(ot, p, arrow[second][0], arrow[second][1], 1);
            p = GhostCard_DrawSlot(ot, p, second + 1);
        }
        g_NextPrim = (u32 *)p;
        RaceMenu_EndFrame(ot);
        if (state != 0) {
            continue;
        }
        text |= 0x400;
        second = !(text & 0x1000);
        if (g_Pad1Pressed & 0x30) {
            Sound_PlayEffect(5, 0x7F, 0);
            return;
        }
        if (g_Pad1Pressed & 0x40) {
            s32 there = g_GhostsOnCard & (second + 1);

            if (save == 0 && !there) {
                Sound_PlayEffect(6, 0x7F, 0);
            } else if (save == 0 || save == 1) {
                Sound_PlayEffect(4, 0x7F, 0);
                slot = second;
                state = save == 0 ? 3 : there ? 7 : 4;
            }
        } else if ((g_Pad1Pressed & 0x1000) && second) {
            Sound_PlayEffect(3, 0x7F, 0);
            text = (text & 0xFFF) | 0x1000;
        } else if (!(g_Pad1Pressed & 0x1000) && (g_Pad1Pressed & 0x4000) && !second) {
            Sound_PlayEffect(3, 0x7F, 0);
            text = (text & 0xFFF) | 0x2000;
        }
    } while (state != 1);
}
#else
INCLUDE_ASM(OVL_ASM_DIR, GhostCard_Run);
#endif

extern s32 Card_Format(void);                        /* format the card */
extern s32 GhostSave_Write(u32 slot, u8 *data, s32 size); /* save a ghost */
extern s32 GhostSave_List(u8 *buf);                     /* look at both ghosts */
extern s32 GhostSave_Load(s32 slot, u8 *out);           /* load a ghost */
void *Menu_DrawPadButton(DrawTable *ot, void *p, s32 x, s32 y, s16 button);

#ifdef NON_MATCHING
/* The memory card: the message for *state in an opening box, and when it can be read
   what is to be done. States: 2 look at the card, 3 load, 4 save, 5 format, 6 format?,
   7 write over?, 8 no data, 9 saved; -1 no card, -2 not formatted, -3 full, -4 and
   -6 error. Next state 0: ready, 1: end */
void *GhostCard_Update(DrawTable *ot, void *p, s16 *state, s16 slot) {
    /* ask: 1 OK / CANCEL, 2 any button */
    static const struct { char *text; s32 ask; } message[16] = {
        /* -6 */ {"            Card error!            ", 2},
        /* -5 */ {0, 0},
        /* -4 */ {"            Card error!            ", 2},
        /* -3 */ {"Not enough Memory blocks available.", 2},
        /* -2 */ {"   Memory Card is not formatted.   ", 2},
        /* -1 */ {"      No Memory Card detected.     ", 2},
        {0, 0},
        {0, 0},
        /* 2 */ {"        Checking Memory Card.      ", 0},
        /* 3 */ {"            Now loading!           ", 0},
        /* 4 */ {"            Now saving!            ", 0},
        /* 5 */ {"          Now formatting!          ", 0},
        /* 6 */ {"       Do you wish to format?      ", 1},
        /* 7 */ {"          Over Write OK?           ", 1},
        /* 8 */ {"              No data!             ", 2},
        /* 9 */ {"          Save Successful!         ", 0},
    };
    s32 n = *state + 6;
    s32 press = g_Pad1Pressed;
    s32 next = *state; /* a new one closes the box */
    POLY_F4 *q;
    s32 w, h, r;

    if (g_GhostBoxFrames < 5) {
        g_GhostBoxFrames++;
        g_GhostMessageFrames = 0;
    } else {
        if (n >= 0 && n < 16 && message[n].text) {
            p = RaceMenu_DrawText(ot, p, message[n].text, 0x14, 0x6B, 1, 1);
            if (message[n].ask == 1) {
                p = RaceMenu_DrawText(ot, p, "   OK    CANCEL", 0x54, 0x79, 1, 1);
                p = Menu_DrawPadButton(ot, p, 0x84, 0x77, 0x40);
                p = Menu_DrawPadButton(ot, p, 0xD4, 0x77, 0x30);
            } else if (message[n].ask == 2) {
                p = RaceMenu_DrawText(ot, p, "          Hit any Button.          ", 0x14, 0x77, 1, 1);
            }
        }
        if (++g_GhostMessageFrames >= 3) {
            g_GhostMessageFrames = 3;
        }
    }
    q = p;
    setPolyF4(q);
    setSemiTrans(q, 1);
    setRGB0(q, 0x85, 0xBF, 0xDD);
    w = g_GhostBoxFrames * 30;
    h = g_GhostBoxFrames * 3;
    q->x0 = q->x2 = -w;
    q->x1 = q->x3 = w;
    q->y0 = q->y1 = -h;
    q->y2 = q->y3 = h;
    addPrim(&ot[GsGetActiveBuff()].org[5], q);
    p = q + 1;
    if (g_GhostMessageFrames < 3) {
        return p;
    }

    switch (*state) {
    case 2:
        r = (s16)GhostSave_List((u8 *)g_GhostInfo);
        g_GhostsOnCard = r < 0 ? 0 : r;
        next = r == 0 ? (g_GhostAction != 0 ? 0 : 8) : r > 0 ? 0 : r;
        break;
    case 3:
        next = (s16)GhostSave_Load(slot, (u8 *)g_GhostData);
        break;
    case 4:
        next = (s16)GhostSave_Write(slot, (u8 *)g_GhostData, 0x3C90);
        if (next >= 0) {
            g_GhostsOnCard = GhostSave_List((u8 *)g_GhostInfo);
            g_GhostSavedFrames = 0;
            next = 9;
        }
        break;
    case 9:
        if (++g_GhostSavedFrames < 31) {
            return p;
        }
        next = 0;
        break;
    case 5:
        Card_Format();
        next = 2;
        break;
    case -2:
        if (press == 0) {
            return p;
        }
        next = 6;
        break;
    case 6:
    case 7:
        if (press & 0x30) {
            next = *state == 6 ? 1 : 0;
        } else if (press & 0x40) {
            next = *state == 6 ? 5 : 4;
        } else {
            return p;
        }
        break;
    case -6:
    case -4:
    case -3:
    case -1:
    case 8:
        if (press == 0) {
            return p;
        }
        next = 1;
        break;
    default:
        return p;
    }
    *state = next;
    g_GhostMessageFrames = 0;
    g_GhostBoxFrames = 0;
    return p;
}
#else
INCLUDE_ASM(OVL_ASM_DIR, GhostCard_Update);
#endif

#include "ovl/shared/Menu_DrawPadButton.c"

#ifdef NON_MATCHING
/* What is saved at place slot (1, 2) of the card: course, boarder and his board */
void *GhostCard_DrawSlot(DrawTable *ot, void *p, s16 slot) {
    static const char *const course[10] = {
        "WHITE RESORT",    "SUNSET DOWNHILL", "BEAR IN THE FOREST", "RAILROAD TRIP", "TAKE IT EASY",
        "PIPELINE CANYON", "FREEZING POINT",  "WINDING RIVER",      "SNOW RUINS",    "DIVE INTO THE CAVE"};
    static const char *const who[7] = {"YAGGI", "JIN", "CINDY", "IRIN", "BOSS", "GRAY", "SNOWMAN"};
    static const char *const style[5] = {"FREE RIDE", "ALL ROUND", "ALPINE   ", "GRAY     ", "SNOWMAN  "};
    static const char *const type[4] = {"TYPE_1 ", "TYPE_2 ", "TYPE_3 ", "SPECIAL"};
    GhostInfo *g = &g_GhostInfo[slot - 1];
#ifdef PORT /* a rival: in the upper half of the number (RunRecord_Start) */
    static const char *const rival[3] = {"JICCHI", "NICK", "KELLY"};
    s32 rider = g->rider & 0xFF, other = g->rider >> 8;
#else
    s32 rider = g->rider;
#endif
    s32 colour = slot == 1 ? 3 : 5;
    s32 own = rider == 5 || rider == 6;

    if (!(g_GhostsOnCard & slot)) {
        return RaceMenu_DrawText(ot, p, "No Data", 0x80, 0xB0, 1, 1);
    }
    p = RaceMenu_DrawText(ot, p, "Course", 0x60, 0xA0, colour, 1);
    p = RaceMenu_DrawText(ot, p, "Player", 0x60, 0xB0, colour, 1);
    p = RaceMenu_DrawText(ot, p, "Board ", 0x60, 0xC0, colour, 1);
    p = RaceMenu_DrawText(ot, p, (char *)course[g->course], 0x98, 0xA0, 1, 1);
#ifdef PORT
    p = RaceMenu_DrawText(ot, p, (char *)(other >= 4 && other <= 6 ? rival[other - 4] : who[rider]), 0x98, 0xB0, 1, 1);
#else
    p = RaceMenu_DrawText(ot, p, (char *)who[rider], 0x98, 0xB0, 1, 1);
#endif
    p = RaceMenu_DrawText(ot, p, (char *)style[own ? rider - 2 : g->boardType >> 2], 0x98, 0xC0, 1, 1);
    p = RaceMenu_DrawText(ot, p, (char *)type[own ? 3 : g->boardType & 3], 0x98, 0xD0, 1, 1);
    if (g->mirror != 0) {
        p = RaceMenu_DrawText(ot, p, "M", 0x58, 0xA0, 4, 1);
    }
    return p;
}
#else
INCLUDE_ASM(OVL_ASM_DIR, GhostCard_DrawSlot);
#endif

#include "ovl/shared/Parts_Find2.c"

#include "ovl/shared/Parts_Take2.c"

#include "ovl/shared/Parts_Release2.c"

#include "ovl/shared/Parts_FindListed2.c"

#include "ovl/shared/Parts_Init2.c"

#include "ovl/shared/Anim_SetLights.c"

#include "ovl/shared/Anim_PlayFrame.c"

#include "ovl/shared/Anim_DoKey.c"

#include "ovl/shared/CourseRecords_Run.c"

#include "ovl/shared/CourseRecords_Draw.c"

#include "ovl/shared/CourseRecords_DrawTables.c"

#include "ovl/shared/CourseRecords_DrawTimes.c"

#include "ovl/shared/CourseRecords_DrawTricks.c"

#include "ovl/shared/CourseRecords_DrawTotals.c"

#include "ovl/shared/Records_DrawRow.c"

#include "ovl/shared/Records_DrawTime.c"

#include "ovl/shared/Records_DrawText.c"

#include "ovl/shared/Records_DrawPoints.c"

#include "ovl/shared/Records_DrawArrows.c"

#include "ovl/shared/BigAirRecords_Run.c"

#include "ovl/shared/BigAirRecords_Draw.c"

#include "ovl/shared/BigAirRecords_DrawTable.c"

#include "ovl/shared/BigAirRecords_DrawRow.c"

#include "ovl/shared/BigAirRecords_DrawText.c"

#include "ovl/shared/BigAirRecords_DrawPoints.c"

#include "ovl/shared/Ranking_Run.c"

#include "ovl/shared/Ranking_Draw.c"

#include "ovl/shared/HalfPipeRecords_DrawTable.c"

#include "ovl/shared/HalfPipeRecords_DrawRow.c"

#include "ovl/shared/HalfPipeRecords_DrawTrickName.c"

#include "ovl/shared/HalfPipeRecords_DrawPoints.c"

#include "ovl/shared/MenuLink_WaitForOther.c"

#include "ovl/shared/MenuLink_Exchange.c"

#include "ovl/shared/MenuLink_OtherTag.c"
