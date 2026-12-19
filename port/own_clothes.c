/* Clothes of the player's own in the game (clothes.h): which there are, and their pictures in the video memory. To the
 * game they are jackets and trousers 6 and more of the rider they were made for; 3 to 5 are the suits (suits.c). */
#include "runtime.h"
#include "big_buffer.h"
#include "clothes.h"
#include "video.h"
#include "cups.h"
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <windows.h>

int cd_read_file(const char *name, u8 *out, u32 max);    /* cdrom.c: size, or -1 */
void gpu_load(int x, int y, int w, int h, const u16 *p); /* gpu.c */
void gpu_store(int x, int y, int w, int h, u16 *p);
s32 port_rival(s32 player); /* rivals.c */
int port_rival_sheet(int rival, int jacket, int trousers, u16 *points, u16 *colours);

enum { MOST = 400, OWN = 6 };
typedef struct { Clothes c; wchar_t name[OWN_NAME + 16]; } One;
static One *all[KINDS];
static int count[KINDS];
static struct { int rider, worn[KINDS]; Clothes c[KINDS]; int own[KINDS]; } race[2]; /* what the players wear in the race */
static int ice;  /* the four cups won (cups.c): ice clothes for every rider, after those */
static int gold; /* the trick contest won in mirror mode (GOLD_WON): gold clothes for every rider, after their own */

void port_own_clothes_gold(s32 won)
{
    gold = won != 0;
    ice = port_cup_prizes();
}

/* Gold clothes: bright at the top, deeper below, with dark gold edges, as if of metal */
static void gold_clothes(Clothes *c, int kind, int rider)
{
    static const int colours[KINDS][OWN_COLOURS] = {{0xFFE27A, 0xB8860B, 0, 0xFFE27A, 0x7A5A10, 0xFFF4C0},
                                                    {0xF0C840, 0x9A7008, 0, 0xFFF0A0, 0x6A4C0C, 0xF0C840}};
    clothes_new(c, kind, rider);
    c->pattern = FADE;
    memcpy(c->colour, colours[kind], sizeof c->colour);
    c->has = kind == JACKET ? 6 : 3; /* jacket: collar and cuffs, zip; trousers: stripe, belt */
}

/* Ice clothes: pale blue, shining at the top, with frost on them and white edges */
static void ice_clothes(Clothes *c, int kind, int rider)
{
    static const int colours[KINDS][OWN_COLOURS] = {{0xF4FDFF, 0x58B4EC, 0, 0xFFFFFF, 0x2C7CC0, 0xFFFFFF},
                                                    {0xB8E6FC, 0x3C94D8, 0, 0xFFFFFF, 0x2468A8, 0xE4F8FF}};
    clothes_new(c, kind, rider);
    c->pattern = FADE;
    memcpy(c->colour, colours[kind], sizeof c->colour);
    c->has = kind == JACKET ? 6 : 3;
}

static int in_order(const void *a, const void *b)
{
    const One *p = a, *q = b;
    return p->c.rider != q->c.rider ? p->c.rider - q->c.rider : _wcsicmp(p->name, q->name);
}

s32 port_own_clothes_of(s32 who, s32 kind)
{
    int n = 0;
    for (int i = 0; i < count[kind]; i++)
        n += all[kind][i].c.rider == who;
    return n;
}

/* Who it is of those in clothes.h: rider as in the setup, where a rival (rivals.c) counts as another one */
static int who_is(s32 player, s32 rider)
{
    int r = port_rival(player);
    return !r ? rider : r >= 7 ? r - 7 + R_BOSS : r - 4 + R_JICCHI;
}

static One *one(int who, int kind, int number) /* number: as the game has it */
{
    for (int i = 0, n = OWN; i < count[kind]; i++)
        if (all[kind][i].c.rider == who && n++ == number)
            return &all[kind][i];
    return NULL;
}

/* Look for the files. sel: rider, board, jacket, trousers and one more of both players, who keep what they wear if it is
   still there */
void port_own_clothes_find(s16 *sel)
{
    static wchar_t kept[2][KINDS][OWN_NAME + 16];
    for (int i = 0; i < 2 * KINDS; i++) {
        One *q = one(who_is(i / KINDS, sel[i / KINDS * 5]), i % KINDS, sel[i / KINDS * 5 + 2 + i % KINDS]);
        wcscpy(kept[i / KINDS][i % KINDS], q ? q->name : L"");
    }
    for (int kind = 0; kind < KINDS; kind++) {
        WIN32_FIND_DATAW d;
        wchar_t path[MAX_PATH + 16];
        int known = all[kind] != NULL;
        count[kind] = 0;
        if (!known && !(all[kind] = calloc(MOST, sizeof(One))))
            continue;
        _snwprintf(path, MAX_PATH, CLOTHES_FOLDER L"\\*%ls", clothes_ext(kind));
        HANDLE h = FindFirstFileW(path, &d);
        if (h != INVALID_HANDLE_VALUE) {
            do {
                One *q = &all[kind][count[kind]];
                if (wcslen(d.cFileName) >= OWN_NAME + 16)
                    continue;
                wcscpy(q->name, d.cFileName);
                _snwprintf(path, MAX_PATH, CLOTHES_FOLDER L"\\%ls", d.cFileName);
                count[kind] += clothes_read(&q->c, path, kind);
            } while (count[kind] < MOST && FindNextFileW(h, &d));
            FindClose(h);
        }
        qsort(all[kind], (size_t)count[kind], sizeof(One), in_order);
        for (int r = 0; gold && r < OWN_RIDERS && count[kind] < MOST; r++) { /* after each rider's own */
            One *q = &all[kind][count[kind]++];
            gold_clothes(&q->c, kind, r);
            wcscpy(q->name, L"*gold*");
        }
        for (int r = 0; ice && r < OWN_RIDERS && count[kind] < MOST; r++) {
            One *q = &all[kind][count[kind]++];
            ice_clothes(&q->c, kind, r);
            wcscpy(q->name, L"*ice*");
        }
        for (int p = 0; p < 2; p++) {
            s16 *v = &sel[p * 5 + 2 + kind];
            int n = OWN, now = 0;
            if (*v < OWN)
                continue;
            for (One *q; (q = one(who_is(p, sel[p * 5]), kind, n)); n++)
                if (!_wcsicmp(q->name, kept[p][kind]))
                    now = n;
            if (now || known || *v >= n) /* (not known: a saved competition, where it has only its number) */
                *v = (s16)now;
        }
    }
}

/* ---- pictures ------------------------------------------------------------------------------------ */
static int folds_there(void)
{
    static int tried, there;
    u8 *p[2] = {NULL, NULL};
    if (tried++)
        return there;
    p[0] = malloc(ENEMY1_SIZE);
    p[1] = malloc(ENEMY2_SIZE);
    if (p[0] && p[1] && cd_read_file("\\DATA\\CHR\\ENEMY1.FBD;1", p[0], ENEMY1_SIZE) > 0 &&
        cd_read_file("\\DATA\\CHR\\ENEMY2.FBD;1", p[1], ENEMY2_SIZE) > 0)
        there = cloth_folds(p[0], p[1]);
    free(p[0]);
    free(p[1]);
    return there;
}

static const Clothes *clothes_of(int who, int kind, int number)
{
    One *q = who >= 0 && who < OWN_RIDERS ? one(who, kind, number) : NULL;
    return q ? &q->c : NULL;
}

/* For race_files.c, which loads the rider's picture: own clothes give way to the original ones 0 in jacket and trousers,
   and are painted over them later */
void port_own_clothes_wear(s32 player, s32 rider, s32 *jacket, s32 *trousers)
{
    s32 *n[KINDS] = {jacket, trousers}, who = who_is(player, rider);
    memset(&race[player], 0, (player ? 1 : 2) * sizeof race[0]); /* player 1 is the first: there may be no other */
    race[player].rider = who;
    for (int kind = 0; kind < KINDS; kind++) {
        const Clothes *c = clothes_of(who, kind, *n[kind]);
        if (c) {
            race[player].own[kind] = 1;
            race[player].c[kind] = *c;
        }
        if (*n[kind] >= OWN)
            *n[kind] = 0;
        race[player].worn[kind] = *n[kind];
    }
    if (who < R_BOSS && *jacket >= ORIGINALS) /* a suit has its trousers */
        race[player].own[PANTS] = 0;
}

static u64 fingerprint(const u16 *p, int n)
{
    u64 key = 14695981039346656037ull;
    for (int i = 0; i < n; i++)
        key = (key ^ p[i]) * 1099511628211ull;
    return key;
}

/* An HD picture (hd_pictures.c) of a rider's own picture in the race, as it is now at x, 0 with its colours in line cy:
   SHARP times as fine, RGBA premultiplied, to free(); NULL = there is none. It is known by a fingerprint of the points
   and colours of the file the picture came from */
static u8 *hd_rider(s32 x, s32 cy)
{
    static u16 *points;
    if (!opt_hd_pictures || !video_has_clothes() || !hd_any())
        return NULL;
    if (!points)
        points = big_buffer((WEAR_W * WEAR_H + WEAR_COLOURS) * 2);
    gpu_store(x, 0, WEAR_W, WEAR_H, points);
    gpu_store(0x300, cy, 256, 2, points + WEAR_W * WEAR_H);
    u64 key = fingerprint(points, WEAR_W * WEAR_H + WEAR_COLOURS);
    int w, h;
    u8 *p = hd_known(key) ? hd_load(key, &w, &h) : NULL;
    if (p && (w != CLOTHES_W * SHARP || h != WEAR_H * SHARP)) {
        free(p);
        p = NULL;
    }
    return p;
}

/* The same in full colours and finer, for the graphics card. The picture itself must be in its place already.
   hd: an HD picture of the rider's own, under them, or NULL */
static void sharpen(int who, int worn, const Clothes *jacket, const Clothes *trousers, int menu, int x, int y, const u8 *hd)
{
    size_t n = (size_t)(CLOTHES_W * SHARP * WEAR_H * SHARP);
    u8 *p = video_has_clothes() ? malloc(n * 4) : NULL;
    if (p) {
        clothes_sharp(who, worn, jacket, trousers, menu, SHARP, p);
        for (size_t i = 0; hd && i < n; i++)
            if (!p[i * 4 + 3])
                memcpy(p + i * 4, hd + i * 4, 4);
        video_clothes(x, y, menu, p);
    }
    free(p);
}

/* Paint them over a picture as the race has it, at x, 0 with its colours in line cy */
static void paint_at(int who, int worn, const Clothes *jacket, const Clothes *trousers, s32 x, s32 cy)
{
    static u16 *points, *colours;
    u8 *hd = hd_rider(x, cy); /* of the picture as the game loaded it */
    if ((!jacket && !trousers) || !folds_there()) {
        if (hd)
            video_clothes(x, 0, 0, hd);
        free(hd);
        return;
    }
    if (!points) {
        points = big_buffer(WEAR_W * WEAR_H * 2);
        colours = big_buffer(WEAR_COLOURS * 2);
    }
    gpu_store(x, 0, WEAR_W, WEAR_H, points);
    gpu_store(0x300, cy, 256, 2, colours);
    clothes_dress(who, worn, jacket, trousers, points, colours);
    gpu_load(x, 0, WEAR_W, WEAR_H, points);
    gpu_load(0x300, cy, 256, 2, colours);
    sharpen(who, worn, jacket, trousers, 0, x, 0, hd);
    free(hd);
}

void port_own_clothes_race(s32 player, s32 x, s32 cy)
{
    const Clothes *c = race[player].c;
    const int *own = race[player].own;
    paint_at(race[player].rider, race[player].worn[JACKET], own[JACKET] ? &c[JACKET] : NULL, own[PANTS] ? &c[PANTS] : NULL, x, cy);
}

/* The same in the competition, where the first riders have their pictures beside each other */
void port_own_clothes_racer(void)
{
    port_own_clothes_race(0, 0x200 + race[0].rider * 0x20, 0x1ED + race[0].rider * 2);
}

/* And in the menu for a rival, whose picture there is that of the race */
void port_own_clothes_rival(s32 rival, s32 jacket, s32 trousers, s32 x, s32 cy)
{
    int who = rival - 4 + R_JICCHI;
    paint_at(who, 0, clothes_of(who, JACKET, jacket), clothes_of(who, PANTS, trousers), x, cy);
}

/* The rider select menu: an HD picture of the rider's picture at x, 0 (TITLE/CHR.DAT), just loaded. Its top (144 lines,
   colours in line cy) and bottom (112 lines, colours in line cy + 1, or cy) are known apart, as they are worn apart.
   The small jackets beside the rider turn round in the bottom, so there it keeps the game's own. It is kept for show */
enum { MENU_TOP = 144, MENU_WIDE = 64, TURNING_W = 0x30 * 2, TURNING_Y = 0xA0 };
static u8 *menu_hd;
static s32 menu_hd_x = -1, menu_hd_y;

/* turning: the small jackets turn there, so it keeps the game's own (not with a suit) */
static void menu_at(s32 x, s32 cy, int turning)
{
    static u16 *points;
    static const int top[2] = {0, MENU_TOP}, high[2] = {MENU_TOP, WEAR_H - MENU_TOP};
    size_t row = (size_t)CLOTHES_W * SHARP * 4;
    free(menu_hd);
    menu_hd = NULL;
    menu_hd_x = x, menu_hd_y = 0;
    if (!opt_hd_pictures || !video_has_clothes() || !hd_any())
        return;
    if (!points)
        points = big_buffer((MENU_WIDE * MENU_TOP + 256) * 2);
    for (int half = 0; half < 2; half++)
        for (s32 line = cy + half; line >= cy; line--) {
            gpu_store(x, top[half], MENU_WIDE, high[half], points);
            gpu_store(0x300, line, 256, 1, points + MENU_WIDE * high[half]);
            u64 key = fingerprint(points, MENU_WIDE * high[half] + 256);
            int w, h;
            u8 *p = hd_known(key) ? hd_load(key, &w, &h) : NULL;
            if (p && w == CLOTHES_W * SHARP && h == high[half] * SHARP && (menu_hd || (menu_hd = calloc(WEAR_H * SHARP, row)))) {
                memcpy(menu_hd + top[half] * SHARP * row, p, (size_t)h * row);
                free(p);
                break;
            }
            free(p);
        }
    for (int y = TURNING_Y * SHARP; turning && menu_hd && y < WEAR_H * SHARP; y++)
        memset(menu_hd + y * row, 0, (size_t)TURNING_W * SHARP * 4);
    if (menu_hd)
        video_clothes(x, 0, 1, menu_hd);
}

void port_own_clothes_menu(s16 k, s32 suit) { menu_at(0x200 + k * 0x40, 0x1DC + k * 2, !suit); }

/* The same for the awards, where the picture of the player's rider (ENDING/M_CHR) is that of the menu, at another place */
void port_own_clothes_award_hd(s32 rider, s32 suit)
{
    static const s16 x[4] = {0x200, 0x240, 0x180, 0x1C0};
    if (rider >= 0 && rider < 4)
        menu_at(x[rider], 0x1DC + rider * 2, !suit);
}

/* The same for Boss, Gray and Snowman, whose picture in the menu is one, 64 x 256 at x, y with its colours in line
   (rival_guests.h) */
static u8 *hd_whole(s32 x, s32 y, s32 line)
{
    static u16 *points;
    if (!opt_hd_pictures || !video_has_clothes() || !hd_any())
        return NULL;
    if (!points)
        points = big_buffer((MENU_WIDE * WEAR_H + 256) * 2);
    gpu_store(x, y, MENU_WIDE, WEAR_H, points);
    gpu_store(0x300, line, 256, 1, points + MENU_WIDE * WEAR_H);
    u64 key = fingerprint(points, MENU_WIDE * WEAR_H + 256);
    int w, h;
    u8 *p = hd_known(key) ? hd_load(key, &w, &h) : NULL;
    if (p && (w != CLOTHES_W * SHARP || h != WEAR_H * SHARP)) {
        free(p);
        p = NULL;
    }
    if (p)
        video_clothes(x, y, 1, p);
    return p;
}

void port_own_clothes_guest(s32 x, s32 y, s32 line)
{
    free(menu_hd);
    menu_hd_x = x, menu_hd_y = y;
    menu_hd = hd_whole(x, y, line);
}

/* The riders beside the player on the podium (ENDING/S_CHR): their pictures are in ENDING.FBD, 64 x 256 at x, 256 */
void port_own_clothes_podium(void)
{
    static const s16 x[4] = {0x2C0, 0x200, 0x240, 0x280};
    for (int n = 0; n < 4; n++)
        free(hd_whole(x[n], 256, 0x1E4 + n));
}

/* The competition: the riders' pictures as the race has them (DATA/CHR/ENEMY1.FBD, ENEMY2.FBD), each in HD if there is one */
void port_own_clothes_competition(void)
{
    static const u16 x[8] = {0x200, 0x220, 0x240, 0x260, 0x180, 0x1A0, 0x1C0, 0x1E0};
    static const u16 cy[8] = {0x1ED, 0x1EF, 0x1F1, 0x1F3, 0x1F7, 0x1F9, 0x1FB, 0x1F5};
    for (int k = 0; k < 8; k++) {
        u8 *hd = hd_rider(x[k], cy[k]);
        if (hd)
            video_clothes(x[k], 0, 0, hd);
        free(hd);
    }
}

/* The menu and the awards have the picture of rider who at x, y, in the original clothes where he or she has no own ones,
   and its colours from line cy on. award: the rivals have such a picture there, but only in their first clothes */
static void show(int who, int jacket, int trousers, int x, int y, int cy, int award)
{
    static u16 *colours, *points, *menu, *menu_colours;
    const Clothes *j = clothes_of(who, JACKET, jacket), *t = clothes_of(who, PANTS, trousers);
    int rival = who >= R_JICCHI;
    jacket = jacket < clothes_originals(who, JACKET) ? jacket : 0;
    trousers = trousers < clothes_originals(who, PANTS) ? trousers : 0;
    int new_jacket = j || (rival && award && jacket), new_trousers = t || (rival && award && trousers);
    if ((!new_jacket && !new_trousers) || !folds_there())
        return;
    if (!colours) {
        colours = big_buffer(WEAR_SIZE); /* with the points behind them, as in the file */
        menu = big_buffer(64 * 256 * 2);
        menu_colours = big_buffer(512 * 2);
    }
    points = colours + WEAR_HEAD / 2 + WEAR_COLOURS;
    if (rival) {
        if (!port_rival_sheet(who - R_JICCHI + 4, jacket, trousers, points, colours + WEAR_HEAD / 2))
            return;
    } else {
        char name[60];
        int at = snprintf(name, sizeof name, "\\DATA\\CHR\\FR\\%s\\", clothes_folder(who));
        clothes_sheet(name + at, who, jacket, trousers);
        if (cd_read_file(name, (u8 *)colours, WEAR_SIZE) != WEAR_SIZE)
            return;
    }
    clothes_dress(who, jacket, j, t, points, colours + WEAR_HEAD / 2);
    gpu_store(x, y, 64, 256, menu);
    gpu_store(0x300, cy, 256, 2, menu_colours);
    clothes_to_menu(who, points, colours + WEAR_HEAD / 2, new_jacket, new_trousers, (u8 *)menu, menu_colours);
    gpu_load(x, y, 64, 256, menu);
    gpu_load(0x300, cy, 256, 2, menu_colours);
    sharpen(who, jacket, j, t, 1, x, y, x == menu_hd_x && y == menu_hd_y ? menu_hd : NULL);
}

void port_own_clothes_show(s32 who, s32 jacket, s32 trousers)
{
    static const struct { s16 x, y, cy; } at[R_JICCHI] = {{0x200, 0, 0x1DC}, {0x240, 0, 0x1DE}, {0x280, 0, 0x1E0}, {0x2C0, 0, 0x1E2},
                                                        {0x280, 256, 0x1E4}, {0x2C0, 256, 0x1E5}, {0x1C0, 0, 0x1DA}};
    if (who < R_JICCHI)
        show(who, jacket, trousers, at[who].x, at[who].y, at[who].cy, 0);
}

/* rider: as in the setup. Gray and Snowman are there in the place of Yaggi (port_guest_award) */
void port_own_clothes_award(s32 rider, s32 jacket, s32 trousers)
{
    static const struct { s16 x, y, cy; } at[OWN_RIDERS] = {{0x200, 0, 0x1DC}, {0x240, 0, 0x1DE}, {0x180, 0, 0x1E0}, {0x1C0, 0, 0x1E2}, {0x2C0, 256, 0x1E4},
                                                            {0x200, 0, 0x1DC}, {0x200, 0, 0x1DC}, {0x200, 256, 0x1E5}, {0x240, 256, 0x1E6}, {0x280, 256, 0x1E7}};
    int who = who_is(0, rider);
    show(who, jacket, trousers, at[who].x, at[who].y, at[who].cy, 1);
}
