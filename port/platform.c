/* Platform layer (Windows): window, picture, keyboard, frame timing.
 *
 * Keys: arrows = d-pad, Z = cross, X = circle, A = square, S = triangle,
 *       Enter = start, Space = select, Q/W = L1/R1, 1/2 = L2/R2,
 *       F2 = save state, F3 = load state, F5 = PS1 or modern graphics, F6 = high quality, F7 = screen effect, F8 = wide picture,
 *       F11 = full screen.
 * Environment: CB2_HEADLESS=1 (no window), CB2_FAST=1 (no 60 fps limit),
 *       CB2_FRAMES=n (stop after n frames), CB2_SHOT=n[,n...] (save frame n as
 *       build/port/shot_n.bmp), CB2_MODERN=1 (with CB2_HEADLESS: those are the modern picture), CB2_WIDE=1 (and a
 *       16:9 window), CB2_ENDING=1 (to the ending at once), CB2_WAV=file (sound.c). */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <mmsystem.h>
#include "vars.h"
#include "video.h"
#include "big_buffer.h"
#include "controller.h"
#include "controls.h"
#include "update.h"
#include <stdio.h>
void rt_dump_ram(FILE *f);
#include <stdio.h>
#include <stdlib.h>

void rt_dump_trace(void);
void sound_init(int silent); /* sound.c */
void gpu_display(u32 *out, int *w, int *h);
void gpu_present(const u32 *out, int w, int h);
void setting_changed(const int *value); /* settings.c: into cb2.ini */
/* Set by the game (port_hold) while it draws a picture only to copy it (the main menu before it breaks apart): the
   window keeps the last one */
static s32 port_hold_picture;
extern int opt_high_quality;            /* the same: smooth textures and edges, HD pictures, smooth moves, half turn */
void settings_quality(void);            /* the same: those five as opt_high_quality */
extern u16 rt_pad_buttons[2]; /* overrides.c */
extern int rt_pad2;

static volatile unsigned frames;

void port_hold(s32 on)
{
    port_hold_picture = on;
}
unsigned port_frames(void) { return frames; } /* for smooth_moves.c */
static int headless, fast;
extern int opt_fast_forward;   /* settings.c: how many times faster, less 2 */
volatile int game_speed = 1;   /* fast forward while its button is held; also for sound.c */
static volatile int standing; /* the window is being moved: no frames */
static HWND wnd;
extern int port_extra_width; /* libgte.c */
extern volatile int sound_silent; /* sound.c */
volatile int state_wanted; /* state.c: 1 save, 2 load */
extern int opt_check_updates; /* settings.c */
static int direct3d; /* the picture goes through video.c, else through GDI */
static u32 *pixels; /* 640 x 480 */
static int pic_w = 320, pic_h = 240;

/* ---- watchdog: if no frame finishes for 5 seconds, show where the code is --- */
static DWORD WINAPI watchdog(LPVOID arg)
{
    unsigned last = ~0u;
    int still = 0;
    (void)arg;
    for (;;) {
        Sleep(1000);
        if (frames == last && !standing) {
            if (++still == 5) {
                fprintf(stderr, "watchdog: no frame for 5 seconds (frame %u)\n", frames);
                rt_dump_trace();
                if (getenv("CB2_DUMP")) {
                    FILE *d = fopen(getenv("CB2_DUMP"), "wb");
                    if (d) {
                        rt_dump_ram(d);
                        fclose(d);
                    }
                }
                ExitProcess(2);
            }
        } else {
            still = 0;
            last = frames;
        }
    }
    return 0;
}

/* ---- window ------------------------------------------------------------------ */
static void full_screen(int on)
{
    static RECT before;
    static int is;
    if (on == is)
        return;
    is = on;
    if (on) {
        MONITORINFO m = {.cbSize = sizeof m};
        GetWindowRect(wnd, &before);
        GetMonitorInfoA(MonitorFromWindow(wnd, MONITOR_DEFAULTTONEAREST), &m);
        SetWindowLongA(wnd, GWL_STYLE, (LONG)(WS_POPUP | WS_VISIBLE));
        SetWindowPos(wnd, HWND_TOP, m.rcMonitor.left, m.rcMonitor.top, m.rcMonitor.right - m.rcMonitor.left,
                     m.rcMonitor.bottom - m.rcMonitor.top, SWP_FRAMECHANGED);
    } else {
        SetWindowLongA(wnd, GWL_STYLE, WS_OVERLAPPEDWINDOW | WS_VISIBLE);
        SetWindowPos(wnd, HWND_NOTOPMOST, before.left, before.top, before.right - before.left,
                     before.bottom - before.top, SWP_FRAMECHANGED);
    }
}

static void next_choice(int *option, int choices)
{
    *option = (*option + 1) % choices;
    setting_changed(option);
    video_options();
}

static int text_height(void)
{
    RECT r;
    GetClientRect(wnd, &r);
    return r.bottom / 28 < 14 ? 14 : r.bottom / 28 > 36 ? 36 : r.bottom / 28;
}

/* Words for the picture: a message for a moment, or the sign of fast forward */
static void show_text(int place, const WCHAR *text)
{
    RECT all = {0, 0, 640, 80};
    u32 *bits = NULL;
    int high = text_height();
    BITMAPINFO bi = {.bmiHeader = {.biSize = sizeof bi.bmiHeader, .biWidth = all.right, .biHeight = -all.bottom,
                                   .biPlanes = 1, .biBitCount = 32, .biCompression = BI_RGB}};
    HDC dc = CreateCompatibleDC(NULL);
    HBITMAP map = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, (void **)&bits, NULL, 0);
    HFONT font = CreateFontA(-high, 0, 0, 0, FW_SEMIBOLD, 0, 0, 0, DEFAULT_CHARSET, 0, 0, ANTIALIASED_QUALITY, 0, "Segoe UI");
    if (dc && map && font) {
        HGDIOBJ old_map = SelectObject(dc, map), old_font = SelectObject(dc, font);
        SIZE size;
        SetTextColor(dc, RGB(255, 255, 255));
        SetBkColor(dc, RGB(0, 0, 0));
        GetTextExtentPoint32W(dc, text, (int)wcslen(text), &size);
        size.cx += high;
        size.cy += high / 2;
        ExtTextOutW(dc, high / 2, high / 4, ETO_OPAQUE, &all, text, (UINT)wcslen(text), NULL);
        GdiFlush();
        for (int y = 0; y < size.cy && y < all.bottom; y++) /* the lines without a gap */
            memmove(bits + y * (size.cx < 640 ? size.cx : 640), bits + y * 640, (size_t)(size.cx < 640 ? size.cx : 640) * 4);
        video_words(place, bits, size.cx < 640 ? size.cx : 640, size.cy < all.bottom ? size.cy : all.bottom);
        SelectObject(dc, old_map);
        SelectObject(dc, old_font);
    }
    DeleteObject(font);
    DeleteObject(map);
    DeleteDC(dc);
}

/* A few words on the picture (state.c) */
void plat_message(const char *text)
{
    WCHAR wide[100];
    fprintf(stderr, "%s\n", text);
    if (direct3d && MultiByteToWideChar(CP_UTF8, 0, text, -1, wide, 100))
        show_text(WORDS_MESSAGE, wide);
}

/* For src/ovl/shared/to_snow_ruins.h: was F9 pressed just now? (not a while ago in a menu) */
static volatile DWORD snow_ruins_pressed;

/* For src/ovl/shared/kickers.h: was F4 pressed just now? */
static volatile DWORD kicker_pressed;
s32 port_kicker_key(void)
{
    DWORD at = kicker_pressed;
    kicker_pressed = 0;
    return at != 0 && GetTickCount() - at < 300;
}
s32 port_snow_ruins_key(void)
{
    DWORD at = snow_ruins_pressed;
    snow_ruins_pressed = 0;
    return at != 0 && GetTickCount() - at < 300;
}

s32 port_snow_ruins_trip(s32 on)
{
    static s32 trip;
    s32 was = trip;
    trip = on;
    return was;
}

/* While the game runs faster: two arrows and how many times */
static void fast_forward_sign(void)
{
    static int speed = 1, high;
    if (game_speed == speed && (speed == 1 || high == text_height()))
        return;
    speed = game_speed;
    high = text_height();
    if (speed == 1) {
        video_words(WORDS_FAST, NULL, 0, 0);
        return;
    }
    WCHAR text[] = L"\x25BA\x25BA 0x";
    text[3] = (WCHAR)(L'0' + speed);
    show_text(WORDS_FAST, text);
}

static LRESULT CALLBACK wndproc(HWND h, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg) {
    case WM_CLOSE:
    case WM_DESTROY:
        ExitProcess(0);
    case WM_KEYDOWN:
        if (lp & 1 << 30) /* held down */
            break;
        if (wp == VK_F9 && opt_f9)
            snow_ruins_pressed = GetTickCount();
        if (wp == VK_F4)
            kicker_pressed = GetTickCount();
        if (wp == VK_F11) {
            opt_fullscreen = !opt_fullscreen;
            setting_changed(&opt_fullscreen);
            full_screen(opt_fullscreen);
        }
        if (wp == VK_F2)
            state_wanted = 1;
        if (wp == VK_F3)
            state_wanted = 2;
        if (wp == VK_F5 && direct3d)
            next_choice(&opt_graphics, 2);
        if (wp == VK_F6 && direct3d) {
            opt_high_quality = !opt_high_quality;
            settings_quality();
            setting_changed(&opt_high_quality);
            video_options();
        }
        if (wp == VK_F7 && direct3d)
            next_choice(&opt_effect, 3);
        if (wp == VK_F8 && direct3d)
            next_choice(&opt_wide, 2);
        break;
    case WM_ENTERSIZEMOVE: /* Windows keeps the thread until the mouse button is up */
    case WM_ENTERMENULOOP:
        standing++;
        game_speed = 1;
        break;
    case WM_EXITSIZEMOVE:
    case WM_EXITMENULOOP:
        standing--;
        break;
    case WM_SETCURSOR:
        if (!opt_fullscreen || LOWORD(lp) != HTCLIENT)
            break;
        SetCursor(NULL);
        return TRUE;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(h, &ps);
        if (direct3d) { /* the next frame does it */
            EndPaint(h, &ps);
            return 0;
        }
        RECT rc;
        GetClientRect(h, &rc);
        BITMAPINFO bi = {0};
        bi.bmiHeader.biSize = sizeof bi.bmiHeader;
        bi.bmiHeader.biWidth = pic_w;
        bi.bmiHeader.biHeight = -pic_h;
        bi.bmiHeader.biPlanes = 1;
        bi.bmiHeader.biBitCount = 32;
        bi.bmiHeader.biCompression = BI_RGB;
        StretchDIBits(dc, 0, 0, rc.right, rc.bottom, 0, 0, pic_w, pic_h, pixels, &bi,
                      DIB_RGB_COLORS, SRCCOPY);
        EndPaint(h, &ps);
        return 0;
    }
    }
    return DefWindowProcA(h, msg, wp, lp);
}

static int unseen, unseen_w = 1280, unseen_h = 960; /* CB2_WIDE: 1280 x 720 */

void plat_init(void)
{
    pixels = big_buffer(640 * 480 * sizeof *pixels);
    timeBeginPeriod(1); /* or Windows wakes plat_frame's Sleep up to 15 ms late: uneven pictures */
    headless = getenv("CB2_HEADLESS") != NULL;
    fast = getenv("CB2_FAST") != NULL || headless;
    if (!getenv("CB2_NO_WATCHDOG"))   /* for long tests inside one frame */
        CreateThread(NULL, 0, watchdog, NULL, 0, NULL);
    sound_init(headless);
    if (headless && getenv("CB2_MODERN")) { /* a window that nobody sees */
        if (getenv("CB2_WIDE"))
            unseen_h = 720;
        HWND w = CreateWindowA("STATIC", "", WS_POPUP, 0, 0, unseen_w, unseen_h, NULL, NULL, GetModuleHandleA(NULL), NULL);
        unseen = w && video_start(w, 0);
        port_extra_width = unseen ? 128 : 0;
        if (unseen)
            video_resize(unseen_w, unseen_h);
    }
    if (headless)
        return;
    WNDCLASSA wc = {0};
    wc.lpfnWndProc = wndproc;
    wc.hInstance = GetModuleHandleA(NULL);
    wc.lpszClassName = "cb2";
    wc.hCursor = LoadCursorA(NULL, (LPCSTR)IDC_ARROW);
    wc.hIcon = LoadIconA(wc.hInstance, MAKEINTRESOURCEA(1)); /* tools/resource.sh */
    RegisterClassA(&wc);
    RECT r = {0, 0, 960, 720};
    SetProcessDPIAware(); /* or Windows enlarges a small picture */
    AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE);
    wnd = CreateWindowA("cb2", "Cool Boarders 2", WS_OVERLAPPEDWINDOW | WS_VISIBLE,
                        CW_USEDEFAULT, CW_USEDEFAULT, r.right - r.left, r.bottom - r.top, NULL,
                        NULL, wc.hInstance, NULL);
    direct3d = video_start(wnd, 0);
    port_extra_width = direct3d ? 128 : 0;
    full_screen(opt_fullscreen);
    if (opt_check_updates && (!getenv("CB2_FRAMES") || getenv("CB2_UPDATE")))
        update_look();
}

static void save_bmp(const char *path, const u32 *pixels, int pic_w, int pic_h)
{
    FILE *f = fopen(path, "wb");
    if (!f)
        return;
    u32 size = 54 + pic_w * pic_h * 4;
    u8 h[54] = {'B', 'M'};
    memcpy(h + 2, &size, 4);
    h[10] = 54;
    h[14] = 40;
    s32 w = pic_w, hh = -pic_h;
    memcpy(h + 18, &w, 4);
    memcpy(h + 22, &hh, 4);
    h[26] = 1;
    h[28] = 32;
    fwrite(h, 1, 54, f);
    fwrite(pixels, 4, (size_t)pic_w * pic_h, f);
    fclose(f);
}

/* CB2_INPUT=frame:button,frame:button,...  presses a button for 6 frames from
   that frame on, frame-frame:button holds it (for testing without a keyboard).
   Buttons: select start up right
   down left l2 r2 l1 r1 triangle circle cross square */
static void scripted_input(void)
{
    static const char *names[16] = {"select", "", "", "start", "up", "right", "down", "left",
                                    "l2", "r2", "l1", "r1", "triangle", "circle", "cross", "square"};
    const char *e = getenv("CB2_INPUT");
    if (!e)
        return;
    char buf[4096], *tok, *save;
    snprintf(buf, sizeof buf, "%s", e);
    for (tok = strtok_r(buf, ",", &save); tok; tok = strtok_r(NULL, ",", &save)) {
        char *colon = strchr(tok, ':');
        if (!colon)
            continue;
        unsigned f = (unsigned)atoi(tok);
        char *to = strchr(tok, '-');
        if (frames < f || frames >= (to && to < colon ? (unsigned)atoi(to + 1) : f + 6))
            continue;
        for (int i = 0; i < 16; i++)
            if (names[i][0] && !strcmp(colon + 1, names[i]))
                rt_pad_buttons[0] &= ~(1u << i);
    }
}

/* CB2_ENDING=1: the first way to the main menu goes to the ending of a competition (tests) */
int port_test_ending(void)
{
    static int done;
    if (done || !getenv("CB2_ENDING"))
        return 0;
    return done = 1;
}

/* cb2.exe --course N (cb2pick.exe): a free ride on course N at once, with the saved rider and board. All ten courses
   stay open until the game ends; nothing of that is saved.
   ask 0: is it still to go (the main menu goes to free style), 1: the same, and the main menu has gone (it gives the
   course), 2: are all courses open, 3: does the race menu start the ride now (once) */
int port_course_picked = -1;
int port_picked_course(int ask)
{
    static int menu, started;
    if (port_course_picked < 0 || port_course_picked > 9)
        return -1;
    if (ask == 2)
        return 1;
    if (ask == 3) {
        if (started || !menu)
            return -1;
        started = 1;
        return port_course_picked;
    }
    if (menu)
        return -1;
    menu = ask;
    return port_course_picked;
}

/* CB2_POKE=frame:addr=value,... writes a word into the game's memory (tests) */
static void poke_script(unsigned frames)
{
    static const char *e;
    static int init;
    if (!init) { e = getenv("CB2_POKE"); init = 1; }
    for (const char *t = e; t && *t; t = strchr(t, ','), t = t ? t + 1 : NULL) {
        unsigned f, a, v;
        if (sscanf(t, "%u:%x=%x", &f, &a, &v) == 3 && f == frames && a >= 0x80000000u && a < 0x80200000u)
            *(u32 *)(uintptr_t)vars_find(a) = v;
    }
}

int cd_skipping(void); /* cdrom.c */
const OverlayInfo *rt_current_overlay(void); /* runtime.c */

/* Do two players play, so that each needs a controller of his own? From the choice of the riders on;
 * the menu before that is for anybody. */
static int two_players(void)
{
    const OverlayInfo *o = rt_current_overlay();
    s32 mode = *(s32 *)(uintptr_t)(MAIN_VAR(0x800570C8u) + 0x18); /* g_SetupBlock.mode */
    return mode == 3 && o && (!strcmp(o->name, "main_sel") || !strcmp(o->name, "vs"));
}

/* Which controllers the two players have (places in read_controllers' lists, -1 = none). Both keep
 * theirs until it is unplugged. With one controller player 1 has the keyboard, which is his in any case. */
static int player_pad[2] = {-1, -1};

static void share_controllers(const char *names[PAD_SLOTS])
{
    int free_pads[PAD_SLOTS], n = 0;
    for (int k = 0; k < 2; k++)
        if (player_pad[k] >= 0 && !names[player_pad[k]])
            player_pad[k] = -1;
    for (int i = 0; i < PAD_SLOTS; i++)
        if (names[i] && i != player_pad[0] && i != player_pad[1])
            free_pads[n++] = i;
    if (player_pad[0] < 0 && player_pad[1] < 0 && n >= 2) {
        player_pad[0] = free_pads[0];
        player_pad[1] = free_pads[1];
    } else if (player_pad[1] < 0 && n > 0) {
        player_pad[1] = free_pads[0];
    } else if (player_pad[0] < 0 && n > 0) {
        player_pad[0] = free_pads[0];
    }
}

static void read_keys(void)
{
    static u16 old_keys, old_pads[PAD_SLOTS];
    static const char *used;
    static char shown[100];
    const char *names[PAD_SLOTS];
    char title[100];
    uint32_t raw[PAD_SLOTS];
    u16 keys = 0, pads[PAD_SLOTS] = {0}, of[2] = {0, 0};
    int count = 0, faster = 0;

    read_controllers(raw, names);
    if (wnd && GetForegroundWindow() == wnd) {
        for (int i = 0; i < PAD_SLOTS; i++)
            pads[i] = controls_pad(raw[i], &faster);
        keys = controls_keys(&faster);
    }
    game_speed = faster ? opt_fast_forward + 2 : 1;
    if (keys & ~old_keys)
        used = "Keyboard";
    old_keys = keys;
    for (int i = 0; i < PAD_SLOTS; i++) {
        count += names[i] != NULL;
        if (pads[i] & ~old_pads[i])
            used = names[i];
        old_pads[i] = pads[i];
    }
    rt_pad2 = count > 0;
    if (two_players()) {
        share_controllers(names);
        of[0] = keys;
        for (int i = 0; i < 2; i++)
            if (player_pad[i] >= 0)
                of[i] |= pads[player_pad[i]];
        rt_pad2 = player_pad[1] >= 0;
        snprintf(title, sizeof title, "Cool Boarders 2 - Player 1: %s, player 2: %s",
                 player_pad[0] >= 0 ? names[player_pad[0]] : "keyboard",
                 player_pad[1] >= 0 ? names[player_pad[1]] : "no controller");
    } else {
        /* all work at any time; the window title names the one pressed last */
        player_pad[0] = player_pad[1] = -1;
        of[0] = keys;
        for (int i = 0; i < PAD_SLOTS; i++)
            of[0] |= pads[i];
        snprintf(title, sizeof title, "Cool Boarders 2%s%s", used ? " - " : "", used ? used : "");
    }
    if (wnd && strcmp(title, shown)) {
        SetWindowTextA(wnd, title);
        strcpy(shown, title);
    }
    rt_pad_buttons[0] = (u16)~of[0];
    rt_pad_buttons[1] = (u16)~of[1];
}

void plat_frame(void)
{
    static int max_frames = -1;
    static LARGE_INTEGER freq, next;
    if (max_frames < 0) {
        const char *e = getenv("CB2_FRAMES");
        max_frames = e ? atoi(e) : 0;
        QueryPerformanceFrequency(&freq);
        QueryPerformanceCounter(&next);
    }
    frames++;
    int skipping = cd_skipping(); /* no pictures and no waiting until everything is loaded */
    static int passed; /* fast forward: only the last of so many frames is shown and waits its 1/60 s */
    int pass = ++passed < game_speed;
    if (!pass)
        passed = 0;
    gpu_display(pixels, &pic_w, &pic_h);

    /* CB2_PROBE=x,y,frame: log what draws on screen pixel x,y during that frame */
    {
        extern int gpu_probe_x, gpu_probe_y;
        static int px = -2, py, pf;
        if (px == -2) {
            const char *e = getenv("CB2_PROBE");
            px = -1;
            if (e)
                sscanf(e, "%d,%d,%d", &px, &py, &pf);
        }
        if (px >= 0) {
            int on = (int)frames >= pf - 4 && (int)frames < pf;
            gpu_probe_x = on ? px : -1;
            gpu_probe_y = on ? py : -1;
        }
    }

    if (unseen && !port_hold_picture)
        gpu_present(pixels, pic_w, pic_h);
    const char *shots = getenv("CB2_SHOT");
    if (shots) {
        char buf[256], *tok;
        snprintf(buf, sizeof buf, "%s", shots);
        for (tok = strtok(buf, ","); tok; tok = strtok(NULL, ","))
            if ((unsigned)atoi(tok) == frames) {
                char path[64];
                snprintf(path, sizeof path, "build/port/shot_%u.bmp", frames);
                if (unseen) {
                    u32 *all = malloc((size_t)unseen_w * unseen_h * 4);
                    video_read_window(all);
                    save_bmp(path, all, unseen_w, unseen_h);
                    free(all);
                } else {
                    save_bmp(path, pixels, pic_w, pic_h);
                }
                fprintf(stderr, "saved %s\n", path);
            }
    }
    if (wnd) {
        MSG m;
        while (PeekMessageA(&m, NULL, 0, 0, PM_REMOVE)) {
            TranslateMessage(&m);
            DispatchMessageA(&m);
        }
        sound_silent = GetForegroundWindow() != wnd; /* minimized too */
        if (direct3d && !IsIconic(wnd)) {
            RECT rc;
            GetClientRect(wnd, &rc);
            video_resize(rc.right, rc.bottom);
            if (!skipping && !pass && !port_hold_picture) {
                fast_forward_sign();
                gpu_present(pixels, pic_w, pic_h);
            }
        } else if (!skipping && !pass) {
            InvalidateRect(wnd, NULL, FALSE);
            UpdateWindow(wnd);
        }
        if (update_found() && !skipping) { /* on the title screen and in the main menu, not in a race */
            const OverlayInfo *o = rt_current_overlay();
            if (o && !strcmp(o->name, "mode_sel")) {
                standing++;
                sound_silent = 1;
                update_ask(wnd);
                standing--;
                QueryPerformanceCounter(&next);
            }
        }
        read_keys();
    } else {
        rt_pad_buttons[0] = rt_pad_buttons[1] = 0xFFFF;
    }
    scripted_input();
    poke_script(frames);
    if (skipping) {
        QueryPerformanceCounter(&next);
    } else if (!fast && !pass) { /* 60 frames a second */
        LARGE_INTEGER now;
        next.QuadPart += freq.QuadPart / 60;
        QueryPerformanceCounter(&now);
        if (next.QuadPart > now.QuadPart)
            Sleep((DWORD)((next.QuadPart - now.QuadPart) * 1000 / freq.QuadPart));
        else
            next = now;
    }
    if (frames % 600 == 0)
        fprintf(stderr, "frame %u\n", frames);
    if (max_frames && frames >= (unsigned)max_frames) {
        fprintf(stderr, "stopping after %u frames (CB2_FRAMES)\n", frames);
        {
            void rt_print_counts(void);
            rt_print_counts();
        }
        void gpu_debug(void);
        gpu_debug();
        if (getenv("CB2_DUMP")) { /* PS1 RAM at the stop, for comparing builds */
            FILE *d = fopen(getenv("CB2_DUMP"), "wb");
            if (d) {
                rt_dump_ram(d);
                fclose(d);
            }
        }
        rt_dump_trace();
        ExitProcess(0);
    }
}
