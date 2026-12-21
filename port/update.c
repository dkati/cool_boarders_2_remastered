/* Is there a newer release than this program? When the game starts, a thread of its own asks GitHub which release is the
 * latest: the page releases/latest leads on to releases/tag/1.2.0, and that address is all that is read. Nothing about the
 * player is sent, nothing is downloaded, and without internet nothing happens. If it is newer than APP_VERSION (the file
 * VERSION), platform.c asks on the title screen or in the main menu whether to open the page of the releases. */
#include <windows.h>
#include <winhttp.h>
#include <shellapi.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "update.h"

#define TEXT_OF_(x) #x
#define TEXT_OF(x) TEXT_OF_(x)
#define HOST L"github.com"
#define RELEASES L"/dkati/cool_boarders_2_remastered/releases"

static char newer[24];              /* its version */
static volatile LONG found;         /* newer is ready; 0 again once asked */

/* 1.2.3, v1.2 ... as three numbers; 0 = it is something else */
static int numbers(const char *t, int *n)
{
    int used = 0;
    n[0] = n[1] = n[2] = 0;
    if (*t == 'v' || *t == 'V')
        t++;
    return sscanf(t, "%5d%n.%5d%n.%5d%n", &n[0], &used, &n[1], &used, &n[2], &used) >= 1 && !t[used] && n[0] >= 0 && n[1] >= 0 && n[2] >= 0;
}

int update_is_newer(const char *there, const char *here)
{
    int a[3], b[3];
    if (!numbers(there, a) || !numbers(here, b))
        return 0;
    for (int i = 0; i < 3; i++)
        if (a[i] != b[i])
            return a[i] > b[i];
    return 0;
}

/* The latest release's tag; 0 = it could not be found out */
int update_latest(char *tag, int room)
{
    HMODULE dll = LoadLibraryA("winhttp.dll");
    int good = 0;
#define FROM_DLL(f) __typeof__(f) *p##f = dll ? (void *)GetProcAddress(dll, #f) : NULL
    FROM_DLL(WinHttpOpen);
    FROM_DLL(WinHttpConnect);
    FROM_DLL(WinHttpOpenRequest);
    FROM_DLL(WinHttpSendRequest);
    FROM_DLL(WinHttpReceiveResponse);
    FROM_DLL(WinHttpQueryOption);
    FROM_DLL(WinHttpSetTimeouts);
    FROM_DLL(WinHttpCloseHandle);
    if (!pWinHttpOpen || !pWinHttpConnect || !pWinHttpOpenRequest || !pWinHttpSendRequest || !pWinHttpReceiveResponse ||
        !pWinHttpQueryOption || !pWinHttpSetTimeouts || !pWinHttpCloseHandle)
        return 0;
    HINTERNET all = pWinHttpOpen(L"cb2", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, NULL, NULL, 0), site = NULL, page = NULL;
    if (all) {
        pWinHttpSetTimeouts(all, 8000, 8000, 8000, 8000);
        site = pWinHttpConnect(all, HOST, INTERNET_DEFAULT_HTTPS_PORT, 0);
    }
    if (site)
        page = pWinHttpOpenRequest(site, L"HEAD", RELEASES L"/latest", NULL, NULL, NULL, WINHTTP_FLAG_SECURE);
    if (page && pWinHttpSendRequest(page, NULL, 0, NULL, 0, 0, 0) && pWinHttpReceiveResponse(page, NULL)) {
        wchar_t url[600] = L""; /* where it led to */
        DWORD size = sizeof url - sizeof *url;
        const wchar_t *at;
        if (pWinHttpQueryOption(page, WINHTTP_OPTION_URL, url, &size) && (at = wcsstr(url, L"/releases/tag/")) != NULL)
            good = snprintf(tag, (size_t)room, "%ls", at + 14) < room && tag[0];
    }
    if (page)
        pWinHttpCloseHandle(page);
    if (site)
        pWinHttpCloseHandle(site);
    if (all)
        pWinHttpCloseHandle(all);
    return good;
}

static DWORD WINAPI look(LPVOID arg)
{
    char tag[24];
    const char *test = getenv("CB2_UPDATE"); /* as if this were the latest */
    (void)arg;
    if (test ? snprintf(tag, sizeof tag, "%s", test) >= (int)sizeof tag : !update_latest(tag, sizeof tag)) {
        fprintf(stderr, "update: the latest release could not be found out\n");
        return 0;
    }
    if (update_is_newer(tag, TEXT_OF(APP_VERSION))) {
        strcpy(newer, tag[0] == 'v' || tag[0] == 'V' ? tag + 1 : tag);
        InterlockedExchange(&found, 1);
    }
    fprintf(stderr, "update: this is " TEXT_OF(APP_VERSION) ", the latest is %.23s\n", tag);
    return 0;
}

void update_look(void)
{
    HANDLE t = CreateThread(NULL, 0, look, NULL, 0, NULL);
    if (t)
        CloseHandle(t);
}

int update_found(void) { return found; }

/* Windows puts a message in the middle of the screen: put it in the middle of the game's window, or the game only seems to
   have stopped */
static HWND game;
static LRESULT CALLBACK to_the_game(int what, WPARAM w, LPARAM l)
{
    static HWND done;
    if (what == HCBT_ACTIVATE && !done) {
        RECT g, d;
        done = (HWND)w;
        if (!IsIconic(game) && GetWindowRect(game, &g) && GetWindowRect(done, &d))
            SetWindowPos(done, NULL, (g.left + g.right - d.right + d.left) / 2, (g.top + g.bottom - d.bottom + d.top) / 2, 0, 0,
                         SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
    }
    return CallNextHookEx(NULL, what, w, l);
}

static DWORD WINAPI question(LPVOID owner)
{
    game = owner;
    HHOOK hook = SetWindowsHookExW(WH_CBT, to_the_game, NULL, GetCurrentThreadId());
    wchar_t text[200];
    _snwprintf(text, 200, L"A new version of the game is out: %hs. You have " TEXT_OF(APP_VERSION) L".\n\nOpen the download page?", newer);
    text[199] = 0;
    if (MessageBoxW(owner, text, L"Cool Boarders 2", MB_YESNO | MB_ICONINFORMATION | MB_SETFOREGROUND) == IDYES) {
        if (!getenv("CB2_UPDATE")) {
            HMODULE dll = LoadLibraryA("shell32.dll");
            FROM_DLL(ShellExecuteW);
            if (pShellExecuteW)
                pShellExecuteW(NULL, L"open", L"https://" HOST RELEASES, NULL, NULL, SW_SHOWNORMAL);
        }
        fprintf(stderr, "update: yes\n");
    }
    if (hook)
        UnhookWindowsHookEx(hook);
    return 0;
}

/* The question, once. The caller's window goes on getting its messages, but nothing else goes on until the answer */
void update_ask(HWND owner)
{
    if (!InterlockedExchange(&found, 0))
        return;
    HANDLE t = CreateThread(NULL, 0, question, owner, 0, NULL); /* the game's own stack is no place for a dialog */
    if (!t)
        return;
    while (MsgWaitForMultipleObjects(1, &t, FALSE, INFINITE, QS_ALLINPUT) == WAIT_OBJECT_0 + 1) {
        MSG m;
        while (PeekMessageA(&m, NULL, 0, 0, PM_REMOVE)) {
            TranslateMessage(&m);
            DispatchMessageA(&m);
        }
    }
    CloseHandle(t);
}
