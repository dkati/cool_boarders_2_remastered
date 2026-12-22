extern ShContest *g_Contest;
extern char g_NoTrickName[7];  /* the name shown for no trick */
extern char g_NameJoinText[];   /* between the two parts of a name */
extern char g_EmptyText[];   /* "" */
extern s32 g_ContestOrder[8];   /* riders in order of placing */
extern s32 g_ContestPlaces[];    /* per rider */
extern s32 Trick_GetName(ShTrick *t, char *s, s32 part);
extern char *strcat();
extern char *strcpy();
extern void Music_Play();
extern void Contest_LetOthersJump();
extern void Contest_Rank();
extern void Contest_SpaceBar();
extern s32 Contest_ShowResults();

#ifdef NON_MATCHING
/* End of a run of the contest: write the rider's score and trick into the
   table, rank the riders and show the results. Returns 2 after the first
   run (a second follows), 1 after the second, when points are given. */
s32 Run_Finished(Rider *r) {
    ShContest *t = g_Contest;
    s32 who = g_Race->rider;
    s32 run = t->run;
    ShTrick *trick = r->tricks;
    s32 score = trick->total;
    char name[2][0x40];
    s32 len[2];
    s32 i;

#ifdef PORT /* the skeleton suit for Boss, as in the big air of its own (Run_EnterRecords__omt.c) */
    if (score > SKELETON_POINTS && !(g_SetupBlock.ridersOpen & SKELETON_WON)) {
        g_SetupBlock.ridersOpen |= SKELETON_WON;
        g_SaveNeeded = 1;
    }
#endif
    for (i = 0; i < 2; i++) {
        (&t->e[who].s[run].line1)[i * 0x22] = 0;
        len[i] = Trick_GetName(trick, name[i], i);
    }
    if (len[0] + len[1] == 0 || score == 0) {
        for (i = 0; i < 7; i++) {
            name[0][i] = g_NoTrickName[i];
        }
    } else if (len[0] + len[1] + 2 < 0x23) { /* fits on one line */
        if (name[0][0] != 0) {
            strcat(name[0], g_NameJoinText);
        }
        if (name[1][0] != 0) {
            strcat(name[0], name[1]);
            name[1][0] = g_EmptyText[0];
        }
    }
    for (i = 0; i < 2; i++) {
        strcpy((char *)&t->e[who].s[run].line1 + i * 0x22, name[i]);
    }
    Music_Play(0x12, 2);
    t->e[who].score[run] = score;
    Contest_LetOthersJump(0);
    Contest_Rank(run == 0 ? 1 : 2, g_ContestOrder, t);
    Contest_SpaceBar(t, g_ContestOrder);
    Contest_ShowResults(run == 0 ? 4 : 6, t, g_ContestOrder, who);
    if (run == 0) {
        t->run++;
        return 2;
    }
    for (i = 0; i < 8; i++) {
        t->e[g_ContestOrder[i]].sum = t->e[g_ContestOrder[i]].points * 10;
    }
    t->place = g_ContestPlaces[who];
    return 1;
}
#else
INCLUDE_ASM(OVL_ASM_DIR, Run_Finished);
#endif
