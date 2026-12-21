extern void Hud_DrawStartSign();
extern void Hud_DrawReplaySign();
extern void Hud_DrawCheckpoint();
extern void Hud_DrawEndMenu();
extern void Hud_DrawTimeLeft();
extern void Hud_DrawRaceBar();
extern RiderStart g_Racers[8];
extern s32 g_RaceStage; /* replay kind */
#ifdef PORT
extern void Font_SetColor(s32 i, u8 r, u8 g, u8 b);
extern void Text_Draw();
extern ShContest *g_Contest;
extern s32 port_rival_look(s32 who);

/* A trick contest (trick_contest.h): on the left the eight riders by their points, the player's name in green */
static void Hud_DrawContestList(DrawTable *w, s32 mine) {
    static const char *const names[10] = {"YAGGI", "JIN", "CINDY", "IRIN", "JICCHI", "NICK", "KELLY", "BOSS", "GRAY", "SNOWMAN"};
    u32 *ot = w->org + 3;
    s32 order[8], i, j, n, look;
    char line[16];

    for (i = 0; i < 8; i++) {
        order[i] = i;
    }
    for (i = 1; i < 8; i++) { /* most points first; the same: who is ahead on the slope */
        n = order[i];
        for (j = i; j > 0 && Hud_ContestBefore(n, order[j - 1]); j--) {
            order[j] = order[j - 1];
        }
        order[j] = n;
    }
    for (i = 0; i < 8; i++) {
        const char *name;
        s32 k = 0, d;

        n = order[i];
        look = port_rival_look(n);
        name = look >= 0 && look < 10 ? names[look] : "?";
        line[k++] = '1' + i;
        line[k++] = ' ';
        while (*name != 0 && k < 9) {
            line[k++] = *name++;
        }
        while (k < 10) {
            line[k++] = ' ';
        }
        d = Hud_ContestPoints(n);
        line[k + 3] = '0' + d % 10;
        line[k + 2] = d >= 10 ? '0' + d / 10 % 10 : ' ';
        line[k + 1] = d >= 100 ? '0' + d / 100 % 10 : ' ';
        line[k] = d >= 1000 ? '0' + d / 1000 % 10 : ' ';
        if (d >= 10000) { /* the longest name leaves one place before the number */
            line[k - 1] = '0' + d / 10000 % 10;
        }
        line[k + 4] = 0;
        if (n == mine) {
            Font_SetColor(g_TextFont, 0x20, 0xFF, 0x20);
        } else {
            Font_SetColor(g_TextFont, 0xC0, 0xC0, 0xC0);
        }
        Text_Draw(ot, g_TextFont, line, -0x98, -0x6C + i * 9, 0);
    }
    Font_SetColor(g_TextFont, 0x80, 0x80, 0x80);
}
#endif

#ifdef NON_MATCHING
/* Draw the panels on the screen: those of this mode, and in replays
   (mode 3) the blinking replay sign */
void Hud_DrawSigns(DrawTable *w, Rider *r, s32 paused, s32 mode) {
    s32 hold = -(paused != mode);

    Hud_DrawStartSign(w, &r->startSign, hold);
    Hud_DrawCheckpoint(w, 1, &r->checkpointSign, hold, 0);
    Hud_DrawEndMenu(w, &r->endSign, hold);
    if (mode != 3) {
        if (r->timeLeft >= 0) {
            Hud_DrawTimeLeft(w, r->timeLeft, 0, 0);
        }
#ifdef PORT
        if (g_SetupBlock.trickContest != 0) { /* the riders by points, not how far they are */
            Hud_DrawContestList(w, r->start->who);
            return;
        }
#endif
        Hud_DrawRaceBar(w, g_Racers);
        return;
    }
    if (g_RaceStage >= 6 && g_RaceStage < 8) {
        Hud_DrawReplaySign(w, hold);
    }
}
#else
INCLUDE_ASM(OVL_ASM_DIR, Hud_DrawSigns);
#endif
