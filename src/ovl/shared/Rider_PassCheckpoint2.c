/* for: bp free hp omt sbc1 tm */
extern s32 g_RaceEnd;    /* state of the race */
extern s32 g_LeaderSplits2[];  /* times of the leader */
extern s32 *g_BestSplits;   /* best split times */

#ifdef NON_MATCHING
/* A rider passed a checkpoint: note the time, show the split (against the
   best one) and give the extra time of the checkpoint; returns the time
   left */
s32 Rider_PassCheckpoint2(s32 left, s32 now) {
    s32 i, lap, prev;
    Rider *r;

    for (i = 0; i < RIDERS; i++) {
        r = g_Riders[i];
        lap = r->checkpoint;
        prev = r->lastCheckpoint;
        if (lap < 4) {
            r->record.splits[prev] = now;
            if (r->place == 1) {
                g_LeaderSplits2[prev] = now;
            }
        }
        if (lap >= 2 && prev < lap) {
            if (lap < 4) {
                r->checkpointSign = 0;
                r->gap = 0;
                r->gapTime = now - r->record.splits[lap - 2] - g_BestSplits[lap - 2];
            }
            if (i == 0) {
                if (lap < 4) {
                    r->record.splits[lap] = now;
#if defined(PORT) && defined(OVL_FREE)
                    if (port_endless()) {
                        left = _endless_checkpoint(left, now, lap - 1);
                        continue;
                    }
#endif
                    left += ((s32 *)g_SectionTimes)[lap - 1];
                } else {
                    g_RaceEnd = 5; /* finished */
                }
            }
        } else if (r->gap == 0) {
            r->gap = -1;
        }
    }
    return left;
}
#else
INCLUDE_ASM(OVL_ASM_DIR, Rider_PassCheckpoint2);
#endif
