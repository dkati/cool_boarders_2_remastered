/* The window, the picture and the sound without the game: it is minimized and brought back again and again while
 * frames are drawn. A frame that takes longer than a second is a freeze, and Windows must never take the window for
 * one that does not respond: then it shows a frozen picture in its place. See windowtest.sh */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include "vars.h"
#include "video.h"
#include "runtime.h"

extern u16 gpu_vram[512][1024];
void gpu_gp0(u32 w);
void gpu_reset(void);
void gpu_show(int on);
void gpu_set_display(int x, int y, int mode);
void gpu_load(int x, int y, int w, int h, const u16 *p);

/* what the rest of the game has */
int rt_verbose, rt_pad2;
u16 rt_pad_buttons[2];
void rt_dump_trace(void) {}
void rt_dump_ram(FILE *f) { (void)f; }
void rt_print_counts(void) {}
int cd_skipping(void) { return 0; }
const OverlayInfo *rt_current_overlay(void) { return NULL; }
u32 vars_find(u32 addr) { return addr; }
u8 main_vars[0x60000];
int port_extra_width;
volatile int sound_silent;
void sound_init(int silent) { (void)silent; }

void plat_init(void);
void plat_frame(void);
static volatile LONG count, stop;
static HWND wnd;
static int wrong, hung;

static void check(const char *what, int ms, int least)
{
    LONG before = count, last = before;
    DWORD worst = 0, since = GetTickCount(), end = since + (DWORD)ms;
    while (GetTickCount() < end) {
        Sleep(5);
        hung += IsHungAppWindow(wnd) != 0;
        if (count != last) {
            last = count;
            since = GetTickCount();
        }
        if (GetTickCount() - since > worst)
            worst = GetTickCount() - since;
    }
    int n = (int)(count - before), bad = n < least || worst > 1000 || hung;
    wrong += bad;
    if (bad || least)
        printf("%s: %.1f frames a second, the longest %lu ms%s%s\n", what, n * 1000.0 / ms, worst, hung ? ", Windows says it does not respond" : "", bad ? "   WRONG" : "");
    hung = 0;
    if (worst > 1000)
        for (int i = 0; i < 10 && count == last; i++)
            Sleep(1000);
    if (worst > 1000 && count == last) {
        printf("it is frozen\n");
        fflush(stdout);
        TerminateProcess(GetCurrentProcess(), 1);
    }
}

static int rounds = 60, seconds = 20;

static DWORD WINAPI user(LPVOID arg)
{
    (void)arg;
    for (DWORD id = 0; id != GetCurrentProcessId(); Sleep(10)) /* not the window of a game that is running */
        if ((wnd = FindWindowExA(NULL, wnd, "cb2", NULL)))
            GetWindowThreadProcessId(wnd, &id);
    check("shown, no keys", 15000, 750);
    for (int i = 0; i < rounds; i++) {
        static const int ways[][2] = {{SC_MINIMIZE, SC_RESTORE}, {SC_MAXIMIZE, SC_RESTORE}};
        int k = i % 5 == 4;
        PostMessageA(wnd, WM_SYSCOMMAND, (WPARAM)ways[k][0], 0);
        check("minimized or maximized", 30 + i * 37 % 500, 0);
        PostMessageA(wnd, WM_SYSCOMMAND, (WPARAM)ways[k][1], 0);
        check("restored", 30 + i * 53 % 400, 0);
    }
    for (int i = 0; i < rounds; i++) { /* from another program: not through the window's messages */
        ShowWindowAsync(wnd, i & 1 ? SW_RESTORE : SW_MINIMIZE);
        check("shown and hidden", 20 + i * 31 % 300, 0);
    }
    ShowWindowAsync(wnd, SW_MINIMIZE);
    ShowWindowAsync(wnd, SW_RESTORE);
    Sleep(500);
    if (GetForegroundWindow() == wnd) { /* Windows may keep another one in front: then there is nothing to see */
        int loud = !sound_silent;
        SetForegroundWindow(GetShellWindow());
        Sleep(500);
        int silent = GetForegroundWindow() != wnd && sound_silent && !IsIconic(wnd);
        printf("in use: %s, another window in use: %s\n", loud ? "sound" : "silent WRONG", silent ? "silent" : "sound WRONG");
        wrong += !loud + !silent;
    } else {
        printf("another window in use: %s\n", sound_silent ? "silent" : "sound WRONG");
        wrong += !sound_silent;
    }
    ShowWindowAsync(wnd, SW_MINIMIZE);
    check("minimized", seconds * 1000, seconds * 55);
    ShowWindowAsync(wnd, SW_RESTORE);
    check("back", 2000, 90); /* Windows takes a moment to show it again */
    stop = 1;
    return 0;
}

int main(int argc, char **argv)
{
    rounds = argc > 1 ? atoi(argv[1]) : rounds;
    seconds = argc > 2 ? atoi(argv[2]) : seconds;
    plat_init();
    gpu_reset();
    gpu_show(1);
    gpu_set_display(0, 0, 1);
    gpu_gp0(0xE3000000);
    gpu_gp0(0xE4000000 | 239u << 10 | 319);
    gpu_gp0(0xE5000000);
    CreateThread(NULL, 0, user, NULL, 0, NULL);
    while (!stop) {
        static u16 picture[64 * 64];
        for (int i = 0; i < 300; i++) { /* triangles with a picture that changes now and then */
            if (i % 60 == 0) {
                memset(picture, rand(), sizeof picture);
                gpu_load(640, 0, 64, 64, picture);
            }
            int x = rand() % 280, y = rand() % 200;
            gpu_gp0(0x24000000u | (u32)(rand() & 0xFFFFFF));
            for (int k = 0; k < 3; k++) {
                gpu_gp0((u32)(y + rand() % 40) << 16 | (u32)(x + rand() % 40));
                gpu_gp0((k == 1 ? (2u << 7 | 10) << 16 : 0) | (u32)(rand() & 0x3F3F));
            }
        }
        plat_frame();
        count++;
    }
    printf("%d wrong\n", wrong);
    fflush(stdout);
    TerminateProcess(GetCurrentProcess(), wrong != 0);
}

/* no 3D maths here (gte.c): no exact positions */
int gte_exact_polygon(int n, const u32 *xy, float *x, float *y, float *dist) { (void)n, (void)xy, (void)x, (void)y, (void)dist; return 0; }
void gte_exact_frame(void) {}
void mc_spare(void *data, int size, int save) { (void)data, (void)size, (void)save; } /* in place of memcard.c */
s32 port_metres(void) { return 0; } /* in place of units.c */
int cd_read_file(const char *name, unsigned char *out, unsigned max) { (void)name, (void)out, (void)max; return -1; }
