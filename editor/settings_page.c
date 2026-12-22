/* The page of the settings: cb2.ini without a text editor. A change is kept at once. The settings
 * themselves are in port/settings.c; one that has no text here is shown with its name.
 *
 * At the left is a list of groups, at the right the settings of the one that is chosen, each with what it does
 * and at its right end a switch, a list or a slider (the volumes). The switches are ordinary check boxes that are drawn here.
 * Below the settings of the menu and the loading pictures is how they look in the game (shots.c) */
#define UNICODE
#include <windows.h>
#include <windowsx.h>
#include <commctrl.h>
#include <commdlg.h>
#include <stdio.h>
#include <stdlib.h>
#include "editor.h"
#include "look.h"
#include "../port/settings.h"
#include "../port/discs.h"
#include "../port/graphics_cards.h"

extern int opt_graphics, opt_playlist, opt_playlist_menus, opt_menu_music, opt_race_music, opt_ks_menus, opt_ks_loading, opt_title; /* port/settings.c */

enum { NAV = 10, FIRST = 100, DISC_PICK = 400, STANDARD, DISC_CHECK, NAME_BOX, CARD_BOX, MOST = 80 };
enum { PICTURE, GAME, WEATHER, TIME, SOUND, VOLUME, LOOKS, START, DISCS, OTHER, GROUPS };
static const struct { const wchar_t *name, *about; } groups[GROUPS] = {
    {L"Graphics", L"How the game looks on your screen. The keys change it while you play"},
    {L"Gameplay", L"Riders, clothes and how the game plays"},
    {L"Weather", L"For looks and sounds only: speed and records stay the same. Random changes it every race"},
    {L"Time of day", L"Day, sunset or night, for looks only. Random changes it every race"},
    {L"Music and voices", L"Choose \"My playlist\" to hear your own songs"},
    {L"Volume", L"How loud the game is. On the PS1 this was in the options"},
    {L"Menus and videos", L"Pictures and videos of the other versions"},
    {L"Starting up", L"What to skip, so that you ride sooner"},
    {L"Game discs", L"Your own disc images, which the game reads everything from"},
    {L"Other", L""},
};

static const struct { const char *name; int group; const wchar_t *text, *choices, *hint; } texts[] = {
    {"graphics", PICTURE, L"Graphics", L"Modern|Like on a PS1",
     L"Modern is sharp and smooth, the other has the big pixels of 1997. Key: F5"},
    {"resolution", PICTURE, L"Resolution", L"As large as the window|1 x PS1|2 x|3 x|4 x|5 x|6 x|7 x|8 x|9 x|10 x|11 x|12 x",
     L"1x is the native PS1 resolution while 12x is the maximum one. Start with 2x and increase it until you play it smoothly depending your GPU"},
    {"high_quality", PICTURE, L"High quality", NULL,
     L"Smooth textures and edges, the HD pictures from the folder textures, smooth moves of the rider, and R1 and L1 turning the rider smoothly half round. Key: F6"},
    {"widescreen", PICTURE, L"Widescreen", NULL,
     L"Shows more of the course at the left and the right in a race. Key: F8"},
    {"screen_effect", PICTURE, L"Old television effect", L"Off|Dark lines|Dark lines and bent glass",
     L"Makes the picture look like on a television of the nineties. Key: F7"},
    {"fullscreen", PICTURE, L"Full screen", NULL, L"The game fills the whole screen when it starts. Key: F11"},
    {"board_tracks", GAME, L"Board tracks in the snow", NULL, L"The line of every board stays in the snow until the race is over"},
    {"snow_spray", GAME, L"Snow spray", L"Big burst, as in the game|30% smaller|A thin trail",
     L"The powder that flies up behind the board"},
    {"sixty_fps", PICTURE, L"60 FPS", NULL,
     L"Races are drawn twice as often, so riding looks smoother. The speed and the records stay as on the PS1"},
    {"save_pictures", PICTURE, L"Save the game's pictures", NULL,
     L"Each menu and race screen picture the game shows goes into textures\\dump, to make HD versions from"},
    {"units", GAME, L"Units", L"Feet and miles per hour|Metres and km/h", L"For the length of a course and your speed in a race"},
    {"fast_forward", GAME, L"Fast forward speed", L"2 times|3 times|4 times|5 times|6 times",
     L"How fast the game runs while you hold Tab, the touchpad button or the right stick's button"},
    {"trick_names", GAME, L"Trick names on the screen", NULL,
     L"The name of your last trick while you ride: free style, competition, half pipe and Big Air contest"},
    {"unlock_riders_and_boards", GAME, L"Unlock all riders and boards", NULL,
     L"Boss, Gray, Snowman, Jicchi, Nick, Kelly and the three special boards, without winning them first"},
    {"unlock_gold_clothes", GAME, L"Unlock the gold clothes", NULL,
     L"Gold clothes for every rider, without winning the trick contest in mirror mode first"},
    {"unlock_skeleton_suit", GAME, L"Unlock the skeleton suit", NULL,
     L"The skeleton suit of Boss, without more than 2600 points in big air first"},
    {"unlock_cup_prizes", GAME, L"Unlock the cups' prizes", NULL,
     L"Ice clothes, the neon board and colours for the snow spray and the tracks, without winning the four cups first"},
    {"unlock_course_boards", GAME, L"Unlock the courses' boards", NULL,
     L"The ten boards of the challenges, without doing them first. They are under CUSTOM"},
    {"extra_clothes", GAME, L"More clothes for Cindy and Irin", NULL,
     L"Three more suits for each of them, which needed a cheat code on the PS1"},
#define WEATHERS L"Random|Original|Sunny|Light snow|Heavy snow|Rain"
    {"weather_white_resort", WEATHER, L"White Resort", WEATHERS, L""},
    {"weather_sunset_downhill", WEATHER, L"Sunset Downhill", WEATHERS, L""},
    {"weather_bear_in_the_forest", WEATHER, L"Bear in the Forest", WEATHERS, L""},
    {"weather_railroad_trip", WEATHER, L"Railroad Trip", WEATHERS, L""},
    {"weather_take_it_easy", WEATHER, L"Take It Easy", WEATHERS, L""},
    {"weather_pipeline_canyon", WEATHER, L"Pipeline Canyon", WEATHERS, L""},
    {"weather_freezing_point", WEATHER, L"Freezing Point", WEATHERS, L""},
    {"weather_winding_river", WEATHER, L"Winding River", WEATHERS, L""},
    {"weather_snow_ruins", WEATHER, L"Snow Ruins", WEATHERS, L""},
    {"weather_dive_into_the_cave", WEATHER, L"Dive into the Cave", WEATHERS, L"Inside the cave it stays dry"},
#define TIMES L"Random|Original|Day|Sunset|Night"
    {"time_white_resort", TIME, L"White Resort", TIMES, L""},
    {"time_sunset_downhill", TIME, L"Sunset Downhill", TIMES, L"At sunset on the PS1"},
    {"time_bear_in_the_forest", TIME, L"Bear in the Forest", TIMES, L""},
    {"time_railroad_trip", TIME, L"Railroad Trip", TIMES, L""},
    {"time_take_it_easy", TIME, L"Take It Easy", TIMES, L""},
    {"time_pipeline_canyon", TIME, L"Pipeline Canyon", TIMES, L""},
    {"time_freezing_point", TIME, L"Freezing Point", TIMES, L"At night on the PS1"},
    {"time_winding_river", TIME, L"Winding River", TIMES, L""},
    {"time_snow_ruins", TIME, L"Snow Ruins", TIMES, L""},
    {"time_dive_into_the_cave", TIME, L"Dive into the Cave", TIMES, L""},
    {"menu_music", SOUND, L"Music in the menus", NULL, L"What plays in the main menu and the race menu"},
    {"race_music", SOUND, L"Music in races", NULL, L"What plays while you ride"},
    {"killing_session_voices", SOUND, L"Announcer calls more tricks", NULL,
     L"Names tricks at which the American version is silent, with the Japanese version's lines"},
    {"music_volume", VOLUME, L"Music", NULL, L"The songs in the menus and in races, your playlist too, and the videos"},
    {"voice_volume", VOLUME, L"Announcer", NULL, L"The voice that calls out your tricks"},
    {"effect_volume", VOLUME, L"Sound effects", NULL, L"The board on the snow, landings, falls, the crowd and the menus' clicks"},
    {"title_screen", LOOKS, L"Title screen", NULL, L"The first picture of the game, with its name"},
    {"killing_session_menus", LOOKS, L"Japanese menu pictures", NULL, L"The menus get the graffiti pictures of the Japanese version"},
    {"killing_session_loading", LOOKS, L"Loading pictures", L"American|Japanese|Both, at random",
     L"What you see while a race loads. The Japanese ones show a rider and how to do a trick"},
    {"killing_session_movies", LOOKS, L"Japanese videos", NULL,
     L"Other videos at the start of the game, in the competition and at the end"},
    {"skip_loading", START, L"Skip loading times", NULL, L"Races and menus open at once. Without it you wait as long as on a PS1"},
    {"skip_intro", START, L"Skip the opening video", NULL, L"The snowboard video before the title screen"},
    {"skip_sony_presents", START, L"Skip \"Sony Computer Entertainment presents\"", NULL, L"The first words on the screen when the game starts"},
    {"skip_uep_systems", START, L"Skip the UEP Systems logo", NULL, L"The logo of the team that made the game"},
    {"check_updates", START, L"Tell me about new versions", NULL,
     L"The game looks on GitHub for a newer version when it starts, and asks before it opens the page"},
};
/* These depend on which discs are there. What plays in the menus and in races: for the player the playlist is one of the choices, in cb2.ini it is a setting
 * of its own that goes before the other */
enum { LIST_PLAYS = -1, ANY_DISC = 1, EUROPE, JAPAN };
static const struct { int *setting, value, needs; const wchar_t *text; } disc_choices[] = {
    {&opt_title, 0, 0, L"American"},
    {&opt_title, 1, JAPAN, L"Japanese (Killing Session)"},
    {&opt_title, 2, EUROPE, L"European"},
    {&opt_menu_music, 0, 0, L"American version"},
    {&opt_menu_music, 1, ANY_DISC, L"European version"},
    {&opt_menu_music, 2, ANY_DISC, L"Both, in turns"},
    {&opt_menu_music, LIST_PLAYS, 0, L"My playlist"},
    {&opt_race_music, 0, 0, L"American version"},
    {&opt_race_music, 3, EUROPE, L"European version"},
    {&opt_race_music, 1, ANY_DISC, L"Japanese and European"},
    {&opt_race_music, 2, ANY_DISC, L"All versions, in turns"},
    {&opt_race_music, LIST_PLAYS, 0, L"My playlist"},
};
/* these are at the playlist, below the settings of the music */
static const char *const elsewhere[] = {"playlist", "playlist_in_menus", "playlist_shuffle"};

static HWND win, playlist; /* music_window.c */
static HFONT font, bold, large;
static int dpi = 96, now;
static int scroll, scroll_most; /* how far the group is scrolled down, and how far it can be (pixels) */
static int group_of[MOST], second, europe; /* the other versions' discs are there */

/* The lines of the group that is shown: a setting, one of the three discs, or the player's name */
enum { THE_NAME = -2, THE_CARD = -3 }; /* as a setting */
typedef struct {
    int setting, disc;
    const wchar_t *text, *hint;
    RECT at;
    int high; /* without its pictures */
    int path; /* the hint is one */
} Row;
static Row rows[MOST];
static int row_count;
static RECT card;
static uint32_t *shots[3][SHOTS]; /* of the American, the Japanese and the European version; NULL = not there */
static int shot_high;             /* on the page */

static int px(int n) { return MulDiv(n, dpi, 96); }
static HWND item(int id) { return GetDlgItem(win, id); }
static int is_switch(int i) { return settings[i].choices == yes_no; }
static int is_slider(int i) { return settings[i].choices == volume_steps; }

static int *list_switch(int i) /* for a setting of the music: does the playlist play there; else NULL */
{
    return settings[i].value == &opt_menu_music ? &opt_playlist_menus : settings[i].value == &opt_race_music ? &opt_playlist : NULL;
}

static int by_disc(int i) { return list_switch(i) || settings[i].value == &opt_title; } /* is it one of disc_choices */

static int playlist_shown(void) { return now == SOUND && (opt_playlist || opt_playlist_menus); }

static int text_of(int setting) /* -1 = none */
{
    for (size_t i = 0; i < sizeof texts / sizeof texts[0]; i++)
        if (!strcmp(texts[i].name, settings[setting].name))
            return (int)i;
    return -1;
}

static int usable(int i) /* can this setting do anything now? */
{
    const char *name = settings[i].name;
    if (!strncmp(name, "killing_session", 15))
        return second;
    if (!strcmp(name, "title_screen"))
        return second || europe;
    if (!strcmp(name, "resolution") || !strcmp(name, "widescreen") || !strcmp(name, "save_pictures"))
        return !opt_graphics;
    return 1;
}

/* ---- the pictures of the game ------------------------------------------------------ */
static int has_shots(int setting)
{
    const int *value = setting < 0 ? NULL : settings[setting].value;
    return value && (value == &opt_ks_menus || value == &opt_ks_loading) && (shots[0][0] || shots[1][0]);
}

static void find_shots(void) /* each time other loading pictures */
{
    LARGE_INTEGER t;
    QueryPerformanceCounter(&t);
    for (int i = 0; i < 3 * SHOTS; i++) {
        uint32_t **to = &shots[i / SHOTS][i % SHOTS];
        if (!*to)
            *to = malloc(sizeof **to * SHOT_W * SHOT_H);
        if (*to && !shot_make(*to, i % SHOTS, i / SHOTS, (int)(t.QuadPart >> 4 & 0xFFFF))) {
            free(*to);
            *to = NULL;
        }
    }
}

/* One with its name below it; faded: the game does not show it */
static void draw_shot(Canvas *c, const uint32_t *shot, int x, int y, const wchar_t *name, int faded)
{
    BITMAPINFO i = {.bmiHeader = {sizeof i.bmiHeader, SHOT_W, -SHOT_H, 1, 32, BI_RGB, 0, 0, 0, 0, 0}};
    int wide = shot_high * SHOT_W / SHOT_H;
    RECT r = {x, y + shot_high + px(4), x + wide, y + shot_high + px(22)};
    SetStretchBltMode(c->dc, HALFTONE);
    SetBrushOrgEx(c->dc, 0, 0, NULL);
    StretchDIBits(c->dc, x, y, wide, shot_high, 0, 0, SHOT_W, SHOT_H, shot, &i, DIB_RGB_COLORS, SRCCOPY);
    GdiFlush();
    COLORREF back = GetSysColor(COLOR_WINDOW);
    int rgb[3] = {GetBValue(back), GetGValue(back), GetRValue(back)};
    for (int n = 0; faded && n < wide * shot_high; n++) {
        uint8_t *q = (uint8_t *)&c->p[(y + n / wide) * c->w + x + n % wide];
        for (int k = 0; k < 3 && x + n % wide < c->w && y + n / wide < c->h; k++)
            q[k] = (uint8_t)((q[k] * 25 + rgb[k] * 75) / 100);
    }
    words(c, name, r, font, faded ? GetSysColor(COLOR_GRAYTEXT) : quiet(), DT_SINGLELINE | DT_CENTER);
}

static void draw_shots(Canvas *c, const Row *q)
{
    int x = q->at.left + px(16), y = q->at.top + q->high, step = shot_high * SHOT_W / SHOT_H + px(16);
    if (settings[q->setting].value == &opt_ks_menus) {
        int other = opt_ks_menus && second && shots[1][0];
        const uint32_t *from[2] = {shots[opt_title][SHOT_TITLE] ? shots[opt_title][SHOT_TITLE] : shots[0][SHOT_TITLE], shots[other][SHOT_MENU]};
        static const wchar_t *const names[2] = {L"Title screen", L"Main menu"};
        for (int i = 0; i < 2; i++)
            if (from[i])
                draw_shot(c, from[i], x + i * step, y, names[i], 0);
        return;
    }
    static const wchar_t *const names[2][2] = {{L"American", L"Japanese"}, {L"American, not shown", L"Japanese, not shown"}};
    for (int i = 0; i < 2; i++)
        if (shots[i][SHOT_LOADING]) {
            int faded = second ? opt_ks_loading == !i : i;
            draw_shot(c, shots[i][SHOT_LOADING], x, y, names[faded][i], faded);
            x += step;
        }
}

/* ---- drawing ------------------------------------------------------------------- */
static void paint(HDC to)
{
    Canvas c;
    RECT all, r;
    const wchar_t *about = groups[now].about;
    GetClientRect(win, &all);
    if (!canvas_begin(&c, to, all))
        return;
    FillRect(c.dc, &all, GetSysColorBrush(COLOR_BTNFACE));
    r = (RECT){card.left, px(18) - scroll, card.right, px(48) - scroll};
    words(&c, groups[now].name, r, large, GetSysColor(COLOR_WINDOWTEXT), DT_SINGLELINE);
    if (now == LOOKS && !second && !europe)
        about = L"Not available: this needs your disc image of another version. See Game discs";
    else if ((now == SOUND || now == LOOKS) && (!second || !europe))
        about = L"There is more to choose with your disc images of the other versions. See Game discs";
    r = (RECT){card.left, px(48) - scroll, card.right, px(70) - scroll};
    words(&c, about, r, font, quiet(), DT_SINGLELINE | DT_END_ELLIPSIS);

    box(&c, card.left, card.top, card.right, card.bottom, px(8), line_colour());
    box(&c, card.left + 1, card.top + 1, card.right - 1, card.bottom - 1, px(8) - 1, GetSysColor(COLOR_WINDOW));
    for (int i = 0; i < row_count; i++) {
        const Row *q = &rows[i];
        int on = q->setting < 0 || usable(q->setting);
        if (i)
            box(&c, q->at.left, q->at.top, q->at.right, q->at.top + 1, 0, line_colour());
        r = q->at;
        r.top += px(11);
        r.left += px(16);
        r.right -= px(240);
        words(&c, q->text, r, bold, on ? GetSysColor(COLOR_WINDOWTEXT) : GetSysColor(COLOR_GRAYTEXT), DT_SINGLELINE | DT_END_ELLIPSIS);
        r.top += px(20);
        words(&c, q->hint, r, font, on ? quiet() : GetSysColor(COLOR_GRAYTEXT), q->path ? DT_SINGLELINE | DT_PATH_ELLIPSIS : DT_WORDBREAK);
        if (has_shots(q->setting) && shot_high)
            draw_shots(&c, q);
        if (q->setting >= 0 && is_slider(q->setting)) {
            wchar_t n[16];
            int v = *settings[q->setting].value * 100 / VOLUME_STEPS;
            _snwprintf(n, 16, v ? L"%d %%" : L"Off", v);
            n[15] = 0;
            r = (RECT){q->at.right - px(16) - px(48), q->at.top, q->at.right - px(16), q->at.bottom};
            words(&c, n, r, bold, GetSysColor(COLOR_WINDOWTEXT), DT_SINGLELINE | DT_VCENTER | DT_RIGHT);
        }
        if (q->disc) {
            DiscState state;
            const wchar_t *s = disc_state(q->disc - 1, &state);
            r = (RECT){q->at.left + px(16), q->at.bottom - px(32), q->at.right - px(16), q->at.bottom - px(12)};
            words(&c, s, r, bold, disc_checking() || state == DISC_NONE ? quiet() : state == DISC_BAD ? RGB(196, 43, 28) : RGB(16, 124, 16),
                  DT_SINGLELINE | DT_END_ELLIPSIS);
        }
    }
    if (now == DISCS) {
        r = (RECT){card.left + px(124), card.bottom + px(14), card.right, card.bottom + px(42)};
        words(&c, L"Compares every file with a good copy. It takes a few seconds for each disc", r, font, quiet(),
              DT_SINGLELINE | DT_VCENTER | DT_END_ELLIPSIS);
    }
    if (playlist_shown()) {
        r = (RECT){card.left, card.bottom + px(18), card.right, card.bottom + px(38)};
        words(&c, L"My playlist", r, bold, GetSysColor(COLOR_WINDOWTEXT), DT_SINGLELINE);
        r.left += px(90);
        words(&c, opt_playlist && opt_playlist_menus ? L"Plays in races and in the menus" : opt_playlist ? L"Plays in races" : L"Plays in the menus",
              r, font, quiet(), DT_SINGLELINE);
    }
    r = (RECT){card.left - px(8), all.bottom - px(50), all.right, all.bottom}; /* what is scrolled goes under it */
    FillRect(c.dc, &r, GetSysColorBrush(COLOR_BTNFACE));
    if (scroll_most)
        box(&c, card.left, r.top, card.right, r.top + 1, 0, line_colour());
    r = (RECT){card.left, all.bottom - px(38), card.right - px(170), all.bottom - px(12)};
    words(&c, L"Saved at once. The game uses changes the next time it starts", r, font, quiet(), DT_SINGLELINE | DT_VCENTER | DT_END_ELLIPSIS);
    canvas_end(&c);
}

/* ---- the controls ---------------------------------------------------------------- */
static HWND make(const wchar_t *kind, int id, const wchar_t *text, DWORD style)
{
    HWND w = CreateWindowExW(0, kind, text, WS_CHILD | style, 0, 0, 10, 10, win, (HMENU)(INT_PTR)id, GetModuleHandleW(NULL), NULL);
    SendMessageW(w, WM_SETFONT, (WPARAM)font, 0);
    return w;
}

static void fill(HWND box, const wchar_t *choices, const char *plain)
{
    wchar_t all[400], *p = all;
    if (choices)
        _snwprintf(all, 400, L"%ls", choices);
    else
        _snwprintf(all, 400, L"%hs", plain);
    all[399] = 0;
    for (wchar_t end = 1; end; p++) {
        size_t n = wcscspn(p, choices ? L"|" : L",");
        end = p[n];
        p[n] = 0;
        ComboBox_AddString(box, p);
        p += n;
    }
}

static void create(void)
{
    int used[GROUPS] = {[DISCS] = 1};
    HWND nav = make(L"LISTBOX", NAV, L"Settings",
                    WS_VISIBLE | WS_TABSTOP | LBS_OWNERDRAWFIXED | LBS_HASSTRINGS | LBS_NOTIFY | LBS_NOINTEGRALHEIGHT);
    for (int i = 0; i < setting_count && i < MOST; i++) {
        int t = text_of(i), away = is_control(i);
        for (size_t k = 0; k < sizeof elsewhere / sizeof elsewhere[0]; k++)
            away |= !strcmp(elsewhere[k], settings[i].name);
        group_of[i] = away ? -1 : t < 0 ? OTHER : texts[t].group;
    }
    for (size_t t = 0; t <= sizeof texts / sizeof texts[0]; t++) /* in the order of the texts, for the Tab key */
        for (int i = 0; i < setting_count && i < MOST; i++) {
            int own = text_of(i);
            wchar_t name[64];
            if (group_of[i] < 0 || (own < 0 ? sizeof texts / sizeof texts[0] : (size_t)own) != t)
                continue;
            used[group_of[i]] = 1;
            _snwprintf(name, 64, L"%hs", settings[i].name);
            name[63] = 0;
            if (is_switch(i))
                make(L"BUTTON", FIRST + i, own < 0 ? name : texts[own].text, BS_AUTOCHECKBOX | WS_TABSTOP);
            else if (is_slider(i)) {
                HWND s = make(TRACKBAR_CLASSW, FIRST + i, L"", TBS_HORZ | TBS_NOTICKS | WS_TABSTOP);
                SendMessageW(s, TBM_SETRANGE, FALSE, MAKELPARAM(0, VOLUME_STEPS));
                SendMessageW(s, TBM_SETPAGESIZE, 0, 2);
            } else if (by_disc(i))
                make(L"COMBOBOX", FIRST + i, L"", CBS_DROPDOWNLIST | WS_TABSTOP | WS_VSCROLL); /* show_choices fills it */
            else
                fill(make(L"COMBOBOX", FIRST + i, L"", CBS_DROPDOWNLIST | WS_TABSTOP | WS_VSCROLL),
                     own < 0 ? NULL : texts[own].choices, settings[i].choices);
        }
    playlist = music_page(win);
    make(L"BUTTON", DISC_PICK, L"&Choose...", WS_TABSTOP);
    make(L"BUTTON", DISC_CHECK, L"Check &discs", WS_TABSTOP);
    name_box(win, NAME_BOX, bold);
    make(L"COMBOBOX", CARD_BOX, L"", CBS_DROPDOWNLIST | WS_TABSTOP | WS_VSCROLL); /* show_cards fills it */
    make(L"BUTTON", STANDARD, L"&Reset all settings", WS_TABSTOP | WS_VISIBLE);
    SendMessageW(nav, LB_SETITEMHEIGHT, 0, px(38));
    for (int g = 0; g < GROUPS; g++)
        if (used[g])
            SendMessageW(nav, LB_SETITEMDATA, (WPARAM)SendMessageW(nav, LB_ADDSTRING, 0, (LPARAM)groups[g].name), g);
    SendMessageW(nav, LB_SETCURSEL, 0, 0);
}

static void find_rows(void) /* of the group that is shown */
{
    static wchar_t names[MOST][64];
    row_count = 0;
    if (now == DISCS) {
        static const struct { const wchar_t *text, *hint; } lines[DISC_COUNT] = {
            {L"American version, which the game needs",
             L"Put its .cue and all .bin files into the folder " IMAGES_FOLDER L" next to the game, or choose the file"},
            {L"Japanese version, for more boards, voices, pictures and videos",
             L"Put the .cue and all .bin files of \"Cool Boarders 2 - Killing Session\" into the folder " IMAGES_FOLDER},
            {L"European version, for its music and title screen", L"Put its .cue and all .bin files into the folder " IMAGES_FOLDER},
        };
        static wchar_t paths[DISC_COUNT][PATH_LONG]; /* discs[] changes when the discs are looked for again */
        for (int i = 0; i < DISC_COUNT; i++) {
            int found = discs[i].tracks > 0;
            if (found)
                _snwprintf(paths[i], PATH_LONG - 1, L"%ls", discs[i].track[0].path);
            rows[row_count++] = (Row){-1, i + 1, lines[i].text, found ? paths[i] : lines[i].hint, {0}, 0, found};
        }
        return;
    }
    if (now == PICTURE)
        rows[row_count++] = (Row){THE_CARD, 0, L"Graphics card", L"Which card draws the game, when your computer has more than one. "
                                  L"Automatic lets Windows choose", {0}, 0, 0};
    if (now == GAME)
        rows[row_count++] = (Row){THE_NAME, 0, L"Your name", L"The game fills it in when you set a record. Click a letter "
                                  L"to choose from all letters and signs, or type", {0}, 0, 0};
    for (size_t t = 0; t < sizeof texts / sizeof texts[0]; t++)
        for (int i = 0; i < setting_count && i < MOST; i++)
            if (group_of[i] == now && text_of(i) == (int)t)
                rows[row_count++] = (Row){i, 0, texts[t].text, texts[t].hint, {0}, 0, 0};
    for (int i = 0; i < setting_count && i < MOST && now == OTHER; i++)
        if (group_of[i] == OTHER) {
            _snwprintf(names[i], 63, L"%hs", settings[i].name);
            rows[row_count++] = (Row){i, 0, names[i], L"", {0}, 0, 0};
        }
}

/* A control is shown only where all of it is above the bottom line of the page */
static void show_in_view(HWND w, int shown, RECT r)
{
    RECT at;
    GetWindowRect(w, &at);
    MapWindowPoints(NULL, win, (POINT *)&at, 2);
    ShowWindow(w, shown && at.top >= 0 && at.bottom <= r.bottom - px(50) ? SW_SHOWNA : SW_HIDE);
}

static void layout(void)
{
    RECT r;
    static int depth, was = -1;
    if (depth > 1) /* the scroll bar came or went: once more with the new width */
        return;
    depth++;
    HDC dc = GetDC(win);
    GetClientRect(win, &r);
    if (now != was)
        scroll = 0;
    int left = px(232), right = r.right - px(24), y = px(80) - scroll;
    if (right > left + px(860))
        right = left + px(860);
    MoveWindow(item(NAV), px(16), px(18), px(192), r.bottom - px(36), TRUE);
    find_rows();
    SelectObject(dc, font);
    card = (RECT){left, y, right, y};
    if (now == LOOKS && now != was)
        find_shots();
    was = now;
    int with_shots = 0, room = r.bottom - px(50) - px(80);
    for (int i = 0; i < row_count; i++) {
        RECT t = {0, 0, right - left - px(256), 0};
        DrawTextW(dc, rows[i].hint, -1, &t, DT_CALCRECT | DT_NOPREFIX | (rows[i].path ? DT_SINGLELINE : DT_WORDBREAK));
        int high = px(11) + px(20) + (rows[i].hint[0] ? t.bottom : 0) + px(13) + (rows[i].disc ? px(22) : 0); /* how the disc is */
        if (rows[i].setting == THE_NAME && high < px(72))
            high = px(72);
        rows[i].high = high;
        with_shots += has_shots(rows[i].setting);
        room -= high;
    }
    /* as large as there is room for, two beside each other, and not larger than they are */
    shot_high = with_shots ? room / with_shots - px(36) : 0;
    if (shot_high > (right - left - px(48)) / 2 * SHOT_H / SHOT_W)
        shot_high = (right - left - px(48)) / 2 * SHOT_H / SHOT_W;
    if (shot_high > px(SHOT_H))
        shot_high = px(SHOT_H);
    if (shot_high < px(50))
        shot_high = 0;
    for (int i = 0; i < row_count; i++) {
        int high = rows[i].high, s = rows[i].setting;
        rows[i].at = (RECT){left, y, right, y + high};
        if (s >= 0 && is_switch(s))
            MoveWindow(item(FIRST + s), right - px(16) - px(96), y + (high - px(28)) / 2, px(96), px(28), TRUE);
        else if (s >= 0 && is_slider(s)) /* the percent at its right */
            MoveWindow(item(FIRST + s), right - px(16) - px(204), y + (high - px(30)) / 2, px(204) - px(52), px(30), TRUE);
        else if (s >= 0)
            MoveWindow(item(FIRST + s), right - px(16) - px(204), y + (high - px(24)) / 2, px(204), px(340), TRUE);
        if (s == THE_CARD)
            MoveWindow(item(CARD_BOX), right - px(16) - px(204), y + (high - px(24)) / 2, px(204), px(340), TRUE);
        if (s == THE_NAME)
            MoveWindow(item(NAME_BOX), right - px(16) - px(204), y + (high - px(48)) / 2, px(204), px(48), TRUE);
        if (rows[i].disc == 1)
            MoveWindow(item(DISC_PICK), right - px(16) - px(110), y + (high - px(28)) / 2, px(110), px(28), TRUE);
        y += high + (has_shots(s) && shot_high ? shot_high + px(36) : 0);
        rows[i].at.bottom = y;
    }
    card.bottom = y;
    ReleaseDC(win, dc);
    /* the page scrolls when the group is taller than the window */
    int view = r.bottom - px(50), whole = card.bottom + scroll + (now == DISCS ? px(50) : px(12));
    scroll_most = whole > view && !playlist_shown() ? whole - view : 0;
    if (scroll > scroll_most) {
        scroll = scroll_most;
        depth--;
        layout();
        return;
    }
    SCROLLINFO bar = {.cbSize = sizeof bar, .fMask = SIF_RANGE | SIF_PAGE | SIF_POS, .nMax = scroll_most ? whole - 1 : 0,
                      .nPage = scroll_most ? (UINT)view : 0, .nPos = scroll};
    SetScrollInfo(win, SB_VERT, &bar, TRUE);
    RECT now_size;
    GetClientRect(win, &now_size);
    if (now_size.right != r.right) {
        layout();
        depth--;
        return;
    }
    MoveWindow(item(STANDARD), right - px(150), r.bottom - px(40), px(150), px(28), TRUE);
    for (int i = 0; i < setting_count && i < MOST; i++)
        if (group_of[i] >= 0)
            show_in_view(item(FIRST + i), group_of[i] == now, r);
    MoveWindow(playlist, left, card.bottom + px(42), right - left, r.bottom - px(50) - card.bottom - px(42), TRUE);
    ShowWindow(playlist, playlist_shown() ? SW_SHOWNA : SW_HIDE);
    music_page_show(playlist_shown());
    show_in_view(item(DISC_PICK), now == DISCS, r);
    show_in_view(item(NAME_BOX), now == GAME, r);
    show_in_view(item(CARD_BOX), now == PICTURE, r);
    MoveWindow(item(DISC_CHECK), left, card.bottom + px(14), px(110), px(28), TRUE);
    show_in_view(item(DISC_CHECK), now == DISCS, r);
    InvalidateRect(win, NULL, FALSE);
    depth--;
}

static void show_choices(int i) /* only what the discs that are there have */
{
    HWND to = item(FIRST + i);
    int value = list_switch(i) && *list_switch(i) ? LIST_PLAYS : *settings[i].value;
    if (settings[i].value == &opt_title)
        value = (value == 1 && !second) || (value == 2 && !europe) ? 0 : value;
    else if (value == 3 && !europe) /* as the game does it (port_tune) */
        value = 2;
    if (value > 0 && !second && !europe)
        value = 0;
    ComboBox_ResetContent(to);
    for (size_t k = 0; k < sizeof disc_choices / sizeof disc_choices[0]; k++) {
        if (disc_choices[k].setting != settings[i].value || (disc_choices[k].needs == EUROPE && !europe) ||
            (disc_choices[k].needs == JAPAN && !second) ||
            (disc_choices[k].needs == ANY_DISC && !second && !europe))
            continue;
        int at = ComboBox_AddString(to, disc_choices[k].text);
        ComboBox_SetItemData(to, at, disc_choices[k].value);
        if (disc_choices[k].value == value)
            ComboBox_SetCurSel(to, at);
    }
}

/* Automatic, then the cards that Windows has; the one in cb2.ini also when it is not there now */
static void show_cards(void)
{
    HWND to = item(CARD_BOX);
    static wchar_t names[CARDS_MOST][CARD_NAME];
    wchar_t chosen[CARD_NAME] = L"", gone[CARD_NAME + 16];
    int n = graphics_cards(names), at = 0;
    MultiByteToWideChar(CP_UTF8, 0, opt_card, -1, chosen, CARD_NAME);
    chosen[CARD_NAME - 1] = 0;
    ComboBox_ResetContent(to);
    ComboBox_AddString(to, L"Automatic");
    for (int i = 0; i < n; i++)
        if (ComboBox_AddString(to, names[i]) >= 0 && !wcscmp(names[i], chosen))
            at = i + 1;
    if (chosen[0] && !at) { /* the game takes the automatic one then */
        _snwprintf(gone, CARD_NAME + 16, L"%ls (not found)", chosen);
        gone[CARD_NAME + 15] = 0;
        at = ComboBox_AddString(to, gone);
    }
    ComboBox_SetCurSel(to, at);
}

static void card_chosen(void)
{
    HWND from = item(CARD_BOX);
    wchar_t name[CARD_NAME + 16];
    char text[CARD_TEXT];
    int at = ComboBox_GetCurSel(from);
    if (at < 0 || ComboBox_GetLBTextLen(from, at) >= CARD_NAME + 16)
        return;
    ComboBox_GetLBText(from, at, name);
    if (!at)
        text[0] = 0;
    else if (wcsstr(name, L" (not found)") || !WideCharToMultiByte(CP_UTF8, 0, name, -1, text, CARD_TEXT, NULL, NULL))
        return; /* the one that is kept already */
    if (strcmp(text, opt_card))
        settings_card(text);
}

static void show_values(void)
{
    show_cards();
    for (int i = 0; i < setting_count && i < MOST; i++) {
        if (group_of[i] < 0)
            continue;
        if (is_switch(i))
            Button_SetCheck(item(FIRST + i), *settings[i].value ? BST_CHECKED : BST_UNCHECKED);
        else if (is_slider(i))
            SendMessageW(item(FIRST + i), TBM_SETPOS, TRUE, *settings[i].value);
        else if (by_disc(i))
            show_choices(i);
        else
            ComboBox_SetCurSel(item(FIRST + i), *settings[i].value);
        EnableWindow(item(FIRST + i), usable(i));
    }
    InvalidateRect(win, NULL, FALSE);
}

void settings_page_show(void)
{
    wchar_t path[PATH_LONG];
    settings_read(path);
    disc_look();
    settings_complete();
    name_box_show(item(NAME_BOX));
    second = discs[DISC_JAPAN].tracks && discs[DISC_JAPAN].track[0].there;
    europe = discs[DISC_EUROPE].tracks && discs[DISC_EUROPE].track[0].there;
    if (now == LOOKS)
        find_shots(); /* else when they are looked at */
    show_values();
    layout();
}

static void disc_news(void) /* a check goes on, or has ended */
{
    static int was;
    int on = disc_checking();
    EnableWindow(item(DISC_CHECK), !on);
    EnableWindow(item(DISC_PICK), !on);
    if (now == DISCS && on != was)
        layout(); /* a disc may have come or gone */
    else if (now == DISCS)
        InvalidateRect(win, NULL, FALSE);
    was = on;
}

static void pick_disc(void)
{
    wchar_t path[PATH_LONG] = L"";
    OPENFILENAMEW o = {.lStructSize = sizeof o};
    o.hwndOwner = frame;
    o.lpstrFilter = L"Disc image (*.cue, *.bin)\0*.cue;*.bin;*.img;*.iso\0All files\0*.*\0";
    o.lpstrFile = path;
    o.nMaxFile = PATH_LONG;
    o.lpstrTitle = L"Choose your Cool Boarders 2 disc image";
    o.Flags = OFN_FILEMUSTEXIST | OFN_HIDEREADONLY | OFN_NOCHANGEDIR | OFN_EXPLORER;
    if (!GetOpenFileNameW(&o))
        return;
    if (disc_good(path))
        settings_disc(path);
    else
        MessageBoxW(frame, L"This is not a complete image of the US version of Cool Boarders 2 (SCUS-94358). The old one stays.",
                    L"Disc image", MB_OK | MB_ICONWARNING);
    game_files(); /* the designs; and the list of the disc's files */
    music_page_disc();
    settings_page_show();
}

static void standard(void)
{
    if (MessageBoxW(frame, L"Put all settings, in every group, back to the standard ones? Your name, your disc image and the songs in your playlist stay.",
                    L"Reset all settings", MB_OKCANCEL | MB_ICONQUESTION) != IDOK)
        return;
    for (int i = 0; i < setting_count && i < MOST; i++)
        if (group_of[i] >= 0 && *settings[i].value != settings[i].standard) {
            *settings[i].value = settings[i].standard;
            setting_changed(settings[i].value);
        }
    if (opt_card[0])
        settings_card("");
    for (int i = 0; i < setting_count; i++)
        if (list_switch(i) && *list_switch(i)) {
            *list_switch(i) = 0;
            setting_changed(list_switch(i));
        }
    show_values();
    layout(); /* the playlist goes */
}

/* Scroll the page by this many pixels (down when more than 0) */
static void settings_scroll(int by)
{
    int to = scroll + by;
    to = to > scroll_most ? scroll_most : to < 0 ? 0 : to;
    if (to != scroll) {
        scroll = to;
        layout();
    }
}

/* The wheel over a setting's box or slider scrolls the page and does not change the setting */
int settings_message(MSG *m)
{
    if (m->message != WM_MOUSEWHEEL || !win || !IsWindowVisible(win) || GetParent(m->hwnd) != win || m->hwnd == item(NAV) ||
        m->hwnd == playlist)
        return 0;
    if (((GetDlgCtrlID(m->hwnd) >= FIRST && GetDlgCtrlID(m->hwnd) < FIRST + MOST) || GetDlgCtrlID(m->hwnd) == CARD_BOX) && SendMessageW(m->hwnd, CB_GETDROPPEDSTATE, 0, 0))
        return 0;
    SendMessageW(win, WM_MOUSEWHEEL, m->wParam, m->lParam);
    return 1;
}

static LRESULT CALLBACK proc(HWND w, UINT m, WPARAM wp, LPARAM lp)
{
    int id = LOWORD(wp), i = id - FIRST, new_value;
    switch (m) {
    case WM_CREATE:
        win = w;
        create();
        return 0;
    case WM_SIZE:
        layout();
        return 0;
    case WM_VSCROLL: { /* the page's own scroll bar */
        RECT r;
        int to = scroll, line = px(48);
        GetClientRect(w, &r);
        switch (LOWORD(wp)) {
        case SB_LINEUP: to -= line; break;
        case SB_LINEDOWN: to += line; break;
        case SB_PAGEUP: to -= r.bottom - px(50) - line; break;
        case SB_PAGEDOWN: to += r.bottom - px(50) - line; break;
        case SB_TOP: to = 0; break;
        case SB_BOTTOM: to = scroll_most; break;
        case SB_THUMBTRACK:
        case SB_THUMBPOSITION: {
            SCROLLINFO bar = {.cbSize = sizeof bar, .fMask = SIF_TRACKPOS};
            GetScrollInfo(w, SB_VERT, &bar);
            to = bar.nTrackPos;
            break;
        }
        }
        settings_scroll(to - scroll);
        return 0;
    }
    case WM_MOUSEWHEEL:
        settings_scroll(-GET_WHEEL_DELTA_WPARAM(wp) * px(48) * 3 / WHEEL_DELTA);
        return 0;
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT: {
        PAINTSTRUCT p;
        paint(BeginPaint(w, &p));
        EndPaint(w, &p);
        return 0;
    }
    case WM_PRINTCLIENT:
        paint((HDC)wp);
        return 0;
    case DISC_NEWS:
        disc_news();
        return 0;
    case WM_CTLCOLORLISTBOX:
        if (GetDlgCtrlID((HWND)lp) == NAV)
            return (LRESULT)GetSysColorBrush(COLOR_BTNFACE);
        break;
    case WM_CTLCOLORSTATIC: /* the check boxes */
        return (LRESULT)GetSysColorBrush(COLOR_WINDOW);
    case WM_DRAWITEM:
        if (wp == NAV)
            group_line((const DRAWITEMSTRUCT *)lp, groups[((const DRAWITEMSTRUCT *)lp)->itemData].name, font, bold);
        return TRUE;
    case WM_NOTIFY: {
        const NMHDR *n = (const NMHDR *)lp;
        if (n->code == NM_CUSTOMDRAW && n->idFrom >= FIRST && n->idFrom < FIRST + MOST && is_switch((int)n->idFrom - FIRST)) {
            if (((const NMCUSTOMDRAW *)lp)->dwDrawStage == CDDS_PREERASE || ((const NMCUSTOMDRAW *)lp)->dwDrawStage == CDDS_PREPAINT)
                draw_switch((const NMCUSTOMDRAW *)lp, font);
            return CDRF_SKIPDEFAULT;
        }
        break;
    }
    case WM_HSCROLL: { /* a slider: kept at once, so that the file is right whenever the game starts */
        int s = GetDlgCtrlID((HWND)lp) - FIRST;
        if (!lp || s < 0 || s >= setting_count || s >= MOST || !is_slider(s))
            break;
        new_value = (int)SendMessageW((HWND)lp, TBM_GETPOS, 0, 0);
        if (new_value != *settings[s].value) {
            *settings[s].value = new_value;
            setting_changed(settings[s].value);
            InvalidateRect(win, NULL, FALSE); /* its percent */
        }
        return 0;
    }
    case WM_LBUTTONDOWN: /* a switch can be pressed anywhere in its line */
        for (int k = 0; k < row_count; k++) {
            POINT at = {GET_X_LPARAM(lp), GET_Y_LPARAM(lp)};
            int s = rows[k].setting;
            RECT r;
            GetClientRect(w, &r);
            if (s >= 0 && at.y < r.bottom - px(50) && IsWindowVisible(item(FIRST + s)) && is_switch(s) && usable(s) && PtInRect(&rows[k].at, at)) {
                SetFocus(item(FIRST + s));
                SendMessageW(item(FIRST + s), BM_CLICK, 0, 0);
            }
        }
        return 0;
    case WM_COMMAND:
        if (id == NAV && HIWORD(wp) == LBN_SELCHANGE) {
            LRESULT n = SendMessageW(item(NAV), LB_GETCURSEL, 0, 0);
            now = n < 0 ? now : (int)SendMessageW(item(NAV), LB_GETITEMDATA, (WPARAM)n, 0);
            layout();
        }
        if (id == DISC_PICK)
            pick_disc();
        if (id == DISC_CHECK) {
            disc_check(win);
            disc_news();
        }
        if (id == STANDARD)
            standard();
        if (id == CARD_BOX && HIWORD(wp) == CBN_SELCHANGE)
            card_chosen();
        if (i < 0 || i >= setting_count || i >= MOST)
            return 0;
        if (is_switch(i)) {
            if (HIWORD(wp) != BN_CLICKED)
                return 0;
            new_value = Button_GetCheck(item(id)) == BST_CHECKED;
        } else {
            if (HIWORD(wp) != CBN_SELCHANGE)
                return 0;
            new_value = ComboBox_GetCurSel(item(id));
            int *plays = list_switch(i);
            if (by_disc(i) && new_value >= 0) {
                new_value = (int)ComboBox_GetItemData(item(id), new_value);
                if (plays && *plays != (new_value == LIST_PLAYS)) {
                    *plays = new_value == LIST_PLAYS;
                    setting_changed(plays);
                    layout(); /* the playlist comes or goes */
                }
            }
        }
        if (new_value >= 0 && new_value != *settings[i].value) {
            *settings[i].value = new_value;
            setting_changed(settings[i].value);
            if (settings[i].value == &opt_graphics)
                show_values(); /* some are only for modern graphics */
            if (has_shots(i) || settings[i].value == &opt_title)
                InvalidateRect(win, NULL, FALSE);
        }
        return 0;
    }
    return DefWindowProcW(w, m, wp, lp);
}

HWND settings_page(HWND parent)
{
    NONCLIENTMETRICSW metrics = {.cbSize = sizeof metrics};
    WNDCLASSW c = {.lpfnWndProc = proc, .lpszClassName = L"cb2_settings"};
    HDC dc = GetDC(NULL);
    dpi = GetDeviceCaps(dc, LOGPIXELSX);
    ReleaseDC(NULL, dc);
    SystemParametersInfoW(SPI_GETNONCLIENTMETRICS, sizeof metrics, &metrics, 0);
    font = CreateFontIndirectW(&metrics.lfMessageFont);
    metrics.lfMessageFont.lfWeight = FW_SEMIBOLD;
    bold = CreateFontIndirectW(&metrics.lfMessageFont);
    metrics.lfMessageFont.lfHeight = metrics.lfMessageFont.lfHeight * 5 / 3;
    large = CreateFontIndirectW(&metrics.lfMessageFont);
    c.hInstance = GetModuleHandleW(NULL);
    c.hCursor = LoadCursorW(NULL, IDC_ARROW);
    RegisterClassW(&c);
    return CreateWindowExW(WS_EX_CONTROLPARENT, L"cb2_settings", L"", WS_CHILD | WS_CLIPCHILDREN | WS_VSCROLL, 0, 0, 10, 10, parent, NULL,
                           c.hInstance, NULL);
}
