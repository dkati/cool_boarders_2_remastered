/* The challenges of the courses (challenges.h): which of them a run has done. The three of a course win its board
 * (prize_boards.c). What is done is kept with the cups' progress (cups.c). */
#include "runtime.h"
#include "cups.h"
#include "challenges.h"

#define ONE(course, t0, k0, n0, t1, k1, n1, t2, k2, n2) {course, {{t0, k0, n0}, {t1, k1, n1}, {t2, k2, n2}}},
static const struct {
    const char *name;
    struct { const char *text; int kind, number; } goal[CHALLENGES];
} courses[COURSES] = {ALL_CHALLENGES(ONE)};

const char *port_challenge_course(s32 course) { return courses[course].name; }
const char *port_challenge_text(s32 course, s32 n) { return courses[course].goal[n].text; }

/* A run that came to the finish: its time in ms, falls, trick points, total, best trick, the most half turns in a jump, its flips
 * and its different grabs. Returns those that it does for the first time, one bit each */
s32 port_challenges_finish(s32 course, const s32 *run)
{
    s32 done = 0, clean = run[1] == 0;
    if (course < 0 || course >= COURSES || run[0] <= 0)
        return 0;
    for (int i = 0; i < CHALLENGES; i++) {
        s32 n = courses[course].goal[i].number, good = 0;
        switch (courses[course].goal[i].kind) {
        case GOAL_CLEAN: good = clean; break;
        case GOAL_TIME: good = run[0] < (n + 1) * 1000; break; /* "in 1:43" is also 1:43.9 */
        case GOAL_CLEAN_TIME: good = clean && run[0] < (n + 1) * 1000; break;
        case GOAL_TRICKS: good = run[2] >= n; break;
        case GOAL_CLEAN_TRICKS: good = clean && run[2] >= n; break;
        case GOAL_TOTAL: good = run[3] >= n; break;
        case GOAL_CLEAN_TOTAL: good = clean && run[3] >= n; break;
        case GOAL_BEST: good = run[4] >= n; break;
        case GOAL_SPIN: good = run[5] * 180 >= n; break;
        case GOAL_FLIP: good = run[6] >= n; break;
        case GOAL_GRABS: good = run[7] >= n; break;
        }
        done |= good << i;
    }
    return port_challenges_win(course, done);
}
