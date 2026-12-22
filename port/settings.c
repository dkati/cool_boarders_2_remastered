/* cb2.ini and the folder with the player's files. It needs nothing of the
 * game, so that the workshop (editor/) has the same settings. */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "settings.h"
#include "controls.h"

#define INI L"cb2.ini"

static int exists(const wchar_t *dir, const wchar_t *name)
{
    wchar_t p[PATH_LONG];
    _snwprintf(p, PATH_LONG, L"%ls\\%ls", dir, name);
    p[PATH_LONG - 1] = 0;
    return GetFileAttributesW(p) != INVALID_FILE_ATTRIBUTES;
}

static int players_folder(const wchar_t *dir)
{
    return exists(dir, INI) || exists(dir, L"saves") || exists(dir, IMAGES_FOLDER);
}

/* Saves and settings are in the current folder, or else beside the exe or up to 3 folders above */
void find_folder(void)
{
    wchar_t own[PATH_LONG], dir[PATH_LONG], *slash;
    if (players_folder(L".") || !GetModuleFileNameW(NULL, own, PATH_LONG - 1))
        return;
    own[PATH_LONG - 1] = 0;
    if (!(slash = wcsrchr(own, L'\\')))
        return;
    *slash = 0;
    wcscpy(dir, own);
    for (int i = 0; i < 4; i++) {
        if (players_folder(dir)) {
            SetCurrentDirectoryW(dir);
            return;
        }
        if (!(slash = wcsrchr(dir, L'\\')))
            break;
        *slash = 0;
    }
    SetCurrentDirectoryW(own);
}

/* cb2.ini has lines like name=value */
static const char *ini_value(char *line, const char *name)
{
    char *p = line + strspn(line, " \t");
    size_t n = strlen(name);
    if (_strnicmp(p, name, n))
        return NULL;
    p += n + strspn(p + n, " \t");
    if (*p++ != '=')
        return NULL;
    p += strspn(p, " \t");
    p[strcspn(p, "\r\n")] = 0;
    return p;
}

/* The settings' values: these are the standard ones */
int opt_graphics, opt_resolution, opt_smooth = 1, opt_effect, opt_fullscreen, opt_wide = 1; /* video.c */
int opt_smooth_edges = 1;                                   /* the same */
int opt_hd_pictures = 1, opt_save_pictures;                 /* the same, and hd_pictures.c */
int opt_fast_forward = 4;                                   /* platform.c: how many times faster, less 2 */
int opt_playlist, opt_playlist_menus, opt_playlist_mix;     /* music.c */
int opt_menu_music = 1, opt_race_music = 3, opt_ks_voices = 1, opt_ks_loading = 2, opt_ks_menus, opt_ks_movies; /* killing_session.c */
int opt_title;                                              /* the same: the disc that the title screen is from */
int opt_metres = 1;                                         /* units.c */
int opt_smooth_moves = 1;                                    /* smooth_moves.c */
int opt_half_turn = 1;                                      /* smooth_moves.c: R1 and L1 turn the rider half round */
int opt_sixty = 1;                                          /* between.c: 60 pictures a second in races */
int opt_high_quality = 1; /* smooth textures and edges, HD pictures, smooth moves and the half turn (settings_quality) */
int opt_snow_spray;                                         /* 0 = the game's burst, 1 = smaller, 2 = a thin trail */
int opt_tracks = 1;                                         /* tracks.c: the boards' lines stay in the snow */
int opt_unlock_cups;                                        /* cups.c: the prizes of the four cups */
int opt_unlock_challenges;                                  /* cups.c: the boards of the ten courses */
int port_snow_spray(void) { return opt_snow_spray; }        /* for src/ovl/shared/SnowSpray_Draw.c */
int opt_weather[10], opt_time[10];                          /* weather.c: for each course, 0 = at random */
int skip_loading = 1;                                       /* cdrom.c: 1 = do not wait for the drive */
int opt_music_volume = 15, opt_voice_volume = 15, opt_effect_volume = 15; /* player_name.c: 5 percent each, so 75 % */
int opt_check_updates = 1;                                  /* update.c: look for a newer release when the game starts */
static int skip_intro = 1, skip_uep_systems = 1, skip_sony_presents = 1, unlock_all, unlock_gold, unlock_skeleton, trick_names, extra_clothes = 1;
int port_extra_clothes(void) { return extra_clothes; }       /* for src/ovl/init.c and mode_sel.c */
int port_trick_names(void) { return trick_names; }           /* for src/ovl/shared/Race_SetUp.c and Race_SetUp__sbc2.c */
int port_unlock_all(void) { return unlock_all; }             /* for src/ovl/main_sel.c: all riders and boards */
int port_unlock_skeleton(void) { return unlock_skeleton; }   /* the same: the skeleton suit of Boss, a prize of the big air */
int port_unlock_gold(void) { return unlock_gold; }           /* the same: the gold clothes, the mirror trick contest's prize */
int port_skip_intro(void) { return skip_intro; }             /* for src/ovl/mode_sel.c */
int port_skip_uep_systems(void) { return skip_uep_systems; } /* for src/ovl/init.c */
int port_skip_sony_presents(void) { return skip_sony_presents; }

/* controls.c */
#define STANDARD_KEY(name, bit, key) K_##key,
#define STANDARD_PAD(name, bit, key) B_##name,
#define B_fast_forward B_touchpad
int opt_f9 = 1; /* platform.c: F9 leads to the finish line of Snow Ruins */
int opt_keys[CONTROLS] = {CONTROL_LIST(STANDARD_KEY)}, opt_pads[CONTROLS] = {CONTROL_LIST(STANDARD_PAD)};
#define KEY_NAME(name, vk, text) "," #name
#define PAD_NAME(name, bit, sony, xbox, brief) "," #name
const char key_names[] = "none" KEY_LIST(KEY_NAME), pad_names[] = "none" PAD_LIST(PAD_NAME);

const char yes_no[] = "false,true";
#define WHICH_DISC "cool_boarders_2,killing_session,both"
const char volume_steps[] = "0,5,10,15,20,25,30,35,40,45,50,55,60,65,70,75,80,85,90,95,100"; /* percent */
static const char weathers[] = "random,original,sunny,light_snow,heavy_snow,rain"; /* as in weather.h */
static const char times[] = "random,original,day,sunset,night";                  /* the same */
Setting settings[] = {
    {"graphics", &opt_graphics, "modern,ps1", 0, 0},
    {"resolution", &opt_resolution, "auto,1,2,3,4,5,6,7,8,9,10,11,12", 0, 0},
    {"high_quality", &opt_high_quality, yes_no, 0, 0},
    {"screen_effect", &opt_effect, "none,scanlines,crt", 0, 0},
    {"widescreen", &opt_wide, yes_no, 0, 0},
    {"fullscreen", &opt_fullscreen, yes_no, 0, 0},
    {"snow_spray", &opt_snow_spray, "burst,smaller,trail", 0, 0},
    {"board_tracks", &opt_tracks, yes_no, 0, 0},
    {"sixty_fps", &opt_sixty, yes_no, 0, 0},
    {"save_pictures", &opt_save_pictures, yes_no, 0, 0},
    {"fast_forward", &opt_fast_forward, "2,3,4,5,6", 0, 0},
    {"playlist", &opt_playlist, yes_no, 0, 0},
    {"playlist_in_menus", &opt_playlist_menus, yes_no, 0, 0},
    {"playlist_shuffle", &opt_playlist_mix, yes_no, 0, 0},
    {"extra_clothes", &extra_clothes, yes_no, 0, 0},
    {"trick_names", &trick_names, yes_no, 0, 0},
    {"unlock_riders_and_boards", &unlock_all, yes_no, 0, 0},
    {"unlock_gold_clothes", &unlock_gold, yes_no, 0, 0},
    {"unlock_skeleton_suit", &unlock_skeleton, yes_no, 0, 0},
    {"unlock_cup_prizes", &opt_unlock_cups, yes_no, 0, 0},
    {"unlock_course_boards", &opt_unlock_challenges, yes_no, 0, 0},
    {"units", &opt_metres, "miles,metres", 0, 0},
    {"menu_music", &opt_menu_music, "cool_boarders_2,europe,both", 0, 0},
    {"race_music", &opt_race_music, "cool_boarders_2,new,all,europe", 0, 0},
    {"killing_session_voices", &opt_ks_voices, yes_no, 0, 0},
    {"killing_session_loading", &opt_ks_loading, WHICH_DISC, 0, 0},
    {"title_screen", &opt_title, "cool_boarders_2,killing_session,europe", 0, 0},
    {"killing_session_menus", &opt_ks_menus, yes_no, 0, 0},
    {"killing_session_movies", &opt_ks_movies, yes_no, 0, 0},
    {"skip_loading", &skip_loading, yes_no, 0, 0},
    {"skip_intro", &skip_intro, yes_no, 0, 0},
    {"skip_uep_systems", &skip_uep_systems, yes_no, 0, 0},
    {"skip_sony_presents", &skip_sony_presents, yes_no, 0, 0},
    {"check_updates", &opt_check_updates, yes_no, 0, 0},
    {"music_volume", &opt_music_volume, volume_steps, 0, 0},
    {"voice_volume", &opt_voice_volume, volume_steps, 0, 0},
    {"effect_volume", &opt_effect_volume, volume_steps, 0, 0},
    {"weather_white_resort", &opt_weather[0], weathers, 0, 0},
    {"weather_sunset_downhill", &opt_weather[1], weathers, 0, 0},
    {"weather_bear_in_the_forest", &opt_weather[2], weathers, 0, 0},
    {"weather_railroad_trip", &opt_weather[3], weathers, 0, 0},
    {"weather_take_it_easy", &opt_weather[4], weathers, 0, 0},
    {"weather_pipeline_canyon", &opt_weather[5], weathers, 0, 0},
    {"weather_freezing_point", &opt_weather[6], weathers, 0, 0},
    {"weather_winding_river", &opt_weather[7], weathers, 0, 0},
    {"weather_snow_ruins", &opt_weather[8], weathers, 0, 0},
    {"weather_dive_into_the_cave", &opt_weather[9], weathers, 0, 0},
    {"time_white_resort", &opt_time[0], times, 0, 0},
    {"time_sunset_downhill", &opt_time[1], times, 0, 0},
    {"time_bear_in_the_forest", &opt_time[2], times, 0, 0},
    {"time_railroad_trip", &opt_time[3], times, 0, 0},
    {"time_take_it_easy", &opt_time[4], times, 0, 0},
    {"time_pipeline_canyon", &opt_time[5], times, 0, 0},
    {"time_freezing_point", &opt_time[6], times, 0, 0},
    {"time_winding_river", &opt_time[7], times, 0, 0},
    {"time_snow_ruins", &opt_time[8], times, 0, 0},
    {"time_dive_into_the_cave", &opt_time[9], times, 0, 0},
#define KEY_SETTING(name, bit, key) {"key_" #name, &opt_keys[CONTROL_##name], key_names, 0, 0},
#define PAD_SETTING(name, bit, key) {"pad_" #name, &opt_pads[CONTROL_##name], pad_names, 0, 0},
    CONTROL_LIST(KEY_SETTING)
    CONTROL_LIST(PAD_SETTING)
    {"f9_snow_ruins", &opt_f9, yes_no, 0, 0},
};
enum { SETTINGS = sizeof settings / sizeof settings[0] };
const int setting_count = SETTINGS;

char opt_name[NAME_LETTERS + 1];
const char name_letters[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789:;<=>[\\]^_?";
#define NAME "player_name"
static int name_in_ini;

char opt_card[CARD_TEXT]; /* video.c: the graphics card's name; "" = Windows chooses */
#define CARD "graphics_card"
static int card_in_ini;

static void take_card(const char *v)
{
    snprintf(opt_card, CARD_TEXT, "%s", _stricmp(v, "auto") ? v : "");
}

static void write_card(FILE *f)
{
    fprintf(f, CARD "=%s\n", opt_card[0] ? opt_card : "auto");
}

static void take_name(const char *v)
{
    int n = 0, some = 0;
    if (!v[0] || v[0] == '-') {
        strcpy(opt_name, v[0] ? "-" : "");
        return;
    }
    for (; n < NAME_LETTERS; n++) {
        char c = *v ? *v++ : '?';
        c = (char)(c >= 'a' && c <= 'z' ? c - 32 : c);
        opt_name[n] = strchr(name_letters, c) ? c : '?';
        some |= opt_name[n] != '?';
    }
    opt_name[n] = 0;
    if (!some)
        strcpy(opt_name, "-");
}

static int is_true(const char *v)
{
    return !_strnicmp(v, "true", 4) || !_strnicmp(v, "yes", 3) || !_strnicmp(v, "on", 2) || *v == '1';
}

static int choice(int setting, const char *v) /* -1 = none of them */
{
    const char *c = settings[setting].choices;
    size_t n = strcspn(v, " \t\r\n");
    if (c == yes_no)
        return is_true(v);
    for (int i = 0;; i++) {
        size_t len = strcspn(c, ",");
        if (len == n && !_strnicmp(c, v, n))
            return i;
        if (!c[len])
            return -1;
        c += len + 1;
    }
}

static void write_setting(FILE *f, int setting)
{
    const char *c = settings[setting].choices;
    for (int i = *settings[setting].value; i > 0; i--)
        c += strcspn(c, ",") + 1;
    fprintf(f, "%s=%.*s\n", settings[setting].name, (int)strcspn(c, ","), c);
}

/* A setting was changed with a key or in a window: change its line too. opt_name, opt_card: those */
static void change_line(const void *value)
{
    static char text[16384];
    char line[PATH_LONG * 3];
    size_t n;
    FILE *f = _wfopen(INI, L"r");
    if (!f)
        return;
    n = fread(text, 1, sizeof text, f);
    int whole = n < sizeof text && feof(f);
    fclose(f);
    if (!whole || !(f = _wfopen(INI, L"w")))
        return;
    text[n] = 0;
    for (char *p = text; *p;) {
        size_t len = strcspn(p, "\n");
        int own = -1;
        snprintf(line, sizeof line, "%.*s", (int)len, p);
        for (int i = 0; i < SETTINGS; i++)
            if (settings[i].value == value && ini_value(line, settings[i].name))
                own = i;
        if (own >= 0)
            write_setting(f, own);
        else if (value == opt_name && ini_value(line, NAME))
            fprintf(f, NAME "=%s\n", opt_name);
        else if (value == opt_card && ini_value(line, CARD))
            write_card(f);
        else
            fprintf(f, "%.*s\n", (int)len, p);
        p += len + (p[len] == '\n');
    }
    fclose(f);
}

void setting_changed(const int *value)
{
    change_line(value);
}

/* What high_quality sets: smooth textures, smooth edges, the HD pictures, smooth moves and the half turn */
void settings_quality(void)
{
    opt_smooth = opt_smooth_edges = opt_hd_pictures = opt_smooth_moves = opt_half_turn = opt_high_quality;
}

/* Add the settings that are not in the file, so that the player can see what can be set */
static void complete_ini(int new_line)
{
    FILE *f = NULL;
    for (int i = 0; i < SETTINGS; i++) {
        if (settings[i].in_ini || (!f && !(f = _wfopen(INI, L"a"))))
            continue;
        if (new_line)
            fputc('\n', f);
        write_setting(f, i);
        new_line = 0;
        settings[i].in_ini = 1;
    }
    if (!name_in_ini && (f || (f = _wfopen(INI, L"a")))) {
        fprintf(f, "%s" NAME "=%s\n", new_line ? "\n" : "", opt_name);
        name_in_ini = 1;
        new_line = 0;
    }
    if (!card_in_ini && (f || (f = _wfopen(INI, L"a")))) {
        if (new_line)
            fputc('\n', f);
        write_card(f);
        card_in_ini = 1;
    }
    if (f)
        fclose(f);
}

static int ini_open_line; /* the file's last line has no end */

int settings_read(wchar_t *path)
{
    char line[PATH_LONG * 3];
    const char *v;
    FILE *f = _wfopen(INI, L"r");
    int found = 0, old_unlock = 0, new_unlock = 0;
    static int before;
    if (!before++)
        for (int i = 0; i < SETTINGS; i++)
            settings[i].standard = *settings[i].value;
    for (int i = 0; i < SETTINGS; i++)
        settings[i].in_ini = 0;
    ini_open_line = name_in_ini = card_in_ini = 0;
    while (f && fgets(line, sizeof line, f)) {
        ini_open_line = !strchr(line, '\n');
        if ((v = ini_value(line, "disc")))
            found = MultiByteToWideChar(CP_UTF8, 0, v, -1, path, PATH_LONG) > 1;
        if ((v = ini_value(line, NAME))) {
            take_name(v);
            name_in_ini = 1;
        }
        if ((v = ini_value(line, CARD))) {
            take_card(v);
            card_in_ini = 1;
        }
        if ((v = ini_value(line, "unlock_players")) || (v = ini_value(line, "unlock_boards"))) /* two settings before */
            old_unlock |= is_true(v);
        for (int i = 0; i < SETTINGS; i++)
            if ((v = ini_value(line, settings[i].name))) {
                settings[i].in_ini = 1;
                new_unlock |= settings[i].value == &unlock_all;
                int c = choice(i, v);
                if (c >= 0)
                    *settings[i].value = c;
            }
    }
    if (f)
        fclose(f);
    if (old_unlock && !new_unlock)
        unlock_all = 1;
    settings_quality();
    return found;
}

void settings_disc(const wchar_t *path)
{
    char s[PATH_LONG * 3];
    FILE *f = _wfopen(INI, L"w");
    if (!f)
        return;
    if (WideCharToMultiByte(CP_UTF8, 0, path, -1, s, sizeof s, NULL, NULL))
        fprintf(f, "disc=%s\n", s);
    fclose(f);
    for (int i = 0; i < SETTINGS; i++)
        settings[i].in_ini = 0;
    name_in_ini = card_in_ini = 0;
    complete_ini(0);
}

void settings_name(const char *name)
{
    take_name(name);
    if (name_in_ini)
        change_line(opt_name);
    else
        settings_complete();
}

void settings_card(const char *name)
{
    take_card(name);
    if (card_in_ini)
        change_line(opt_card);
    else
        settings_complete();
}

void settings_complete(void)
{
    complete_ini(ini_open_line);
    ini_open_line = 0;
}
