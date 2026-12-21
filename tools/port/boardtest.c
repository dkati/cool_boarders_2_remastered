/* Test of the workshop (editor/) and of how the game finds its boards (port/own_boards.c),
 * without the game: sh tools/port/boardtest.sh. Works in build/boardtest, with a cb2.ini of its own and
 * the image in original_rom/usa to find the disc. Leaves pictures of the window there. */
#include <windows.h>
#include <shellapi.h>
#include <shlobj.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "prize_boards.h"
#include "../../editor/editor.h"
#include "../../port/settings.h"
#include "../../port/discs.h"
#include "../../port/controls.h"
#include "../../port/clothes.h"

int sound_has_track(int track), sound_read_track(int track, unsigned sector, void *out);

int port_own_boards_find(void), port_own_boards(void), port_own_board_now(int player), port_own_board_kind(int player);
int port_own_board_use(int player, int n), port_own_boards_of(int style), port_own_boards_first(int style);
int port_own_board_style(int player, int style);
void port_own_clothes_find(int16_t *sel), port_own_clothes_wear(int player, int rider, int *jacket, int *trousers);
int port_own_clothes_of(int who, int kind);
void port_own_clothes_race(int player, int x, int cy);
void port_own_board_load(int player, int cx, int cy, int x, int y), port_own_board_word(int x, int y);

/* in place of gpu.c: the video memory */
static uint16_t vram[512][1024];
void gpu_load(int x, int y, int w, int h, const uint16_t *p);
void gpu_load(int x, int y, int w, int h, const uint16_t *p)
{
    for (int i = 0; i < h; i++)
        memcpy(&vram[y + i][x], p + i * w, (size_t)w * 2);
}
void gpu_store(int x, int y, int w, int h, uint16_t *p);
void gpu_store(int x, int y, int w, int h, uint16_t *p)
{
    for (int i = 0; i < h; i++)
        memcpy(p + i * w, &vram[y + i][x], (size_t)w * 2);
}

static int shown(const Board *b, int cx, int cy, int x, int y)
{
    int same = !memcmp(&vram[cy][cx], b->colours, 512);
    for (int i = 0; i < BOARD_H; i++)
        same &= !memcmp(&vram[y + i][x], b->points + i * BOARD_W, BOARD_W);
    return same;
}

static int wrong;
#define CHECK(what) do { if (!(what)) { wrong++; printf("wrong: %s (line %d)\n", #what, __LINE__); } } while (0)

static void pump(int ms);

/* What a window shows now, without asking it to paint again */
static uint32_t *on_screen(HWND w, int *n)
{
    RECT r;
    GetClientRect(w, &r);
    BITMAPINFO info = {{sizeof info.bmiHeader, r.right, -r.bottom, 1, 32, BI_RGB, 0, 0, 0, 0, 0}, {{0, 0, 0, 0}}};
    HDC from = GetDC(w), dc = CreateCompatibleDC(from);
    void *q = NULL;
    HBITMAP map = CreateDIBSection(dc, &info, DIB_RGB_COLORS, &q, NULL, 0);
    HGDIOBJ before = SelectObject(dc, map);
    BitBlt(dc, 0, 0, r.right, r.bottom, from, 0, 0, SRCCOPY);
    GdiFlush();
    *n = r.right * r.bottom * 4;
    uint32_t *out = malloc((size_t)*n);
    memcpy(out, q, (size_t)*n);
    SelectObject(dc, before);
    DeleteObject(map);
    DeleteDC(dc);
    ReleaseDC(w, from);
    return out;
}

/* The 3D view: the side that looks at us has the picture of that side, all the way round */
static void check_preview(void)
{
    enum { W = 416, H = 166 };
    static uint32_t out[W * H];
    static Picture p;
    for (int i = 0; i < BOARD_POINTS; i++)
        p.p[i] = i / BOARD_W < SIDE_H ? colour_of(255, 0, 0) : colour_of(0, 0, 255);
    for (int step = 0; step < 24; step++) {
        double turn = 0.1 + step * 6.283185307 / 24;
        int side = preview_draw(&p, out, W, H, turn, -0.12, 0), count[2] = {0, 0};
        for (int i = 0; i < W * H; i++) {
            int r = (int)(out[i] >> 16 & 255), b = (int)(out[i] & 255);
            count[0] += r > 2 * b;
            count[1] += b > 2 * r;
        }
        CHECK(side == (cos(turn) < 0) || fabs(cos(turn)) < 0.15);
        if (fabs(cos(turn)) > 0.4)
            CHECK(count[side] > 3000 && count[!side] == 0);
        for (int y = 0; y < H; y++) /* not cut off */
            CHECK(!out[y * W] && !out[y * W + W - 1]);
    }
}

/* After the window has another size the board and the colours are as if painted anew */
static void check_resize(HWND all, HWND w)
{
    static const int ids[2] = {140, 141}, by[4][2] = {{120, 0}, {0, 90}, {-70, -50}, {-50, -40}};
    for (int i = 0; i < 4; i++) {
        RECT r;
        GetWindowRect(all, &r);
        SetWindowPos(all, NULL, 0, 0, r.right - r.left + by[i][0], r.bottom - r.top + by[i][1], SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
        pump(100);
        for (int k = 0; k < 2; k++) {
            HWND one = GetDlgItem(w, ids[k]);
            int n, m;
            uint32_t *now = on_screen(one, &n), *anew;
            InvalidateRect(one, NULL, FALSE);
            UpdateWindow(one);
            anew = on_screen(one, &m);
            CHECK(n == m && n > 1000 && !memcmp(now, anew, (size_t)n));
            free(now);
            free(anew);
        }
    }
}

static void window_picture(HWND w, const char *path)
{
    RECT r;
    void *q;
    GetWindowRect(w, &r);
    int wide = r.right - r.left, high = r.bottom - r.top;
    BITMAPINFO i = {{sizeof i.bmiHeader, wide, -high, 1, 32, BI_RGB, 0, 0, 0, 0, 0}, {{0, 0, 0, 0}}};
    HDC dc = CreateCompatibleDC(NULL);
    HBITMAP b = CreateDIBSection(dc, &i, DIB_RGB_COLORS, &q, NULL, 0);
    SelectObject(dc, b);
    PrintWindow(w, dc, 2);
    GdiFlush();
    BITMAPFILEHEADER h = {0x4D42, 54 + (DWORD)(wide * high * 4), 0, 0, 54};
    FILE *f = fopen(path, "wb");
    if (f) {
        fwrite(&h, 14, 1, f);
        fwrite(&i.bmiHeader, 40, 1, f);
        fwrite(q, 4, (size_t)(wide * high), f);
        fclose(f);
    }
    DeleteDC(dc);
    DeleteObject(b);
}

static void pump(int ms)
{
    MSG m;
    for (DWORD end = GetTickCount() + (DWORD)ms; GetTickCount() < end; Sleep(5))
        while (PeekMessageW(&m, NULL, 0, 0, PM_REMOVE))
            if (!workshop_message(&m)) {
                TranslateMessage(&m);
                DispatchMessageW(&m);
            }
}

static int prizes; /* in place of cups.c: all four cups are won */
int port_cup_prizes(void), port_prize_board(int n);
int port_cup_prizes(void) { return prizes; }
int port_prize_board(int n) { return prizes && n < NEON_BOARDS; }
int cd_read_file(const char *name, uint8_t *out, unsigned max); /* in place of cdrom.c */
int cd_read_file(const char *name, uint8_t *out, unsigned max)
{
    char folder[60] = "";
    const char *end = strrchr(name, '\\');
    for (int i = 1; name + i < end; i++)
        folder[i - 1] = name[i] == '\\' ? '/' : name[i], folder[i] = 0;
    uint8_t *p = game_file(0, folder, end + 1, max);
    if (!p)
        return -1;
    memcpy(out, p, max);
    free(p);
    return (int)max;
}

int video_has_clothes(void) { return 1; } /* port/video.c */
static int sharp_clothes; /* 1 = own clothes came in full colours: on the chest, not on the face */
void video_clothes(int x, int y, int deep, const uint8_t *rgba)
{
    const uint8_t *chest = rgba + (20 * 8 * 128 * 8 + 12 * 8) * 4, *face = rgba + (20 * 8 * 128 * 8 + 110 * 8) * 4;
    sharp_clothes = x == 0x240 && y == 0 && !deep && chest[3] == 255 && face[3] == 0;
}

/* Does the game paint Yaggi's first own jacket and pants as the workshop does? */
static int clothes_paint(int trousers)
{
    static uint16_t points[WEAR_W * WEAR_H], colours[WEAR_COLOURS], got[WEAR_W * WEAR_H], got_colours[WEAR_COLOURS], old[WEAR_W * WEAR_H];
    wchar_t path[MAX_PATH] = L"clothes/";
    WIN32_FIND_DATAW d;
    Clothes c;
    int jacket = 6, worn = trousers;
    HANDLE h = FindFirstFileW(L"clothes/*.jacket", &d);
    if (h == INVALID_HANDLE_VALUE)
        return 0;
    FindClose(h);
    wcscat(path, d.cFileName);
    if (!clothes_read(&c, path, JACKET) || !rider_clothes(0, 0, trousers, points, colours))
        return 0;
    memcpy(old, points, sizeof old);
    gpu_load(0x240, 0, WEAR_W, WEAR_H, points);
    gpu_load(0x300, 0x1ED, 256, 2, colours);
    port_own_clothes_wear(0, 0, &jacket, &worn);
    port_own_clothes_race(0, 0x240, 0x1ED);
    gpu_store(0x240, 0, WEAR_W, WEAR_H, got);
    gpu_store(0x300, 0x1ED, 256, 2, got_colours);
    clothes_dress(0, 0, &c, NULL, points, colours);
    return sharp_clothes && !jacket && worn == trousers && memcmp(old, got, sizeof old) && !memcmp(points, got, sizeof got) && !memcmp(colours, got_colours, sizeof colours);
}

static int in_file(const char *name, const char *line) /* how often the file has this line */
{
    char s[2000];
    int n = 0;
    FILE *f = fopen(name, "r");
    while (f && fgets(s, sizeof s, f)) {
        s[strcspn(s, "\r\n")] = 0;
        n += !strcmp(s, line);
    }
    if (f)
        fclose(f);
    return n;
}

static int setting_id(const char *name)
{
    for (int i = 0; i < setting_count; i++)
        if (!strcmp(settings[i].name, name))
            return 100 + i;
    return 0;
}

static void choose(HWND page, int id, int n) /* as the player does in a list */
{
    SendMessageW(GetDlgItem(page, id), CB_SETCURSEL, (WPARAM)n, 0);
    SendMessageW(page, WM_COMMAND, MAKEWPARAM(id, CBN_SELCHANGE), (LPARAM)GetDlgItem(page, id));
}

static void group(HWND set, int n) /* of the settings */
{
    SendMessageW(GetDlgItem(set, 10), LB_SETCURSEL, (WPARAM)n, 0);
    SendMessageW(set, WM_COMMAND, MAKEWPARAM(10, LBN_SELCHANGE), (LPARAM)GetDlgItem(set, 10));
}

/* The check of the disc images. The files here are links to the player's own: they are deleted and written anew, never changed */
static void disc_says(HWND all, HWND set, const wchar_t *us, const wchar_t *japan, const wchar_t *europe, const char *picture)
{
    const wchar_t *want[DISC_COUNT] = {us, japan, europe};
    DiscState state;
    SendMessageW(GetDlgItem(set, 402), BM_CLICK, 0, 0);
    CHECK(!IsWindowEnabled(GetDlgItem(set, 402)));
    for (int i = 0; i < 600 && disc_checking(); i++)
        pump(100);
    pump(200);
    CHECK(!disc_checking() && IsWindowEnabled(GetDlgItem(set, 402)));
    for (int i = 0; i < DISC_COUNT; i++)
        if (wcscmp(disc_state(i, &state), want[i])) {
            printf("disc %d: %ls\n", i, disc_state(i, &state));
            CHECK(0);
        }
    window_picture(all, picture);
}

static void spoil(const wchar_t *path, long at, long less) /* a wrong byte, or a shorter file */
{
    FILE *f = _wfopen(path, L"rb");
    static uint8_t p[4000000];
    size_t n = f ? fread(p, 1, sizeof p, f) : 0;
    if (f)
        fclose(f);
    CHECK(n > 0 && n < sizeof p && DeleteFileW(path));
    p[at] ^= 1;
    if ((f = _wfopen(path, L"wb"))) {
        fwrite(p, 1, n - (size_t)less, f);
        fclose(f);
    }
}

static void check_name(HWND all, HWND set)
{
    HWND box = GetDlgItem(set, 403);
    group(set, 1);
    CHECK(IsWindowVisible(box) && in_file("cb2.ini", "player_name=") == 1);
    SendMessageW(box, WM_LBUTTONDOWN, 0, MAKELPARAM(5, 5));
    for (const char *p = "aB7*"; *p; p++)
        SendMessageW(box, WM_CHAR, (WPARAM)*p, 0);
    CHECK(in_file("cb2.ini", "player_name=AB7<") == 1);
    CHECK(!FindWindowW(L"cb2_letters", NULL)); /* typing closes it */
    SendMessageW(box, WM_KEYDOWN, VK_DOWN, 0);
    HWND letters = FindWindowW(L"cb2_letters", NULL);
    CHECK(letters != NULL);
    RedrawWindow(letters, NULL, NULL, RDW_INVALIDATE | RDW_UPDATENOW);
    Sleep(100); /* until Windows has it on the screen */
    window_picture(letters, "letters.bmp");
    SendMessageW(letters, WM_KEYDOWN, VK_RIGHT, 0);
    SendMessageW(letters, WM_CHAR, VK_RETURN, 0);
    CHECK(in_file("cb2.ini", "player_name=AB7=") == 1 && !FindWindowW(L"cb2_letters", NULL));
    SendMessageW(box, WM_KEYDOWN, VK_LEFT, 0);
    SendMessageW(box, WM_CHAR, 8, 0);
    CHECK(in_file("cb2.ini", "player_name=AB?=") == 1);
    SendMessageW(box, WM_KEYDOWN, VK_LEFT, 0);
    RECT q;
    GetClientRect(box, &q);
    SendMessageW(box, WM_LBUTTONDOWN, 0, MAKELPARAM(q.right * 3 / 8, 5)); /* the second, and the last sign: nothing */
    letters = FindWindowW(L"cb2_letters", NULL);
    GetClientRect(letters, &q);
    SendMessageW(letters, WM_LBUTTONDOWN, 0, MAKELPARAM(q.right - 20, q.bottom - 20)); /* nothing is there */
    CHECK(FindWindowW(L"cb2_letters", NULL) == letters);
    SendMessageW(letters, WM_LBUTTONDOWN, 0, MAKELPARAM(q.right * 10 / 12, q.bottom - 20));
    CHECK(in_file("cb2.ini", "player_name=A?\?=") == 1 && !FindWindowW(L"cb2_letters", NULL));
    SendMessageW(box, WM_LBUTTONDOWN, 0, MAKELPARAM(5, 5));
    SendMessageW(FindWindowW(L"cb2_letters", NULL), WM_CHAR, VK_ESCAPE, 0);
    CHECK(in_file("cb2.ini", "player_name=A?\?=") == 1 && !FindWindowW(L"cb2_letters", NULL));
    pump(100);
    window_picture(all, "player_name.bmp");
    settings_name("????");
    CHECK(in_file("cb2.ini", "player_name=-") == 1);
    workshop_page(SETTINGS_PAGE);
    settings_name("kev");
    CHECK(in_file("cb2.ini", "player_name=KEV?") == 1 && in_file("cb2.ini", "units=metres") == 1);
    group(set, 0);
    CHECK(!IsWindowVisible(box));
}

static void check_discs(HWND all, HWND set)
{
    static const wchar_t good[] = L"Complete and correct";
    #define JP L"original_rom\\japan\\Cool Boarders 2 - Killing Session (Japan) (Track %d).bin"
    #define EU L"original_rom\\europe\\Cool Boarders 2 (Europe) (Track %02d).bin"
    wchar_t path[200];
    DiscState state;
    int n = (int)SendMessageW(GetDlgItem(set, 10), LB_GETCOUNT, 0, 0);
    for (int i = 0; i < n && !IsWindowVisible(GetDlgItem(set, 402)); i++)
        group(set, i);
    if (!discs[DISC_JAPAN].tracks || !discs[DISC_EUROPE].tracks)
        return;
    CHECK(IsWindowVisible(GetDlgItem(set, 402)));
    disc_says(all, set, good, good, good, "discs_good.bmp");
    workshop_page(SETTINGS_PAGE); /* what was found out stays */
    disc_look();
    CHECK(!wcscmp(disc_state(DISC_JAPAN, &state), good) && state == DISC_GOOD);
    _snwprintf(path, 200, JP, 17);
    spoil(path, 1000000, 0);
    disc_look(); /* the file is another one, of the right size */
    CHECK(!wcscmp(disc_state(DISC_JAPAN, &state), L"Found, not checked yet"));
    _snwprintf(path, 200, EU, 7);
    CHECK(DeleteFileW(path));
    _snwprintf(path, 200, EU, 12);
    CHECK(DeleteFileW(path));
    _snwprintf(path, 200, EU, 16);
    spoil(path, 0, 2352);
    disc_says(all, set, good, L"Damaged: track 17. ", L"Missing: tracks 7, 12. Wrong size: track 16. ", "discs_bad.bmp");
}

/* The pictures of the menus change with their switch, and the loading picture that is not chosen is faded */
static void check_shots(HWND all, HWND set)
{
    static uint32_t shot[2][SHOT_W * SHOT_H];
    HWND menus = GetDlgItem(set, setting_id("killing_session_menus"));
    static uint32_t title[SHOT_W * SHOT_H];
    int second = discs[DISC_JAPAN].tracks != 0, europe = discs[DISC_EUROPE].tracks != 0, n = 0, id = setting_id("title_screen");
    CHECK(shot_make(title, SHOT_TITLE, 2, 7) == europe && !shot_make(shot[0], SHOT_MENU, 2, 7));
    CHECK(shot_make(shot[0], SHOT_TITLE, 0, 7) && memcmp(title, shot[0], sizeof title));
    CHECK(SendMessageW(GetDlgItem(set, id), CB_GETCOUNT, 0, 0) == 1 + second + europe);
    for (int what = 0; what < SHOTS; what++) {
        CHECK(shot_make(shot[0], what, 0, 7) && shot_make(shot[1], what, 1, 7) == second);
        CHECK(memcmp(shot[0], shot[1], sizeof shot[0]));
    }
    for (int random = 0; random < 264; random++) /* none is out of the file */
        CHECK(random % 24 || (shot_make(shot[0], SHOT_LOADING, 0, random) && shot_make(shot[1], SHOT_LOADING, 1, random) == second));
    group(set, 6); /* Menus and videos, after Volume */
    pump(100);
    uint32_t *before = on_screen(set, &n), *after;
    window_picture(all, "shots0.bmp");
    SendMessageW(menus, BM_CLICK, 0, 0);
    choose(set, setting_id("killing_session_loading"), 0);
    pump(400);
    after = on_screen(set, &n);
    window_picture(all, "shots1.bmp");
    CHECK(before && after && (!second || memcmp(before, after, (size_t)n)));
    free(before);
    free(after);
    SendMessageW(menus, BM_CLICK, 0, 0);
    choose(set, setting_id("killing_session_loading"), 2);
    choose(set, id, second + europe);
    CHECK(!europe || in_file("cb2.ini", "title_screen=europe") == 1);
    pump(200);
    window_picture(all, "title.bmp");
    choose(set, id, 0);
    CHECK(in_file("cb2.ini", "title_screen=cool_boarders_2") == 1);
}

/* the rider of the guide: every trick, and that the rider moves in the window */
static void check_rider(HWND rider)
{
    enum { W = 192, H = 250, TIMES = 120 };
    static uint32_t p[2][W * H];
    ULONGLONG start = GetTickCount64();
    int n = 0;
    CHECK(rider_load());
    for (int k = 0; k < 13 + 15; k++) {
        static const Trick more[15] = {{TRICK_JUMP, 0, 0, 0, 0}, {TRICK_JUMP, 0, 0, 2, 0}, {TRICK_JUMP, 0, 0, 0, -1}, {TRICK_JUMP, 0, 0, 3, 1},
                                      {TRICK_JUMP, MUTE, METHOD, 0, 0}, {TRICK_BACKSIDE, 0, 0, 1, 0}, {TRICK_ROUND, 0, 0, 0, 0}, {TRICK_RAIL, 0, 0, 0, 0},
                                      {TRICK_PIPE, 0, 0, 2, 0}, {TRICK_PIPE, 0, 0, 0, 1}, {TRICK_PIPE_LEFT, 0, 0, 2, -1}, {TRICK_PIPE_RIGHT, 0, 0, 2, -1},
                                      {TRICK_PIPE, 0, 0, -2, 0}, {TRICK_PIPE_LEFT, STALEFISH, 0, 0, 0}, {TRICK_PIPE, INDY, METHOD, 0, 0}};
        Trick grab = {TRICK_JUMP, SHIFTY + k, 0, 0, 0};
        for (int i = 0; i < TIMES; i += 7) {
            rider_draw(p[i / 7 & 1], W, H, k < 13 ? &grab : &more[k - 13], i);
            CHECK(memcmp(p[0], p[1], sizeof p[0]));
        }
    }
    printf("the rider: %.1f ms for a picture\n", (double)(GetTickCount64() - start) / (28 * (TIMES / 7 + 1)));
    pump(300);
    CHECK(IsWindowVisible(rider));
    uint32_t *a = on_screen(rider, &n), *b;
    pump(400);
    b = on_screen(rider, &n);
    CHECK(a && b && memcmp(a, b, (size_t)n));
    free(a);
    free(b);
}

/* a line of the guide is clicked, the mouse is over another; only lines with a trick have the hand */
static void check_lines(HWND all, HWND guide)
{
    static const struct { int part, x, y, over, hand; const char *picture; } tries[] = {
        {0, 400, 460, 300, 1, "lines0.bmp"}, {1, 400, 230, 330, 1, "lines1.bmp"}, {3, 400, 330, 170, 1, "lines2.bmp"},
        {2, 400, 190, 240, 1, NULL}, {3, 400, 530, 530, 0, NULL}, {4, 400, 330, 170, 1, "lines3.bmp"}, {5, 400, 170, 230, 0, NULL}};
    int n = 0;
    for (int i = 0; i < (int)(sizeof tries / sizeof tries[0]); i++) {
        SendMessageW(GetDlgItem(guide, 10), LB_SETCURSEL, (WPARAM)tries[i].part, 0);
        SendMessageW(guide, WM_COMMAND, MAKEWPARAM(10, LBN_SELCHANGE), (LPARAM)GetDlgItem(guide, 10));
        pump(100);
        uint32_t *before = on_screen(guide, &n), *after;
        SendMessageW(guide, WM_LBUTTONDOWN, 0, MAKELPARAM(tries[i].x, tries[i].y));
        InvalidateRect(guide, NULL, FALSE);
        UpdateWindow(guide);
        after = on_screen(guide, &n);
        int same = 1; /* at the right of the list, where the lines are */
        RECT r;
        GetClientRect(guide, &r);
        for (int k = 0; before && after && k < r.right * r.bottom; k++)
            same &= k % r.right < 232 || before[k] == after[k];
        CHECK(before && after && same == !tries[i].hand);
        free(before);
        SendMessageW(guide, WM_MOUSEMOVE, 0, MAKELPARAM(tries[i].x, tries[i].over));
        UpdateWindow(guide);
        before = on_screen(guide, &n);
        same = 1;
        for (int k = 0; before && after && k < r.right * r.bottom; k++)
            same &= k % r.right < 232 || before[k] == after[k];
        CHECK(same == !tries[i].hand);
        if (tries[i].picture)
            window_picture(all, tries[i].picture);
        SendMessageW(guide, WM_MOUSELEAVE, 0, 0);
        free(before);
        free(after);
    }
    SendMessageW(GetDlgItem(guide, 10), LB_SETCURSEL, 0, 0);
    SendMessageW(guide, WM_COMMAND, MAKEWPARAM(10, LBN_SELCHANGE), (LPARAM)GetDlgItem(guide, 10));
}

/* The window has one size; the grabs are longer than the page, which scrolls to the last of them */
static void check_scroll(HWND all, HWND guide)
{
    int n = 0, m = 0, same = 1;
    InvalidateRect(guide, NULL, FALSE);
    pump(100); /* the page sets its scroll bar after it is painted */
    CHECK(!(GetWindowLongW(all, GWL_STYLE) & (WS_THICKFRAME | WS_MAXIMIZEBOX)));
    SCROLLINFO i = {sizeof i, SIF_ALL, 0, 0, 0, 0, 0};
    CHECK(GetScrollInfo(guide, SB_VERT, &i) && i.nMax + 1 > (int)i.nPage);
    uint32_t *top = on_screen(guide, &n), *end;
    SendMessageW(guide, WM_VSCROLL, SB_BOTTOM, 0);
    UpdateWindow(guide);
    end = on_screen(guide, &m);
    for (int k = 0; top && end && n == m && k < n / 4; k++)
        same &= top[k] == end[k];
    CHECK(top && end && !same && GetScrollPos(guide, SB_VERT) > 0);
    window_picture(all, "guide_end.bmp");
    SendMessageW(guide, WM_VSCROLL, SB_TOP, 0);
    UpdateWindow(guide);
    CHECK(GetScrollPos(guide, SB_VERT) == 0);
    free(top);
    free(end);
}

/* Saves in the box that asks for a board's name */
static int dialogs;
static void CALLBACK say_yes(HWND w, UINT m, UINT_PTR id, DWORD t)
{
    HWND d = GetLastActivePopup(frame);
    (void)w, (void)m, (void)t;
    if (d == frame || !GetDlgItem(d, 400))
        return;
    KillTimer(NULL, id);
    window_picture(d, "name.bmp");
    dialogs++;
    SendMessageW(d, WM_COMMAND, IDOK, 0);
}

static void check_save(HWND editor) /* always into the game's folder */
{
    wchar_t text[100];
    workshop_page(BOARDS);
    for (int id = 200; id < 217; id++) /* all are in the menu */
        CHECK(GetMenuState(GetMenu(frame), (UINT)id, MF_BYCOMMAND) != (UINT)-1);
    CreateDirectoryW(L"elsewhere", NULL);
    CHECK(CopyFileW(L"boards\\a.board", L"elsewhere\\away.board", FALSE) && DeleteFileW(L"elsewhere\\away.board") &&
          CopyFileW(L"boards\\a.board", L"elsewhere\\away.board", FALSE));
    board_open(L"elsewhere\\away.board");
    CHECK(GetFileAttributesW(L"boards\\away.board") == INVALID_FILE_ATTRIBUTES);
    SetTimer(NULL, 0, 200, say_yes);
    SendMessageW(editor, WM_COMMAND, 126, 0);
    CHECK(dialogs == 1 && DeleteFileW(L"boards\\away.board"));
    SendMessageW(editor, WM_COMMAND, 126, 0); /* it is there now: no question */
    CHECK(dialogs == 1 && GetFileAttributesW(L"boards\\away.board") != INVALID_FILE_ATTRIBUTES);
    DeleteFileW(L"boards\\away.board");
    SendMessageW(editor, WM_COMMAND, 200, 0); /* a new one gets a name that is free */
    SetTimer(NULL, 0, 200, say_yes);
    SendMessageW(editor, WM_COMMAND, 126, 0);
    GetWindowTextW(frame, text, 100);
    CHECK(dialogs == 2 && !wcscmp(text, L"My board - Cool Boarders 2 workshop") && DeleteFileW(L"boards\\My board.board"));
}

static void press(int vk, LPARAM more) /* for the line that waits */
{
    MSG m = {.message = WM_KEYDOWN, .wParam = (WPARAM)vk, .lParam = 1 | (LPARAM)MapVirtualKeyW((UINT)vk, MAPVK_VK_TO_VSC) << 16 | more};
    CHECK(controls_message(&m) == 1);
}

static void check_controls(HWND all)
{
    HWND page = FindWindowExW(all, NULL, L"cb2_controls", NULL);
    wchar_t text[80];
    workshop_page(CONTROLS_PAGE);
    pump(200);
    CHECK(IsWindowVisible(page) && !GetMenu(all));
    window_picture(all, "controls.bmp");
    CHECK(in_file("cb2.ini", "key_cross=Z") == 1 && in_file("cb2.ini", "pad_fast_forward=touchpad") == 1 && in_file("cb2.ini", "key_l2=1") == 1);
#define CLICK(id) SendMessageW(GetDlgItem(page, id), BM_CLICK, 0, 0)
    CLICK(100 + CONTROL_cross); /* a key that nothing else has */
    GetWindowTextW(GetDlgItem(page, 100 + CONTROL_cross), text, 80);
    CHECK(!wcscmp(text, L"Press a key..."));
    press(VK_F5, 0); /* not this one, */
    press('J', 1 << 30); /* and not while it is still held */
    CHECK(opt_keys[CONTROL_cross] == K_Z);
    pump(100);
    press('J', 0);
    CHECK(opt_keys[CONTROL_cross] == K_J && in_file("cb2.ini", "key_cross=J") == 1 && in_file("cb2.ini", "key_cross=Z") == 0);
    CLICK(100 + CONTROL_square); /* one that R1 has: they change places */
    press('W', 0);
    CHECK(in_file("cb2.ini", "key_square=W") == 1 && in_file("cb2.ini", "key_r1=A") == 1);
    CLICK(100 + CONTROL_start);
    press(VK_ESCAPE, 0);
    CHECK(opt_keys[CONTROL_start] == K_Enter);
    CLICK(100 + CONTROL_select);
    press(VK_CONTROL, 1 << 24);
    CHECK(opt_keys[CONTROL_select] == K_RightCtrl);
    CLICK(100 + CONTROL_circle);
    press(VK_SHIFT, 0);
    CHECK(opt_keys[CONTROL_circle] == K_LeftShift);
    CHECK(in_file("cb2.ini", "f9_snow_ruins=true") == 1);
    CLICK(301);
    CHECK(!opt_f9 && in_file("cb2.ini", "f9_snow_ruins=false") == 1);
    controls_pad_now(0);
    CLICK(200 + CONTROL_fast_forward); /* the stick is no button, L2 is triangle's then */
    controls_pad_now(1 << 22);
    CHECK(opt_pads[CONTROL_fast_forward] == B_touchpad);
    pump(100);
    window_picture(all, "controls_wait.bmp");
    CLICK(200 + CONTROL_fast_forward);
    controls_pad_now(0);
    controls_pad_now(1 << 8);
    CHECK(in_file("cb2.ini", "pad_fast_forward=l2") == 1 && in_file("cb2.ini", "pad_l2=touchpad") == 1);
    int faster = 0; /* and what the game makes of it */
    CHECK(controls_pad(1 << 8, &faster) == 0 && faster);
    faster = 0;
    CHECK(controls_pad(1 << 16 | 1 << 14 | 1 << 23, &faster) == (1 << 8 | 1 << 14 | 1 << 7) && !faster);
    CHECK(controls_keys(&faster) == 0);
    pump(200);
    window_picture(all, "controls_new.bmp");
    RECT full;
    GetWindowRect(all, &full);
    SetWindowPos(all, NULL, 0, 0, 100, 100, SWP_NOMOVE | SWP_NOZORDER);
    pump(200);
    window_picture(all, "controls_small.bmp");
    SetWindowPos(all, NULL, 0, 0, full.right - full.left, full.bottom - full.top, SWP_NOMOVE | SWP_NOZORDER);
}

static void check_clothes(HWND all)
{
    HWND page = FindWindowExW(all, NULL, L"cb2_clothes", NULL);
    wchar_t text[80];
    workshop_page(CLOTHES_PAGE);
    pump(100);
    window_picture(all, "clothes_first.bmp");
#define PRESS(id) SendMessageW(GetDlgItem(page, id), BM_CLICK, 0, 0)
    CHECK(SendMessageW(GetDlgItem(page, 100), CB_GETCOUNT, 0, 0) == 3 && !IsWindowVisible(GetDlgItem(page, 104)));
    PRESS(101); /* new, for Yaggi */
    CHECK(in_file("clothes/Yaggi jacket 1.jacket", "rider = yaggi") == 1 && IsWindowVisible(GetDlgItem(page, 104)));
    choose(page, 105, 4);
    PRESS(121);
    CHECK(in_file("clothes/Yaggi jacket 1.jacket", "pattern = checks") == 1 && in_file("clothes/Yaggi jacket 1.jacket", "edges = 202830") == 1 &&
          in_file("clothes/Yaggi jacket 1.jacket", "zip = 606468") == 0 && in_file("clothes/Yaggi jacket 1.jacket", "# zip = 606468") == 1);
    PRESS(102); /* a copy, with another name */
    SetWindowTextW(GetDlgItem(page, 104), L" My: coat. ");
    SendMessageW(GetDlgItem(page, 104), WM_KEYDOWN, VK_RETURN, 0);
    CHECK(in_file("clothes/My- coat.jacket", "pattern = checks") == 1 && in_file("clothes/Yaggi jacket 2.jacket", "rider") <= 0);
    CHECK(SendMessageW(GetDlgItem(page, 100), CB_GETCOUNT, 0, 0) == 5 && SendMessageW(GetDlgItem(page, 100), CB_GETCURSEL, 0, 0) == 3);
    PRESS(201);
    choose(page, 205, 10);
    PRESS(220);
    pump(100);
    window_picture(all, "clothes.bmp");
    PRESS(12); /* Cindy has none yet */
    CHECK(SendMessageW(GetDlgItem(page, 100), CB_GETCOUNT, 0, 0) == 3 && SendMessageW(GetDlgItem(page, 100), CB_GETCURSEL, 0, 0) == 0);
    PRESS(201);
    pump(100);
    window_picture(all, "clothes_cindy.bmp");
    PRESS(13);
    PRESS(201);
    CHECK(!IsWindowEnabled(GetDlgItem(page, 221))); /* a belt under her jacket */
    PRESS(10);
    GetWindowTextW(GetDlgItem(page, 104), text, 80);
    CHECK(!wcscmp(text, L"My- coat"));
    RECT r;
    GetWindowRect(all, &r);
    SetWindowPos(all, NULL, 0, 0, 100, 100, SWP_NOMOVE | SWP_NOZORDER);
    pump(100);
    window_picture(all, "clothes_small.bmp");
    SetWindowPos(all, NULL, 0, 0, r.right - r.left, r.bottom - r.top, SWP_NOMOVE | SWP_NOZORDER);

    /* the game: two jackets and one pair of pants for Yaggi, none for Jin, and pants for the other two */
    int16_t sel[10] = {0, 0, 7, 6, 0, 2, 0, 1, 6, 0};
    port_own_clothes_find(sel);
    CHECK(port_own_clothes_of(0, 0) == 2 && port_own_clothes_of(0, 1) == 1 && !port_own_clothes_of(1, 0) && port_own_clothes_of(2, 1) == 1);
    CHECK(sel[2] == 7 && sel[3] == 6 && sel[7] == 1 && sel[8] == 6);
    CHECK(clothes_paint(0));
    CHECK(DeleteFileW(L"clothes/My- coat.jacket"));
    port_own_clothes_find(sel); /* the other one is now the first */
    CHECK(sel[2] == 6 && sel[3] == 6 && sel[8] == 6);
    port_own_clothes_find(sel);
    CHECK(sel[2] == 6);
    CHECK(clothes_paint(2));
    CHECK(DeleteFileW(L"clothes/Yaggi jacket 1.jacket"));
    port_own_clothes_find(sel);
    CHECK(sel[2] == 0 && sel[3] == 6);

    static const struct { const char *name, *file; int jackets, pants; } others[6] = { /* the six after the first four */
        {"Boss", "boss", 2, 1}, {"Gray", "gray", 1, 1}, {"Snowman", "snowman", 1, 1}, {"Jicchi", "jicchi", 4, 4}, {"Nick", "nick", 4, 4}, {"Kelly", "kelly", 4, 4}};
    for (int i = 0; i < 6; i++) {
        char path[80], line[40];
        PRESS(14 + i);
        CHECK(SendMessageW(GetDlgItem(page, 100), CB_GETCOUNT, 0, 0) == others[i].jackets && SendMessageW(GetDlgItem(page, 200), CB_GETCOUNT, 0, 0) == others[i].pants);
        PRESS(101);
        choose(page, 105, 7);
        PRESS(201);
        choose(page, 205, 1);
        snprintf(line, sizeof line, "rider = %s", others[i].file);
        snprintf(path, sizeof path, "clothes/%s jacket 1.jacket", others[i].name);
        CHECK(in_file(path, line) == 1);
        snprintf(path, sizeof path, "clothes/%s pants 1.pants", others[i].name);
        CHECK(in_file(path, line) == 1);
        CHECK(IsWindowEnabled(GetDlgItem(page, 120)) == (i != 2) && IsWindowEnabled(GetDlgItem(page, 222)) == (i != 2)); /* Snowman's sleeves and knees */
        pump(100);
        snprintf(path, sizeof path, "clothes_%s.bmp", others[i].file);
        window_picture(all, path);
    }
    /* a picture of one's own: on Kelly's chest, then another one, moved, and gone again */
    static uint8_t red_blue[40 * 30 * 4];
    Clothes with;
    for (int i = 0; i < 40 * 30; i++)
        memcpy(&red_blue[i * 4], i % 40 < 20 ? "\x10\x20\xE0\xFF" : "\xE0\x40\x10\xFF", 4);
    CHECK(clothes_read(&with, L"clothes/Kelly jacket 1.jacket", JACKET) && !with.logo[LOGO_FRONT].picture);
    with.logo[LOGO_FRONT] = clothes_new_logo(&with, LOGO_FRONT, cloth_picture(red_blue, 40, 30));
    CHECK(clothes_write(&with, L"clothes/Kelly jacket 1.jacket"));
    clothes_page_show();
    PRESS(130);
    HWND logo = FindWindowW(L"cb2_logo", NULL);
    CHECK(logo != NULL);
    SendMessageW(GetDlgItem(logo, 1), TBM_SETPOS, TRUE, 30);
    SendMessageW(GetDlgItem(logo, 3), TBM_SETPOS, TRUE, -5);
    SendMessageW(logo, WM_HSCROLL, 0, 0);
    CHECK(clothes_read(&with, L"clothes/Kelly jacket 1.jacket", JACKET) && with.logo[LOGO_FRONT].size == 30 && with.logo[LOGO_FRONT].y == -5);
    CHECK(with.logo[LOGO_FRONT].picture == cloth_picture(red_blue, 40, 30) && !with.logo[LOGO_FRONT].cut && with.pattern == DOTS);
    RedrawWindow(logo, NULL, NULL, RDW_INVALIDATE | RDW_UPDATENOW | RDW_ALLCHILDREN);
    Sleep(100);
    window_picture(logo, "logo.bmp");
    pump(100);
    window_picture(all, "clothes_logo.bmp");
    CHECK(!image_load(&(Image){0}, L"cb2.ini", LOGO_MOST));
    if (FindWindowW(L"cb2_logo", NULL) && logo_take(L"logo.bmp"))
        CHECK(clothes_read(&with, L"clothes/Kelly jacket 1.jacket", JACKET) && with.logo[LOGO_FRONT].picture->w == LOGO_MOST && with.logo[LOGO_FRONT].size == 30);
    SendMessageW(logo, WM_COMMAND, 6, 0);
    CHECK(!FindWindowW(L"cb2_logo", NULL));
    CHECK(clothes_read(&with, L"clothes/Kelly jacket 1.jacket", JACKET) && !with.logo[LOGO_FRONT].picture);

    int16_t guests[10] = {4, 0, 6, 6, 0, 6, 0, 6, 7, 0};
    port_own_clothes_find((int16_t[10]){0}); /* a player cannot wear what the game does not know yet */
    port_own_clothes_find(guests);
    for (int i = 4; i < 10; i++)
        CHECK(port_own_clothes_of(i, 0) == 1 && port_own_clothes_of(i, 1) == 1);
    CHECK(guests[2] == 6 && guests[3] == 6 && guests[7] == 6 && guests[8] == 0);
    PRESS(10);

    clothes_page_show(); /* and the workshop without them */
    CHECK(SendMessageW(GetDlgItem(page, 100), CB_GETCURSEL, 0, 0) == 0 && SendMessageW(GetDlgItem(page, 100), CB_GETCOUNT, 0, 0) == 3);
}

static void pages(HWND all)
{
    check_clothes(all);
    HWND set = FindWindowExW(all, NULL, L"cb2_settings", NULL), music = FindWindowExW(set, NULL, L"cb2_music", NULL);
    wchar_t text[300];
    FILE *f;

    /* the settings: what is there stays, changes are in the file at once */
    if ((f = fopen("cb2.ini", "a"))) {
        fputs("graphics=ps1\n", f);
        fclose(f);
    }
    workshop_page(SETTINGS_PAGE);
    pump(200);
    for (int i = 0; i < (int)SendMessageW(GetDlgItem(set, 10), LB_GETCOUNT, 0, 0); i++) { /* the groups */
        char name[40];
        group(set, i);
        pump(100);
        snprintf(name, sizeof name, "settings%d.bmp", i);
        window_picture(all, name);
    }
    check_shots(all, set);
    check_discs(all, set);
    check_name(all, set);
    GetWindowTextW(all, text, 300);
    CHECK(!wcscmp(text, L"Cool Boarders 2 workshop") && !GetMenu(all));
    CHECK(IsWindowVisible(set) && !IsWindowVisible(music));
    CHECK(SendMessageW(GetDlgItem(set, setting_id("graphics")), CB_GETCURSEL, 0, 0) == 1);
    int was = (int)SendMessageW(GetDlgItem(set, setting_id("skip_intro")), BM_GETCHECK, 0, 0);
    SendMessageW(GetDlgItem(set, setting_id("skip_intro")), BM_CLICK, 0, 0);
    CHECK(in_file("cb2.ini", was ? "skip_intro=false" : "skip_intro=true") == 1);
    choose(set, setting_id("fast_forward"), 4);
    choose(set, setting_id("screen_effect"), 2);
    choose(set, setting_id("resolution"), 12);
    CHECK(in_file("cb2.ini", "fast_forward=6") == 1 && in_file("cb2.ini", "screen_effect=crt") == 1 &&
          in_file("cb2.ini", "resolution=12") == 1);
    for (int i = 0; i < setting_count; i++) { /* each is somewhere, and none has become two */
        char s[64];
        int n = 0;
        if (strncmp(settings[i].name, "playlist", 8) && !is_control(i)) /* the playlist's are in its own window */
            CHECK(GetDlgItem(set, 100 + i) != NULL);
        if ((f = fopen("cb2.ini", "r"))) {
            for (char line[2000]; fgets(line, sizeof line, f);)
                n += !strncmp(line, settings[i].name, strlen(settings[i].name)) && line[strlen(settings[i].name)] == '=';
            fclose(f);
        }
        snprintf(s, sizeof s, "%s is %d times in cb2.ini", settings[i].name, n);
        if (n != 1 && i)
            printf("%s\n", s), wrong++;
    }
    static wchar_t disc[PATH_LONG];
    CHECK(settings_read(disc));
    DeleteFileW(L"cb2.ini"); /* a new player */
    workshop_page(BOARDS);
    workshop_page(SETTINGS_PAGE);
    CHECK(in_file("cb2.ini", "fast_forward=6") == 1 && in_file("cb2.ini", "extra_clothes=true") == 1);

    /* the music: the playlist is the last choice in both lists */
    group(set, 4);
    pump(100);
    window_picture(all, "unused.bmp");
    HWND menus = GetDlgItem(set, setting_id("menu_music")), races = GetDlgItem(set, setting_id("race_music"));
    int last = (int)SendMessageW(menus, CB_GETCOUNT, 0, 0) - 1;
    choose(set, setting_id("menu_music"), last);
    CHECK(IsWindowVisible(music)); /* it is there when it is chosen */
    CHECK(in_file("cb2.ini", "playlist_in_menus=true") == 1 && in_file("cb2.ini", "menu_music=europe") == 1);
    choose(set, setting_id("menu_music"), 0);
    CHECK(!IsWindowVisible(music));
    CHECK(in_file("cb2.ini", "playlist_in_menus=false") == 1 && in_file("cb2.ini", "menu_music=cool_boarders_2") == 1);
    pump(200);
    HWND list = GetDlgItem(music, 100);
    int european = discs[DISC_EUROPE].tracks != 0, all_songs = 16 + (discs[DISC_JAPAN].tracks ? 4 : 0) + (european ? 14 : 0);
    int songs = (int)SendMessageW(list, LVM_GETITEMCOUNT, 0, 0);
    CHECK(!IsWindowVisible(music) && IsWindowVisible(set) && songs == all_songs);
    CHECK(in_file("cb2.ini", "playlist=false") == 1);
    choose(set, setting_id("race_music"), (int)SendMessageW(races, CB_GETCOUNT, 0, 0) - 1);
    CHECK(IsWindowVisible(music));
    CHECK(GetFileAttributesW(L"playlist.m3u8") == INVALID_FILE_ATTRIBUTES); /* only looked at */
    static wchar_t here[MAX_PATH];
    if ((f = fopen("song.wav", "wb"))) { /* a second of a tone */
        static int16_t tone[44100];
        uint32_t head[11] = {0x46464952, 88236, 0x45564157, 0x20746D66, 16, 0x10001, 44100, 88200, 0x100002, 0x61746164, 88200};
        for (int i = 0; i < 44100; i++)
            tone[i] = (int16_t)(3000 * sin(i * 0.0627));
        fwrite(head, 4, 11, f);
        fwrite(tone, 2, 44100, f);
        fclose(f);
    }
    GetFullPathNameW(L"song.wav", MAX_PATH, here, NULL);
    HDROP drop = GlobalAlloc(GHND, sizeof(DROPFILES) + sizeof here);
    DROPFILES *d = GlobalLock(drop);
    d->pFiles = sizeof *d;
    d->fWide = TRUE;
    wcscpy((wchar_t *)(d + 1), here);
    GlobalUnlock(drop);
    SendMessageW(music, WM_DROPFILES, (WPARAM)drop, 0);
    CHECK(SendMessageW(list, LVM_GETITEMCOUNT, 0, 0) == all_songs + 1);
    CHECK(in_file("cb2.ini", "playlist=true") == 1 && in_file("playlist.m3u8", european ? "disc:204" : "disc:4") == 1);
    pump(200);
    window_picture(all, "music.bmp");
    RECT full;
    GetWindowRect(all, &full);
    SetWindowPos(all, NULL, 0, 0, 100, 100, SWP_NOMOVE | SWP_NOZORDER); /* as small as it can be */
    pump(200);
    window_picture(all, "small.bmp");
    SetWindowPos(all, NULL, 0, 0, full.right - full.left, full.bottom - full.top, SWP_NOMOVE | SWP_NOZORDER);
    SendMessageW(GetDlgItem(music, 106), BM_CLICK, 0, 0); /* shuffle */
    CHECK(in_file("cb2.ini", "playlist_shuffle=true") == 1);
    /* the game runs (a window like its own) and the list is changed: it has to be started again */
    WNDCLASSA like = {.lpfnWndProc = DefWindowProcA, .lpszClassName = "cb2"};
    RegisterClassA(&like);
    HWND game = CreateWindowA("cb2", "", WS_POPUP, 0, 0, 10, 10, NULL, NULL, NULL, NULL);
    GetWindowTextW(GetDlgItem(music, 107), text, 300);
    CHECK(!wcsstr(text, L"Close it and start it again"));
    SendMessageW(GetDlgItem(music, 106), BM_CLICK, 0, 0);
    GetWindowTextW(GetDlgItem(music, 107), text, 300);
    CHECK(wcsstr(text, L"Close it and start it again") != NULL);
    window_picture(all, "restart.bmp");
    DestroyWindow(game);
    pump(500);
    GetWindowTextW(GetDlgItem(music, 107), text, 300);
    CHECK(!wcsstr(text, L"Close it and start it again"));
    workshop_page(BOARDS);
    CHECK(GetMenu(all) && !IsWindowVisible(music));
    workshop_page(SETTINGS_PAGE);
    CHECK(IsWindowVisible(music));
    group(set, 0);
    CHECK(!IsWindowVisible(music));
    CHECK(SendMessageW(list, LVM_GETITEMCOUNT, 0, 0) == all_songs + 1);
    CHECK(in_file("cb2.ini", "playlist=true") == 1 && in_file("cb2.ini", "playlist_shuffle=false") == 1);

    /* the disc's music can be read, and only whole images are taken */
    static unsigned char raw[2352];
    CHECK(sound_has_track(5) && sound_read_track(5, 2000, raw) && !sound_has_track(1));
    CHECK(!disc_good(L"song.wav"));
    CHECK(disc_good(disc));
    settings_disc(disc);
    game_files();
    CHECK(discs[DISC_US].tracks == 21 && in_file("cb2.ini", "playlist_shuffle=false") == 1);
}

static double difference(const Picture *a, const Picture *b) /* mean, 0 to 255, on the board */
{
    double sum = 0;
    int n = 0;
    for (int i = 0; i < BOARD_POINTS; i++)
        if (outlines[a->style][i]) {
            sum += abs(red(a->p[i]) - red(b->p[i])) + abs(green(a->p[i]) - green(b->p[i])) + abs(blue(a->p[i]) - blue(b->p[i]));
            n += 3;
        }
    return sum / n;
}

static LPARAM place_of(HWND c, int side, int x, int y) /* a point of the board on the canvas, at 96 dpi */
{
    RECT r;
    GetClientRect(c, &r);
    int z = (int)fmin((r.right - 8) / BOARD_W, (r.bottom - 48) / BOARD_H);
    return MAKELPARAM((r.right - BOARD_W * z) / 2 + x * z + z / 2, 20 + side * (SIDE_H * z + 24) + y * z + z / 2);
}

int main(void)
{
    static Picture p, q, r;
    static Board b, c, list[7];
    static uint8_t card[0x20000];
    uint8_t file[BOARD_SIZE];
    FILE *f;

    /* the outlines: our own, then those of the game */
    outlines_make();
    int own[STYLES], same[STYLES] = {0}, real[STYLES] = {0};
    static uint8_t before[STYLES][BOARD_POINTS];
    memcpy(before, outlines, sizeof before);
    game_files();
    for (int s = 0; s < STYLES; s++) {
        own[s] = 0;
        for (int i = 0; i < BOARD_POINTS; i++) {
            own[s] += before[s][i];
            real[s] += outlines[s][i];
            same[s] += before[s][i] == outlines[s][i];
        }
        printf("outline %d: the game's %d points, our own %d, the same in %.1f%%\n", s, real[s], own[s], same[s] * 100.0 / BOARD_POINTS);
        CHECK(real[s] > 6500 && real[s] < 8000 && same[s] > 7800);
    }
    CHECK(designs != NULL);

    /* a picture with few colours keeps them all; black and white stay */
    for (int i = 0; i < BOARD_POINTS; i++)
        p.p[i] = (uint16_t)(i % 250 * 131 & 0x7FFF);
    p.p[16 * 128 + 64] = 0;
    p.p[16 * 128 + 65] = WHITE;
    p.style = 1;
    p.type = 2;
    picture_to_board(&p, &b);
    picture_from_board(&b, &q);
    CHECK(q.style == 1 && q.type == 2 && difference(&p, &q) == 0);
    CHECK(b.colours[BOARD_NONE] == 0 && (b.colours[b.points[16 * 128 + 64]] == 0x8000));
    for (int i = 0; i < BOARD_POINTS; i++)
        if ((b.points[i] == BOARD_NONE) == outlines[1][i]) {
            CHECK(!"the points outside");
            break;
        }

    /* many colours: near them */
    for (int i = 0; i < BOARD_POINTS; i++)
        p.p[i] = colour_of(i % 128 * 2, i / 128 * 4, (i % 128 + i / 128) * 255 / 190);
    int many = count_colours(&p);
    picture_to_board(&p, &b);
    picture_from_board(&b, &q);
    printf("%d colours to %d: mean difference %.2f of 255\n", many, count_colours(&q), difference(&p, &q));
    CHECK(many > 255 && count_colours(&q) <= 255 && difference(&p, &q) < 6);

    /* the file, and a damaged one */
    board_pack(&b, file);
    CHECK(board_unpack(&c, file) && !memcmp(&b, &c, sizeof b));
    file[0x1234] ^= 1;
    CHECK(!board_unpack(&c, file));
    board_pack(&b, file);

    /* a memory card with the board in the blocks 3 and 9 */
    memcpy(card, "MC", 2);
    for (int i = 1; i < 16; i++)
        card[i * 128] = 0xA0;
    card[3 * 128] = 0x51;
    card[3 * 128 + 8] = 9 - 1;
    card[9 * 128] = 0x53;
    memcpy(card + 3 * 0x2000 + 0x200, file, 0x1E00);
    memcpy(card + 9 * 0x2000, file + 0x1E00, BOARD_SIZE - 0x1E00);
    if ((f = fopen("card.mcd", "wb"))) {
        fwrite(card, 1, sizeof card, f);
        fclose(f);
    }
    CHECK(card_boards(L"card.mcd", list, 7) == 1 && !memcmp(&list[0], &b, sizeof b));

    /* out as a PNG and in again */
    CHECK(picture_export(&p, L"board.png"));
    Image m = {0};
    CHECK(image_load(&m, L"board.png", 1024) && m.w == 1024 && m.h == 512);
    Place a = {ACROSS, 0, 0, 0, 0, 0};
    place_fit(&a, &m, COVER);
    q = p;
    picture_clear(&q, WHITE);
    image_put(&q, &m, &a);
    printf("out and in again: mean difference %.2f\n", difference(&p, &q));
    CHECK(difference(&p, &q) < 8);
    for (int i = 0; i < BOARD_POINTS; i++) /* few colours come back as they were */
        r.p[i] = (uint16_t)(i / 128 / 8 * 1057 & 0x7FFF);
    r.style = 0;
    CHECK(picture_export(&r, L"few.png") && image_load(&m, L"few.png", 1024));
    q = r;
    picture_clear(&q, WHITE);
    image_put(&q, &m, &a);
    CHECK(difference(&r, &q) == 0);
    image_free(&m);

    /* what the game does with the folder */
    CreateDirectoryW(L"boards", NULL);
    static const struct { const wchar_t *name; int style, type; } made[] = {
        {L"boards\\b.board", 0, 1}, {L"boards\\a.board", 2, 0}, {L"boards\\c.board", 0, 2}, {L"boards\\d.board", 1, 0}};
    CHECK(port_own_boards_find() == 0 && port_own_board_now(0) == -1 && port_own_board_now(1) == -1);
    port_own_board_load(0, 0x300, 0x1EF, 0x200, 0);
    CHECK(vram[0x1EF][0x301] == 0);
    for (int i = 0; i < 4; i++) {
        b.style = made[i].style;
        b.type = made[i].type;
        b.points[16 * 128 + 64] = (uint8_t)i;
        CHECK(board_write(&b, made[i].name));
    }
    if ((f = fopen("boards/bad.board", "wb"))) {
        fputs("no board", f);
        fclose(f);
    }
    /* sorted by style: b and c (free style), d (all-around), a (alpine) */
    CHECK(port_own_boards_find() == 4 && port_own_boards() == 4);
    CHECK(port_own_board_now(0) == 0 && port_own_board_now(1) == 0 && port_own_board_kind(1) == 1);
    CHECK(port_own_boards_of(0) == 2 && port_own_boards_of(1) == 1 && port_own_boards_of(2) == 1);
    CHECK(port_own_boards_first(0) == 0 && port_own_boards_first(1) == 2 && port_own_boards_first(2) == 3);
    CHECK(port_own_board_style(0, 2) && port_own_board_kind(0) == 8 && port_own_board_use(0, 1) && port_own_board_kind(0) == 2 && port_own_board_kind(1) == 1);
    CHECK(port_own_board_style(0, 1) && port_own_board_now(0) == 2 && port_own_board_style(0, 0) && port_own_board_now(0) == 1); /* the last of the style */
    CHECK(port_own_board_use(1, 2) && port_own_board_kind(1) == 4 && port_own_board_now(0) == 1);
    CHECK(!port_own_board_use(0, 4) && !port_own_board_use(0, -1) && port_own_board_now(0) == 1);
    port_own_board_load(0, 0x300, 0x1EF, 0x200, 0); /* as a race of two does */
    port_own_board_load(1, 0x300, 0x1F6, 0x200, 0x40);
    CHECK(shown(&b, 0x300, 0x1F6, 0x200, 0x40) && !shown(&b, 0x300, 0x1EF, 0x200, 0));
    CHECK(board_read(&c, L"boards\\c.board") && shown(&c, 0x300, 0x1EF, 0x200, 0));
    CHECK(port_own_boards_find() == 4 && port_own_board_now(0) == 1 && port_own_board_now(1) == 2); /* they stay */
    DeleteFileW(L"boards\\c.board");
    CHECK(port_own_boards_find() == 3 && port_own_board_now(0) == 0 && port_own_board_now(1) == 1);
    prizes = 1; /* a neon board in each style, after the player's own */
    CHECK(port_own_boards_find() == 6 && port_own_boards_of(0) == 2 && port_own_boards_of(1) == 2 && port_own_boards_of(2) == 2);
    CHECK(port_own_board_use(0, 1) && port_own_board_kind(0) == 2);
    memset(&vram[0x1EF][0x300], 0, 512);
    port_own_board_load(0, 0x300, 0x1EF, 0x200, 0);
    CHECK(prize_board_glows(&vram[0x1EF][0x300]) && port_own_boards_find() == 6 && port_own_board_now(0) == 1);
    prizes = 0;
    CHECK(port_own_boards_find() == 3 && port_own_board_use(0, 0) && port_own_board_use(1, 1));
    port_own_board_word(0x1A0, 0xF0);
    CHECK(vram[0xF0][0x1A0] == 0xFFFF && vram[0xF8][0x1A0] == 0x8EFF);

    /* the window: draw on it, undo, put a picture on it */
    HWND all = workshop_open(NULL), w = FindWindowExW(all, NULL, L"cb2_editor", NULL), canvas = GetDlgItem(w, 140);
    pump(200);
    CHECK(IsWindowVisible(FindWindowExW(all, NULL, L"cb2_settings", NULL)) && !IsWindowVisible(w)); /* the first tab */
    workshop_page(BOARDS);
    pump(100);
    SendMessageW(canvas, WM_LBUTTONDOWN, 0, place_of(canvas, 0, 30, 10));
    SendMessageW(canvas, WM_MOUSEMOVE, 0, place_of(canvas, 0, 90, 20));
    SendMessageW(canvas, WM_LBUTTONUP, 0, place_of(canvas, 0, 90, 20));
    SendMessageW(GetDlgItem(w, 105), BM_CLICK, 0, 0); /* a filled ellipse */
    SendMessageW(canvas, WM_LBUTTONDOWN, 0, place_of(canvas, 1, 40, 4));
    SendMessageW(canvas, WM_MOUSEMOVE, 0, place_of(canvas, 1, 80, 27));
    SendMessageW(canvas, WM_LBUTTONUP, 0, place_of(canvas, 1, 80, 27));
    pump(300);
    window_picture(all, "drawn.bmp");
    wchar_t text[300];
    GetWindowTextW(all, text, 300);
    CHECK(!wcscmp(text, L"New board * - Cool Boarders 2 workshop") && GetMenu(all));
    GetWindowTextW(GetDlgItem(w, 143), text, 300);
    CHECK(wcsstr(text, L"2 colours") != NULL);
    SendMessageW(all, WM_COMMAND, 205, 0); /* undo, twice */
    SendMessageW(all, WM_COMMAND, 205, 0);
    GetWindowTextW(GetDlgItem(w, 143), text, 300);
    CHECK(wcsstr(text, L"1 colour") != NULL);
    HDROP none = GlobalAlloc(GHND, sizeof(DROPFILES) + 64);
    DROPFILES *d = GlobalLock(none);
    d->pFiles = sizeof *d;
    d->fWide = TRUE;
    wcscpy((wchar_t *)(d + 1), GetFileAttributesW(L"photo.png") == INVALID_FILE_ATTRIBUTES ? L"board.png" : L"photo.png");
    GlobalUnlock(none);
    SendMessageW(w, WM_DROPFILES, (WPARAM)none, 0);
    pump(300);
    window_picture(all, "placing.bmp");
    SendMessageW(GetDlgItem(w, 156), BM_CLICK, 0, 0); /* put it there */
    pump(300);
    window_picture(all, "placed.bmp");
    check_preview();
    check_resize(all, w);
    window_picture(all, "resized.bmp");
    pages(all);
    check_save(w);
    check_controls(all);
    HWND guide = FindWindowExW(all, NULL, L"cb2_guide", NULL);
    workshop_page(GUIDE);
    check_rider(GetDlgItem(guide, 11));
    CHECK(IsWindowVisible(guide) && SendMessageW(GetDlgItem(guide, 10), LB_GETCOUNT, 0, 0) == 7);
    for (int i = 0; i < 7; i++) {
        char name[40];
        SendMessageW(GetDlgItem(guide, 10), LB_SETCURSEL, (WPARAM)i, 0);
        SendMessageW(guide, WM_COMMAND, MAKEWPARAM(10, LBN_SELCHANGE), (LPARAM)GetDlgItem(guide, 10));
        pump(100);
        CHECK(!IsWindowVisible(GetDlgItem(guide, 11)) == (i > 4));
        snprintf(name, sizeof name, "guide%d.bmp", i);
        window_picture(all, name);
        if (i == 5) { /* the end of the longest list */
            SendMessageW(guide, WM_VSCROLL, SB_BOTTOM, 0);
            window_picture(all, "unlockables_end.bmp");
        }
    }
    check_lines(all, guide);
    check_scroll(all, guide);
    SetWindowPos(all, NULL, 0, 0, 1, 1, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE); /* as small as it can be */
    for (int i = 0; i < 6; i++) {
        char name[40];
        SendMessageW(GetDlgItem(guide, 10), LB_SETCURSEL, (WPARAM)i, 0);
        SendMessageW(guide, WM_COMMAND, MAKEWPARAM(10, LBN_SELCHANGE), (LPARAM)GetDlgItem(guide, 10));
        pump(100);
        snprintf(name, sizeof name, "small%d.bmp", i);
        window_picture(all, name);
    }
    printf("%d wrong\n", wrong);
    return wrong != 0;
}

/* no HD pictures in the workshop's test (hd_pictures.c): own_clothes.c finds none */
int hd_any(void) { return 0; }
int hd_known(uint64_t key) { (void)key; return 0; }
uint8_t *hd_load(uint64_t key, int *w, int *h) { (void)key, (void)w, (void)h; return NULL; }
