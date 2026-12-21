#define OVL_TM
#include "ovl/shared.h"
#define OVL_ASM_DIR "asm/ovl/tm/nonmatchings/tm"

extern void State_FreeFiles(u32 *h);
#ifdef NON_MATCHING
#define RACE_ENTRY ovl_tm_entry
#include "ovl/shared/race_entry.inc"
#undef RACE_ENTRY
#else
INCLUDE_ASM(OVL_ASM_DIR, ovl_tm_entry);
#endif

#include "ovl/shared/State_FreeFiles.c"

#include "ovl/shared/Race_SetUp.c"

#include "ovl/shared/Race_Alloc.c"

#include "ovl/shared/Race_Free2.c"

#include "ovl/shared/Race_StartFrame.c"

#include "ovl/shared/TimeLimit_Change.c"

#include "ovl/shared/RaceClock_Start.c"

#include "ovl/shared/RaceClock_Step.c"

#include "ovl/shared/Race_SetFrameRate.c"

#include "ovl/shared/Screen_Fade.c"

#include "ovl/shared/Screen_FadeLate.c"

#include "ovl/shared/Screen_SetLayout.c"

#include "ovl/shared/Race_Loop.c"

#include "ovl/shared/Race_DrawFrame.c"

#include "ovl/shared/Rider_DrawView.c"

#include "ovl/shared/Screen_DrawBox.c"

#include "ovl/shared/Course_HidesSky.c"

#include "ovl/shared/Course_DrawPiece.c"

#include "ovl/shared/Rider_Draw2.c"

#include "ovl/shared/Scenery_Move.c"

#include "ovl/shared/Flyer_Update.c"

#include "ovl/shared/Course_IsInFront.c"

#include "ovl/shared/Rider_RefreshParts2.c"

#include "ovl/shared/Rider_UpdateBoardSound2.c"

#include "ovl/shared/Hud_Draw.c"

#include "ovl/shared/Hud_DrawSigns__tm.c"

#include "ovl/shared/Race_SetPlaces2.c"

#include "ovl/shared/Race_BumpRiders2.c"

#include "ovl/shared/Race_MeasureSpeeds2.c"

#include "ovl/shared/Race_TotalPoints.c"

#include "ovl/shared/Rider_Restart2.c"

#include "ovl/shared/Figure_PlaceAt.c"

#include "ovl/shared/Rider_PassCheckpoint2.c"

#include "ovl/shared/Run_NotFinished__bp.c"

#include "ovl/shared/RaceSound_Pause.c"

#include "ovl/shared/RaceSound_Resume.c"

#include "ovl/shared/Rider_SetName.c"

#include "ovl/shared/Camera_Clear.c"

#include "ovl/shared/Camera_NextView2.c"

#include "ovl/shared/Camera_SetView.c"

#include "ovl/shared/Camera_AddPoint.c"

#ifdef NON_MATCHING
/* Move the four last points of the trail n course parts up the hill */
void Park_MoveTrail(Camera *cam, s32 n) {
    s32 i;

    for (i = 0; i < 4; i++) {
        s32 *v = cam->points[i].pos;

        v[1] += n * 0x4CD2;
        v[2] -= n * 0x83D4;
    }
}
#else
INCLUDE_ASM(OVL_ASM_DIR, Park_MoveTrail);
#endif

#include "ovl/shared/Camera_Smooth.c"

#include "ovl/shared/Camera_FollowClose2.c"

#include "ovl/shared/Camera_FollowFar2.c"

#include "ovl/shared/Camera_FollowSteering2.c"

#include "ovl/shared/Camera_SetOffset.c"

#include "ovl/shared/Camera_SetOffsetCopy.c"

#include "ovl/shared/Camera_LookAt.c"

#include "ovl/shared/Camera_LookDown.c"

#include "ovl/shared/Camera_MoveAtStart2.c"

#include "ovl/shared/Camera_Move.c"

#include "ovl/shared/Rider_AddGravity2.c"

#include "ovl/shared/Rider_LimitSpeed2.c"

#include "ovl/shared/Rider_TurnSpeed2.c"

#include "ovl/shared/Rider_GetSlope2.c"

#include "ovl/shared/Rider_JumpUp2.c"

#include "ovl/shared/Rider_Push2.c"

#include "ovl/shared/Rider_PushCopy2.c"

#include "ovl/shared/Race_Run.c"

#include "ovl/shared/Race_Start2.c"

#include "ovl/shared/Course_Load2__tm.c"

#include "ovl/shared/Course_AllocParts.c"

void Race_ClearSpare(s32 demo) {
}

#include "ovl/shared/Race_ClearFlags.c"

#include "ovl/shared/Lights_Set.c"

#include "ovl/shared/DrawTable_Init.c"

#include "ovl/shared/Camera_Init.c"

#include "ovl/shared/Course_SetUpParts.c"

#include "ovl/shared/Rider_PutAtStart.c"

#include "ovl/shared/Rider_FillStart2.c"

#include "ovl/shared/Rider_ClearState2.c"

#include "ovl/shared/Rider_Init2.c"

#include "ovl/shared/Figure_Init__comb.c"

#include "ovl/shared/Figure_Start.c"

#include "ovl/shared/Figure_TakeRoot.c"

#include "ovl/shared/Rider_MirrorPictures.c"

#include "ovl/shared/RaceSound_LoadForCourse.c"

#include "ovl/shared/RaceSound_LoadFiles.c"

#include "ovl/shared/Figure_Play.c"

void Race_ClearEvent(s32 demo) {
}

#include "ovl/shared/Board_SetSpeeds.c"

#include "ovl/shared/Rider_Move.c"

#include "ovl/shared/Rider_SaveState2.c"

#include "ovl/shared/Rider_LoadState2.c"

#include "ovl/shared/Rider_SetMatrices2.c"

#include "ovl/shared/Rider_PutOnGround.c"

#include "ovl/shared/Voices_AreSilent.c"

#include "ovl/shared/Speaker_Say.c"

#include "ovl/shared/Rider_Cry2.c"

#include "ovl/shared/Trick_CountPoints2.c"

#include "ovl/shared/Trick_LosePoints.c"

#include "ovl/shared/Trick_AddUp.c"

#include "ovl/shared/Trick_ReadButtons2.c"

#include "ovl/shared/Rider_WindSpins.c"

#include "ovl/shared/Rider_WindSpin.c"

#include "ovl/shared/Camera_ClearSlopes.c"

#ifdef NON_MATCHING
/* The list of tricks is full: go on with only the last one in it */
void Trick_KeepLast(Rider *r) {
    typedef struct { s32 w[13]; } Trick;
    s32 n = r->trickCount;
    Trick *list;

    if (n == r->trickMax) {
        list = (Trick *)r->tricks;
        list[0] = list[n - 1];
        r->trickCount = 1;
    }
}
#else
INCLUDE_ASM(OVL_ASM_DIR, Trick_KeepLast);
#endif

#include "ovl/shared/Shadow_Init.c"

#include "ovl/shared/Rider_DrawSpeed.c"

#include "ovl/shared/Hud_DrawLongTimeLeft.c"

#include "ovl/shared/Hud_DrawReplaySign.c"

#include "ovl/shared/Hud_DrawFakieSign.c"

#include "ovl/shared/Shadow_Draw.c"

#include "ovl/shared/Rider_DrawArrow2.c"

#include "ovl/shared/Hud_DrawJumpPoints.c"

#include "ovl/shared/Hud_DrawTrickDebug.c"

#include "ovl/shared/Hud_DrawTrickName.c"

#include "ovl/shared/Trick_GetName.c"

#include "ovl/shared/Hud_DrawStartSign.c"

#include "ovl/shared/Hud_DrawBigWords.c"

#include "ovl/shared/Hud_DrawCheckpoint.c"

#include "ovl/shared/Hud_DrawCourseSign.c"

#include "ovl/shared/Hud_DrawPlace.c"

#include "ovl/shared/Rider_IsOnScreen2.c"

#include "ovl/shared/Hud_BlinkRiderMark.c"

#include "ovl/shared/Hud_DrawScore3.c"

#include "ovl/shared/Hud_DrawFalls.c"

#include "ovl/shared/Hud_DrawTurns.c"

extern char g_ComboFormat[];      /* "%d Combo" */
extern int sprintf();
extern s32 g_BigTextFont;   /* a font */
void Font_SetColorMode(s32 i, s32 on, u8 r, u8 g, u8 b);
void Text_Draw(u32 *ot, s32 i, u8 *a2, s32 a3, s32 a4, s32 a5);

#ifdef NON_MATCHING
/* Show how many tricks in a row were right, from two on */
void Hud_DrawRightInRow(DrawTable *w, s32 n) {
    char text[0x40];

    if (n >= 2) {
        sprintf(text, g_ComboFormat, n);
        Font_SetColorMode(g_BigTextFont, 0, 0x40, 0x80, 0x40);
        Text_Draw(w->org + 3, g_BigTextFont, (u8 *)text, 0x38, -0x5C, 0);
        Font_SetColorMode(g_BigTextFont, 0, 0x80, 0x80, 0x80);
    }
}
#else
INCLUDE_ASM(OVL_ASM_DIR, Hud_DrawRightInRow);
#endif

#include "ovl/shared/Hud_DrawEndMenu.c"

#include "ovl/shared/Rails_SetUp.c"

#include "ovl/shared/Rider_Grind2.c"

#include "ovl/shared/Rail_FindPart.c"

#include "ovl/shared/Rider_MoveOnGround2.c"

#include "ovl/shared/Ground_Height.c"

#include "ovl/shared/Ground_FindFace.c"

#include "ovl/shared/Rider_HitCourseEdge.c"

#include "ovl/shared/Wall_FindEdge.c"

#include "ovl/shared/Rider_FindGround.c"

#include "ovl/shared/Ground_Find.c"

#include "ovl/shared/Ground_NearestPoint.c"

#include "ovl/shared/Ground_Reflect.c"

#include "ovl/shared/Ground_Slope.c"

#include "ovl/shared/Ground_SlopeTowards.c"

#include "ovl/shared/Rider_CheckGround2.c"

#include "ovl/shared/Rail_PointBeside.c"

#include "ovl/shared/Rail_Slide.c"

#include "ovl/shared/Walls_Set.c"

#include "ovl/shared/Walls_Init.c"

#include "ovl/shared/Rider_HitWalls2__omt.c"

#include "ovl/shared/Rider_CrossLines2.c"

#include "ovl/shared/Rider_HitPost2.c"

#include "ovl/shared/Walls_ClearSeenPosts.c"

#include "ovl/shared/Line_CrossLine.c"

#include "ovl/shared/Lines_Cross.c"

#include "ovl/shared/Lines_Cross16.c"

#include "ovl/shared/Rider_Bounce__tm.c"

#include "ovl/shared/Rider_SlideAlong__bp.c"

#include "ovl/shared/Rider_CrossLines__tm.c"

#include "ovl/shared/Rider_PushOff.c"

#include "ovl/shared/Rider_SetPose2.c"

#include "ovl/shared/Rider_PoseAtFinish.c"

#include "ovl/shared/Rider_PoseAtEnd.c"

#include "ovl/shared/TextMenu_Reset.c"

#include "ovl/shared/TextMenu_DrawBar.c"

#include "ovl/shared/TextMenu_Ask.c"

#include "ovl/shared/TextMenu_Run.c"

#include "ovl/shared/RespawnSpots_Select.c"

#include "ovl/shared/RespawnSpots_Mirror.c"

#include "ovl/shared/RunRecord_Start2.c"

#include "ovl/shared/Trick_Clear.c"

#include "ovl/shared/RunRecord_Save2.c"

#include "ovl/shared/RunRecord_Load2.c"

#include "ovl/shared/Rider_LeaveCourse2.c"

#include "ovl/shared/Rider_OffCourse2.c"

#include "ovl/shared/Rider_PutBack2.c"

#include "ovl/shared/Rider_WaitToPush2.c"

#include "ovl/shared/RacePads_Clear.c"

#include "ovl/shared/RacePads_Read.c"

#include "ovl/shared/RacePads_Swap.c"

/* The contest: a course without an end, made of four parts taken from 12 models,
   and one wanted trick after the other */
typedef struct {
    s16 grab1, grab2;          /* the grabs; -1 any */
    s16 turn, flip;            /* half turns, flips */
    s8 otherStance;            /* -1: only in the other stance */
    s8 otherSide;              /* turn to the other side; with a flip, -1: this side only */
    s8 done;                   /* -1 shown */
    s8 padB;
} TmTrick;
extern s16 g_ParkPart;         /* part of the course the rider is in */
extern s16 g_ParkPartModel[];       /* which course model each of the 4 parts uses */
extern s16 g_ParkLevelTricks[20];     /* tricks of each level */
extern TmTrick g_ParkTricks[19][10];
extern s16 g_ParkLevel;         /* level reached */
extern s16 g_ParkTrickLevel;         /* level of the wanted trick */
extern s16 g_ParkLastLevel;         /* the last level */
extern s16 g_ParkDone;         /* tricks done in this level */
extern s16 g_ParkTrick;         /* number of the wanted trick in its level */
extern s32 g_ParkNameFrame;         /* frames its name has been shown */
extern s32 g_ParkNameFrames;         /* frames to show it */
extern s16 g_ParkShowButtons;         /* -1: show its buttons too */
extern s32 g_ParkMade;         /* made */
extern s32 g_ParkMissed;         /* missed */
extern s32 g_ParkRightInRow;         /* made in a row */
extern s16 g_ParkTurnTimes;         /* how many times the turn */
extern s16 g_ParkScreenKind;         /* kind of picture on the screens (ParkScreens_Update) */
extern u32 *g_ParkScreenPictures;         /* these pictures */
void Park_PlaceParts(void);

#ifdef NON_MATCHING
/* Start it; pictures: those of the screens beside the course */
void Park_Start(u32 *pictures) {
    s32 i, j;

    g_ParkPartModel[0] = 2;
    g_ParkPart = 1;
    g_ParkPartModel[1] = 12;
    g_ParkPartModel[2] = 0;
    g_ParkPartModel[3] = 1;
    Park_PlaceParts();
    g_ParkLastLevel = 99;
    g_ParkNameFrame = -1;
    g_ParkLevel = 0;
    g_ParkTrickLevel = 0;
    g_ParkDone = 0;
    g_ParkTrick = 0;
    g_ParkNameFrames = 60;
    g_ParkShowButtons = 0;
    g_ParkMade = 0;
    g_ParkMissed = 0;
    g_ParkRightInRow = 0;
    g_ParkTurnTimes = 1;
    for (i = 0; i < 19; i++) {
        for (j = 0; j < 10; j++) {
            g_ParkTricks[i][j].done = 0;
        }
    }
    g_ParkScreenKind = 0;
    g_ParkScreenPictures = pictures;
}
#else
INCLUDE_ASM(OVL_ASM_DIR, Park_Start);
#endif

#ifdef NON_MATCHING
/* Show the first trick */
void Park_ShowFirst(void) {
    g_ParkNameFrame = 0;
    g_ParkShowButtons = -1;
}
#else
INCLUDE_ASM(OVL_ASM_DIR, Park_ShowFirst);
#endif

#ifdef NON_MATCHING
s32 Park_GetMade(void) {
    return g_ParkMade;
}
#else
INCLUDE_ASM(OVL_ASM_DIR, Park_GetMade);
#endif

#ifdef NON_MATCHING
s32 Park_GetMissed(void) {
    return g_ParkMissed;
}
#else
INCLUDE_ASM(OVL_ASM_DIR, Park_GetMissed);
#endif

#ifdef NON_MATCHING
/* The grade: 10 at the start, one better every two levels, 0 the best */
s32 Park_GetGrade(void) {
    s32 n = g_ParkLevel - 1;

    n = (n < 0 ? 0 : n) / 2;
    return n < 10 ? 10 - n : 0;
}
#else
INCLUDE_ASM(OVL_ASM_DIR, Park_GetGrade);
#endif

s32 Park_NextTrick(s16 ok, s16 pad);

#ifdef NON_MATCHING
/* Half turns wanted, with the number of times */
static s32 _tm_turn(const TmTrick *w) {
    return w->turn * (w->flip == 0 ? g_ParkTurnTimes : (g_ParkTurnTimes + 1) / 2);
}

/* Is the trick t the wanted one? */
static s32 _tm_right(const TmTrick *w, const ShTrick *t) {
    s32 ok = -1;
    s32 turn, bad;

    if (w->otherStance == -1 && t->fakie == 0) {
        ok = 0;
    }
    if (w->grab1 != -1 && (w->grab1 != t->grab1 || w->grab2 != t->grab2)) {
        ok = 0;
    }
    if (w->turn != 0) {
        turn = _tm_turn(w);
        if (w->otherSide != 0) {
            turn = -turn;
        }
        if (t->fakie == 0) {
            turn = -turn;
        }
        if ((turn > 0 && t->halfTurns < turn) || (turn < 0 && turn < t->halfTurns)) {
            bad = -1;
            if (w->flip != 0 && w->otherSide != -1) { /* with a flip either side will do */
                bad = (t->halfTurns < 0 ? -t->halfTurns : t->halfTurns) < (turn < 0 ? -turn : turn);
            }
            if (bad) {
                ok = 0;
            }
        }
    } else if (w->flip != 0 && t->halfTurns != 0) {
        ok = 0;
    }
    if (w->flip != 0) {
        if ((w->flip > 0 && t->flips < w->flip) || (w->flip < 0 && w->flip < t->flips)) {
            if (w->turn == 0 || t->flips == 0) {
                ok = 0;
            }
        }
    } else if (w->turn != 0 && t->flips != 0) {
        ok = 0;
    }
    return ok;
}
#endif

#ifdef NON_MATCHING
/* The trick t is over (made == -1: landed): -1 if it was the wanted one, else 0 */
s32 Park_CheckTrick(void *unused, ShTrick *t, s32 pad) {
    TmTrick *w = &g_ParkTricks[g_ParkTrickLevel][g_ParkTrick];
    s32 ok = 0;

    if (t != NULL) {
        if (t->made == -1) {
            ok = _tm_right(w, t);
        }
        if (Park_NextTrick(ok, pad) == -1) {
            w->done = -1;
        }
    }
    return ok;
}
#else
INCLUDE_ASM(OVL_ASM_DIR, Park_CheckTrick);
#endif

extern int rand();
void Park_CountTrick(s32 ok, s32 pad);

#ifdef NON_MATCHING
/* Go on to the next trick: in the first level whatever happened, later only after
   the right one. Returns -1 if it did */
s32 Park_NextTrick(s16 ok, s16 pad) {
    s32 was = g_ParkLevel;
    s32 ret = 0;
    s32 n;

    if (ok == -1 || was == 0) {
        ret = -1;
        g_ParkDone++;
        n = was < 19 ? g_ParkLevelTricks[was] : was < 26 ? 7 : was < 41 ? 8 : 10;
        if (g_ParkDone >= n) { /* next level */
            if (g_ParkLevel == 0) {
                RaceClock_Start();
            }
            g_ParkDone = 0;
            g_ParkLevel++;
            if (g_ParkLevel > g_ParkLastLevel) {
                g_ParkLevel = g_ParkLastLevel;
            }
            g_ParkNameFrames = g_ParkLevel < 26 ? 60 : 30;
        }
        if (g_ParkLevel < 19) {
            g_ParkTrickLevel = g_ParkLevel;
            g_ParkTrick = g_ParkDone;
        } else { /* any trick but the same again */
            g_ParkTrickLevel = rand() % 18 + 1;
            do {
                n = rand() % g_ParkLevelTricks[g_ParkTrickLevel];
            } while (n == g_ParkTrick);
            g_ParkTrick = n;
        }
        g_ParkTurnTimes = g_ParkLevel < 17 ? 1 : rand() % 8 + 1;
    }
    Park_CountTrick(ok, pad);
    if (g_ParkLevel == 0) {
        g_ParkShowButtons = -1;
        g_ParkScreenKind = g_ParkTrick != 0;
    } else if (was == 0) {
        g_ParkShowButtons = 0;
        g_ParkScreenKind = 2;
    } else {
        g_ParkScreenKind = 3;
    }
    if (ok == -1) {
        g_ParkRightInRow++;
    } else {
        g_ParkRightInRow = 0;
    }
    return ret;
}
#else
INCLUDE_ASM(OVL_ASM_DIR, Park_NextTrick);
#endif

extern void SoundQueue_AddEffect();

#ifdef NON_MATCHING
/* Count the trick, and show the next one (after a wrong one the buttons) */
void Park_CountTrick(s32 ok, s32 pad) {
    if (ok == -1) {
        g_ParkShowButtons = 0;
        g_ParkNameFrame = 0;
        g_ParkMade++;
        SoundQueue_AddEffect(0x1A, pad);
    } else {
        g_ParkShowButtons = -1;
        g_ParkMissed++;
        if (g_ParkLevel >= 19) {
            g_ParkNameFrame = 0;
        }
        SoundQueue_AddEffect(0x1B, pad);
    }
}
#else
INCLUDE_ASM(OVL_ASM_DIR, Park_CountTrick);
#endif

#include "ovl/shared/Course_Draw__tm.c"

extern void GsSortObject4();
extern void NearModel_Draw();
void Park_DrawObject(SceneObject *obj, DrawTable *ot, s32 shift, u32 *scr, s32 deep, s32 cut, s32 attr);

#ifdef NON_MATCHING
/* Draw the six objects of a piece of a course model, moved back by off. other: it belongs
   to another part than the rider's. near: its triangles are cut at the screen */
void Park_DrawPiece(DrawTable *ot, s32 *off, s32 piece, s32 model, s32 other, s32 near) {
    static const s8 order[6] = {1, 2, 3, 4, 5, 0};
    static const s16 deep[6] = {8, 0x30, 8, 0x18, 8, 0x18};
    s32 *obj = g_ParkCourses[model].parts[piece].objects;
    Coord2 *pos = FROM32(Coord2 *, FROM32(SceneObject *, obj[0])->coord);
    u32 *scr = (u32 *)((u8 *)0x1F800000 + g_ScratchUsed * 4);
    s32 attr = g_CourseFog != 0 ? 8 : 0;
    MATRIX m;
    s32 i;

    pos->coord.t[0] -= off[0];
    pos->coord.t[1] -= off[1];
    pos->coord.t[2] -= off[2];
    pos->flag = 0;
    GsGetLs(pos, &m);
    GsSetLsMatrix(&m);
    if (near != 0) {
        attr |= 0x400;
    }
    for (i = 0; i < 6; i++) {
        Park_DrawObject(FROM32(SceneObject *, obj[order[i]]), ot, 3, scr, deep[i], i != 0 && near != 0, attr);
    }
    pos->coord.t[0] += off[0];
    pos->coord.t[1] += off[1];
    pos->coord.t[2] += off[2];
}
#else
INCLUDE_ASM(OVL_ASM_DIR, Park_DrawPiece);
#endif

#ifdef NON_MATCHING
/* Draw an object, deep entries further back in the list */
void Park_DrawObject(SceneObject *obj, DrawTable *ot, s32 shift, u32 *scr, s32 deep, s32 cut, s32 attr) {
    if (obj == NULL) {
        return;
    }
    obj->attribute = attr;
    ot->org += deep;
    if (cut == 0) {
        GsSortObject4(obj, ot, shift, scr);
    } else if (cut == 1) {
        NearModel_Draw(obj, ot, shift, scr);
    }
    ot->org -= deep;
}
#else
INCLUDE_ASM(OVL_ASM_DIR, Park_DrawObject);
#endif

extern void Speaker_Say();
extern void Trick_KeepLast();
extern void Park_MoveTrail();
s32 Park_ChooseModel(void);
#ifdef PORT
void port_tracks_move(s32 y, s32 z); /* port/tracks.c */
#endif

#ifdef NON_MATCHING
/* The rider has come into the third part: take the first away, put a new one at the
   end, and move him back by one part. On the ground that also counts as a trick not
   done */
void Park_MoveOn(Rider *r) {
    ShTrick *t;
    s32 i, n;

    if (g_ParkPart == 2) {
        for (i = 0; i < 3; i++) {
            g_ParkPartModel[i] = g_ParkPartModel[i + 1];
        }
        g_ParkPartModel[3] = Park_ChooseModel();
        g_ParkPart = 1;
        if (r->now.air != 0) {
            r->inJump = -1;
        } else {
            n = r->trickCount;
            if (n < r->trickMax) {
                t = (ShTrick *)((u8 *)r->tricks + n * TRICK_SIZE);
                r->trickCount = n + 1;
                Trick_Clear(t);
                t->fromX = r->now.pos[0];
                t->fromZ = r->now.pos[2];
                t->made = 0;
                r->jumpPoints = 0;
                r->jumpResult = 0;
                if (r->who <= 0) {
                    Speaker_Say(8);
                    SoundQueue_AddEffect(0x1B, r->sound);
                }
                Park_NextTrick(0, r->sound);
                Speaker_Say(8);
                Trick_KeepLast(r);
            }
        }
        for (i = 0; i < 3; i++) { /* the places on the ground */
            (&r->now)[i].pos[1] -= 0x4CD2;
            (&r->now)[i].pos[2] += 0x83D4;
        }
#ifdef PORT
        port_tracks_move(-0x4CD2, 0x83D4);
#endif
        Park_MoveTrail(r->camera, -1);
    }
    Park_PlaceParts();
}
#else
INCLUDE_ASM(OVL_ASM_DIR, Park_MoveOn);
#endif

void Park_PlacePiece(ParkCourse *m, s32 piece, s32 part);

#ifdef NON_MATCHING
/* Put the models of the four parts where they belong, the rider's part is at 0 */
void Park_PlaceParts(void) {
    s32 i, k;

    for (i = 0; i < 4; i++) {
        for (k = 0; k < 8; k++) {
            Park_PlacePiece(&g_ParkCourses[g_ParkPartModel[i]], k, i - 1);
        }
        if (i == g_ParkPart) {
            Walls_Set(g_ParkCourses[g_ParkPartModel[i]].head, NULL);
        }
    }
}
#else
INCLUDE_ASM(OVL_ASM_DIR, Park_PlaceParts);
#endif

#ifdef NON_MATCHING
/* Move piece of model m by part parts down the hill */
void Park_PlacePiece(ParkCourse *m, s32 piece, s32 part) {
    s32 *at = m->parts[piece].pos;
    Coord2 *pos = &m->coords[piece];

    at[0] = m->corner[piece][0];
    at[1] = m->corner[piece][1] + part * 0x4CD2;
    at[2] = m->corner[piece][2] - part * 0x83D4;
    pos->flag = 0;
    pos->coord.t[0] = at[0];
    pos->coord.t[1] = at[1];
    pos->coord.t[2] = at[2];
}
#else
INCLUDE_ASM(OVL_ASM_DIR, Park_PlacePiece);
#endif

#ifdef NON_MATCHING
/* The model of the next part: in the first level in order, for the eighth trick 3;
   then any of 12 that is not there already */
s32 Park_ChooseModel(void) {
    s32 n, i;

    if (g_ParkLevel == 0 && g_ParkDone < 10) {
        return g_ParkDone == 7 ? 3 : g_ParkPartModel[1] + 2;
    }
    do {
        n = rand() % 12;
        for (i = 0; i < 3 && g_ParkPartModel[i] != n; i++) {
        }
    } while (i < 3);
    return n;
}
#else
INCLUDE_ASM(OVL_ASM_DIR, Park_ChooseModel);
#endif

extern void Hud_DrawTrickName();
void *TrickButtons_Draw(u_long *ot, void *p, s16 level, s16 n, u16 way);

#ifdef NON_MATCHING
/* Show the wanted trick: its name, in the first levels also its buttons. way: the
   rider's stance */
void Park_ShowTrick(DrawTable *w, s32 way) {
    TmTrick *k = &g_ParkTricks[g_ParkTrickLevel][g_ParkTrick];
    ShTrick t;

    if (g_ParkShowButtons == -1 && g_ParkLevel < 19) {
        g_NextPrim = TrickButtons_Draw(w->org + 3, g_NextPrim, g_ParkTrickLevel, g_ParkTrick, way);
    }
    Trick_Clear(&t);
    t.grab1 = k->grab1;
    t.grab2 = k->grab2;
    t.halfTurns = _tm_turn(k);
    t.flips = k->flip;
    t.made = -1;
    t.fakie = k->otherStance != 0 ? 0x28 : 0;
    t.backside = k->otherSide != 0 ? 0x28 : 0;
    t.grabs[0] = k->grab1 != -1 ? 0x28 : 0;
    t.grabs[1] = k->grab2 != -1 ? 0x28 : 0;
    t.spin = (t.halfTurns < 0 ? -t.halfTurns : t.halfTurns) * 40;
    t.flip = (k->flip < 0 ? -k->flip : k->flip) * 40;
    /* in the first levels the name stays */
    Hud_DrawTrickName(w, &t, &g_ParkNameFrame, g_ParkLevel < 19 && g_ParkNameFrame >= g_ParkNameFrames / 2 ? -1 : 0, g_ParkNameFrames);
}
#else
INCLUDE_ASM(OVL_ASM_DIR, Park_ShowTrick);
#endif

#include "ovl/shared/Hud_SetPictures.c"

#include "ovl/shared/Hud_SetPicture.c"

#include "ovl/shared/Hud_AllocPictures.c"

#include "ovl/shared/Hud_FreePictures.c"

#include "ovl/shared/Hud_DrawPlaceLabel.c"

#include "ovl/shared/Hud_DrawSpeedUnit.c"

#include "ovl/shared/Hud_DrawRiderMark.c"

#include "ovl/shared/Hud_DrawScoreLabels.c"

#include "ovl/shared/Hud_DrawBestLabels.c"

#include "ovl/shared/Hud_DrawFakiePicture.c"

#include "ovl/shared/Hud_DrawReplayPicture.c"

#include "ovl/shared/Hud_DrawDemoPicture.c"

#include "ovl/shared/Hud_SetFonts.c"

#include "ovl/shared/Hud_SetDigits.c"

#include "ovl/shared/Hud_SetPlaceDigits.c"

#include "ovl/shared/Font_Add.c"

#include "ovl/shared/Hud_AllocDigits.c"

#include "ovl/shared/Hud_FreeDigits.c"

#include "ovl/shared/Hud_DrawNumber.c"

#include "ovl/shared/Hud_DrawSpeedNumber.c"

#include "ovl/shared/Text_DrawNumber.c"

#include "ovl/shared/Hud_DrawPlaceDigit.c"

extern void *g_DigitSprites;  /* the digits (sprites) */
extern void *g_DigitModes;  /* their pages */
extern void *g_DigitSizes;  /* their sizes */
extern void Draw_AddSprite();
extern void Draw_AddMode();

#ifdef NON_MATCHING
/* Draw val with n digits from (x, y) on; empty places as `pad` (-1: not) */
static void _tm_digits(u32 *ot, SPRT *s, s32 x, s32 y, s32 n, s32 val, s32 pad, s32 adv) {
    s32 digit[6];
    s32 i = 0;
    u8 u;

    if (val < 0) {
        val = -val;
    }
    do {
        digit[i++] = val % 10;
        val /= 10;
    } while (val > 0 && i < n);
    while (i < n) {
        digit[i++] = pad;
    }
    s->x0 = x;
    s->y0 = y;
    for (i = n - 1; i >= 0; i--) {
        if (digit[i] >= 0) {
            u = s->u0;
            s->u0 = u + s->w * digit[i];
            Draw_AddSprite(ot, s);
            s->u0 = u;
        }
        s->x0 += adv;
    }
}
#endif

#ifdef NON_MATCHING
/* Draw a time (ms) as minutes:seconds.thousandths */
void Park_DrawTime(DrawTable *w, s32 x, s32 y, u32 ms) {
    u32 *ot = w->org + 3;
    SPRT *s = (SPRT *)g_DigitSprites;
    s32 adv = *(s16 *)g_DigitSizes;
    s32 u = s->u0;
    s32 marks = u + s->w * 10; /* the colon and the point follow the digits */
    s32 min = ms / 60000 % 1000;

    y -= 4;
    s->r0 = 0x60;
    s->g0 = 0x80;
    s->b0 = 0x60;
    if (min >= 100) {
        _tm_digits(ot, s, x, y, 1, min / 100, -1, adv);
        x += adv;
    }
    if (min >= 10) {
        _tm_digits(ot, s, x, y, 1, min / 10 % 10, -1, adv);
        x += adv;
    }
    _tm_digits(ot, s, x, y, 1, min % 10, -1, adv);
    x += adv;
    s->u0 = marks;
    _tm_digits(ot, s, x, y, 1, 0, -1, adv);
    x += adv;
    s->u0 = u;
    _tm_digits(ot, s, x, y, 2, ms / 1000 % 60, 0, adv);
    x += adv * 2;
    s->u0 = marks;
    _tm_digits(ot, s, x, y, 1, 1, -1, adv);
    x += adv;
    s->u0 = u;
    _tm_digits(ot, s, x, y, 3, ms % 1000, 0, adv);
    Draw_AddMode(ot, g_DigitModes);
    s->r0 = s->g0 = s->b0 = 0x80;
}
#else
INCLUDE_ASM(OVL_ASM_DIR, Park_DrawTime);
#endif

#include "ovl/shared/Text_DrawTime.c"

#include "ovl/shared/Hud_DrawPoints.c"

#include "ovl/shared/Hud_DrawBest.c"

#include "ovl/shared/Hud_DrawFallCount.c"

#ifdef NON_MATCHING
/* The panel: the time, tricks made (green), missed (red) */
void Park_DrawPanel(DrawTable *w, s32 x, s32 y, s32 ms, s32 made, s32 missed) {
    u32 *ot = w->org + 3;
    SPRT *s = (SPRT *)g_DigitSprites;
    s32 adv = ((s16 *)g_DigitSizes)[0];
    s32 h = ((s16 *)g_DigitSizes)[1];

    Park_DrawTime(w, x, y, ms);
    s->r0 = 0x40;
    s->g0 = 0x80;
    s->b0 = 0x80;
    _tm_digits(ot, s, x + adv * 3, y + 0xD, 5, made, -1, adv);
    s->r0 = 0x80;
    s->g0 = 0x40;
    s->b0 = 0x40;
    _tm_digits(ot, s, x + adv * 3, y + 0xE + h, 5, missed, -1, adv);
}
#else
INCLUDE_ASM(OVL_ASM_DIR, Park_DrawPanel);
#endif

#include "ovl/shared/BigText_DrawInGrid.c"

#include "ovl/shared/BigText_DrawLetters.c"

#include "ovl/shared/BigText_DrawLetter.c"

#include "ovl/shared/Sky_Create.c"

#include "ovl/shared/Sky_Draw.c"

#include "ovl/shared/Sky_Free.c"

#include "ovl/shared/Snowfall_Create.c"

#include "ovl/shared/Snowfall_Draw.c"

#include "ovl/shared/Snowfall_Free.c"

#include "ovl/shared/SnowSpray_Create.c"

#include "ovl/shared/SnowSpray_Add.c"

#include "ovl/shared/SnowSpray_Draw.c"

#include "ovl/shared/SnowSpray_Clear.c"

#include "ovl/shared/SnowSpray_Free.c"

#include "ovl/shared/StartSign_Draw.c"

#include "ovl/shared/StartSign_DrawTurned.c"

#include "ovl/shared/StartSign_DrawPieces.c"

#include "ovl/shared/CourseSign_Draw.c"

#include "ovl/shared/JumpPoints_Draw.c"

#include "ovl/shared/Draw_TurnedCell.c"

#include "ovl/shared/JumpPoints_DrawNumber.c"

#include "ovl/shared/JumpPoints_DrawScaled.c"

#include "ovl/shared/JumpPoints_DrawGrowing.c"

#include "ovl/shared/BigWords_Draw.c"

#include "ovl/shared/BigWords_DrawCell.c"

#include "ovl/shared/Checkpoint_Draw.c"

#include "ovl/shared/Checkpoint_DrawGap.c"

#include "ovl/shared/Course_Progress.c"

#include "ovl/shared/Course_Progress5.c"

#include "ovl/shared/Course_Progress6.c"

#include "ovl/shared/Course_Progress8.c"

#include "ovl/shared/Course_Progress9.c"

#include "ovl/shared/BoardSound_Start.c"

#include "ovl/shared/BoardSound_Stop.c"

#include "ovl/shared/BoardSound_Update.c"

#include "ovl/shared/FadeSound_Start.c"

#include "ovl/shared/FadeSound_Update.c"

#include "ovl/shared/FadeSound_Stop.c"

#include "ovl/shared/RacePads_SetLayout.c"

#include "ovl/shared/Track_Set.c"

#include "ovl/shared/Computer_PressButtons.c"

#include "ovl/shared/Track_Point.c"

#include "ovl/shared/Track_Direction.c"

#include "ovl/shared/Waterfall_Draw.c"

#include "ovl/shared/Waterfall_SetUp.c"

#include "ovl/shared/Course_Mirror.c"

#include "ovl/shared/Model_Mirror.c"

#include "ovl/shared/Course_MirrorPieces.c"

#include "ovl/shared/Course_MirrorWalls.c"

#include "ovl/shared/Scenery_ScrollStrip.c"

#include "ovl/shared/StartLights_Save.c"

#include "ovl/shared/StartLights_ShowReady.c"

#include "ovl/shared/StartLights_ShowGo.c"

#include "ovl/shared/Flyer_SetUp.c"

#include "ovl/shared/Flyer_Draw.c"

#include "ovl/shared/Scenery_ScrollDown.c"

#include "ovl/shared/Scenery_ScrollLeft.c"

#include "ovl/shared/Scenery_NextPicture.c"

#include "ovl/shared/TrackCamera_Start.c"

#include "ovl/shared/TrackCamera_Move2.c"

/* The buttons of the wanted trick: 0 to 9 pictures, then the words + / TO 3D SPIN
   FLIP */
extern s16 g_TrickButtons[][10][11];
extern s16 g_TrickButtonCount[][10];   /* how many */
s32 TrickButtons_Width(s16 sign);
void *TrickButtons_DrawButton(u_long *ot, void *p, s16 sign, s16 x, u16 way);
void *TrickButtons_DrawWord(u_long *ot, void *p, s16 sign, s16 x);
void *TrickButtons_DrawBar(u_long *ot, void *p, s16 w);

#ifdef NON_MATCHING
/* Show them in the middle of a bar */
void *TrickButtons_Draw(u_long *ot, void *p, s16 level, s16 n, u16 way) {
    s16 *sign = g_TrickButtons[level][n];
    s32 count = g_TrickButtonCount[level][n];
    s32 w = 0;
    s32 i, x;

    for (i = 0; i < count; i++) {
        w += TrickButtons_Width(sign[i]);
    }
    x = (0x140 - w) / 2;
    if ((level == 4 && n == 3) || (level == 18 && n == 6)) { /* the same for both stances */
        way = 0;
    }
    w = 0;
    for (i = 0; i < count; i++) {
        if (sign[i] < 10) {
            p = TrickButtons_DrawButton(ot, p, sign[i], x + w, way);
        } else {
            p = TrickButtons_DrawWord(ot, p, sign[i], x + w);
        }
        w += TrickButtons_Width(sign[i]);
    }
    return TrickButtons_DrawBar(ot, p, w);
}
#else
INCLUDE_ASM(OVL_ASM_DIR, TrickButtons_Draw);
#endif

extern s16 g_ParkScreenFrames;         /* frames a picture has been shown */
extern s16 g_ParkScreenSwapA, g_ParkScreenSwapB; /* which of two */

#ifdef NON_MATCHING
/* The pictures on the screens beside the course, a new one every 11 frames. kind: 0
   to 2 two in turn, 3 any but `not` (0 to 3), else image. set: offsets (words) and
   the pictures */
void ParkScreens_Update(s32 kind, u32 *set, u32 *image, s32 not) {
    static const u8 any[4] = {2, 3, 4, 6};
    RECT area;
    s32 n = 0;

    area.x = 0x2C0;
    area.y = 0x1E0;
    area.w = 0x40;
    area.h = 0x20;
    if (g_ParkScreenFrames >= 11) {
        g_ParkScreenFrames = 0;
    }
    if (g_ParkScreenFrames == 0) {
        switch (kind) {
        case 0:
        case 1:
            g_ParkScreenSwapA = (g_ParkScreenSwapA + 1) % 2;
            n = g_ParkScreenSwapA != 0 ? 1 : 5 + kind;
            break;
        case 2:
            g_ParkScreenSwapB = (g_ParkScreenSwapB + 1) % 2;
            n = g_ParkScreenSwapB != 0 ? 2 : 5;
            break;
        case 3:
            do {
                n = rand() % 4;
            } while (n == not);
            n = any[n];
            break;
        }
        if (kind >= 0 && kind <= 3) {
            image = set + set[n];
        }
        LoadImage(&area, (u_long *)(image + 16));
    }
    g_ParkScreenFrames++;
}
#else
INCLUDE_ASM(OVL_ASM_DIR, ParkScreens_Update);
#endif

#ifdef NON_MATCHING
/* The width of a sign */
s32 TrickButtons_Width(s16 sign) {
    return sign < 10 ? 0x10 : sign < 12 ? 0x18 : sign < 14 ? 0x20 : 0x28;
}
#else
INCLUDE_ASM(OVL_ASM_DIR, TrickButtons_Width);
#endif

extern s16 g_LastButtonSign;         /* the last sign 8 or 9 */
extern s16 g_ButtonSignPicture;         /* which of its two pictures */
extern s32 GetGraphType();

#ifdef NON_MATCHING
/* Draw a button. 2 and 3, 8 and 9 change places with the stance; 8 and 9 have two
   pictures each */
void *TrickButtons_DrawButton(u_long *ot, void *p, s16 sign, s16 x, u16 way) {
    static const u8 cell[8] = {6, 7, 4, 5, 2, 3, 0, 1};
    SPRT *s = p;
    DR_TPAGE *d = (DR_TPAGE *)(s + 1);
    s32 n = 0;

    if (sign == 2 || sign == 3) {
        n = cell[way != 0 ? sign ^ 1 : sign];
    } else if (sign >= 0 && sign < 8) {
        n = cell[sign];
    } else if (sign == 8 || sign == 9) {
        if (g_LastButtonSign != sign) {
            g_ButtonSignPicture = rand() % 2;
        }
        g_LastButtonSign = sign;
        if ((sign == 8) == (way != 0)) {
            n = g_ButtonSignPicture != 0 ? 11 : 8;
        } else {
            n = g_ButtonSignPicture != 0 ? 10 : 9;
        }
    }
    setlen(s, 4);
    setcode(s, 0x64);
    s->r0 = s->g0 = s->b0 = 0x80;
    if (sign == 4 || sign == 5) {
        s->g0 = s->b0 = 0x30;
    } else if (sign == 6 || sign == 7) {
        s->r0 = s->g0 = 0x30;
    }
    s->clut = GetClut(0x320 + n * 0x10, 0x1D2);
    s->x0 = x - 0xA0;
    s->y0 = 0x38;
    s->u0 = n * 0x10;
    s->v0 = 0x10;
    s->w = 0x10;
    s->h = 0xC;
    addPrim(ot, s);
    setlen(d, 1);
    if (GetGraphType() == 1 || GetGraphType() == 2) {
        d->code[0] = 0xE1001000 | (GetTPage(0, 0, 0x140, 0) & 0x27FF);
    } else {
        d->code[0] = 0xE1000400 | (GetTPage(0, 0, 0x140, 0) & 0x9FF);
    }
    addPrim(ot, d);
    return d + 1;
}
#else
INCLUDE_ASM(OVL_ASM_DIR, TrickButtons_DrawButton);
#endif

void *SmallText_Draw(u_long *ot, void *p, char *text, u16 x, u16 y);

#ifdef NON_MATCHING
/* Write one of the words */
void *TrickButtons_DrawWord(u_long *ot, void *p, s16 sign, s16 x) {
    static char *const word[6] = {" + ", " / ", " TO ", " 3D ", " SPIN ", " FLIP "};

    if (sign < 10 || sign >= 16) {
        return p;
    }
    return SmallText_Draw(ot, p, word[sign - 10], x, 0xB0);
}
#else
INCLUDE_ASM(OVL_ASM_DIR, TrickButtons_DrawWord);
#endif

#ifdef NON_MATCHING
/* The see-through bar behind them */
void *TrickButtons_DrawBar(u_long *ot, void *p, s16 w) {
    POLY_F4 *q = p;
    s32 x = (0x140 - w) / 2;

    setlen(q, 5);
    setcode(q, 0x2A);
    q->r0 = 0x80;
    q->g0 = 0xC0;
    q->b0 = 0x80;
    q->x0 = q->x2 = x - 0xA4;
    q->x1 = q->x3 = x + w - 0x9C;
    q->y0 = q->y1 = 0x36;
    q->y2 = q->y3 = 0x46;
    addPrim(ot, q);
    return q + 1;
}
#else
INCLUDE_ASM(OVL_ASM_DIR, TrickButtons_DrawBar);
#endif

#include "ovl/shared/SmallText_Draw.c"

#include "ovl/shared/EndMenu_Draw__tm.c"

#include "ovl/shared/Ranking_Run.c"

#include "ovl/shared/Ranking_Draw.c"

#include "ovl/shared/ParkRecords_DrawTable.c"

#include "ovl/shared/ParkRecords_DrawRow.c"

#include "ovl/shared/ParkRecords_DrawTime.c"

#include "ovl/shared/ParkRecords_DrawGrade.c"

#include "ovl/shared/ParkRecords_DrawTrickCounts.c"

typedef struct {
    u8 name[4];
    u16 grade, made, missed;
    s16 pad;
    u32 time;
} TmRecord;
extern s32 g_SaveNeeded;         /* something to save */
extern char g_ParkNameEntryFile[];
extern void Music_Play();
extern void Music_Stop();
extern void Sound_PlayPhraseOn();
extern s32 File_Load();
extern s32 Heap_Free(void *ptr);
extern void RunName_Enter();
extern void Ranking_Run(s32 mark);
extern s32 AfterRun_Menu2();
s32 Park_FindPlace(TmRecord *list, s32 grade, s32 made, u32 time);

#ifdef NON_MATCHING
/* The contest is over: put it in the ranking and let the player write the name, or
   show the ranking; then the menu, whose choice is returned */
s32 Park_Finish(s32 grade, s32 made, s32 missed, s32 time) {
    TmRecord *list = (TmRecord *)g_SetupBlock.parkRec;
    s32 rank = Park_FindPlace(list, grade, made, time);
    void *pictures;
    TmRecord *e;
    s32 i, ret;

    if (rank >= 0) {
        g_SaveNeeded = 1;
        for (i = 2; i > rank; i--) {
            list[i] = list[i - 1];
        }
        e = &list[rank];
        e->grade = grade;
        e->made = made;
        e->missed = missed;
        e->time = time;
        for (i = 0; i < 4; i++) {
            e->name[i] = '@';
        }
        File_Load(g_ParkNameEntryFile, &pictures, 0);
        Music_Play(0x12, 2);
        Sound_PlayPhraseOn(0x20000, 0x19);
        RunName_Enter(pictures, e, rank);
        Heap_Free(pictures);
    } else {
        Music_Play(0x12, 2);
        Ranking_Run(-1);
    }
    if (grade == 0 && !(g_Setup->ridersOpen & 0x20)) { /* the best grade for the first time */
        g_Setup->ridersOpen |= 0x20;
        g_SaveNeeded = 1;
    }
    ret = AfterRun_Menu2(rank, grade, made, missed, time);
    Music_Stop();
    return ret;
}
#else
INCLUDE_ASM(OVL_ASM_DIR, Park_Finish);
#endif

#ifdef NON_MATCHING
/* The place in the ranking (0 to 2), -1 none: the better grade, then more tricks
   made, then the shorter time */
s32 Park_FindPlace(TmRecord *list, s32 grade, s32 made, u32 time) {
    s32 i;

    for (i = 0; i < 3; i++) {
        TmRecord *e = &list[i];

        if (grade < e->grade || (grade == e->grade && (made > e->made || (made == e->made && time < e->time)))) {
            return i;
        }
    }
    return -1;
}
#else
INCLUDE_ASM(OVL_ASM_DIR, Park_FindPlace);
#endif

#include "ovl/shared/RunName_Enter.c"

#include "ovl/shared/NameEntry_DrawCell2.c"

#include "ovl/shared/AfterRun_Menu2.c"

#include "ovl/shared/AfterRun_Draw2__tm.c"

typedef struct { s32 x0, y0, x1, y1, x2, y2; } TmBar;
extern TmBar g_GradeBar;       /* the bar: its thin end, its thick end's corners */
extern TexCell g_GradeBarMark;
extern RECT g_GradeBarFont;        /* letters */
extern char g_StoolieText[];      /* the words at its ends */
extern char g_CoolBoarderText[];
extern void *Draw_Text();

#ifdef NON_MATCHING
/* The bar of the grade, filled up to fill (0 to 255), moved right by x */
void *Park_DrawGradeBar(u_long *ot, void *p, s32 x, s32 fill) {
    TmBar b = g_GradeBar;
    TexCell mark = g_GradeBarMark;
    RECT font = g_GradeBarFont;
    RgbBytes rgb = g_ParkAfterRunColour;
    POLY_F3 *f3;
    POLY_F4 *f4;
    POLY_G3 *g3;

#define BAR_X(t) (b.x0 + (b.x1 - b.x0) * (t) / 287 + x)
#define BAR_Y(t) (b.y0 + (b.y1 - b.y0) * (t) / 287)
    p = Draw_Sprite(ot, p, BAR_X(fill + 0x20) - ((s16)mark.w / 2 + 6), BAR_Y(fill + 0x20) - ((s16)mark.h + 2),
                      &mark, 0x80);
    f3 = Draw_TexturePage(ot, p, mark.tpage);
    setlen(f3, 4);
    setcode(f3, 0x20);
    f3->r0 = 0xC0;
    f3->g0 = f3->b0 = 0;
    f3->x0 = BAR_X(fill + 0x20) - 6;
    f3->y0 = BAR_Y(fill + 0x20) - 2;
    f3->x1 = BAR_X(fill);
    f3->y1 = BAR_Y(fill);
    f3->x2 = f3->x1 - 0xC;
    f3->y2 = f3->y1 - 5;
    addPrim(ot, f3);
    f4 = (POLY_F4 *)(f3 + 1);
    setlen(f4, 5);
    setcode(f4, 0x28);
    f4->r0 = 0xC0;
    f4->g0 = f4->b0 = 0;
    f4->x0 = b.x0 + x - 3;
    f4->y0 = b.y0 - 2;
    f4->x1 = b.x0 + x - 8;
    f4->y1 = b.y0 - 4;
    f4->x2 = BAR_X(fill + 0x18) - 4;
    f4->y2 = BAR_Y(fill + 0x18) - 1;
    f4->x3 = BAR_X(fill + 0x18) - 8;
    f4->y3 = BAR_Y(fill + 0x18) - 4;
    addPrim(ot, f4);
    g3 = (POLY_G3 *)(f4 + 1);
    setlen(g3, 6);
    setcode(g3, 0x30);
    g3->r0 = g3->g0 = g3->b0 = 0xA8;
    g3->r1 = g3->g1 = g3->b1 = 0xA8;
    g3->r2 = g3->g2 = g3->b2 = 0x60;
    g3->x0 = b.x0 + x;
    g3->y0 = b.y0;
    g3->x1 = b.x1 + x;
    g3->y1 = b.y1;
    g3->x2 = b.x2 + x;
    g3->y2 = b.y2;
    addPrim(ot, g3);
    f4 = (POLY_F4 *)(g3 + 1);
    setlen(f4, 5);
    setcode(f4, 0x28);
    f4->r0 = f4->g0 = f4->b0 = 0xE0;
    f4->x0 = b.x0 + x;
    f4->y0 = b.y0;
    f4->x1 = b.x1 + x;
    f4->y1 = b.y1;
    f4->x2 = b.x0 + x - 0xC;
    f4->y2 = b.y0 - 5;
    f4->x3 = b.x1 + x - 0xC;
    f4->y3 = b.y1 - 5;
    addPrim(ot, f4);
    p = Draw_Text(ot, f4 + 1, &font, 0x7330, x + 0xA0, 0x72, g_StoolieText, &rgb, 0);
    return Draw_Text(ot, p, &font, 0x7330, x + 0x30, 0xD2, g_CoolBoarderText, &rgb, 0);
#undef BAR_X
#undef BAR_Y
}
#else
INCLUDE_ASM(OVL_ASM_DIR, Park_DrawGradeBar);
#endif

#include "ovl/shared/Records_DrawArrows.c"

#include "ovl/shared/Vector_FromAngles.c"

#include "ovl/shared/Vector_ToAngles.c"

#include "ovl/shared/Replay_Pack.c"

#include "ovl/shared/Pack_Open.c"

#include "ovl/shared/Replay_Unpack.c"

#include "ovl/shared/NearModel_Draw.c"

#include "ovl/shared/NearModel_ClipCode.c"

#include "ovl/shared/NearModel_IsSmall.c"

#include "ovl/shared/NearModel_DrawTF3L.c"

#include "ovl/shared/NearModel_DrawTG3L.c"

#include "ovl/shared/NearModel_DrawNG3.c"

#include "ovl/shared/NearModel_DrawTNG3.c"

#include "ovl/shared/NearModel_DrawTNF3.c"

#include "ovl/shared/NearModel_SetClip.c"

#include "ovl/shared/NearModel_SetNearest.c"

#include "ovl/shared/NearModel_SetFar.c"

#include "ovl/shared/Vector_Length.c"

#include "ovl/shared/Vector_LengthRounded.c"

#include "ovl/shared/Vector_Between.c"

#include "ovl/shared/Line_CrossPlane.c"

#include "ovl/shared/Text_FromNumber.c"

#include "ovl/shared/Text_SetPage.c"

#include "ovl/shared/Text_DrawLetters.c"

#include "ovl/shared/Text_Draw.c"

#include "ovl/shared/Text_DrawInGrid.c"

#include "ovl/shared/Font_ClearAll.c"

#include "ovl/shared/Font_AddTim.c"

#include "ovl/shared/Font_SetColor.c"

#include "ovl/shared/Font_SetColorMode.c"

#include "ovl/shared/World_TurnBackLong.c"

#include "ovl/shared/World_TurnBack.c"

#include "ovl/shared/World_Turn.c"

#include "ovl/shared/World_SetTurn.c"

#include "ovl/shared/RacePads_SetButtons.c"

#include "ovl/shared/Model_SetUpPackets.c"

#include "ovl/shared/Draw_AddSprite.c"

#include "ovl/shared/Draw_AddMode.c"

#include "ovl/shared/Image_LoadSprite.c"

#include "ovl/shared/Parts_Init.c"

#include "ovl/shared/Anim_SetLights.c"

#include "ovl/shared/Anim_PlayFrame.c"

#include "ovl/shared/Anim_DoKey.c"

#include "ovl/shared/Parts_Find.c"

#include "ovl/shared/Parts_FindListed.c"

#include "ovl/shared/Parts_Take.c"

#include "ovl/shared/Parts_Release.c"

#include "ovl/shared/Parts_Swap.c"

#include "ovl/shared/Anim_Relocate.c"

#include "ovl/shared/Anim_PlayFrameBack.c"

#include "ovl/shared/Anim_DoKeyBack.c"
