/* killing_session.c: what a second disc has, Cool Boarders 2 - Killing Session (the Japanese edition), when the
 * player has its image too (discs.c) */
#pragma once
#include "runtime.h"
#include "discs.h"
#include <wchar.h>

/* Its sectors come after those of the game's own disc, for the game like one long disc: first its track of
 * data, then the songs that are not on the other. 449999 (99 minutes) is the last place a PS1 can say; the
 * European disc's songs come after it, which the port can say too: its minutes go up to 159 */
enum { KS_FIRST = 310000, KS_LAST = 449999, EU_FIRST = 450000, EU_LAST = 719999,
       EU_DATA = 800000 }; /* its track of data; only the port reads there, so a PS1 need not be able to say it */
/* Track n of Killing Session is 100 + n for sound.c and music.c, that of the European disc 200 + n */
enum { KS_TRACK = 100, EU_TRACK = 200, EU_TRACKS = 20 };
/* The songs of both are the game's tunes 22 to 37; 38 to 40 are the European disc's short tunes */
enum { OTHER_SONGS = 19, CHOICES = 16, OTHER_TUNE = 22 };
enum { MUSIC_NEW = 1, MUSIC_ALL, MUSIC_EUROPE }; /* opt_race_music, 0 = the game's own */

enum { TITLE_OWN, TITLE_JAPAN, TITLE_EUROPE }; /* opt_title */

extern int opt_metres, opt_title; /* cb2.ini */
extern int opt_menu_music, opt_race_music, opt_ks_voices, opt_ks_loading, opt_ks_menus, opt_ks_movies; /* cb2.ini */

void ks_start(void);              /* disc.c: look for the disc */
int ks_there(void);
const char *ks_name(const char *name); /* cdrom.c: the file of that disc to use for this one, NULL = none */

/* cdrom.c */
void cd_set_second(FILE *f);
int cd_read_second(const char *name, u8 *out, u32 max); /* size, or -1 */
void cd_set_europe(FILE *f);
int cd_read_europe(const char *name, u8 *out, u32 max);
/* sound.c: adds one, returns the sector after it */
u32 sound_add_track(const DiscTrack *t, int number, u32 start);
