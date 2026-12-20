/* cb2pick.exe: choose a course, and the game starts a free ride on it at once, with the saved rider and board. All ten
 * courses are open in that run (also those not yet won); nothing of that is saved. It runs cb2.exe from its own folder: cb2.exe --course N */
#include <windows.h>
#include <stdio.h>
#include "../port/challenges.h"

#define NAME(course, t0, k0, n0, t1, k1, n1, t2, k2, n2) L"" course,
static const wchar_t *courses[] = {ALL_CHALLENGES(NAME)};
enum { W = 220, H = 34, GAP = 8, EDGE = 16 };

static void play(HWND w, int course)
{
    wchar_t exe[MAX_PATH], line[MAX_PATH + 32], *slash;
    STARTUPINFOW si = {0};
    PROCESS_INFORMATION pi;
    si.cb = sizeof si;
    GetModuleFileNameW(NULL, exe, MAX_PATH);
    slash = wcsrchr(exe, L'\\');
    wcscpy(slash ? slash + 1 : exe, L"cb2.exe");
    swprintf(line, sizeof line / sizeof *line, L"\"%ls\" --course %d", exe, course);
    if (slash)
        slash[0] = 0; /* the game's folder: its saves and cb2.ini */
    if (!CreateProcessW(NULL, line, NULL, NULL, FALSE, 0, NULL, slash ? exe : NULL, &si, &pi)) {
        MessageBoxW(w, L"cb2.exe is not in this folder. Put cb2pick.exe beside it.", L"Cool Boarders 2", MB_ICONWARNING);
        return;
    }
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    DestroyWindow(w);
}

static LRESULT CALLBACK proc(HWND w, UINT m, WPARAM wp, LPARAM lp)
{
    if (m == WM_COMMAND && LOWORD(wp) >= 100 && LOWORD(wp) < 110) {
        play(w, LOWORD(wp) - 100);
        return 0;
    }
    if (m == WM_DESTROY) {
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(w, m, wp, lp);
}

int WINAPI wWinMain(HINSTANCE in, HINSTANCE prev, PWSTR args, int show)
{
    (void)prev, (void)args;
    NONCLIENTMETRICSW nm = {0};
    WNDCLASSW c = {0};
    RECT r = {0, 0, EDGE * 2 + W * 2 + GAP, EDGE * 2 + 24 + 5 * H + 4 * GAP};
    MSG msg;
    nm.cbSize = sizeof nm;
    SystemParametersInfoW(SPI_GETNONCLIENTMETRICS, sizeof nm, &nm, 0);
    nm.lfMessageFont.lfHeight = -15;
    HFONT font = CreateFontIndirectW(&nm.lfMessageFont);
    c.lpfnWndProc = proc;
    c.hInstance = in;
    c.hCursor = LoadCursor(NULL, IDC_ARROW);
    c.hIcon = LoadIconW(in, MAKEINTRESOURCEW(1));
    c.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    c.lpszClassName = L"cb2_pick";
    RegisterClassW(&c);
    AdjustWindowRect(&r, WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX, FALSE);
    HWND w = CreateWindowW(L"cb2_pick", L"Cool Boarders 2: play a course", WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
                           CW_USEDEFAULT, CW_USEDEFAULT, r.right - r.left, r.bottom - r.top, NULL, NULL, in, NULL);
    HWND t = CreateWindowW(L"STATIC", L"Free ride, with your saved rider and board", WS_CHILD | WS_VISIBLE, EDGE, EDGE - 4, W * 2, 20, w, NULL, in, NULL);
    SendMessageW(t, WM_SETFONT, (WPARAM)font, 0);
    for (int i = 0; i < 10; i++) {
        HWND b = CreateWindowW(L"BUTTON", courses[i], WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON, EDGE + (i / 5) * (W + GAP),
                               EDGE + 24 + (i % 5) * (H + GAP), W, H, w, (HMENU)(INT_PTR)(100 + i), in, NULL);
        SendMessageW(b, WM_SETFONT, (WPARAM)font, 0);
    }
    ShowWindow(w, show);
    while (GetMessageW(&msg, NULL, 0, 0) > 0)
        if (!IsDialogMessageW(w, &msg)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    return 0;
}
