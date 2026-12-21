/* The four cups and their prizes, and where the PC's own progress is kept.
 *
 * A cup is a competition of five races by the rules of the free ride's TOTAL: tricks and time together. The game knows it as
 * a trick contest (src/ovl/shared/trick_contest.h) with a number above 1 in g_SetupBlock.trickContest: from that come which
 * cup it is, and the order of its courses, drawn anew each time. So a saved state needs nothing more. */
#include "runtime.h"
#include "cups.h"
#include "endless.h"
#include "tracks.h"
#include "prize_boards.h"
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* ---- progress -------------------------------------------------------------------------------
 * In a frame of the memory card that the PS1 leaves empty (memcard.c): it goes where the card goes, and is gone when the
 * card is cleared */
void mc_spare(void *data, int size, int save);

static struct {
    char mark[4];
    u8 cups, spray, tracks, free_;
    u8 challenges[COURSES];
    EndlessBest endless; /* nothing in an older card */
} now;

static void look(void)
{
    mc_spare(&now, sizeof now, 0);
    if (memcmp(now.mark, "CB2P", 4))
        memset(&now, 0, sizeof now);
}

static void keep(void)
{
    memcpy(now.mark, "CB2P", 4);
    mc_spare(&now, sizeof now, 1);
}

/* ---- the cups ------------------------------------------------------------------------------- */
enum { FIRST = 2, SEEDS = 4096 };

s32 port_cup_of(s32 contest) { return contest < FIRST ? -1 : (contest & 7) - FIRST; }

/* The number for a new cup, with other courses than the last time */
s32 port_cup_start(s32 cup)
{
    static u32 seed;
    if (!seed)
        seed = (u32)time(NULL);
    seed = seed * 1103515245u + 12345u;
    return (cup + FIRST) | (s32)(seed >> 16) % SEEDS << 3;
}

/* Which course it is in race n (from 0); in any other competition the courses have their order */
s32 port_cup_course(s32 contest, s32 n)
{
    u8 order[COURSES];
    if (contest < FIRST || n < 0 || n >= COURSES)
        return n;
    u32 seed = (u32)contest * 2654435761u | 1;
    for (int i = 0; i < COURSES; i++)
        order[i] = (u8)i;
    for (int i = COURSES - 1; i > 0; i--) {
        seed = seed * 1103515245u + 12345u;
        int k = (int)((seed >> 16) % (u32)(i + 1));
        u8 t = order[i];
        order[i] = order[k], order[k] = t;
    }
    return order[n];
}

const char *port_cup_name(s32 cup)
{
    static const char *const names[CUPS] = {"SUNNY CUP", "NIGHT CUP", "SNOW CUP", "RAIN CUP"};
    return cup >= 0 && cup < CUPS ? names[cup] : "";
}

const char *port_cup_line(s32 cup)
{
    static const char *const lines[CUPS] = {"YOU WON THE SUNNY CUP", "YOU WON THE NIGHT CUP", "YOU WON THE SNOW CUP", "YOU WON THE RAIN CUP"};
    return lines[cup & 3];
}

static const s32 goals[COURSES] = {115000, 120000, 113000, 134000, 71000, 150000, 128000, 115000, 126000, 65000};

/* The free ride's TOTAL: the tricks' points, 2500, 50 for each second under the course's time (or less for each over it), and
   500 without a fall or -10 for each. time in ms; below 0: not at the finish */
s32 port_cup_total(s32 course, s32 tricks, s32 time, s32 falls)
{
    if (course < 0 || course >= COURSES)
        return 0;
    s32 total = tricks + 2500 + (goals[course] - time) / 20 + (falls ? -falls * 10 : 500);
    return total < 0 ? 0 : total > 0x7FFF ? 0x7FFF : total; /* kept in 16 bits, as the tricks' points */
}

s32 port_cup_goal(s32 course) { return course >= 0 && course < COURSES ? goals[course] : 0; } /* the course's time, ms */

s32 port_cups_won(void) /* one bit each */
{
    look();
    return now.cups;
}

/* Returns 0 won before, 1 for the first time, 2 and now all four */
s32 port_cup_win(s32 cup)
{
    look();
    if (cup < 0 || cup >= CUPS || now.cups >> cup & 1)
        return 0;
    now.cups |= (u8)(1 << cup);
    keep();
    return now.cups == (1 << CUPS) - 1 ? 2 : 1;
}

extern int opt_unlock_cups; /* settings.c */
s32 port_cup_prizes(void)   /* are the ice clothes, the neon board and the colours there */
{
    look();
    return opt_unlock_cups || now.cups == (1 << CUPS) - 1;
}

/* ---- the challenges (challenges.c) -------------------------------------------------------------- */
s32 port_challenges_done(s32 course)
{
    look();
    return course >= 0 && course < COURSES ? now.challenges[course] & 7 : 0;
}

s32 port_challenges_win(s32 course, s32 done)
{
    s32 more = done & ~port_challenges_done(course);
    if (more) {
        now.challenges[course] |= (u8)more;
        keep();
    }
    return more;
}

extern int opt_unlock_challenges; /* settings.c */
s32 port_prize_board(s32 n)       /* is board n of prize_boards.c won */
{
    return n < NEON_BOARDS ? port_cup_prizes() : opt_unlock_challenges || port_challenges_done(n - NEON_BOARDS) == 7;
}

/* ---- the progress on the main menu ------------------------------------------------------------
 * The cups' and challenges' share of the 100 (_progress in src/ovl/mode_sel.c has the rest): 5 for each cup, 1 for each
 * challenge. Only what is won: the unlock_ settings do not count */
s32 port_progress(void)
{
    s32 sum = 0;
    look();
    for (int i = 0; i < CUPS; i++)
        sum += (now.cups >> i & 1) * 5;
    for (int i = 0; i < COURSES; i++)
        for (int k = 0; k < 3; k++)
            sum += now.challenges[i] >> k & 1;
    return sum;
}

/* ---- the best run of ENDLESS (endless.c) ------------------------------------------------------ */
void port_endless_best(EndlessBest *best, s32 set)
{
    look();
    if (!set) {
        *best = now.endless;
        return;
    }
    now.endless = *best;
    keep();
}

/* ---- the colours of the spray and the tracks --------------------------------------------------- */
s32 port_effect(s32 tracks)
{
    if (!port_cup_prizes())
        return EFFECT_OFF;
    s32 v = tracks ? now.tracks : now.spray;
    return v < EFFECTS ? v : EFFECT_OFF;
}

void port_effect_set(s32 tracks, s32 colour)
{
    look();
    *(tracks ? &now.tracks : &now.spray) = (u8)((colour + EFFECTS) % EFFECTS);
    keep();
}

int port_track_colour(void) { return port_effect(1); }

/* For src/ovl/shared/SnowSpray_Draw.c: how bright puff n is, 0xBBGGRR with 0x40 for white */
u32 port_spray_colour(s32 n)
{
    static u32 moment;
    u32 c, kind = (u32)port_effect(0);
    if (kind == EFFECT_OFF)
        return 0x404040;
    moment += n == 0;
    c = effect_colour((int)kind, (float)moment * 60 - (float)n * 450);
    return (c >> 2 & 0x3F3F3F) + 0x040404;
}

/* For the menu (src/ovl/cups_menu.h): the colour, 0xBBGGRR; part 0-15 of the rainbow */
u32 port_effect_shade(s32 colour, s32 part) { return effect_colour(colour, (float)part * 250); }
