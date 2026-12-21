/* The four cups, their prizes and the PC's own progress (cups.c) */
#ifndef CUPS_H
#define CUPS_H
#include <stdint.h>
enum { COURSES = 10, CUPS = 4 };
enum { CUP_SUNNY, CUP_NIGHT, CUP_SNOW, CUP_RAIN };
int32_t port_cup_of(int32_t contest); /* contest: g_SetupBlock.trickContest. -1 = it is no cup */
int32_t port_cup_course(int32_t contest, int32_t n);
int32_t port_cup_goal(int32_t course);                      /* the course's time, ms */
int32_t port_cup_prizes(void);
int32_t port_prize_board(int32_t n);                       /* is board n of prize_boards.c won */
int32_t port_challenges_done(int32_t course);               /* one bit for each of the three */
int32_t port_challenges_win(int32_t course, int32_t done);  /* returns those that are new */
#endif
