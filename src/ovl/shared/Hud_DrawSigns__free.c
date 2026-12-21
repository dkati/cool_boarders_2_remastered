extern void Hud_DrawStartSign();
extern void Hud_DrawReplaySign();
extern void Hud_DrawCheckpoint();
extern void Hud_DrawEndMenu();
extern void Hud_DrawTimeLeft();
extern s32 g_RaceStage; /* replay kind */

#ifdef NON_MATCHING
/* Draw the panels on the screen: those of this mode, and in replays
   (mode 3) the blinking replay sign */
void Hud_DrawSigns(DrawTable *w, Rider *r, s32 paused, s32 mode) {
    s32 hold = -(paused != mode);

#ifdef PORT
    if (s_endless.results) {
        return;
    }
#endif
    Hud_DrawStartSign(w, &r->startSign, hold);
    Hud_DrawCheckpoint(w, 1, &r->checkpointSign, hold, 0);
    Hud_DrawEndMenu(w, &r->endSign, hold);
    if (mode != 3) {
        if (r->timeLeft >= 0) {
            Hud_DrawTimeLeft(w, r->timeLeft, 0, 0);
        }
        return;
    }
    if (g_RaceStage >= 6 && g_RaceStage < 8) {
        Hud_DrawReplaySign(w, hold);
    }
}
#else
INCLUDE_ASM(OVL_ASM_DIR, Hud_DrawSigns);
#endif
