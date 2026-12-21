/* A newer release on GitHub (update.c) */
#ifndef UPDATE_H
#define UPDATE_H
#include <windows.h>

void update_look(void);      /* find out, in the background */
int update_found(void);      /* there is one that the player was not asked about yet */
void update_ask(HWND owner); /* ask whether to open the page; comes back with the answer */

/* for tests */
int update_is_newer(const char *there, const char *here);
int update_latest(char *tag, int room);
#endif
