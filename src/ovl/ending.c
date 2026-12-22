#define OVL_ENDING
#include "ovl/shared.h"
#define OVL_ASM_DIR "asm/ovl/ending/nonmatchings/ending"

/* The end of a competition: for the first three places the award scene (podium in the
   snow, the three riders, the points of every course scrolling by), the film of the
   staff, and what has been won for the next time */



extern int CdSync(int mode, u_char *result);

/* A rider, with four movements one after the other, the last again and again */
typedef struct {
    Coord2 coord;              /* 0x0000 */
    u32 *tmd;                  /* 0x0050 */
    SceneList list;            /* 0x0054: list of the parts */
    SceneObject part[32];      /* 0x0060 */
    Coord2 bone[32];           /* 0x0260 */
    u8 param[32][0x28];        /* 0x0C60 */
    u32 *move[4];              /* 0x1160 */
    void *cur;                 /* 0x1170: the movement under way */
    s16 len[4];                /* 0x1174 */
    s16 first[4];              /* 0x117C: its first frame */
    s16 time;                  /* 0x1184 */
    s16 no;                    /* 0x1186 */
    VECTOR pos;                /* 0x1188 */
    SVECTOR rot;               /* 0x1198 */
} EndRider; /* 0x11A0 */

typedef struct { s32 w[3]; u8 r, g, b, pad; } EndLight; /* GsF_LIGHT */
typedef struct { s32 vp[3], vr[3], rz; s32 super; } EndView; /* GsRVIEW2 */

extern s16 g_EndPieceCount;         /* pieces of the scene */
extern Coord2 g_EndWorld;    /* the world */
extern u32 *g_EndLists[2];     /* drawing lists */
extern void *g_EndPrims[2];    /* space for primitives */
extern s16 g_EndFrameWait;         /* VSync every so many frames */
extern s16 g_EndShowTimes;         /* show the times */
extern s32 g_EndMaxHsync;         /* the longest frame */
extern EndLight g_EndLights[3];
extern EndLight g_EndSceneLights[3];
extern s32 g_EndPartNumbers[];
extern u16 g_AutoSave;         /* save to the memory card without asking */
extern u16 g_Pad1Held, g_Pad2Held, g_Pad1Repeated;
extern u16 g_Pad2Repeated, g_Pad1Pressed, g_Pad2Pressed;
extern u32 g_PadsPressed, g_PadsHeld;
extern void Sound_LoadFromMemory();   /* sound: load */
extern void Sound_PlayEffectOn();   /* sound: play */
extern void Sound_SetVoiceVolume();   /* sound: volume */
extern void Sound_PlayPhraseOn();   /* sound: voice */
extern void Music_SeekTune();   /* music: find */
extern void Music_Play();   /* music: play */
extern void Music_Stop();   /* music: stop */
extern s32 Save_Write(void); /* save */
extern s32 Heap_Free(void *ptr);
extern void *Heap_Alloc();
extern void Screen_SetSize();
extern void GsSetProjection();   /* SetGeomScreen */
extern void GsDrawOt();
extern void GsSetWorkBase();
extern void GsSortObject4();
extern s32 GetGraphType();
extern MATRIX *TransMatrix();
extern MATRIX *RotMatrix();
extern void FntFlush();
extern void FntPrint();
extern void SetDrawArea();
extern void GsSortClear();
extern void GsSwapDispBuff();
extern void GsClearOt();
extern void GsInitCoordinate2();
extern void GsMapModelingData();
extern void GsLinkObject4();
extern void GsGetLws();
extern void GsSetLsMatrix();
extern void GsSetLightMatrix();
extern void GsSetLightMode();
extern void GsSetRefView2L();
extern void GsSetFlatLight();
extern void GsSetAmbient();
void Menu_ReadPads(void);
void Menu_LoadTim(u32 *tim);
struct MenuLight;
void Menu_SetLights(struct MenuLight *lights, s16 n);
void Parts_Init2();
void *Anim_PlayFrame();
void Movie_PlayNumber(s32 i);
void Sky_Create(u8 r, u8 g, u8 b, s32 a, s32 el);
void Sky_Draw();
void *SmallText_Draw(u_long *ot, void *p, char *text, u16 x, u16 y);
void End_FinishFrame(DrawTable *ot, s32 white);
#ifdef PORT
void port_wide_frame(void);
#endif
void End_SetUp(DrawTable *ot);
void End_SetClothes(void);
#ifdef PORT
s32 port_rival(s32 player);
u32 *port_guest_award(void); /* port/rival_guests.h */
void port_boss_award(s32 jacket);
void port_guest_award_place(s16 (*m)[3], s32 *t);
static EndRider *g_EndGuest;
void port_own_clothes_award(s32 rider, s32 jacket, s32 trousers); /* port/own_clothes.c */
void port_own_clothes_award_hd(s32 rider, s32 suit);
void port_own_clothes_podium(void);
s32 port_suit_ending(s32 who, s32 n, u32 *tmd, u32 **upper, u32 **lower); /* port/suits.c */
#endif
void End_ShowAwards(DrawTable *ot, CoursePiece *scene, EndRider *rider);
CoursePiece *EndScene_Create(u32 *file);
void EndRider_Create(EndRider *r, u32 *file);
void End_ShowPrize(DrawTable *ot);
void EndScene_Draw(DrawTable *ot, CoursePiece *scene);
void EndScene_DrawPiece(DrawTable *ot, s32 n, CoursePiece *scene);
s32 EndRider_Draw(DrawTable *ot, EndRider *r, s32 move);
void *EndList_DrawTitle(DrawTable *ot, void *p);
void *EndList_Draw(DrawTable *ot, void *p, s32 x, s32 y);
void *EndList_DrawStage(DrawTable *ot, void *p, s32 x, s32 y, s32 n, s32 place);
void *EndList_DrawSum(DrawTable *ot, void *p, s32 x, s32 y, s32 points);
void *EndList_DrawPlaceTitle(DrawTable *ot, void *p, s32 x, s32 y);
void *EndList_DrawPlace(DrawTable *ot, void *p, s32 x, s32 y);
void End_SetLights(EndLight *light, s32 n);
void *End_DrawFade(DrawTable *ot, void *p, s32 shade, s32 abr);
void *EndPrize_DrawButtons(u_long *ot, void *p, s32 what, s32 x, s32 y);

#ifdef NON_MATCHING
static u32 *_file_part(u32 *file, s32 n) {
    return file + file[n];
}
#endif

#ifdef NON_MATCHING
#ifdef PORT
s32 port_cup_of(s32 contest); /* port/cups.c */
s32 port_cup_course(s32 contest, s32 n);
s32 port_cup_win(s32 cup);
char *port_cup_line(s32 cup);
extern char g_TextNiceShredding[];

/* After a cup, won or not */
static void _cup_prize(DrawTable *ot) {
    static char *const all[] = {"YOU HAVE ALL FOUR CUPS", "ICE CLOTHES FOR EVERY RIDER", "A NEON BOARD", "COLOURED SPRAY AND TRACKS",
                                "SEE OPTIONS  EFFECTS"};
    s32 cup = port_cup_of(g_Setup->trickContest), i, k, won, skip;

    if (g_Setup->place != 0) {
        return;
    }
    won = port_cup_win(cup);
    for (i = 0, skip = 0; i < 90 && !skip; i++) {
        u_long *org = (u_long *)&ot[GsGetActiveBuff()].org[1];

        g_NextPrim = SmallText_Draw(org, g_NextPrim, g_TextNiceShredding, 0x3C, 0x60);
        g_NextPrim = SmallText_Draw(org, g_NextPrim, port_cup_line(cup), 0x3C, 0x78);
        End_FinishFrame(ot, 0);
        skip = i > 20 && (g_Pad1Pressed & 0x840);
    }
    for (i = 0, skip = 0; i < 200 && won == 2 && !skip; i++) { /* the last of the four */
        u_long *org = (u_long *)&ot[GsGetActiveBuff()].org[1];

        for (k = 0; k < 5; k++) {
            g_NextPrim = SmallText_Draw(org, g_NextPrim, all[k], 0x30, 0x40 + k * 0x14 + (k ? 8 : 0) + (k == 4 ? 8 : 0));
        }
        End_FinishFrame(ot, 0);
        skip = i > 40 && (g_Pad1Pressed & 0x840);
    }
}
#endif

/* state: file the scene, files[0] pictures of the boards and clothes, files[1] to [3]
   the riders, files[4], files[5] sounds. Returns the next part of the game */
s32 ovl_ending_entry(GameState *state) {
    DrawTable ot[2];
    static EndRider rider[3]; /* (on the stack in the original) */
    CoursePiece *scene;
    u32 *pictures;
    s32 i, j;
#ifdef PORT
    s32 jacket = g_Setup->sel[0].v[2], trousers = g_Setup->sel[0].v[3];
#endif

    Sound_LoadFromMemory(FROM32(void *, state->files[4]), 0x29, FROM32(void *, state->files[5]), 0x2A);
    Heap_Free(FROM32(void *, state->files[4]));
    Heap_Free(FROM32(void *, state->files[5]));
    End_SetUp(ot);
    scene = EndScene_Create(FROM32(u32 *, state->file));
    for (i = 0; i < 3; i++) {
        EndRider_Create(&rider[i], FROM32(u32 *, state->files[1 + i]));
    }
    pictures = FROM32(u32 *, state->files[0]);
#ifdef PORT
    port_own_clothes_podium(); /* HD pictures */
#endif
#ifdef PORT /* a rival has more clothes than the rider in whose place he or she is (port/rivals.c) */
    if (port_rival(0) != 0) {
        port_boss_award(g_Setup->sel[0].v[2]);
        g_Setup->sel[0].v[2] = 0;
        g_Setup->sel[0].v[3] = 0;
    }
    if (g_Setup->sel[0].v[2] >= 6) { /* clothes of the player's own go over the first ones */
        g_Setup->sel[0].v[2] = 0;
    }
    if (g_Setup->sel[0].v[3] >= 6) {
        g_Setup->sel[0].v[3] = 0;
    }
    i = g_Setup->sel[0].v[2] - 3;
    if (i >= 0) { /* an extra suit */
        u32 *upper, *lower;

        if (port_suit_ending(g_Setup->sel[0].v[0], i, g_Setup->place < 3 ? rider[g_Setup->place].tmd : NULL, &upper, &lower)) {
            Menu_LoadTim(upper);
            Menu_LoadTim(lower);
            DrawSync(0);
            port_own_clothes_award_hd(g_Setup->sel[0].v[0], 1); /* HD pictures */
        }
    } else
#endif
    {
        Menu_LoadTim(_file_part(pictures, 1 + g_Setup->sel[0].v[2] * 2));
        Menu_LoadTim(_file_part(pictures, 2 + g_Setup->sel[0].v[3] * 2));
#ifdef PORT
        DrawSync(0);
        port_own_clothes_award_hd(g_Setup->sel[0].v[0], 0); /* HD pictures */
#endif
        End_SetClothes();
    }
#ifdef PORT /* Gray and Snowman, with the models of the menu */
    g_EndGuest = NULL;
    if (g_Setup->place < 3) {
        u32 *file = port_guest_award();

        if (file != NULL) {
            g_EndGuest = &rider[g_Setup->place];
            EndRider_Create(g_EndGuest, file);
        }
    }
    if (port_rival(0) != 0 || jacket < 3 || jacket >= 6) { /* a suit has its trousers */
        port_own_clothes_award(g_Setup->sel[0].v[0], jacket, trousers);
    }
    if (port_rival(0) == 0) {
        g_Setup->sel[0].v[2] = jacket;
        g_Setup->sel[0].v[3] = trousers;
    }
#endif
    if (g_Setup->place < 3) {
        End_ShowAwards(ot, scene, rider);
    }
#ifdef PORT
    if (port_cup_of(g_Setup->trickContest) >= 0) { /* a cup: no film */
        _cup_prize(ot);
    } else
#endif
    Movie_PlayNumber(2);
#ifdef PORT
    if (g_Setup->place < 3 && port_cup_of(g_Setup->trickContest) < 0) {
#else
    if (g_Setup->place < 3) {
#endif
        End_ShowPrize(ot);
    }
    /* the competition is over: a new one starts from nothing */
    g_Setup->stage = 0;
    g_Setup->run = 0;
    g_Setup->place = 0;
    for (i = 0; i < 8; i++) {
        RiderRec *r = &g_Setup->rec[i];

        r->board = 0;
        r->score[1] = -1;
        for (j = 0; j < (s32)sizeof(r->trickName); j++) {
            ((char *)r->trickName)[j] = 0;
        }
        r->points = 0;
        r->sum = 0;
        for (j = 0; j < 10; j++) {
            r->places[j] = -1;
        }
    }
    State_GoMainMenu(state, 1);
    return 3;
}
#else
INCLUDE_ASM(OVL_ASM_DIR, ovl_ending_entry);
#endif

extern char g_TextHsync[];      /* "Hsync = %03d" */
extern char g_TextMaxHsync[];      /* "Max Hsync = %03d" */
extern char g_TextWait[];      /* "Wait = %02d" */

#ifdef NON_MATCHING
/* The end of a frame. The second pad can show the times (select) and change the
   speed (L2 with up and down) */
void End_FinishFrame(DrawTable *ot, s32 white) {
    s32 buf = GsGetActiveBuff();
    s32 c = white ? 0xFF : 0;
    s32 t;

    Menu_ReadPads();
    if (g_EndShowTimes != 0) {
        FntFlush(-1);
    }
    DrawSync(0);
    t = VSync(g_EndFrameWait);
    GsSwapDispBuff();
#ifdef PORT
    port_wide_frame(); /* port/gpu.c: as wide as the window */
#endif
    GsSortClear(c, c, c, &ot[buf]);
    GsDrawOt(&ot[buf]);
    buf = GsGetActiveBuff();
    GsClearOt(0, 0, &ot[buf]);
    GsSetWorkBase(g_EndPrims[buf]);
    if (g_Pad2Pressed & 0x100) {
        g_EndShowTimes = (g_EndShowTimes + 1) % 2;
    }
    if (g_Pad2Pressed & 0x800) {
        g_EndMaxHsync = 0;
    }
    if (g_Pad2Held & 4) {
        if ((g_Pad2Pressed & 0x1000) && ++g_EndFrameWait >= 31) {
            g_EndFrameWait = 30;
        }
        if ((g_Pad2Pressed & 0x4000) && --g_EndFrameWait < 0) {
            g_EndFrameWait = 0;
        }
    }
    if (g_EndMaxHsync < t) {
        g_EndMaxHsync = t;
    }
    FntPrint(g_TextHsync, t);
    FntPrint(g_TextMaxHsync, g_EndMaxHsync);
    FntPrint(g_TextWait, g_EndFrameWait);
}
#else
INCLUDE_ASM(OVL_ASM_DIR, End_FinishFrame);
#endif

#ifdef NON_MATCHING
/* Make the screen, the drawing lists and the lights ready */
void End_SetUp(DrawTable *ot) {
    static const EndLight light[3] = {
        {{0, 1, -1}, 0x40, 0x40, 0x40, 0},
        {{1, 1, 1}, 0x40, 0x40, 0x40, 0},
        {{-1, 1, 0}, 0x40, 0x40, 0x40, 0},
    };
    s32 i;

    Screen_SetSize(0x140, 0xF0);
    GsSetProjection(0x200);
    GsInitCoordinate2(0, &g_EndWorld);
    for (i = 0; i < 2; i++) {
        g_EndLists[i] = Heap_Alloc(0x4180);
        ot[i].length = 12;
        ot[i].org = g_EndLists[i];
        ot[i].offset = 0;
        ot[i].point = 0;
        ot[i].tag = g_EndLists[i] + 0xFFF;
    }
    i = GsGetActiveBuff();
    GsClearOt(0, 0, &ot[i]);
    g_EndPrims[0] = Heap_Alloc(0x1D4C0);
    g_EndPrims[1] = Heap_Alloc(0x1D4C0);
    GsSetWorkBase(g_EndPrims[i]);
    g_EndFrameWait = 3;
    g_EndShowTimes = 0;
    GsSetLightMode(0);
    for (i = 0; i < 3; i++) {
        g_EndLights[i] = light[i];
    }
    Menu_SetLights((struct MenuLight *)g_EndLights, 4);
    g_PadsPressed = 0;
    g_PadsHeld = 0;
    g_EndMaxHsync = 0;
    g_Pad1Pressed = 0;
    g_Pad1Held = 0;
    g_Pad2Pressed = 0;
    g_Pad2Held = 0;
    g_Pad1Repeated = 0;
    g_Pad2Repeated = 0;
}
#else
INCLUDE_ASM(OVL_ASM_DIR, End_SetUp);
#endif

#include "ovl/shared/Menu_ReadPads.c"

#include "ovl/shared/Menu_SetLights.c"

#include "ovl/shared/Menu_LoadTim.c"

#ifdef NON_MATCHING
/* The winner's clothes have three colours below each other in the picture: turn them
   until the chosen one is on top */
void End_SetClothes(void) {
    static const s16 x[4] = {0x200, 0x240, 0x180, 0x1C0};
    u_long row[0x30 * 0x20 / 2];
    s32 px = x[g_Setup->sel[0].v[0]];
    RECT r;
    s32 i;

    r.x = px;
    r.w = 0x30;
    r.h = 0x20;
    for (i = 0; i < g_Setup->sel[0].v[2]; i++) {
        r.y = 0xA0;
        StoreImage(&r, row);
        r.y = 0xC0;
        MoveImage(&r, px, 0xA0);
        r.y = 0xE0;
        MoveImage(&r, px, 0xC0);
        r.y = 0xE0;
        LoadImage(&r, row);
    }
    DrawSync(0);
}
#else
INCLUDE_ASM(OVL_ASM_DIR, End_SetClothes);
#endif

extern VECTOR g_EndRiderStarts[3];   /* where the riders stand at first */
extern VECTOR g_PodiumPlaces[3];   /* and on the podium */

#ifdef NON_MATCHING
/* A frame of the scene but for what is written over it. at: the camera; move: which
   riders move */
static void _award_scene(DrawTable *ot, CoursePiece *scene, EndRider *rider, EndView *view, s32 *at, s16 *move,
                         s32 once) {
    DrawTable *o = &ot[GsGetActiveBuff()];
    s32 i;

    view->vp[0] = at[0];
    view->vp[1] = at[1];
    view->vp[2] = at[2];
    GsSetRefView2L(view);
    EndScene_Draw(ot, scene);
    for (i = 0; i < 3; i++) {
        g_EndSceneLights[i].r = g_EndSceneLights[i].g = g_EndSceneLights[i].b = 0xA0;
    }
    End_SetLights(g_EndSceneLights, 2);
    for (i = 0; i < 3; i++) {
        if (EndRider_Draw(o, &rider[i], move[i]) == 2 && once) {
            move[i] = 0;
        }
    }
}

static void _camera(s32 *at, const VECTOR *pos, s32 x, s32 y, s32 z) {
    at[0] = pos->vx + x;
    at[1] = pos->vy + y;
    at[2] = pos->vz + z;
}

static s32 _skip(void) {
    return (g_Pad1Pressed & 0x800) != 0;
}
#endif

#ifdef NON_MATCHING
/* The award scene; start ends it */
void End_ShowAwards(DrawTable *ot, CoursePiece *scene, EndRider *rider) {
    const VECTOR *winner = &g_PodiumPlaces[g_Setup->place];
    s32 who = g_Setup->sel[0].v[0];
    struct { u32 tag, code[2]; } list_area[2], full_area[2]; /* DR_AREA */
    s16 move[3] = {0, 0, 0};
    EndView view;
    RECT r;
    DrawTable *o;
    s32 at[3];
    s32 vol = 0, skip = 0, scroll = 0;
    s32 buf, i, t, y;

    /* the list of points is cut off below its title */
    for (i = 0; i < 2; i++) {
        r.x = 0;
        r.y = i == 0 ? 0x148 : 0x48;
        r.w = 0x140;
        r.h = 0x88;
        SetDrawArea(&list_area[i], &r);
        r.y = i == 0 ? 0x100 : 0;
        r.h = 0xF0;
        SetDrawArea(&full_area[i], &r);
    }
    Sky_Create(0x2A, 0x59, 0xB0, 0, 0);
    for (i = 0; i < 3; i++) {
        rider[i].pos.vx = g_EndRiderStarts[i].vx;
        rider[i].pos.vy = g_EndRiderStarts[i].vy;
        rider[i].pos.vz = g_EndRiderStarts[i].vz;
        rider[i].rot.vx = 0;
        rider[i].rot.vy = 0x800;
        rider[i].rot.vz = 0;
    }
    /* look at the winner (all three moved by the height of piece 1, as the original
       does) */
    view.vp[0] = view.vp[1] = view.vp[2] = 0;
    view.vr[0] = scene[1].pos[1] + winner->vx;
    view.vr[1] = scene[1].pos[1] + winner->vy - 0x190;
    view.vr[2] = scene[1].pos[1] + winner->vz;
    view.rz = 0;
    view.super = 0;
    GsSetRefView2(&view);
    Music_SeekTune(0x13);
    CdSync(0, NULL);
    _camera(at, winner, -0x1C00, -0x380, -0xC00);
    Sound_PlayEffectOn(0x5CE, 0x100000, 0, 0); /* the crowd */

    /* out of the white, past the podium */
    for (t = 0; !skip; t++) {
        _award_scene(ot, scene, rider, &view, at, move, 0);
        if (t <= 0x40) {
            g_NextPrim = End_DrawFade(&ot[GsGetActiveBuff()], g_NextPrim, 0xFF - t * 4, 1);
        }
        End_FinishFrame(ot, 1);
        if (t == 0x37) {
            Music_Play(0x13, 1);
        }
        if (t < 0x40) {
            vol = t * 16 / 30;
            Sound_SetVoiceVolume(0x100000, vol);
        } else if (t < 0x108) {
            at[0] += 0x1C;
            at[2] += 2;
        } else {
            break;
        }
        skip = _skip();
    }

    /* the riders walk to it */
    if (!skip) {
        _camera(at, winner, 0x140, 0x280, -0x500);
    }
    move[0] = move[1] = move[2] = 1;
    for (t = 0; !skip;) {
        _award_scene(ot, scene, rider, &view, at, move, 1);
        End_FinishFrame(ot, 1);
        if (++t == 50) {
            Sound_PlayPhraseOn(0x10000, g_Setup->place + 4);
        }
        if (t >= 61) {
            break;
        }
        vol = vol > 2 ? vol - 2 : 0;
        Sound_SetVoiceVolume(0x100000, vol);
        skip = _skip();
    }

    /* they stand on it, seen from three places */
    if (!skip) {
        _camera(at, winner, -0x800, -0xC0, -0x780);
        for (i = 0; i < 3; i++) {
            rider[i].pos.vx = g_PodiumPlaces[i].vx;
            rider[i].pos.vy = g_PodiumPlaces[i].vy;
            rider[i].pos.vz = g_PodiumPlaces[i].vz;
            move[i] = 1;
        }
        _award_scene(ot, scene, rider, &view, at, move, 0);
        End_FinishFrame(ot, 1);
    }
    move[0] = move[1] = move[2] = 0;
    for (t = 0; !skip;) {
        _award_scene(ot, scene, rider, &view, at, move, 0);
        End_FinishFrame(ot, 1);
        if (t < 5) {
            at[0] += 0xC8;
            at[2] += 0xC8;
        } else if (t < 10) {
            at[0] -= 0xC8;
            at[2] += 0xC8;
            at[1] += 0xC8;
        } else if (t < 15) {
            at[1] += 0x64;
            at[2] += 0x320 - t % 10 * 0x64;
        }
        t++;
        if (t == 5) {
            _camera(at, winner, 0x800, -0x600, -0x780);
        } else if (t == 10) {
            _camera(at, winner, 0, -0x300, -0x1400);
        } else if (t == 15) {
            Sound_PlayPhraseOn(0x10000, who);
        } else if (t == 25) {
            move[0] = move[1] = move[2] = 1;
        } else if (t >= 41) {
            break;
        }
        skip = _skip();
    }

    /* the points of all courses scroll up while the camera leaves */
    if (!skip) {
        Sound_PlayEffectOn(0x5CE, 0x100000, 1, 0x40);
        Sound_PlayPhraseOn(0x10000, who + 7);
    }
    for (t = 0; !skip; t++) {
        buf = GsGetActiveBuff();
        o = &ot[buf];
        if (t >= 861) {
            g_NextPrim = End_DrawFade(o, g_NextPrim, (t - 860) * 5, 2);
        }
        g_NextPrim = EndList_DrawTitle(o, g_NextPrim);
        addPrim(&o->org[3], &full_area[buf]);
        y = scroll / 100 + 0xD0;
        g_NextPrim = EndList_Draw(o, g_NextPrim, 0, y);
        addPrim(&o->org[3], &list_area[buf]);
        if (y >= -0x1C8) {
            scroll -= 0x53;
        }
        _award_scene(ot, scene, rider, &view, at, move, 0);
        End_FinishFrame(ot, 1);
        if (t < 40) {
            at[0] += t - 30;
            at[2] += t - 50;
        } else if (t < 400) {
            at[0] += 0x14;
            at[1] -= 5;
            at[2] -= 10;
        } else if (t < 921) {
            Sound_SetVoiceVolume(0x100000, 0x40 - (t - 400) / 2);
            at[2] -= 4;
            view.vr[1] -= 4 + (t - 400) / 10;
        } else {
            break;
        }
        skip = _skip() || ((g_Pad1Held & 0x100) && (g_Pad1Held & 0x800));
    }
    Music_Stop();
    Sound_SetVoiceVolume(0x100000, 0);
    DrawSync(0);
}
#else
INCLUDE_ASM(OVL_ASM_DIR, End_ShowAwards);
#endif

#ifdef NON_MATCHING
/* Make the models of the scene ready */
CoursePiece *EndScene_Create(u32 *file) {
    static const s16 attr1[6] = {0x400, 0x200, 0, 0, 0x400, 0x400}; /* of piece 1 */
    u32 *tmd = file + file[1] + 1;
    u32 *head = file + file[2] + 1;
    CoursePiece *scene = (CoursePiece *)(head + 1);
    Coord2 *coord;
    SceneObject *obj[6], *o;
    SVECTOR rot;
    VECTOR pos;
    s32 i, k, n;

    g_EndPieceCount = head[0];
    GsMapModelingData(tmd);
    coord = Heap_Alloc(g_EndPieceCount * sizeof(Coord2));
    for (k = 0; k < 6; k++) {
        obj[k] = Heap_Alloc(g_EndPieceCount * sizeof(SceneObject));
    }
    for (i = 0; i < g_EndPieceCount; i++) {
        CoursePiece *e = &scene[i];

        GsInitCoordinate2(&g_EndWorld, &coord[i]);
        for (k = 0; k < 6; k++) {
            n = e->objects[k];
            e->objects[k] = 0;
            if (n != 0) {
                o = &obj[k][i];
                e->objects[k] = TO32(o);
                GsLinkObject4(tmd + 2, o, n - 1);
                o->coord = TO32(&coord[i]);
                o->attribute = i == 1 ? attr1[k] : 0;
            }
        }
        pos.vx = e->pos[0];
        pos.vy = e->pos[1];
        pos.vz = e->pos[2];
        TransMatrix(&coord[i].coord, &pos);
        rot.vx = 0;
        rot.vy = 0;
        rot.vz = 0;
        RotMatrix(&rot, &coord[i].coord);
        coord[i].flag = 0;
    }
    return scene;
}
#else
INCLUDE_ASM(OVL_ASM_DIR, EndScene_Create);
#endif

#ifdef NON_MATCHING
/* Make a rider ready. file: its models and four movements */
void EndRider_Create(EndRider *r, u32 *file) {
    static const s8 dir[3][3] = {{0, 1, 1}, {1, 1, 1}, {-1, 1, 1}};
    u32 *p;
    s32 i;

    for (i = 0; i < 3; i++) {
        g_EndSceneLights[i].w[0] = dir[i][0];
        g_EndSceneLights[i].w[1] = dir[i][1];
        g_EndSceneLights[i].w[2] = dir[i][2];
    }
    r->tmd = file + file[1] + 1;
    GsMapModelingData(r->tmd);
    for (i = 0; i < 4; i++) {
        p = file + file[2 + i] + 1;
        r->len[i] = p[0];
        r->move[i] = p + 1;
        r->first[i] = p[2];
    }
    r->cur = r->move[0];
    GsInitCoordinate2(&g_EndWorld, &r->coord);
    Parts_Init2(&r->list, r->part, r->bone, r->param, 32);
    Anim_PlayFrame(0, r->move[0], &r->list, g_EndPartNumbers, r->tmd, 0);
    /* the part that hangs on no other one hangs on the rider */
    for (i = 0; i < 31 && (r->part[i].id == -1 || FROM32(Coord2 *, r->part[i].coord)->super != 0); i++) {
    }
    FROM32(Coord2 *, r->part[i].coord)->super = TO32(&r->coord);
    r->no = 0;
    r->time = r->first[0];
}
#else
INCLUDE_ASM(OVL_ASM_DIR, EndRider_Create);
#endif

extern char *g_PrizeNames[3];    /* "HARD MODE", "MIRROR MODE", "BOOST MODE" */
extern char g_TextNiceShredding[];      /* "NICE SHREADING!!" (sic) */
extern char g_TextNextLevel[];      /* "NOW TAKE IT TO THE NEXT LEVEL" */
extern char g_EndTextSaving[];      /* "Now saving!" */
extern char g_EndTextSaved[];      /* "Save Successful!" */

#ifdef NON_MATCHING
#ifdef PORT /* prize 4: the trick contest won in mirror mode (GOLD_WON) */
static char s_TextGold[] = "YOU WON GOLD CLOTHES";
static char s_TextGoldAll[] = "FOR EVERY RIDER";
/* prize 5: riders, the bits of ridersOpen that are new */
static s32 s_newRiders;
static char s_TextRiders[] = "YOU WON";
static char *const s_riderNames[4] = {"BOSS", "GRAY", "SNOWMAN", "JICCHI  NICK  KELLY"}; /* bits 0x10 to 0x80 */
#endif
static void _prize(DrawTable *ot, s32 what, char *below) {
    u_long *org = (u_long *)&ot[GsGetActiveBuff()].org[1];

#ifdef PORT
    if (what == 4) {
        g_NextPrim = SmallText_Draw(org, g_NextPrim, g_TextNiceShredding, 0x3C, 0x60);
        g_NextPrim = SmallText_Draw(org, g_NextPrim, s_TextGold, 0x50, 0x78);
        g_NextPrim = SmallText_Draw(org, g_NextPrim, s_TextGoldAll, 0x64, 0x88);
    } else if (what == 5) {
        s32 i, y = 0x78;

        g_NextPrim = SmallText_Draw(org, g_NextPrim, g_TextNiceShredding, 0x3C, 0x50);
        g_NextPrim = SmallText_Draw(org, g_NextPrim, s_TextRiders, 0x3C, 0x64);
        for (i = 0; i < 4; i++) {
            if (s_newRiders & 0x10 << i) {
                g_NextPrim = SmallText_Draw(org, g_NextPrim, s_riderNames[i], 0x50, y);
                y += 0x10;
            }
        }
    } else
#endif
    if (what != 2) {
        g_NextPrim = SmallText_Draw(org, g_NextPrim, g_TextNiceShredding, 0x3C, 0x60);
        g_NextPrim = SmallText_Draw(org, g_NextPrim, g_TextNextLevel, 0x3C, 0x70);
        g_NextPrim = SmallText_Draw(org, g_NextPrim, g_PrizeNames[what], 0x44, 0x88);
        g_NextPrim = EndPrize_DrawButtons(org, g_NextPrim, what, 0xA4, 0x86);
    }
    if (below != NULL) {
        g_NextPrim = SmallText_Draw(org, g_NextPrim, below, 0x74, 0xD0);
    }
    End_FinishFrame(ot, 0);
}
#endif

#ifdef NON_MATCHING
/* What the place has won: 0 (after mirror mode) hard mode, 1 mirror mode and all
   courses, 2 nothing new to show, only to save; PC: 4 gold clothes, 5 riders */
void End_ShowPrize(DrawTable *ot) {
    s32 what = 0;
    s32 i;
#ifdef PORT /* the trick contest won in mirror mode: gold clothes for every rider (port/own_clothes.c) */
    s32 gold = g_Setup->place == 0 && g_Setup->mirrorMode != 0 && g_Setup->trickContest != 0 &&
               !(g_Setup->ridersOpen & GOLD_WON);
    s32 had = g_Setup->ridersOpen;

    if (gold) {
        g_Setup->ridersOpen |= GOLD_WON;
    }
#endif

    if (g_Setup->place == 0) {
        if (g_Setup->mirrorMode != 0) {
#ifndef PORT /* PC: Boss is won in hard mode, below */
            g_Setup->ridersOpen |= 0x10;
#endif
        } else if (g_Setup->hardWon != 0 && !(g_Setup->ridersOpen & 0x40)) {
            g_Setup->ridersOpen |= 0x40;
            what = 3;
        }
#ifdef PORT /* hard mode: Jicchi, Nick and Kelly (port/rivals.c) */
        if (g_Setup->hardMode != 0 && !(g_Setup->ridersOpen & 0x80)) {
            g_Setup->ridersOpen |= 0x80;
            what = 3;
        }
#endif
    }
#ifdef PORT /* hard mode, the first three places: Boss */
    if (g_Setup->hardMode != 0 && g_Setup->place < 3) {
        g_Setup->ridersOpen |= 0x10;
    }
    s_newRiders = g_Setup->ridersOpen & ~had & 0xF0;
#endif
    if (g_Setup->place < 3) {
        if (g_Setup->mirrorMode != 0) {
            if (g_Setup->hardWon == 0) {
                g_Setup->hardWon = 1;
                g_Setup->mirrorCoursesOpen = 10;
                what = 0;
            } else {
                what = -1;
            }
        } else if (g_Setup->mirrorWon == 0) {
            g_Setup->mirrorWon = 1;
            g_Setup->mirrorCoursesOpen = 3;
            g_Setup->coursesOpen = 10;
            what = 1;
        } else {
            what = what == 3 ? 2 : -1;
        }
    }
#ifdef PORT
    if (s_newRiders != 0) { /* (mirror mode, the gold and the modes have no riders) */
        what = 5;
    }
    if (gold && what < 0) { /* only the gold: it is shown while it is saved */
        what = 4;
    } else if (gold) { /* first the gold, then the other prize */
        for (i = 0; i < 90; i++) {
            _prize(ot, 4, NULL);
        }
    }
#endif
    if (what >= 0) {
        for (i = 0; i < 90; i++) {
            _prize(ot, what, i > 60 && g_AutoSave != 0 ? g_EndTextSaving : NULL);
        }
        if (g_AutoSave != 0) {
            Save_Write();
            if (g_AutoSave != 0) {
                for (i = 0; i < 45; i++) {
                    _prize(ot, what, g_EndTextSaved);
                }
            }
        }
    }
    DrawSync(0);
}
#else
INCLUDE_ASM(OVL_ASM_DIR, End_ShowPrize);
#endif

#ifdef NON_MATCHING
/* Draw the scene and the sky, with weak light */
void EndScene_Draw(DrawTable *ot, CoursePiece *scene) {
    DrawTable *o = &ot[GsGetActiveBuff()];
    s32 i;

    for (i = 0; i < 3; i++) {
        g_EndSceneLights[i].r = g_EndSceneLights[i].g = g_EndSceneLights[i].b = 0x30;
    }
    End_SetLights(g_EndSceneLights, 4);
    for (i = 0; i < g_EndPieceCount; i++) {
        EndScene_DrawPiece(o, i, scene);
    }
    Sky_Draw(o, (void *)0x1F800000, 0xC0);
}
#else
INCLUDE_ASM(OVL_ASM_DIR, EndScene_Draw);
#endif

#ifdef NON_MATCHING
/* Draw piece n; its models go to different depths of the list */
void EndScene_DrawPiece(DrawTable *ot, s32 n, CoursePiece *scene) {
    static const s16 deep[6] = {0x60, 0x60, 0x20, 4, 0x60, 0x20};
    CoursePiece *e = &scene[n];
    MATRIX lw, ls;
    s32 k;

    GsGetLws(FROM32(Coord2 *, FROM32(SceneObject *, e->objects[0])->coord), &lw, &ls);
    GsSetLsMatrix(&ls);
    GsSetLightMatrix(&lw);
    for (k = 0; k < 6; k++) {
        if (e->objects[k] != 0) {
            ot->org += deep[k];
            GsSortObject4(FROM32(SceneObject *, e->objects[k]), ot, 2, 0x1F800000);
            ot->org -= deep[k];
        }
    }
}
#else
INCLUDE_ASM(OVL_ASM_DIR, EndScene_DrawPiece);
#endif

#ifdef NON_MATCHING
/* Draw a rider; move: go on with his movement. Returns its number */
s32 EndRider_Draw(DrawTable *ot, EndRider *r, s32 move) {
    MATRIX m, lw;
    s32 i;

#ifdef PORT /* Gray stays as he is after he has waved: his movement does not end where it starts */
    if (r == g_EndGuest && r->no >= 2 && port_rival(0) == 8) {
        move = 0;
    }
#endif
    if (move) {
        r->cur = Anim_PlayFrame(r->time, r->cur, &r->list, g_EndPartNumbers, r->tmd, 2);
    }
    m = g_IdentityMatrix;
    RotMatrix(&r->rot, &m);
    TransMatrix(&m, &r->pos);
#ifdef PORT
    if (r == g_EndGuest) {
        port_guest_award_place(m.m, m.t);
    }
#endif
    r->coord.coord = m;
    r->coord.flag = 0;
    for (i = 0; i < 32; i++) {
        FROM32(Coord2 *, r->part[i].coord)->flag = 0;
        if (r->part[i].id != -1 && r->part[i].model != 0) {
            GsGetLws(FROM32(Coord2 *, r->part[i].coord), &lw, &m);
            GsSetLsMatrix(&m);
            GsSetLightMatrix(&lw);
            GsSortObject4(&r->part[i], ot, 2, 0x1F800000);
        }
    }
    if (move) {
        r->time++;
        if (r->time == r->first[r->no] + r->len[r->no]) {
            if (++r->no >= 4) {
                r->no = 3;
            }
            r->time = r->first[r->no];
            r->cur = r->move[r->no];
        }
    }
    if (g_Pad2Pressed & 0x800) { /* pad 2: start */
        r->no = 1;
        r->time = r->first[1];
        r->cur = r->move[1];
    }
    return r->no;
}
#else
INCLUDE_ASM(OVL_ASM_DIR, EndRider_Draw);
#endif

#ifdef NON_MATCHING
/* A picture: page, palette, corner and size in the page, place from the middle of the
   screen */
typedef struct {
    s16 cx, cy, u, v, x, y, w, h;
} EndPic;

/* Draw it moved by (x, y) in list entry n. in: 1 = its last column and row are not
   repeated */
static void *_end_pic(DrawTable *ot, void *p, const EndPic *c, s32 x, s32 y, s32 du, s32 in, s32 n) {
    POLY_FT4 *q = p;

    setlen(q, 9);
    setcode(q, 0x2C);
    q->tpage = GetTPage(0, 0, 0x140, 0x100);
    q->clut = GetClut(c->cx, c->cy);
    q->r0 = q->g0 = q->b0 = 0x80;
    q->u0 = q->u2 = c->u + du;
    q->u1 = q->u3 = c->u + du + c->w - in;
    q->v0 = q->v1 = c->v;
    q->v2 = q->v3 = c->v + c->h - in;
    q->x0 = q->x2 = x + c->x;
    q->x1 = q->x3 = x + c->x + c->w;
    q->y0 = q->y1 = y + c->y;
    q->y2 = q->y3 = y + c->y + c->h;
    addPrim(&ot->org[n], q);
    return q + 1;
}
#endif

#ifdef NON_MATCHING
/* The title over the points */
void *EndList_DrawTitle(DrawTable *ot, void *p) {
    static const EndPic t[2] = {
        {0x390, 0x1CC, 0, 0x60, -0x34, -0x68, 0x68, 0x18},
        {0x300, 0x1CC, 0, 0x18, -0x40, -0x40, 0xB0, 0x10},
    };

    p = _end_pic(ot, p, &t[0], 0, 0, 0, 0, 4);
    return _end_pic(ot, p, &t[1], 0, 0, 0, 0, 4);
}
#else
INCLUDE_ASM(OVL_ASM_DIR, EndList_DrawTitle);
#endif

#ifdef NON_MATCHING
/* The player's places in all stages, the points, the result; what is on the screen */
void *EndList_Draw(DrawTable *ot, void *p, s32 x, s32 y) {
    static const s16 points[10] = {0, 9, 7, 5, 4, 3, 2, 1, 0, 0}; /* of places -1 to 8 */
    s16 *place = g_Setup->rec[g_Setup->sel[0].v[0]].places;
    s32 sum = 0;
    s32 i;

    for (i = 0; i < 10; i++) {
        sum += points[place[i] + 1];
    }
    for (i = 0; i < g_Setup->stages; i++) {
        if (y + i * 0x30 < 0xF1 && y + i * 0x30 >= 0x38) {
            p = EndList_DrawStage(ot, p, x, y, i, place[i]);
        }
    }
    p = EndList_DrawSum(ot, p, x, y, sum);
    if (y + 0x1C8 < 0xF0) {
        p = EndList_DrawPlaceTitle(ot, p, x, y);
    }
    if (y + 0x260 < 0xF0) {
        p = EndList_DrawPlace(ot, p, x, y);
    }
    return p;
}
#else
INCLUDE_ASM(OVL_ASM_DIR, EndList_Draw);
#endif

#ifdef NON_MATCHING
/* Stage n: its number (the last one a word), the name of the course, the place */
void *EndList_DrawStage(DrawTable *ot, void *p, s32 x, s32 y, s32 n, s32 place) {
    static const EndPic name[10] = {
        {0x350, 0x1CD, 0, 0xC0, -0x3C, -0x78, 0x58, 0x10},
        {0x3D0, 0x1CC, 0x50, 0x80, -0x3C, -0x48, 0x70, 0x10},
        {0x3F0, 0x1CC, 0x60, 0x90, -0x3C, -0x18, 0x80, 0x10},
        {0x3E0, 0x1CC, 0, 0x90, -0x3C, 0x18, 0x60, 0x10},
        {0x330, 0x1CD, 0x78, 0xB0, -0x3C, 0x48, 0x50, 0x10},
        {0x300, 0x1CD, 0, 0xA0, -0x3C, 0x78, 0x70, 0x10},
        {0x310, 0x1CD, 0x70, 0xA0, -0x3C, 0xA8, 0x68, 0x10},
        {0x360, 0x1CD, 0x58, 0xC0, -0x3C, 0xD8, 0x60, 0x10},
        {0x340, 0x1CD, 0, 0x80, -0x3C, 0x108, 0x50, 0x10},
        {0x320, 0x1CD, 0, 0xB0, -0x3C, 0x138, 0x78, 0x10},
    };
    static const EndPic stage = {0x360, 0x1CC, 0xA0, 0x38, -0x90, -0x78, 0x30, 0x10};
    static const EndPic final = {0x3A0, 0x1CC, 0x70, 0x38, -0x88, -0x78, 0x30, 0x10};
    static const EndPic rank = {0x310, 0x1CC, 0, 0x28, 0x64, -0x78, 0x18, 0x10};
    static const EndPic none = {0x320, 0x1CC, 0xC0, 0x48, 0x54, -0x78, 0x30, 0x10};
    s32 last = g_Setup->stages - 1;
    s32 row = y + n * 0x30;
    SPRT *s;
    DR_TPAGE *d;

    p = _end_pic(ot, p, n == last ? &final : &stage, x, row, 0, 0, 3);
    if (n != last) {
        s = p;
        setlen(s, 4);
        setcode(s, 0x64);
        s->r0 = s->g0 = s->b0 = 0x80;
        s->clut = GetClut(0x370, 0x1CC);
        s->u0 = 0xB0 + (n + 1) * 8;
        s->v0 = 0x18;
        s->x0 = x - 0x58;
        s->y0 = row - 0x78;
        s->w = 8;
        s->h = 0x10;
        addPrim(&ot->org[3], s);
        d = (DR_TPAGE *)(s + 1);
        setlen(d, 1);
        d->code[0] = 0xE1000000 | (GetTPage(0, 0, 0x140, 0x100) &
                                   (GetGraphType() == 1 || GetGraphType() == 2 ? 0x27FF : 0x9FF));
        addPrim(&ot->org[3], d);
        p = d + 1;
    }
#ifdef PORT
    if (port_cup_of(g_Setup->trickContest) >= 0) { /* a cup: its own courses */
        EndPic own = name[port_cup_course(g_Setup->trickContest, n)];

        own.y = name[n].y;
        p = _end_pic(ot, p, &own, x, y, 0, 0, 3);
    } else
#endif
    p = _end_pic(ot, p, &name[n], x, y, 0, 0, 3);
    if (place != -1) {
        return _end_pic(ot, p, &rank, x, row, place * rank.w, 0, 3);
    }
    return _end_pic(ot, p, &none, x, row, 0, 0, 3);
}
#else
INCLUDE_ASM(OVL_ASM_DIR, EndList_DrawStage);
#endif

#ifdef NON_MATCHING
/* The sum of the points */
void *EndList_DrawSum(DrawTable *ot, void *p, s32 x, s32 y, s32 points) {
    static const EndPic t[2] = {
        {0x330, 0x1CC, 0, 0x38, -0x3C, 0x178, 0x70, 0x10},
        {0x3C0, 0x1CC, 0xC8, 0x60, 0x54, 0x178, 0x18, 0x10},
    };
    static const EndPic digit = {0x3B0, 0x1CC, 0x68, 0x60, 0x3C, 0x178, 8, 0x10};

    p = _end_pic(ot, p, &t[0], x, y, 0, 0, 3);
    p = _end_pic(ot, p, &t[1], x, y, 0, 0, 3);
    if (points / 10 != 0) {
        p = _end_pic(ot, p, &digit, x, y, points / 10 * 8, 0, 3);
    }
    return _end_pic(ot, p, &digit, x + 8, y, points % 10 * 8, 0, 3);
}
#else
INCLUDE_ASM(OVL_ASM_DIR, EndList_DrawSum);
#endif

#ifdef NON_MATCHING
/* The heading of the final place */
void *EndList_DrawPlaceTitle(DrawTable *ot, void *p, s32 x, s32 y) {
    static const EndPic t = {0x380, 0x1CC, 0, 0x48, -0x60, 0x1C8, 0xC0, 0x18};

    return _end_pic(ot, p, &t, x, y, 0, 0, 3);
}
#else
INCLUDE_ASM(OVL_ASM_DIR, EndList_DrawPlaceTitle);
#endif

#ifdef NON_MATCHING
/* The final place */
void *EndList_DrawPlace(DrawTable *ot, void *p, s32 x, s32 y) {
    static const EndPic t[4] = {
        {0x340, 0x1CC, 0x68, 0x70, -0x5C, 0x1E8, 0x58, 0x10},
        {0x340, 0x1CC, 0xD0, 0x38, 0x34, 0x1E8, 0x28, 0x10},
        {0x350, 0x1CC, 0, 0, 0xC, 0x1E0, 0x20, 0x18}, /* 1st, 2nd, 3rd ... */
        {0x340, 0x1CC, 0, 0xD0, -0x70, 0x200, 0xE0, 0x20},
    };

    p = _end_pic(ot, p, &t[0], x, y, 0, 1, 3);
    p = _end_pic(ot, p, &t[1], x, y, 0, 1, 3);
    p = _end_pic(ot, p, &t[2], x, y, g_Setup->place * 0x20, 0, 3);
    return _end_pic(ot, p, &t[3], x, y, 0, 0, 3);
}
#else
INCLUDE_ASM(OVL_ASM_DIR, EndList_DrawPlace);
#endif

#ifdef NON_MATCHING
/* Three flat lights and an ambient level of 1/n */
void End_SetLights(EndLight *light, s32 n) {
    s32 i;

    for (i = 0; i < 3; i++) {
        GsSetFlatLight(i, &light[i]);
    }
    GsSetAmbient(0x1000 / n, 0x1000 / n, 0x1000 / n);
}
#else
INCLUDE_ASM(OVL_ASM_DIR, End_SetLights);
#endif

#ifdef NON_MATCHING
/* Cover the screen with a grey that is added (abr 1) or taken away (2) */
void *End_DrawFade(DrawTable *ot, void *p, s32 shade, s32 abr) {
    POLY_F4 *q = p;
    DR_TPAGE *d;
    s32 i;

    shade = shade > 0xFF ? 0xFF : shade < 0 ? 0 : shade;
    for (i = 0; i < 2; i++, q++) {
        setlen(q, 5);
        setcode(q, 0x2A);
        q->r0 = q->g0 = q->b0 = shade;
        q->x0 = q->x2 = i * 0xA0 - 0xA0;
        q->x1 = q->x3 = i * 0xA0;
        q->y0 = q->y1 = -0x78;
        q->y2 = q->y3 = 0x78;
        addPrim(&ot->org[2], q);
    }
    d = (DR_TPAGE *)q;
    setlen(d, 1);
    d->code[0] = 0xE1000000 | (GetTPage(0, abr, 0x140, 0xF0) &
                               (GetGraphType() == 1 || GetGraphType() == 2 ? 0x27FF : 0x9FF));
    addPrim(&ot->org[2], d);
    return d + 1;
}
#else
INCLUDE_ASM(OVL_ASM_DIR, End_DrawFade);
#endif

#include "ovl/shared/SmallText_Draw.c"

#ifdef NON_MATCHING
/* The buttons to hold for the prize: what 0 to 2 */
void *EndPrize_DrawButtons(u_long *ot, void *p, s32 what, s32 x, s32 y) {
    static const s16 list[3][3] = {{1, 0, 6}, {3, 0, 6}, {2, 0, 6}};
    static const struct { s16 cx; u8 u, v, w; } cell[9] = {
        {0x350, 0x80, 0x60, 0x10}, {0x310, 0x80, 0x50, 0x20}, {0x320, 0xA0, 0x50, 0x20},
        {0x330, 0xC0, 0x50, 0x20}, {0x340, 0xE0, 0x50, 0x20}, {0x360, 0x90, 0x60, 0x10},
        {0x370, 0xA0, 0x60, 0x10}, {0x380, 0xB0, 0x60, 0x10}, {0x390, 0xC0, 0x60, 0x10},
    };
    SPRT *s = p;
    DR_TPAGE *d;
    s32 i, n;

    for (i = 0; i < 3; i++, s++) {
        n = list[what][i];
        setlen(s, 4);
        setcode(s, 0x64);
        s->r0 = s->g0 = s->b0 = 0x80;
        s->clut = GetClut(cell[n].cx, 0x1CE);
        s->u0 = cell[n].u;
        s->v0 = cell[n].v;
        s->x0 = x - 0xA0;
        s->y0 = y - 0x78;
        s->w = cell[n].w;
        s->h = 0x10;
        addPrim(ot, s);
        x += cell[n].w + 8;
    }
    d = (DR_TPAGE *)s;
    setlen(d, 1);
    if (GetGraphType() == 1 || GetGraphType() == 2) {
        d->code[0] = 0xE1001000 | (GetTPage(0, 0, 0x1C0, 0x100) & 0x27FF);
    } else {
        d->code[0] = 0xE1000400 | (GetTPage(0, 0, 0x1C0, 0x100) & 0x9FF);
    }
    addPrim(ot, d);
    return d + 1;
}
#else
INCLUDE_ASM(OVL_ASM_DIR, EndPrize_DrawButtons);
#endif

#include "ovl/shared/Sky_Create.c"

#include "ovl/shared/Sky_Draw.c"

#include "ovl/shared/Sky_Free.c"

#include "ovl/shared/Parts_Find2.c"

#include "ovl/shared/Parts_Take2.c"

#include "ovl/shared/Parts_Release2.c"

#include "ovl/shared/Parts_FindListed2.c"

#include "ovl/shared/Parts_Init2.c"

#include "ovl/shared/Anim_SetLights.c"

#include "ovl/shared/Anim_PlayFrame.c"

#include "ovl/shared/Anim_DoKey.c"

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

INCLUDE_ASM("asm/ovl/ending/nonmatchings/ending", s_mode_sel_8006F704);

INCLUDE_ASM("asm/ovl/ending/nonmatchings/ending", DecDCTvlc);

#include "ovl/shared/DecDCTvlcBuild.c"
#endif
