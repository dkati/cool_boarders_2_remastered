/* Save state and load state: a paused race, in saves/state.bin. The pause menu has both (src/ovl/shared/Race_Loop.c),
 * also as the keys F2 and F3; loading works from anywhere.
 * Not for two players.
 *
 * A state must also be good for later versions of this program, so it has no place in the code in it. It is the
 * game's data at two moments: when the race's program began, and at the pause. To load it, the first is put back
 * and the race starts as it always does, which also makes ready all that port/ has; when it comes to its main loop,
 * the second is put back. The loop's own variables are in it by name.
 *
 * The game's data are the PS1's memory and the game's variables (.game, vars.s), which build.sh puts at a fixed
 * place, so pointers from one to another stay good. What a state depends on is that the variables and the structures
 * are the same: layout() and the sizes that the race tells. If one of them changes, old states are refused;
 * STATE_VERSION is for changes that these do not notice. */
#include "vars.h"
#include "state.h"
#include "endless.h"
#include <windows.h>
#include <direct.h>
#include <stdio.h>
#include <stdlib.h>

enum { STATE_VERSION = 1 };
enum { NO_RAM = 0x10000, NO_RAM_END = 0x50000 }; /* the main program's place, which nothing may touch (load_exe) */
enum { SOUND_MEMORY = 0x80000, OTHERS = 0x6000, LOOP = 2048 };

extern volatile int state_wanted;         /* platform.c: 1 save, 2 load */
extern u16 gpu_vram[512][1024];
void plat_message(const char *text);
void sound_state(u8 *memory, int loaded); /* sound.c */
void cd_stop(void);                       /* cdrom.c */
void video_state(int *v, int loaded);     /* video.c */
int mc_busy(void);                        /* memcard.c */
void rt_start_again(void);                /* runtime.c */
s32 vars_run_again(void *state);          /* vars.c */
u32 rivals_state(u8 *to, int loaded);     /* what the player has chosen: rivals.c, own_boards.c, killing_session.c */
u32 boards_state(u8 *to, int loaded);
u32 other_board_state(u8 *to, int loaded);

#define VARS_SIZE ((u32)(game_stack - main_vars))

/* The data at one moment */
typedef struct {
    u8 low[NO_RAM], high[RAM_SIZE - NO_RAM_END], scratch[0x400];
    u16 vram[512][1024];
    u8 sound[SOUND_MEMORY];
    int video[3];
} Moment;

typedef struct {
    char mark[8];
    u32 version, layout, bytes, vars_size;
    u32 code, code_end;   /* where the program was that made it */
    u32 sum;              /* of all that follows */
} Head;

typedef struct {
    u8 main_state[64];    /* GameState of src/game.c */
    u8 others[OTHERS];
    char loop[LOOP];      /* the race's: name, size, value */
    Moment start, pause;
} Body;                   /* then the variables at the start and at the pause */

static Head head;
static Body *body;          /* of the race that runs: only the start until it is saved */
static u8 *vars[2];
static int loading;         /* 1: the race starts again; it will be put to the pause */
static u32 frames, in_race; /* vertical waits; when the race's loop was last seen */

static u32 sum(u32 h, const void *p, u32 n)
{
    const u32 *w = p;
    for (u32 i = 0; i < n / 4; i++) {
        h = (h ^ w[i]) * 0x01000193u;
        h ^= h >> 15;
    }
    return h;
}

/* The places of all the game's variables */
static u32 layout(void)
{
    static u32 h;
    if (h)
        return h;
    h = 0x811C9DC5u;
    for (int i = 0; i < var_block_count; i++) {
        const VarBlock *b = &var_blocks[i];
        u32 v[3] = {(u32)(uptr)b->at, b->start, b->size};
        h = sum(h, v, sizeof v);
        for (int k = 0; k < b->moved_count; k++) {
            const MovedVar *m = &b->moved[k];
            u32 w[3] = {m->addr, m->size, (u32)(uptr)m->at};
            h = sum(h, w, sizeof w);
            h = sum(h, m->parts, (u32)m->part_count * sizeof *m->parts);
        }
    }
    return h;
}

static int make_room(void)
{
    if (!body)
        body = calloc(1, sizeof *body);
    for (int i = 0; i < 2; i++)
        if (!vars[i])
            vars[i] = calloc(1, VARS_SIZE);
    return body && vars[0] && vars[1];
}

static u8 *ram(u32 at) { return (u8 *)(uptr)(0x80000000u + at); }

static void keep(Moment *m, u8 *v)
{
    memcpy(m->low, ram(0), sizeof m->low);
    memcpy(m->high, ram(NO_RAM_END), sizeof m->high);
    memcpy(m->scratch, (void *)0x1F800000u, sizeof m->scratch);
    memcpy(v, main_vars, VARS_SIZE);
    memcpy(m->vram, gpu_vram, sizeof m->vram);
    sound_state(m->sound, 0);
    video_state(m->video, 0);
}

/* all = 0: a word that is an address in the old program (something of port/) or on the stack stays as it is: the start
 * of the race has just made it. (So do a few pixels that look like one, and they are right too) */
static void put(u8 *to, const u8 *from, u32 size, int all)
{
    u32 stack = (u32)(uptr)game_stack;
    u32 *t = (u32 *)(void *)to;
    const u32 *f = (const u32 *)(const void *)from;
    for (u32 i = 0; i < size / 4; i++)
        if (all || (f[i] - head.code >= head.code_end - head.code && f[i] - stack >= GAME_STACK))
            t[i] = f[i];
}

static void put_back(Moment *m, const u8 *v, int all)
{
    put(ram(0), m->low, sizeof m->low, all);
    put(ram(NO_RAM_END), m->high, sizeof m->high, all);
    put((u8 *)0x1F800000u, m->scratch, sizeof m->scratch, all);
    put(main_vars, v, VARS_SIZE, all);
    memcpy(gpu_vram, m->vram, sizeof m->vram);
    sound_state(m->sound, 1);
    video_state(m->video, 1);
}

/* vars.c: the program of a race or menu is about to begin */
void state_start(const void *main_state)
{
    if (loading || !make_room())
        return;
    memset(body->others, 0, OTHERS);
    memcpy(body->main_state, main_state, sizeof body->main_state);
    u32 n = rivals_state(body->others, 0);
    n += boards_state(body->others + n, 0);
    other_board_state(body->others + n, 0);
    keep(&body->start, vars[0]);
}

/* ---- the file ------------------------------------------------------------ */
static const char *file_name(void)
{
    const char *e = getenv("CB2_STATE"); /* another file (tests) */
    return e ? e : "saves/state.bin";
}

static u32 body_sum(void)
{
    return sum(sum(sum(1, body, sizeof *body), vars[0], VARS_SIZE), vars[1], VARS_SIZE);
}

/* First a file beside it: if the disk is full, the state from before is still there */
static int write_file(void)
{
    char beside[280];
    extern char __bss_end__[]; /* the linker's */
    head = (Head){.mark = "CB2RACE", .version = STATE_VERSION, .layout = layout(), .bytes = sizeof *body,
                  .vars_size = VARS_SIZE, .code = (u32)(uptr)game_packets + GAME_PACKETS,
                  .code_end = (u32)(uptr)__bss_end__, .sum = body_sum()};
    _mkdir("saves");
    snprintf(beside, sizeof beside, "%s.new", file_name());
    FILE *f = fopen(beside, "wb");
    if (!f)
        return 0;
    int good = fwrite(&head, sizeof head, 1, f) == 1 && fwrite(body, sizeof *body, 1, f) == 1 &&
               fwrite(vars[0], VARS_SIZE, 1, f) == 1 && fwrite(vars[1], VARS_SIZE, 1, f) == 1;
    good = !fclose(f) && good;
    good = good && MoveFileExA(beside, file_name(), MOVEFILE_REPLACE_EXISTING);
    if (!good)
        remove(beside);
    return good;
}

static const char *read_file(void) /* what is wrong, or NULL. Nothing has changed then */
{
    Head h;
    Body *b = NULL;
    u8 *v[2] = {NULL, NULL};
    const char *wrong = NULL;
    FILE *f = fopen(file_name(), "rb");
    if (!f)
        return "No saved state";
    if (fread(&h, sizeof h, 1, f) != 1 || memcmp(h.mark, "CB2RACE", 8) || h.version != STATE_VERSION ||
        h.layout != layout() || h.bytes != sizeof *b || h.vars_size != VARS_SIZE)
        wrong = "The saved state does not fit this version of the game";
    else if (!(b = malloc(sizeof *b)) || !(v[0] = malloc(VARS_SIZE)) || !(v[1] = malloc(VARS_SIZE)) ||
             fread(b, sizeof *b, 1, f) != 1 || fread(v[0], VARS_SIZE, 1, f) != 1 || fread(v[1], VARS_SIZE, 1, f) != 1 ||
             sum(sum(sum(1, b, sizeof *b), v[0], VARS_SIZE), v[1], VARS_SIZE) != h.sum)
        wrong = "The saved state is damaged";
    fclose(f);
    if (wrong) {
        free(b), free(v[0]), free(v[1]);
        return wrong;
    }
    free(body), free(vars[0]), free(vars[1]);
    head = h, body = b, vars[0] = v[0], vars[1] = v[1];
    return NULL;
}

/* ---- the race ------------------------------------------------------------ */
/* The race's own variables: each as its name, its size and its value */
static int keep_loop(const StateVar *v, int count)
{
    char *to = body->loop;
    memset(to, 0, LOOP);
    for (int i = 0; i < count; i++) {
        size_t n = strlen(v[i].name) + 1;
        if (to + n + 4 + v[i].size > body->loop + LOOP - 1)
            return 0;
        memcpy(to, v[i].name, n);
        memcpy(to + n, &v[i].size, 4);
        memcpy(to + n + 4, v[i].at, (size_t)v[i].size);
        to += n + 4 + (size_t)v[i].size;
    }
    return 1;
}

/* One that is not in an old state stays as the start of the race has it. Returns 0 if one has another size */
static int put_loop(const StateVar *v, int count)
{
    for (int i = 0; i < count; i++)
        for (const char *p = body->loop; *p;) {
            size_t n = strlen(p) + 1;
            s32 size;
            memcpy(&size, p + n, 4);
            if (!strcmp(p, v[i].name)) {
                if (size != v[i].size)
                    return 0;
                if (v[i].kind == STATE_SIZE && memcmp(v[i].at, p + n + 4, (size_t)size))
                    return 0;
                memcpy(v[i].at, p + n + 4, (size_t)size);
            }
            p += n + 4 + size;
        }
    return 1;
}

void port_player_name(u8 *name); /* player_name.c; g_SetupBlock.playerName */
void port_volumes_put(s16 *volumes); /* the same; g_SetupBlock.cdVolume */

static int two_players(void)
{
    s32 mode = *(s32 *)(uintptr_t)(MAIN_VAR(0x800570C8u) + 0x18); /* g_SetupBlock.mode */
    return mode == 3 || mode == 4;
}

static int no_states(void) { return two_players() || port_endless(); }

/* Each round of the race's loop begins with this. Returns 1 if the race is now the saved one */
s32 port_state_point(const StateVar *v, s32 count, s32 paused)
{
    in_race = frames;
    if (loading) {
        loading = 0;
        if (!put_loop(v, count)) { /* the race that has just begun is all there is now */
            plat_message("The saved state does not fit this version of the game");
            return 0;
        }
        put_back(&body->pause, vars[1], 0);
        port_player_name((u8 *)(uintptr_t)(MAIN_VAR(0x800570C8u) + 0x2C)); /* the one of now, not of then */
        port_volumes_put((s16 *)(uintptr_t)(MAIN_VAR(0x800570C8u) + 0xEF0));
        plat_message("State loaded");
        return 1;
    }
    if (state_wanted != 1)
        return 0;
    state_wanted = 0;
    if (two_players()) {
        plat_message("No saved states with two players");
        return 0;
    }
    if (port_endless()) {
        plat_message("No saved states in ENDLESS");
        return 0;
    }
    if (!paused) {
        plat_message("Pause the race to save a state");
        return 0;
    }
    if (body && vars[1] && keep_loop(v, count)) {
        keep(&body->pause, vars[1]);
        plat_message(write_file() ? "State saved" : "The state could not be saved");
    }
    return 0;
}

s32 port_state_loading(void) { return loading; }

/* The pause menu: two lines more, before the last one */
enum { SAVE = 5, LOAD, LAST };
void port_pause_lines(u8 **from, u8 **to)
{
    for (int i = 0; i < 5; i++)
        to[i] = from[i];
    if (port_endless())
        to[3] = to[4] = NULL; /* no restart and no other course */
    to[SAVE] = no_states() ? NULL : (u8 *)"Save state";
    to[LOAD] = !no_states() && GetFileAttributesA(file_name()) != INVALID_FILE_ATTRIBUTES ? (u8 *)"Load state" : NULL;
    to[LAST] = from[5];
}

/* The line taken, as the game counts them; -1 also after one of the two */
s32 port_pause_choice(s32 line)
{
    if (line == SAVE || line == LOAD)
        state_wanted = line == SAVE ? 1 : 2;
    return line == LAST ? 5 : line == SAVE || line == LOAD ? -1 : line;
}

/* overrides.c: the game waits for the vertical blank. Nothing else runs then, so the game can be left here */
void state_wait(void)
{
    frames++;
    if (state_wanted == 1 && frames - in_race > 10) {
        state_wanted = 0;
        plat_message("Pause a race to save a state");
    }
    if (loading)
        state_wanted = 0;
    if (state_wanted != 2 || mc_busy()) /* (a file on the card would stay half written) */
        return;
    state_wanted = 0;
    const char *wrong = read_file();
    if (wrong) {
        plat_message(wrong);
        return;
    }
    cd_stop();
    loading = 1;
    rt_start_again();
}

/* main() of src/game.c, which has started again: the race as it began. Returns what comes after it */
s32 port_state_race(void *main_state)
{
    u32 n = rivals_state(body->others, 1);
    n += boards_state(body->others + n, 1);
    other_board_state(body->others + n, 1);
    put_back(&body->start, vars[0], 1);
    port_endless_set(0);
    memcpy(main_state, body->main_state, sizeof body->main_state);
    return vars_run_again(main_state);
}
