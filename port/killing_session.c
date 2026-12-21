/* The other editions of the game. The European one has 12 other songs and another title
 * screen, and no more is taken from it. Cool Boarders 2 - Killing Session: the Japanese edition has four other songs,
 * 18 other boards, phrases that are silent on the US disc, and other pictures and movies. With its image
 * (discs.c) the game has them too. Nothing of it is needed: without it all is as on the US disc.
 *
 * Its files have the same names and the same form (the boards' and the sounds' programs are alike too),
 * so most of it is only another place to read from: ks_name. */
#include "killing_session.h"
#include "settings.h"
#include "big_buffer.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void gpu_load(int x, int y, int w, int h, const u16 *p); /* gpu.c */
int cd_read_file(const char *name, u8 *out, u32 max); /* cdrom.c: size, or -1 */

enum { EXE_SIZE = 266240, EXE_BASE = 0x80010000u - 0x800, SOUND_FILES = 0x38154, SOUND_FILE_COUNT = 66 };
#define EXE_HASH 0xDEE5054Bu /* FNV-1a of SLPS_009.67 */

/* The European disc's tracks 2 and 3 (the music of the menus) are the same songs as those of Killing Session and
 * are used in their place when that disc is there. Its tracks 13 and 20 are on the game's own disc */
static const struct { u8 track, instead; } other_songs[OTHER_SONGS] = { /* instead: the game's tune at its place */
    {KS_TRACK + 2, 2}, {KS_TRACK + 3, 3}, {KS_TRACK + 15, 15}, {KS_TRACK + 16, 16},
    {EU_TRACK + 4, 4}, {EU_TRACK + 5, 5}, {EU_TRACK + 6, 6}, {EU_TRACK + 7, 7}, {EU_TRACK + 8, 8},
    {EU_TRACK + 9, 9}, {EU_TRACK + 10, 10}, {EU_TRACK + 11, 11}, {EU_TRACK + 12, 12},
    {EU_TRACK + 14, 15}, {EU_TRACK + 19, 20}, {EU_TRACK + 15, 16},
    {EU_TRACK + 16, 17}, {EU_TRACK + 17, 18}, {EU_TRACK + 18, 19}, /* a finish, the records, the ending */
};
static int there;
static u8 *exe;

int ks_there(void) { return there; }

/* ---- the discs ----------------------------------------------------------------- */
static int europe;

void ks_start(void)
{
    static const u8 sync[12] = {0, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 0};
    u8 head[12];
    u32 hash = 0x811C9DC5u, at;
    FILE *f;
    cd_set_europe(disc_data(DISC_EUROPE));
    europe = discs[DISC_EUROPE].tracks == EU_TRACKS;
    at = EU_FIRST;
    for (int i = 2; europe && i < EU_TRACKS; i++)
        if (i != 13)
            at = sound_add_track(&discs[DISC_EUROPE].track[i - 1], EU_TRACK + i, at);
    const Disc *d = &discs[DISC_JAPAN];
    if (!d->tracks)
        return;
    f = disc_data(DISC_JAPAN);
    if (!f || fread(head, 1, 12, f) != 12 || memcmp(head, sync, 12)) {
        fprintf(stderr, "killing session: %ls cannot be used\n", d->track[0].path);
        if (f)
            fclose(f);
        return;
    }
    cd_set_second(f);
    exe = big_buffer(EXE_SIZE);
    int size = cd_read_second("\\SLPS_009.67;1", exe, EXE_SIZE);
    for (int i = 0; i < size; i++)
        hash = (hash ^ exe[i]) * 0x01000193u;
    if (size != EXE_SIZE || hash != EXE_HASH) {
        fprintf(stderr, "killing session: this is another version of the disc\n");
        cd_set_second(NULL);
        fclose(f);
        return;
    }
    there = 1;
    at = KS_FIRST + d->track[0].count;
    for (int i = 0; i < 4 && d->tracks > 16; i++)
        at = sound_add_track(&d->track[other_songs[i].track - KS_TRACK - 1], other_songs[i].track, at);
}

static int begins(const char *s, const char *with) { return !strncmp(s, with, strlen(with)); }

const char *ks_name(const char *name)
{
    static int title;
    static const struct {
        const char *name, *other; /* other: NULL = the same, and all that begin so */
        const int *on;
    } files[] = {
        {"\\SOUND\\FR\\", NULL, &opt_ks_voices},          {"\\SOUND\\SBC\\SBC1ST", NULL, &opt_ks_voices},
        {"\\SOUND\\SBC\\SBC2ND", NULL, &opt_ks_voices},   {"\\SOUND\\CS\\HP", NULL, &opt_ks_voices},
        {"\\SOUND\\CS\\TM", NULL, &opt_ks_voices},        {"\\ETC\\CB2T1A.FBD", "\\ETC\\CB2T1.FBD;1", &title},
        {"\\ETC\\CB2T2A.FBD", "\\ETC\\CB2T2.FBD;1", &title},
        {"\\TITLE\\MODE_SEL.FBD", NULL, &opt_ks_menus},     {"\\TITLE\\MAIN_SEL.FBD", NULL, &opt_ks_menus},
        {"\\SOUND\\ETC\\SEL_VO", NULL, &opt_ks_menus},
        {"\\MOVIE\\OPMOVIEA.STR", "\\MOVIE\\OPMOVIE.STR;1", &opt_ks_movies},
        {"\\MOVIE\\SBCMOVA.STR", "\\MOVIE\\SBCMOV.STR;1", &opt_ks_movies},
        {"\\MOVIE\\STAFFA.STR", "\\MOVIE\\STAFF.STR;1", &opt_ks_movies},
    };
    title = opt_title == TITLE_JAPAN;
    for (unsigned i = 0; there && i < sizeof files / sizeof files[0]; i++)
        if (*files[i].on && begins(name, files[i].name))
            return files[i].other ? files[i].other : name;
    return NULL;
}

/* For the title screen, just before this picture of it is shown: the European one in its place. image: the game's file,
 * 20 bytes of where it goes, the colours, then 320 x 240 points. The European one is 256 high, for the televisions
 * there; the game keeps other things below the 240, so 8 empty lines at the top and as many at the bottom go */
void port_title_picture(u8 *image, s32 link)
{
    enum { COLOURS = 20 + 512, WIDE = 320, HIGH = 240, SIZE = COLOURS + WIDE * 256 };
    static u8 file[SIZE];
    if (opt_title != TITLE_EUROPE || cd_read_europe(link ? "\\ETC\\CB2T2E.FBD;1" : "\\ETC\\CB2T1E.FBD;1", file, SIZE) != SIZE)
        return;
    memcpy(image + 20, file + 20, 512);
    memcpy(image + COLOURS, file + COLOURS + 8 * WIDE, WIDE * HIGH);
}

/* For the menus: their pictures are those of the other disc, with titles of another form */
s32 port_other_menus(void)
{
    return there && opt_ks_menus;
}

/* ---- for the game's sound.c ------------------------------------------------------ */
/* Where the sounds of file n (g_SoundFiles) are in it: the other disc's program has the same table */
s32 port_sound_offsets(s32 n, s32 *offsets, s32 count)
{
    s32 entry[4]; /* file, offsets, count, pitch */
    u32 from;
    int menus = n == 3 && opt_ks_menus; /* SEL_VO */
    int races = opt_ks_voices && ((n >= 5 && n <= 26) || (n >= 28 && n <= 38) || (n >= 43 && n <= 50));
    if (!there || n < 0 || n >= (s32)SOUND_FILE_COUNT || !(menus || races))
        return 0;
    memcpy(entry, exe + SOUND_FILES + n * 16, sizeof entry);
    from = (u32)entry[1] - EXE_BASE;
    if (entry[2] != count || from > EXE_SIZE - (u32)(count + 1) * 4)
        return 0;
    memcpy(offsets, exe + from, (size_t)(count + 1) * 4);
    return 1;
}

/* The place of song n of the other discs and its end; returns 0 = there is no such */
void sound_track_place(int number, u32 *start, u32 *end); /* sound.c */

s32 port_other_tune(s32 n, u32 *start, u32 *end)
{
    if (n < 0 || n >= OTHER_SONGS)
        return 0;
    sound_track_place(europe && n < 2 ? EU_TRACK + 2 + n : other_songs[n].track, start, end);
    return *end != 0;
}

/* For the menus: is all the music that of the European version? */
s32 port_europe_music(void) { return europe && opt_race_music == MUSIC_EUROPE; }

/* What to play for this tune: a song that another disc has in its place, or all in turns. 0 = random songs:
 * the European version has nine songs for the races, and at the tenth course it plays them in a random order */
s32 port_tune(s32 tune)
{
    static u8 turn[OTHER_TUNE];
    s32 choice[3];
    int n = 0, which = tune == 2 || tune == 3 ? opt_menu_music : opt_race_music;
    u32 start, end;
    if (tune <= 0 || tune >= OTHER_TUNE || !which)
        return tune;
    if (tune > 3 && port_europe_music()) {
        for (int i = 4; i < OTHER_SONGS; i++)
            if (tune == other_songs[i].instead)
                return OTHER_TUNE + i;
        return tune == 13 ? 0 : tune;
    }
    for (int i = 0; i < CHOICES; i++)
        if (tune == other_songs[i].instead && port_other_tune(i, &start, &end))
            choice[n++] = OTHER_TUNE + i;
    if (!n || which != MUSIC_NEW)
        choice[n++] = tune;
    turn[tune] = (u8)(turn[tune] % n);
    return choice[turn[tune]++];
}

/* ---- the boards --------------------------------------------------------------------- */
/* Its board n has the same form as the game's board n: 6 of each style. DATA/CHR/BOARD.DAT has their pictures
 * (the PS1's TIM: colours, then 128 x 64 points) and also where they are in the menu's video memory */
enum { BOARDS = 18, STYLE = 6 };
static int other_board[2]; /* does the player have one of the other disc */

static const u16 *board_file(int other) /* NULL = not there */
{
    static u16 *files[2];
    static int tried[2];
    enum { MAX = 0x40000 };
    if (!tried[other]++) {
        u8 *p = big_buffer(MAX);
        int size = other ? cd_read_second("\\DATA\\CHR\\BOARD.DAT;1", p, MAX) : cd_read_file("\\DATA\\CHR\\BOARD.DAT;1", p, MAX);
        if (size > 0)
            files[other] = (u16 *)(void *)p;
        else
            free(p);
    }
    return files[other];
}

static const u16 *board_tim(int other, int n) /* from its place in the file, in 4-byte words */
{
    const u16 *f = board_file(other);
    return f ? f + *(const u32 *)(const void *)(f + (4 + n) * 2) * 2 : NULL;
}

u32 other_board_state(u8 *to, int loaded) /* for state.c */
{
    memcpy(loaded ? (u8 *)other_board : to, loaded ? to : (u8 *)other_board, sizeof other_board);
    return sizeof other_board;
}

s32 port_other_boards(void) { return there && board_file(0) && board_file(1); }
s32 port_other_board(s32 player) { return other_board[player]; }
void port_other_board_set(s32 player, s32 on) { other_board[player] = on && port_other_boards(); }

/* TIM: a mark, a kind, then twice: size in bytes (4), x, y, width, height, data */
static void load_tim(const u16 *t, int cx, int cy, int x, int y)
{
    const u16 *colours = t + 4, *points = colours + *(const u32 *)(const void *)colours / 2;
    gpu_load(cx < 0 ? colours[2] : cx, cx < 0 ? colours[3] : cy, colours[4], colours[5], colours + 6);
    gpu_load(cx < 0 ? points[2] : x, cx < 0 ? points[3] : y, points[4], points[5], points + 6);
}

/* For a race: the picture of the player's board n, when it is one of the other disc */
void port_other_board_load(s32 player, s32 n, s32 cx, s32 cy, s32 x, s32 y)
{
    if (other_board[player] && n >= 0 && n < BOARDS && port_other_boards())
        load_tim(board_tim(1, n), cx, cy, x, y);
}

/* For the menu: the place of the game's board `place` has the picture of this disc's board n. place = -1: the
   menu begins, the places have the game's own */
void port_other_board_show(s32 place, s32 n, s32 other)
{
    static u8 shown[BOARDS];
    if (place < 0) {
        for (int i = 0; i < BOARDS; i++)
            shown[i] = (u8)i;
    } else if (place < BOARDS && n >= 0 && n < BOARDS && shown[place] != n + other * BOARDS && port_other_boards()) {
        const u16 *at = board_tim(0, place) + 4, *points = at + *(const u32 *)(const void *)at / 2;
        load_tim(board_tim(other, n), at[2], at[3], points[2], points[3]);
        shown[place] = (u8)(n + other * BOARDS);
    }
}

/* ---- the pictures while it loads ------------------------------------------------------- */
/* LOAD.DAT: "NOW LOADING" in 20 sectors (not used), 12 riders 120 wide in 15 sectors each and 22 pages with
 * tricks 200 wide in 24 each; a screen is one of each side by side. All 240 high, with 256 colours */
enum { RIDERS = 12, PAGES = 22, SECTOR = 2048, HEAD = 20 / 2 };

/* Puts one to the video memory: the rider at (0, 256) with its colours at (0, 510), the page at (64, 256)
   with them at (0, 511). Returns 0 = one of the game's own pictures should come */
s32 port_other_loading(s32 random)
{
    static u8 *file;
    static int size;
    enum { MAX = 0x170000 };
    int all = RIDERS * PAGES;
    if (!there || !opt_ks_loading || (opt_ks_loading == 2 && random % 2))
        return 0;
    if (!file) {
        file = big_buffer(MAX);
        size = cd_read_second("\\LOAD\\LOAD.DAT;1", file, MAX);
    }
    if (size < (20 + RIDERS * 15 + PAGES * 24) * SECTOR)
        return 0;
    random = random / 2 % all;
    const u16 *rider = (const u16 *)(const void *)(file + (20 + random % RIDERS * 15) * SECTOR) + HEAD;
    const u16 *page = (const u16 *)(const void *)(file + (20 + RIDERS * 15 + random / RIDERS * 24) * SECTOR) + HEAD;
    gpu_load(0, 510, 256, 1, rider);
    gpu_load(0, 256, 60, 240, rider + 256);
    gpu_load(0, 511, 256, 1, page);
    gpu_load(64, 256, 100, 240, page + 256);
    return 1;
}
