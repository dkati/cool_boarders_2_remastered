/* ENDLESS (COMPETITION, ENDLESS): one course after the other, in random order and with random weather, against one clock that
 * goes on from course to course. Time is won at the checkpoints, at the finish and with tricks. All its numbers are here.
 *
 * To the game it is a free ride (mode 2); src/ovl/shared/endless.h is its part of the race. Nothing of a run is in the PS1's
 * memory, so a saved state does not have it: there are none in this mode (state.c). */
#include "runtime.h"
#include "cups.h"
#include "challenges.h"
#include "endless.h"
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
#include <time.h>

/* ---- the numbers ---------------------------------------------------------------------------- */
enum {
    START = 60000,      /* on the clock at the start, ms */
    MOST = 99999,       /* it holds no more: two digits */
    /* A course gives, in three parts (two checkpoints and the finish), this part of its own time (port_cup_goal), in %: */
    SHARE_FIRST = 100,  /* the first course */
    SHARE_LESS = 4,     /* each one after it so much less */
    SHARE_LEAST = 40,
    PRIZE_COURSES = 10  /* so many in one run unlock Gray */
};
static const struct { s32 points, seconds; } tricks[] = {{900, 5}, {700, 4}, {500, 3}, {300, 2}, {1, 1}}; /* a landed trick */

/* ---- the run -------------------------------------------------------------------------------- */
static s32 on, save, new_best;
static struct {
    s32 clock, courses, points, snow, gain;
    double metres;
    u8 bag[COURSES]; /* the ten courses in random order; when they are used up, again */
    s32 next;
    s32 carry; /* the speed from the course before, while the next one loads and begins; 0 = it begins at the gate */
} run;

s32 port_endless(void) { return on; }
void port_endless_set(s32 yes) { on = yes; }
s32 port_endless_clock(void) { return run.clock; }
s32 port_endless_course(void) { return run.bag[run.next]; }
s32 port_endless_new_best(void) { return new_best; }
s32 port_endless_carry(void) { return on ? run.carry : 0; }
void port_endless_carried(void) { run.carry = 0; }

/* Is there something new for the memory card (Gray)? set 1: from now on. Asked once */
s32 port_endless_save(s32 set)
{
    s32 was = save;
    save = set;
    return was;
}

/* CB2_ENDLESS=seconds: each course is at its end after so many (tests) */
s32 port_endless_test(void)
{
    const char *e = getenv("CB2_ENDLESS");
    return e ? atoi(e) : 0;
}

/* CB2_ENDLESS_KICK=piece: the big kicker stands at that piece of the course, not before its finish (tests) */
s32 port_endless_kick_test(void)
{
    const char *e = getenv("CB2_ENDLESS_KICK");
    return e ? atoi(e) : 0;
}

static void fill_bag(void)
{
    static u32 seed;
    s32 last = run.bag[COURSES - 1];
    if (!seed)
        seed = (u32)time(NULL) * 2654435761u | 1;
    for (int i = 0; i < COURSES; i++)
        run.bag[i] = (u8)i;
    for (int i = COURSES - 1; i > 0; i--) {
        seed = seed * 1103515245u + 12345u;
        int k = (int)((seed >> 16) % (u32)(i + 1));
        u8 t = run.bag[i];
        run.bag[i] = run.bag[k], run.bag[k] = t;
    }
    if (run.bag[0] == last) /* not the same twice */
        run.bag[0] = run.bag[COURSES / 2], run.bag[COURSES / 2] = (u8)last;
    run.next = 0;
}

void port_endless_begin(void)
{
    u8 last = run.bag[run.next]; /* nor in the next run */
    memset(&run, 0, sizeof run);
    run.bag[COURSES - 1] = last;
    run.clock = getenv("CB2_ENDLESS_TIME") ? atoi(getenv("CB2_ENDLESS_TIME")) * 1000 : START; /* tests: a longer clock */
    new_best = 0;
    fill_bag();
    if (getenv("CB2_ENDLESS_FIRST")) { /* tests: this course first */
        s32 want = atoi(getenv("CB2_ENDLESS_FIRST"));
        for (int i = 0; i < COURSES; i++)
            if (run.bag[i] == want)
                run.bag[i] = run.bag[0], run.bag[0] = (u8)want;
    }
}

/* ---- the clock ------------------------------------------------------------------------------ */
static s32 add(s32 left, s32 ms)
{
    run.gain = ms;
    left += ms;
    return left > MOST ? MOST : left;
}

/* A part of the course (0 to 2) is done; sections: the time the game gives for each. Returns the new time left */
s32 port_endless_checkpoint(s32 left, s32 course, s32 section, const s32 *sections)
{
    s32 share = SHARE_FIRST - run.courses * SHARE_LESS, all = sections[0] + sections[1] + sections[2];
    if (share < SHARE_LEAST)
        share = SHARE_LEAST;
    if (all <= 0)
        return left;
    s32 ms = (s32)((s64)port_cup_goal(course) * sections[section] / all * share / 100);
    return add(left, (ms + 500) / 1000 * 1000); /* whole seconds, as they are shown */
}

/* The course is done and the next one is to come. Returns 1 if it is the one that wins the prize */
s32 port_endless_finish(s32 left, s32 course, const s32 *sections, s32 vx, s32 vz)
{
    run.clock = port_endless_checkpoint(left < 0 ? 0 : left, course, 2, sections);
    run.carry = (s32)sqrt((double)vx * vx + (double)vz * vz) | 1;
    if (++run.next == COURSES)
        fill_bag();
    return ++run.courses == PRIZE_COURSES;
}

s32 port_endless_trick(s32 left, s32 points)
{
    run.points += points;
    points += run.snow;
    run.snow = 0;
    for (size_t i = 0; i < sizeof tricks / sizeof tricks[0]; i++)
        if (points >= tricks[i].points)
            return add(left, tricks[i].seconds * 1000);
    return left;
}

/* Tricks on the snow: they count with the next jump */
void port_endless_snow(s32 points) { run.points += points, run.snow += points; }

/* So far in one of the race's moments, 30 a second (as Rider_DrawSpeed works out the speed) */
void port_endless_moved(s32 length) { run.metres += length * (108000.0 / 170500 * 100 / 110) / (3.6 * 30); }

/* The run is over: is it the best */
void port_endless_end(void)
{
    EndlessBest best;
    port_endless_best(&best, 0);
    new_best = run.courses > best.courses || (run.courses == best.courses && (u32)run.metres > best.metres);
    if (new_best) {
        best = (EndlessBest){(u16)(run.courses < 9999 ? run.courses : 9999), 0, (u32)run.metres, (u32)run.points};
        port_endless_best(&best, 1);
    }
}

/* ---- the texts ------------------------------------------------------------------------------- */
s32 port_metres(void); /* units.c */

static void distance(char *to, size_t size, double metres)
{
    if (port_metres())
        snprintf(to, size, "%.1f km", metres / 1000);
    else
        snprintf(to, size, "%.1f miles", metres / 1609.344);
}

char *port_endless_text(s32 n)
{
    static char texts[8][48];
    char *to = texts[n & 7], far_[24];
    size_t size = sizeof texts[0];
    EndlessBest best;
    port_endless_best(&best, 0);
    distance(far_, sizeof far_, n == END_METRES ? run.metres : best.metres);
    switch (n) {
    case END_COURSE: snprintf(to, size, "%d. %s", (int)run.courses + 1, port_challenge_course(port_endless_course())); break;
    case END_GAIN: snprintf(to, size, "+%d", (int)run.gain / 1000); break;
    case END_COURSES: snprintf(to, size, "%d", (int)run.courses); break;
    case END_METRES: snprintf(to, size, "%s", far_); break;
    case END_POINTS: snprintf(to, size, "%d", (int)run.points); break;
    case END_LEVEL: /* which course of the run it is, out of the ten of the prize */
        if (run.courses < PRIZE_COURSES)
            snprintf(to, size, "Course %d/%d", (int)run.courses + 1, PRIZE_COURSES);
        else
            snprintf(to, size, "Course %d", (int)run.courses + 1);
        break;
    default:
        if (!best.metres)
            snprintf(to, size, "None yet");
        else
            snprintf(to, size, "%d course%s, %s", best.courses, best.courses == 1 ? "" : "s", far_);
    }
    return to;
}
