extern s32 g_Mirrored;
extern void Trick_Clear();
extern void bzero();

#ifdef PORT
s32 port_rival(s32 player); /* port/rivals.c */
#endif

#ifdef NON_MATCHING
/* Clear the rider's run record for pad buttons
   a1, then take the saved record if it is for this course and mode */
void RunRecord_Start(Rider *p, u16 *a1, RunRecord *save) {
    RunRecord *buf = &p->record;
    s16 course = g_Race->course;
    s32 *part = (s32 *)g_SectionTimes;
    s32 i;
    s32 j;

    p->frames = 0;
    p->time = 0;
    bzero(buf, sizeof(RunRecord));
    p->record.active = 0;
    p->record.mirror = g_Mirrored;
    p->record.course = course;
    p->record.rider = a1[0];
#ifdef PORT /* a rival: in the upper half */
    p->record.rider |= port_rival(a1 != (u16 *)g_Race) << 8;
#endif
    p->record.finish = 0;
    p->record.frames = 0;
    p->record.falls = 0;
    p->record.rule = 0;
    p->record.boardType = a1[1];
    for (i = 0; i < 6; i++) {
        Trick_Clear(&buf->tracks[i]);
    }
    Trick_Clear(&p->jump);
    p->tricks = buf->tracks;
#ifdef PORT
    /* Some modes (the demo race) have no part table (NULL). The PS1 then
       reads RAM address 0, the mirror of 0x80000000, where the PC port keeps
       PS1 RAM too. */
    if (part == NULL) {
        part = (s32 *)0x80000000;
    }
#endif
    for (i = 0; i < 4; i++) {
        buf->splits[i] = 0;
        for (j = 0; j < i; j++) {
            buf->splits[i] += part[j];
        }
    }
#if defined(PORT) && defined(OVL_FREE)
    if (port_endless()) { /* no ghost */
        return;
    }
#endif
    if (save != NULL && save->active != 0 && save->course == course) {
        if (save->mirror == g_Mirrored) {
            *buf = *save;
        }
    }
}
#else
INCLUDE_ASM(OVL_ASM_DIR, RunRecord_Start);
#endif
