/* The player's own boards, made with the board editor (editor/): the files boards/NAME.board. Each
 * player has one of them in use. The game's menu (src/ovl/main_sel.c) goes through those of a style
 * under its CUSTOM, and the races (Course_Load and the like) ask for their pictures. */
#include "runtime.h"
#include "board_file.h"
#include "prize_boards.h"
#include "cups.h"
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>

void gpu_load(int x, int y, int w, int h, const u16 *p); /* gpu.c */
void gpu_store(int x, int y, int w, int h, u16 *p);

enum { MAX_BOARDS = 200, PRIZE = 0xFFFD }; /* PRIZE: how a won board's name begins, after all others */
static struct {
    int style;
    wchar_t name[MAX_PATH]; /* of the file */
} boards[MAX_BOARDS]; /* sorted: the styles one after the other, each by name */
static int count, count_of[3], first_of[3]; /* all, and those of each style */
static struct { /* what a player uses */
    int n;      /* -1 none */
    int last[3]; /* the last one of each style */
    wchar_t name[MAX_PATH];
    Board board;
} use[2] = {{.n = -1}, {.n = -1}};

static int in_order(const void *a, const void *b)
{
    const __typeof__(boards[0]) *p = a, *q = b;
    return p->style != q->style ? p->style - q->style : _wcsicmp(p->name, q->name);
}

static int load(int n, Board *b)
{
    wchar_t path[MAX_PATH + 16];
    if (boards[n].name[0] == PRIZE) /* no file: drawn here */
        return prize_board(boards[n].name[1] - 'A', b);
    _snwprintf(path, MAX_PATH + 16, BOARD_FOLDER L"\\%ls", boards[n].name);
    path[MAX_PATH + 15] = 0;
    return board_read(b, path);
}

/* The player takes board n. Returns 1, or 0 if its file is not there any more */
s32 port_own_board_use(s32 player, s32 n)
{
    if (n < 0 || n >= count || !load(n, &use[player].board))
        return 0;
    use[player].n = use[player].last[boards[n].style] = n;
    wcscpy(use[player].name, boards[n].name);
    return 1;
}

/* For state.c: the boards in use, with their pictures, as the files can be gone later. Returns the size */
u32 boards_state(u8 *to, int loaded)
{
    if (loaded)
        memcpy(use, to, sizeof use);
    else
        memcpy(to, use, sizeof use);
    return sizeof use;
}

/* How many there are of a style, and the number of the first of them */
s32 port_own_boards_of(s32 style) { return count_of[style]; }
s32 port_own_boards_first(s32 style) { return first_of[style]; }

/* The player takes a board of this style: the last one he had of it, or the first */
s32 port_own_board_style(s32 player, s32 style)
{
    return count_of[style] && port_own_board_use(player, use[player].last[style]);
}

/* Look for the files. The boards in use stay the same ones if they are still there. Returns how many
   there are */
s32 port_own_boards_find(void)
{
    WIN32_FIND_DATAW d;
    Board b;
    HANDLE h = FindFirstFileW(BOARD_FOLDER L"\\*" BOARD_EXT, &d);
    count = 0;
    if (h != INVALID_HANDLE_VALUE) {
        do {
            wcscpy(boards[count].name, d.cFileName);
            if (load(count, &b))
                boards[count++].style = b.style;
        } while (count < MAX_BOARDS && FindNextFileW(h, &d));
        FindClose(h);
    }
    for (int i = 0; i < PRIZE_BOARDS && count < MAX_BOARDS; i++)
        if (port_prize_board(i)) {
            swprintf(boards[count].name, MAX_PATH, L"%lc%lc", (wint_t)PRIZE, (wint_t)('A' + i));
            if (load(count, &b))
                boards[count++].style = b.style;
        }
    qsort(boards, (size_t)count, sizeof boards[0], in_order);
    for (int s = 0, i = 0; s < 3; s++) {
        first_of[s] = i;
        while (i < count && boards[i].style == s)
            i++;
        count_of[s] = i - first_of[s];
    }
    for (int p = 0; p < 2; p++) {
        int i = 0;
        memcpy(use[p].last, first_of, sizeof first_of);
        use[p].n = -1;
        while (i < count && _wcsicmp(boards[i].name, use[p].name))
            i++;
        port_own_board_use(p, i < count ? i : 0);
    }
    return count;
}

s32 port_own_boards(void) { return count; }

/* The number of the player's board, -1 if there are none */
s32 port_own_board_now(s32 player) { return use[player].n; }

/* Its kind: 4 * style + type */
s32 port_own_board_kind(s32 player)
{
    return use[player].n < 0 ? 0 : use[player].board.style * 4 + use[player].board.type;
}

/* Its colours and its picture to these places in the video memory */
void port_own_board_load(s32 player, s32 cx, s32 cy, s32 x, s32 y)
{
    if (use[player].n < 0)
        return;
    gpu_load(cx, cy, 256, 1, use[player].board.colours);
    gpu_load(x, y, BOARD_W / 2, BOARD_H, (const u16 *)(const void *)use[player].board.points);
}

/* The menu's ring of boards. The pictures of up to 12 own boards go to the places of the game's boards 0
 * to 11, which are not on the screen then, and to those of 12 to 14 what the three styles have over them
 * (over: pictures in the PS1's format). Afterwards the game's come back.
 * Place n: 128 x 64 points at (0x300 + n % 4 * 64, n / 4 * 64), its colours at (0x300, 0x1EB + n) */
enum { RING = 12, RING_W = 256, RING_H = 256, RING_PLACES = RING + 3 }; /* RING: also in main_sel.c */
static int ring_first = -1, ring_count;
static int ring_style[RING];

static void to_ring(int n, const u16 *colours, const void *points)
{
    gpu_load(0x300, 0x1EB + n, 256, 1, colours);
    gpu_load(0x300 + n % 4 * 64, n / 4 * 64, BOARD_W / 2, BOARD_H, points);
}

static void ring_keep(int back)
{
    static u16 points[RING_W * RING_H], colours[256 * RING_PLACES];
    if (back) {
        gpu_load(0x300, 0, RING_W, RING_H, points);
        gpu_load(0x300, 0x1EB, 256, RING_PLACES, colours);
    } else {
        gpu_store(0x300, 0, RING_W, RING_H, points);
        gpu_store(0x300, 0x1EB, 256, RING_PLACES, colours);
    }
}

/* The player's board and those of its style after it. Returns how many; style: of each, -1 if its file has gone */
s32 port_own_ring_show(s32 player, const u32 *over[3], s32 *style)
{
    Board b;
    if (use[player].n < 0)
        return 0;
    if (ring_first < 0) {
        ring_keep(0);
        for (int i = 0; i < 3; i++)
            to_ring(RING + i, (const u16 *)(over[i] + 5), over[i] + 136);
    }
    if (ring_first != use[player].n) {
        int s = use[player].board.style, from = first_of[s], all = count_of[s];
        ring_first = use[player].n;
        ring_count = all < RING ? all : RING;
        for (int i = 0; i < ring_count; i++) {
            ring_style[i] = -1;
            if (load(from + (ring_first - from + i) % all, &b)) {
                ring_style[i] = b.style;
                to_ring(i, b.colours, b.points);
            }
        }
    }
    for (int i = 0; i < ring_count; i++)
        style[i] = ring_style[i];
    return ring_count;
}

void port_own_ring_hide(void)
{
    if (ring_first >= 0)
        ring_keep(1);
    ring_first = -1;
}

/* The word CUSTOM in the place of the PS1's ORIGINAL, in its colours: 64 x 16 points of 4 bits */
void port_own_board_word(s32 x, s32 y)
{
    static const char word[16][65] = {
        "FFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFF",
        "FFFFFEE99449EE999EFEEEEEEE9744EFFFFFFEEEEEEEE7449EFEEEEFFEEEEEFF",
        "FFFFFE700000E9700EFE700E7000004EE9994400004700000EE740EFE9700EFF",
        "FFFFE700000009400EF9400970000004000000000000000004E7004EE7000EFF",
        "FFFE9700777004400EF740070007740000000004774007740097000E74000EFF",
        "FFFE7004E97747004EE70047004E77477777004997004E970044000970000EFF",
        "FFF9400EEE97E7004EE700474000499E9EE7009E9700EEE70070000000000EFF",
        "FFE7400EFFFFE7009FE70097700000EFFF9700EF7400EF970070000000000EFF",
        "FFE8224EFE999822EF9822EE8884224EFF8422EF8422EE842282282224424EFF",
        "FFE8226EE8622622EE8622826988622EFE8226EF8622E9822662282228226FFF",
        "FFE8333983336633E86333633998333EFE8336EF9833983338333886E8336FFF",
        "FFE883333336883366333683333333EEFE8339FF9833333398336E8EE8336FFF",
        "FFFE8633336EE8633333368833333EEEF9833EFFE8333339E8339FFFE8339FFF",
        "FFFE988888EEE883336339E88888EEEFF9633EFFE88888EEE833EFFFE8339FFF",
        "FFFFE99EEEEFFE8888889EE9999EEEFFF9869EFFFEEE9EEEE889EFFFE889EFFF",
        "FFFFFFFFFFFFFEEEEE99EEFFFFFFFFFFFE89EEFFFFFFFFFFE99EEFFFE99EEFFF",
    };
    u16 p[16 * 16] = {0};
    for (int i = 0; i < 16 * 64; i++) {
        char c = word[i / 64][i % 64];
        p[i / 4] |= (u16)((c <= '9' ? c - '0' : c - 'A' + 10) << i % 4 * 4);
    }
    gpu_load(x, y, 16, 16, p);
}
