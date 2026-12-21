/* The setting `units`: lengths of the courses and the speed in feet and miles, as in this game, or in
 * metres and kilometres, as on its Japanese disc (killing_session.c). The units' names are parts of
 * pictures, so those parts are changed in the video memory: from the disc that has the right ones, or
 * with the letters below when there is no second disc. */
#include "killing_session.h"
#include "settings.h"
#include "big_buffer.h"
#include <string.h>

int cd_read_file(const char *name, u8 *out, u32 max);    /* cdrom.c: size, or -1 */
void gpu_load(int x, int y, int w, int h, const u16 *p); /* gpu.c */
void gpu_store(int x, int y, int w, int h, u16 *p);
s32 port_other_menus(void);

typedef struct { int x, y, w, h; } Area; /* in words of the video memory, each 4 points */
static const Area race_labels = {0x180, 0, 0x1A, 70}, pipe_labels = {0x1B0, 4, 4, 122}, speed_unit = {0x16A, 0x190, 6, 16};

s32 port_metres(void) { return opt_metres; }

/* Load part a of a picture file (a word, two rectangles, their points) */
static void load_part(const u8 *file, int size, const Area *a)
{
    const u16 *head = (const u16 *)(const void *)(file + 4), *p = head + 8, *end = (const u16 *)(const void *)(file + size);
    u16 part[0x1A * 122];
    for (int i = 0; i < 8; p += head[i + 2] * head[i + 3], i += 4) {
        int w = head[i + 2], x = a->x - head[i], y = a->y - head[i + 1];
        if (x < 0 || y < 0 || x + a->w > w || y + a->h > head[i + 3] || p + (y + a->h) * w > end)
            continue;
        for (int k = 0; k < a->h; k++)
            memcpy(part + k * a->w, p + (y + k) * w + x, (size_t)a->w * 2);
        gpu_load(a->x, a->y, a->w, a->h, part);
        return;
    }
}

/* mode_sel.c: part (x, y, w, h) of the American menu's pictures, from their file: with the Japanese pictures in the
 * video memory (killing_session_menus) the letters of TIME, TRICK, CUPS and ENDLESS come from here. 1 = there */
s32 port_american_menu(s32 x, s32 y, s32 w, s32 h, u16 *to)
{
    enum { MAX = 0x80100, HEAD = 20, WIDE = 512 };
    static u8 *file;
    static int size;
    if (!file) {
        file = big_buffer(MAX);
        size = cd_read_file("\\TITLE\\MODE_SEL.FBD;1", file, MAX);
    }
    if (size < HEAD + WIDE * 512 * 2 || x < WIDE || x + w > 2 * WIDE || y + h > 512)
        return 0;
    for (int k = 0; k < h; k++)
        memcpy(to + k * w, file + HEAD + ((y + k) * WIDE + x - WIDE) * 2, (size_t)w * 2);
    return 1;
}

static int point(const u16 *part, int w, int x, int y) { return part[y * w + x / 4] >> x % 4 * 4 & 15; }
static void set_point(u16 *part, int w, int x, int y, int colour)
{
    u16 *p = &part[y * w + x / 4];
    *p = (u16)((*p & ~(15 << x % 4 * 4)) | colour << x % 4 * 4);
}

/* "ft." at (x, y) of part a becomes "m"; the colours of the paint behind it are paint and those in keep */
static void write_m(const Area *a, int x, int y, int paint, const char *keep)
{
    static const char *const m[6] = {"..##.###.###.", "..###.###.##.", ".##..##..##..", ".##..##..##..", "##..##..##..#", "##..##..###.."};
    u16 part[0x1A * 122];
    gpu_store(a->x, a->y, a->w, a->h, part);
    for (int j = 0; j < 21; j++)
        for (int i = 0; i < 15; i++)
            if (!strchr(keep, "0123456789abcdef"[point(part, a->w, x + i, y + j)]))
                set_point(part, a->w, x + i, y + j, paint);
    for (int j = 0; j < 6; j++)
        for (int i = 0; i < 13; i++)
            if (m[j][i] == '#')
                set_point(part, a->w, x + i, y + 9 + j, 13);
    gpu_load(a->x, a->y, a->w, a->h, part);
}

/* main_sel.c, when its pictures are there: the labels of the courses' figures */
void port_unit_labels(void)
{
    enum { MAX = 0xB0100 };
    static const char name[] = "\\TITLE\\MAIN_SEL.FBD;1";
    static u8 *file;
    if (opt_metres == port_other_menus())
        return;
    if (opt_metres && !ks_there()) {
        static const u8 pipe_lines[4] = {4, 51, 75, 101};
        write_m(&race_labels, 88, 4, 5, "345f");
        for (int i = 0; i < 4; i++)
            write_m(&pipe_labels, 0, pipe_lines[i], 2, "23f");
        return;
    }
    if (!file)
        file = big_buffer(MAX);
    int size = opt_metres ? cd_read_second(name, file, MAX) : cd_read_file(name, file, MAX);
    if (size > 20) {
        load_part(file, size, &race_labels);
        load_part(file, size, &pipe_labels);
    }
}

/* Hud_SetPictures: "km/h" in place of "mph" */
void port_speed_picture(void)
{
    static const char *const own[9] = {
        "....##............#.##..", "....##...........#..##..", "...##............#.##...",
        "...##.##..##.##.#..####.", "...####..######.#..##.##", "..###...##.#.##.#.##.##.",
        "..####..##.#.##.#.##.##.", "..##.##.#.#.##.#.##.##..", ".##..##.#.#.##.#.##.##.."};
    enum { MAX = 0x32000 };
    static u8 *file;
    static int size;
    if (!opt_metres)
        return;
    if (!file) {
        file = big_buffer(MAX);
        size = ks_there() ? cd_read_second("\\DATA\\EFFECT\\EFCT_FR.FBD;1", file, MAX) : 0;
    }
    if (ks_there() && size > 20) {
        load_part(file, size, &speed_unit);
        return;
    }
    u16 part[6 * 16];
    memset(part, 0xFF, sizeof part);
    for (int pass = 0; pass < 2; pass++) /* a dark edge, then the letters */
        for (int j = 0; j < 9; j++)
            for (int i = 0; i < 24; i++)
                for (int k = 0; k < 9 && own[j][i] == '#'; k++) {
                    int x = i + k % 3 - 1, y = j + 4 + k / 3 - 1;
                    if (x >= 0 && x < 24 && (!pass || k == 4))
                        set_point(part, 6, x, y, pass ? 7 : 1);
                }
    gpu_load(speed_unit.x, speed_unit.y, speed_unit.w, speed_unit.h, part);
}
