/* The challenges: three on each course, in free style. Read by the game (challenges.c) and the workshop's Guide.
 * ONE(course, text, kind, number, text, kind, number, text, kind, number): easy, medium, hard. The text has room for 24 letters:
 * in the run it must end left of the middle, so that it goes to the wide picture's edge (port_hud_wide) */
#ifndef CHALLENGES_H
#define CHALLENGES_H
enum { GOAL_CLEAN /* no fall */, GOAL_TIME /* at most, in seconds */, GOAL_CLEAN_TIME, GOAL_TRICKS /* points */, GOAL_CLEAN_TRICKS,
       GOAL_TOTAL, GOAL_CLEAN_TOTAL, GOAL_BEST /* points of one trick */, GOAL_SPIN /* degrees in one jump */, GOAL_FLIP,
       GOAL_GRABS /* how many different ones */ };
enum { CHALLENGES = 3 };
const char *port_challenge_course(int course); /* its name */
#define ALL_CHALLENGES(ONE) \
    ONE("White Resort", "Finish without a fall", GOAL_CLEAN, 0, "1500 trick points", GOAL_TRICKS, 1500, "A total of 5000", GOAL_TOTAL, 5000) \
    ONE("Sunset Downhill", "Land a 360", GOAL_SPIN, 360, "Finish in 1:58", GOAL_TIME, 118, "2500 tricks, no fall", GOAL_CLEAN_TRICKS, 2500) \
    ONE("Bear in the Forest", "Land a grab", GOAL_GRABS, 1, "Land a trick worth 450", GOAL_BEST, 450, "Finish in 1:43", GOAL_TIME, 103) \
    ONE("Railroad Trip", "Finish in 2:20", GOAL_TIME, 140, "Land a flip", GOAL_FLIP, 1, "A total of 5000", GOAL_TOTAL, 5000) \
    ONE("Take It Easy", "800 trick points", GOAL_TRICKS, 800, "1:10 without a fall", GOAL_CLEAN_TIME, 70, "Land a 720", GOAL_SPIN, 720) \
    ONE("Pipeline Canyon", "Finish without a fall", GOAL_CLEAN, 0, "Land 3 different grabs", GOAL_GRABS, 3, "2500 trick points", GOAL_TRICKS, 2500) \
    ONE("Freezing Point", "Land a 360", GOAL_SPIN, 360, "Finish in 2:15", GOAL_TIME, 135, "Land a trick worth 700", GOAL_BEST, 700) \
    ONE("Winding River", "Finish in 2:05", GOAL_TIME, 125, "2000 trick points", GOAL_TRICKS, 2000, "1:48 without a fall", GOAL_CLEAN_TIME, 108) \
    ONE("Snow Ruins", "1000 trick points", GOAL_TRICKS, 1000, "Land a 540", GOAL_SPIN, 540, "5000 total, no fall", GOAL_CLEAN_TOTAL, 5000) \
    ONE("Dive into the Cave", "Finish without a fall", GOAL_CLEAN, 0, "Land a flip", GOAL_FLIP, 1, "Finish in 1:00", GOAL_TIME, 60)
#endif
