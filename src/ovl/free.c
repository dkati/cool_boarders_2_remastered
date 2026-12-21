#define OVL_FREE
#include "ovl/shared.h"
#define OVL_ASM_DIR "asm/ovl/free/nonmatchings/free"

extern void State_FreeFiles(u32 *h);
#ifdef NON_MATCHING
#define RACE_ENTRY ovl_free_entry
#include "ovl/shared/race_entry.inc"
#undef RACE_ENTRY
#else
INCLUDE_ASM(OVL_ASM_DIR, ovl_free_entry);
#endif

#include "ovl/shared/State_FreeFiles.c"

#include "ovl/shared/Race_SetUp.c"

#include "ovl/shared/Race_Alloc.c"

#include "ovl/shared/Race_Free.c"

#include "ovl/shared/Race_StartFrame.c"

#include "ovl/shared/TimeLimit_Change.c"

#include "ovl/shared/RaceClock_Start.c"

#include "ovl/shared/RaceClock_Step.c"

#include "ovl/shared/Race_SetFrameRate.c"

#include "ovl/shared/Screen_Fade.c"

#include "ovl/shared/Screen_FadeLate.c"

#include "ovl/shared/Screen_SetLayout.c"

#ifdef PORT
extern s32 g_GoalTimes[];
#include "ovl/shared/endless.h"
#include "ovl/shared/challenges.h"
#endif
#include "ovl/shared/Race_Loop.c"

#include "ovl/shared/Race_DrawFrame.c"

#include "ovl/shared/Rider_DrawView.c"

#include "ovl/shared/Screen_DrawBox.c"

#include "ovl/shared/Course_HidesSky.c"

#include "ovl/shared/Course_Draw.c"

#include "ovl/shared/Course_DrawPiece.c"

#include "ovl/shared/Rider_Draw.c"

#include "ovl/shared/Scenery_Move.c"

#include "ovl/shared/Flyer_Update.c"

#include "ovl/shared/Course_IsInFront.c"

#include "ovl/shared/Rider_RefreshParts.c"

#include "ovl/shared/Rider_UpdateBoardSound.c"

#include "ovl/shared/Hud_Draw.c"

#include "ovl/shared/Hud_DrawSigns__free.c"

#include "ovl/shared/Race_SetPlaces.c"

#include "ovl/shared/Race_BumpRiders.c"

#include "ovl/shared/Race_MeasureSpeeds.c"

#include "ovl/shared/Race_TotalPoints.c"

#include "ovl/shared/Rider_Restart.c"

#include "ovl/shared/Figure_PlaceAt.c"

#include "ovl/shared/Rider_PassCheckpoint2.c"

extern s32 g_GoalTimes[]; /* time to beat per course */
extern s32 Records_FindTimePlace();
extern s32 Records_FindPointsPlace();
extern void Speaker_Say(); /* start a tune */

#ifdef NON_MATCHING
/* The tune at the finish of a free ride: one if the run gets into any of the
   course's three lists (time, trick points, total points), another if not.
   The total is the trick points plus 2500, 1 for each 20 units of time under
   the time to beat, and 500 without a fall or -10 for each. */
void Run_PlayTune(Rider *r) {
    CourseRecords *rec = &g_SetupBlock.courseRec[g_Race->course];
    ShTrick *track = r->tricks;
    s32 time = r->record.splits[3];
    s32 falls = r->record.falls;
    s32 tricks = 0;
    s32 total, i;

    for (i = 0; i < 6; i++) {
        tricks += track[i].total;
    }
    total = tricks + 2500 + (g_GoalTimes[g_Race->course] - time) / 20;
    total += falls != 0 ? -falls * 10 : 500;
    if (total < 0) {
        total = 0;
    }
    if (Records_FindTimePlace(rec->table[0], time) < 0 && Records_FindPointsPlace(rec->table[1], tricks) < 0 &&
        Records_FindPointsPlace(rec->table[2], total) < 0) {
        Speaker_Say(0x15);
    } else {
        Speaker_Say(0x16);
    }
}
#else
INCLUDE_ASM(OVL_ASM_DIR, Run_PlayTune);
#endif

#include "ovl/shared/Run_Finished__omt.c"

#include "ovl/shared/Run_NotFinished__bp.c"

#include "ovl/shared/RaceSound_Pause.c"

#include "ovl/shared/RaceSound_Resume.c"

#include "ovl/shared/Rider_SetName.c"

#include "ovl/shared/Camera_Clear.c"

#include "ovl/shared/Camera_NextView.c"

#include "ovl/shared/Camera_SetView.c"

#include "ovl/shared/Camera_AddPoint.c"

#include "ovl/shared/Camera_Smooth.c"

#include "ovl/shared/Camera_FollowClose.c"

#include "ovl/shared/Camera_FollowFar.c"

#include "ovl/shared/Camera_FollowSteering.c"

#include "ovl/shared/Camera_SetOffset.c"

#include "ovl/shared/Camera_SetOffsetCopy.c"

#include "ovl/shared/Camera_LookAt.c"

#include "ovl/shared/Camera_LookDown.c"

#include "ovl/shared/Camera_MoveAtStart.c"

#include "ovl/shared/Camera_Move.c"

#include "ovl/shared/Rider_AddGravity.c"

#include "ovl/shared/Rider_LimitSpeed__free.c"

#include "ovl/shared/Rider_TurnSpeed.c"

#include "ovl/shared/Rider_GetSlope.c"

#include "ovl/shared/Rider_JumpUp.c"

#include "ovl/shared/Rider_Push.c"

#include "ovl/shared/Rider_PushCopy.c"

#include "ovl/shared/Race_Run.c"

#include "ovl/shared/Race_Start2.c"

#include "ovl/shared/Course_Load.c"

#include "ovl/shared/Course_AllocParts.c"

#include "ovl/shared/Course_FreePartsAndCopies.c"

#include "ovl/shared/Race_ClearFlags.c"

#include "ovl/shared/Lights_Set.c"

#include "ovl/shared/DrawTable_Init.c"

#include "ovl/shared/Camera_Init.c"

#include "ovl/shared/Course_SetUpParts.c"

#include "ovl/shared/Rider_PutAtStart.c"

#include "ovl/shared/Rider_FillStart2.c"

#include "ovl/shared/Rider_ClearState.c"

#include "ovl/shared/Rider_Init.c"

#include "ovl/shared/Figure_Init__free.c"

#include "ovl/shared/Figure_Start.c"

#include "ovl/shared/Figure_TakeRoot.c"

#include "ovl/shared/Figure_InitRider.c"

#ifdef NON_MATCHING
/* Multiply all colours of a model part by scale / 4096. The part has a list of
   groups of polygons (count first) as offsets from its base. Each group starts
   with its kind (bits 16-19) and number of polygons; a polygon has two packets,
   one for each of the two frames, then data for the transformation. */
void Model_ScaleColours(u8 *part, s32 scale) {
    static const struct {
        u8 packet;  /* size of a packet */
        u8 size;    /* size of a polygon */
        u8 colours; /* 1 for the whole polygon or 1 for each corner */
        u8 step;    /* between colours */
    } kinds[16] = {
        {0x20, 0x58, 1, 0}, {0x28, 0x70, 1, 0}, {0x28, 0x68, 3, 12}, {0x34, 0x88, 4, 12},
        {0x14, 0x40, 1, 0}, {0x18, 0x50, 1, 0}, {0x1C, 0x50, 3, 8},  {0x24, 0x68, 4, 8},
        {0x20, 0x4C, 1, 0}, {0x28, 0x60, 1, 0}, {0x28, 0x5C, 3, 12}, {0x34, 0x78, 4, 12},
        {0x14, 0x34, 1, 0}, {0x18, 0x40, 1, 0}, {0x1C, 0x44, 3, 8},  {0x24, 0x58, 4, 8},
    };
    s32 *list = FROM32(s32 *, *(s32 *)(part + 0xC));
    s32 groups = *list++;
    s32 n, f, c, i;
    u32 kind;
    u8 *p, *rgb;

    while (groups-- != 0) {
        p = FROM32(u8 *, *(s32 *)(part + 8)) + *list++;
        kind = *(u32 *)p >> 16 & 0xF;
        n = *(u32 *)p & 0xFFFF;
        for (p += 4; n > 0; n--, p += kinds[kind].size) {
            for (f = 0; f < 2; f++) {
                for (c = 0; c < kinds[kind].colours; c++) {
                    rgb = p + f * kinds[kind].packet + 4 + c * kinds[kind].step;
                    for (i = 0; i < 3; i++) {
                        rgb[i] = rgb[i] * scale / 4096;
                    }
                }
            }
        }
    }
}
#else
INCLUDE_ASM(OVL_ASM_DIR, Model_ScaleColours);
#endif

#include "ovl/shared/Rider_MirrorPictures.c"

#include "ovl/shared/RaceSound_Load.c"

#include "ovl/shared/RaceSound_LoadFiles.c"

#include "ovl/shared/Figure_Play.c"

void Race_ClearSpare(s32 demo) {
}

#include "ovl/shared/Board_SetSpeeds.c"

#include "ovl/shared/Rider_Move.c"

#include "ovl/shared/Rider_SaveState.c"

#include "ovl/shared/Rider_LoadState.c"

#include "ovl/shared/Rider_SetMatrices.c"

#include "ovl/shared/Rider_PutOnGround.c"

#include "ovl/shared/Voices_AreSilent.c"

#include "ovl/shared/Speaker_Say.c"

#include "ovl/shared/Rider_Cry.c"

#include "ovl/shared/Trick_CountPoints.c"

#include "ovl/shared/Trick_LosePoints.c"

#include "ovl/shared/Trick_AddUp.c"

#include "ovl/shared/Trick_ReadButtons.c"

#include "ovl/shared/Rider_WindSpins.c"

#include "ovl/shared/Rider_WindSpin.c"

#include "ovl/shared/Camera_ClearSlopes.c"

#include "ovl/shared/Shadow_Init.c"

#include "ovl/shared/Rider_DrawSpeed.c"

#include "ovl/shared/Hud_DrawTimeLeft.c"

#include "ovl/shared/Hud_DrawReplaySign.c"

#include "ovl/shared/Hud_DrawFakieSign.c"

#include "ovl/shared/Shadow_Draw.c"

#include "ovl/shared/Rider_DrawArrow.c"

#include "ovl/shared/Hud_DrawJumpPoints.c"

#include "ovl/shared/Hud_DrawTrickDebug.c"

#include "ovl/shared/Hud_DrawTrickName.c"

#include "ovl/shared/Trick_GetName.c"

#include "ovl/shared/Hud_DrawStartSign.c"

#include "ovl/shared/Hud_DrawBigWords.c"

#include "ovl/shared/Hud_DrawCheckpoint.c"

#include "ovl/shared/Hud_DrawEndMenu.c"

#include "ovl/shared/Hud_DrawCourseSign.c"

#include "ovl/shared/Hud_DrawPlace.c"

#include "ovl/shared/Rider_IsOnScreen.c"

#include "ovl/shared/Hud_BlinkRiderMark.c"

#include "ovl/shared/Hud_DrawScore.c"

#include "ovl/shared/Hud_DrawFalls.c"

#include "ovl/shared/Hud_DrawTurns.c"

#include "ovl/shared/Rails_SetUp.c"

#include "ovl/shared/Rider_Grind.c"

#include "ovl/shared/Rail_FindPart.c"

#include "ovl/shared/Rider_MoveOnGround.c"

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

#include "ovl/shared/Rider_CheckGround.c"

#include "ovl/shared/Rail_PointBeside.c"

#include "ovl/shared/Rail_Slide.c"

#include "ovl/shared/Walls_Set.c"

#include "ovl/shared/Walls_Init.c"

#include "ovl/shared/Rider_HitWalls.c"

#include "ovl/shared/Rider_CrossLines.c"

#include "ovl/shared/Rider_HitPost.c"

#include "ovl/shared/Walls_ClearSeenPosts.c"

#include "ovl/shared/Line_CrossLine.c"

#include "ovl/shared/Lines_Cross.c"

#include "ovl/shared/Lines_Cross16.c"

#include "ovl/shared/Rider_Bounce__comb.c"

#include "ovl/shared/Rider_SlideAlong__comb.c"

#include "ovl/shared/Race_ShowStart.c"

#include "ovl/shared/Rider_SetPose.c"

#include "ovl/shared/Rider_PoseAtFinish.c"

#include "ovl/shared/Rider_PoseAtEnd.c"

#include "ovl/shared/TextMenu_Reset.c"

#include "ovl/shared/TextMenu_DrawBar.c"

#include "ovl/shared/TextMenu_Ask.c"

#include "ovl/shared/TextMenu_Run.c"

#include "ovl/shared/RespawnSpots_Select.c"

#include "ovl/shared/RespawnSpots_Mirror.c"

#include "ovl/shared/RunRecord_Start.c"

#include "ovl/shared/Trick_Clear.c"

#include "ovl/shared/RunRecord_Save.c"

#include "ovl/shared/RunRecord_Load.c"

#include "ovl/shared/Rider_LeaveCourse.c"

#include "ovl/shared/Rider_OffCourse.c"

#include "ovl/shared/Rider_PutBack.c"

#include "ovl/shared/Rider_WaitToPush.c"

#include "ovl/shared/RacePads_Clear.c"

#include "ovl/shared/RacePads_Read.c"

#include "ovl/shared/RacePads_Swap.c"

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

#include "ovl/shared/Hud_DrawClock.c"

#include "ovl/shared/Text_DrawTime.c"

#include "ovl/shared/Hud_DrawPoints.c"

#include "ovl/shared/Hud_DrawBest.c"

#include "ovl/shared/Hud_DrawFallCount.c"

void Race_ClearEvent(s32 demo) {
}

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

#include "ovl/shared/TrackCamera_Move.c"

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

#include "ovl/shared/Run_EnterRecords.c"

#include "ovl/shared/Bits_Count.c"

#include "ovl/shared/RunName_Enter.c"

#include "ovl/shared/AfterRun_Menu.c"

#include "ovl/shared/AfterRun_Draw.c"

#include "ovl/shared/MatchPanel_SlideIn.c"

#include "ovl/shared/MatchPanel_Menu.c"

#include "ovl/shared/MatchPanel_Draw.c"

#include "ovl/shared/MatchPanel_DrawNumber.c"

#include "ovl/shared/EndMenu_Draw.c"

#include "ovl/shared/EndMenu_DrawItems.c"

#include "ovl/shared/RetiredMenu_Run.c"

#include "ovl/shared/BoardPanel_Run.c"

#include "ovl/shared/BoardPanel_Draw.c"

#include "ovl/shared/BoardPanel_DrawTitle.c"

#include "ovl/shared/BoardPanel_DrawName.c"

#include "ovl/shared/BoardPanel_DrawLabels.c"

#include "ovl/shared/BoardPanel_DrawBar.c"

#include "ovl/shared/BoardPanel_DrawBoard.c"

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
