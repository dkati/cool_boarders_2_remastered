/* ENDLESS: one course after the other against one clock (endless.c) */
#ifndef ENDLESS_H
#define ENDLESS_H
#include <stdint.h>
int32_t port_endless(void);              /* is it on */
void port_endless_set(int32_t on);
void port_endless_begin(void);           /* a new run */
int32_t port_endless_course(void);       /* the course that comes now */
int32_t port_endless_clock(void);        /* the time left at its start, ms */
int32_t port_endless_checkpoint(int32_t left, int32_t course, int32_t section, const int32_t *sections);
int32_t port_endless_finish(int32_t left, int32_t course, const int32_t *sections, int32_t vx, int32_t vz);
int32_t port_endless_carry(void);        /* after a finish: the speed the next course begins with, 0 = at the gate */
void port_endless_carried(void);
int32_t port_endless_trick(int32_t left, int32_t points);
void port_endless_snow(int32_t points);
void port_endless_moved(int32_t length);
void port_endless_end(void);
int32_t port_endless_new_best(void);
char *port_endless_text(int32_t n);
int32_t port_endless_save(int32_t set);
int32_t port_endless_test(void);
int32_t port_endless_kick_test(void);
/* the texts */
enum { END_COURSE, END_GAIN, END_COURSES, END_METRES, END_POINTS, END_BEST, END_BEST_MENU, END_LEVEL };

typedef struct { uint16_t courses, pad; uint32_t metres, points; } EndlessBest;
void port_endless_best(EndlessBest *best, int32_t set); /* cups.c: on the memory card */
#endif
