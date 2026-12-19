/* Memory card in slot 1, kept in a standard 128 KB card image (the raw ".mcd"
 * format emulators use), so saves can be moved to and from emulators.
 *
 * The game goes through the BIOS file functions on "bu00:NAME" (open, read,
 * write, lseek, close, format) and the card events; bios.c forwards those here.
 * Slot 2 ("bu10:") has no card.
 *
 * Card layout: 16 blocks of 8 KB, each 64 frames of 128 bytes. Block 0 is the
 * directory: frame 0 "MC" header, frames 1-15 one entry per data block (state,
 * file size, next block, name), frames 16-35 the broken-sector list, frame 63
 * a copy of frame 0. Blocks 1-15 hold the files' data. */
#include "runtime.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern int rt_verbose;

#define CARD_SIZE (128 * 1024)
#define BLOCK 8192
#define FRAME 128

#define ST_FREE 0xA0
#define ST_FIRST 0x51
#define ST_MIDDLE 0x52
#define ST_LAST 0x53

static u8 card[CARD_SIZE];
static int loaded;
static char path[260];

static u8 *frame(int n) { return card + n * FRAME; }

static void checksum(u8 *f)
{
    u8 x = 0;
    for (int i = 0; i < FRAME - 1; i++)
        x ^= f[i];
    f[FRAME - 1] = x;
}

/* a freshly formatted card */
static void format_card(void)
{
    memset(card, 0, sizeof card);
    u8 *f = frame(0);
    f[0] = 'M';
    f[1] = 'C';
    checksum(f);
    for (int i = 1; i < 16; i++) {
        f = frame(i);
        f[0] = ST_FREE;
        f[8] = f[9] = 0xFF;
        checksum(f);
    }
    for (int i = 16; i < 36; i++) {
        f = frame(i);
        memset(f, 0xFF, 4);
        f[8] = f[9] = 0xFF;
        checksum(f);
    }
    memcpy(frame(63), frame(0), FRAME);
}

static void save_card(void)
{
    FILE *fp = fopen(path, "wb");
    if (!fp) {
        fprintf(stderr, "memcard: cannot write %s\n", path);
        return;
    }
    fwrite(card, 1, sizeof card, fp);
    fclose(fp);
}

static void load_card(void)
{
    if (loaded)
        return;
    loaded = 1;
    const char *e = getenv("CB2_CARD");
    snprintf(path, sizeof path, "%s", e ? e : "saves/card1.mcd");
    FILE *fp = fopen(path, "rb");
    if (fp && fread(card, 1, sizeof card, fp) == sizeof card && card[0] == 'M' && card[1] == 'C') {
        fclose(fp);
        return;
    }
    if (fp)
        fclose(fp);
    format_card();
    if (!e) {
        /* create the folder for the default path */
#ifdef _WIN32
        extern int _mkdir(const char *);
        _mkdir("saves");
#endif
    }
    save_card();
    if (rt_verbose)
        fprintf(stderr, "memcard: new formatted card %s\n", path);
}

/* The card as it is now, beside it as .old: before the game writes over a save it could not read */
void port_card_keep_copy(void)
{
    char old[270];
    load_card();
    snprintf(old, sizeof old, "%s.old", path);
    FILE *fp = fopen(old, "wb");
    if (fp) {
        fwrite(card, 1, sizeof card, fp);
        fclose(fp);
    }
}

/* Empty the card, for a new start (the game's options). As it was, it is kept beside it as .old */
void port_card_clear(void)
{
    port_card_keep_copy();
    format_card();
    save_card();
}

/* Frame 40, between the list of broken sectors and the copy of the header, which the PS1 leaves empty: the PC's own
   progress (cups.c). Read it, or write it into the card's file */
void mc_spare(void *data, int size, int save)
{
    load_card();
    if (!save) {
        memcpy(data, frame(40), (size_t)size);
        return;
    }
    memcpy(frame(40), data, (size_t)size);
    save_card();
}

/* ---- directory -------------------------------------------------------------- */
static u32 rd32(const u8 *p) { return p[0] | p[1] << 8 | p[2] << 16 | (u32)p[3] << 24; }
static void wr32(u8 *p, u32 v) { p[0] = v, p[1] = v >> 8, p[2] = v >> 16, p[3] = v >> 24; }

/* block number (1-15) of the file's first block, or 0 */
static int find_file(const char *name)
{
    for (int b = 1; b < 16; b++) {
        const u8 *f = frame(b);
        if (f[0] == ST_FIRST && !strncmp((const char *)f + 0x0A, name, 20))
            return b;
    }
    return 0;
}

/* the n-th block of a file (following the chain), or 0 */
static int nth_block(int first, int n)
{
    int b = first;
    while (n-- > 0 && b) {
        u32 next = frame(b)[8] | frame(b)[9] << 8;
        b = next == 0xFFFF ? 0 : (int)next + 1;
    }
    return b;
}

static int create_file(const char *name, int blocks)
{
    int list[15], n = 0;
    for (int b = 1; b < 16 && n < blocks; b++)
        if ((frame(b)[0] & 0xF0) == ST_FREE)
            list[n++] = b;
    if (blocks < 1 || n < blocks)
        return 0;
    for (int i = 0; i < n; i++) {
        u8 *f = frame(list[i]);
        memset(f, 0, FRAME);
        f[0] = n == 1 ? ST_FIRST : i == 0 ? ST_FIRST : i == n - 1 ? ST_LAST : ST_MIDDLE;
        if (i == 0) {
            wr32(f + 4, (u32)blocks * BLOCK);
            strncpy((char *)f + 0x0A, name, 20);
        }
        u32 next = i + 1 < n ? (u32)(list[i + 1] - 1) : 0xFFFF;
        f[8] = next & 0xFF;
        f[9] = next >> 8;
        checksum(f);
        memset(card + list[i] * BLOCK, 0, BLOCK);
    }
    return list[0];
}

/* ---- open files -------------------------------------------------------------- */
#define MAX_FD 4
static struct { int used, first, pos, size; } fds[MAX_FD];

/* "bu00:NAME" -> NAME for slot 1; NULL for anything else */
static const char *card_name(const char *dev)
{
    if (!dev || strncmp(dev, "bu00:", 5))
        return NULL;
    return dev + 5;
}

/* returns the file descriptor, or -1 */
int mc_open(const char *dev, u32 flags)
{
    const char *name = card_name(dev);
    if (!name)
        return -1;
    load_card();
    int first = find_file(name);
    if (flags & 0x200) { /* create: the block count is in the top 16 bits */
        if (first)
            return -1;
        first = create_file(name, (int)(flags >> 16));
        if (!first)
            return -1;
        save_card();
    }
    if (!first)
        return -1;
    for (int fd = 0; fd < MAX_FD; fd++)
        if (!fds[fd].used) {
            fds[fd].used = 1;
            fds[fd].first = first;
            fds[fd].pos = 0;
            fds[fd].size = (int)rd32(frame(first) + 4);
            if (rt_verbose > 1)
                fprintf(stderr, "memcard: open %s flags %X -> fd %d\n", name, flags, fd);
            return fd;
        }
    return -1;
}

static int valid(int fd) { return fd >= 0 && fd < MAX_FD && fds[fd].used; }

/* copy between the file and buf (len a multiple of 128); returns bytes moved */
static int transfer(int fd, u8 *buf, int len, int writing)
{
    if (!valid(fd) || len < 0)
        return -1;
    int done = 0;
    while (done < len && fds[fd].pos < fds[fd].size) {
        int b = nth_block(fds[fd].first, fds[fd].pos / BLOCK);
        if (!b)
            break;
        int off = fds[fd].pos % BLOCK, n = BLOCK - off;
        if (n > len - done)
            n = len - done;
        u8 *p = card + b * BLOCK + off;
        if (writing)
            memcpy(p, buf + done, (size_t)n);
        else
            memcpy(buf + done, p, (size_t)n);
        done += n;
        fds[fd].pos += n;
    }
    if (writing && done)
        save_card();
    return done;
}

int mc_read(int fd, u8 *buf, int len) { return transfer(fd, buf, len, 0); }
int mc_write(int fd, u8 *buf, int len) { return transfer(fd, buf, len, 1); }

int mc_lseek(int fd, int off, int whence)
{
    if (!valid(fd))
        return -1;
    int pos = whence == 0 ? off : whence == 1 ? fds[fd].pos + off : fds[fd].size + off;
    if (pos < 0)
        return -1;
    fds[fd].pos = pos;
    return pos;
}

int mc_close(int fd)
{
    if (!valid(fd))
        return -1;
    fds[fd].used = 0;
    return fd;
}

/* is a file open? (state.c) */
int mc_busy(void)
{
    for (int fd = 0; fd < MAX_FD; fd++)
        if (fds[fd].used)
            return 1;
    return 0;
}

/* format("bu00:"): returns 1 on success */
int mc_format(const char *dev)
{
    if (!card_name(dev))
        return 0;
    load_card();
    format_card();
    save_card();
    return 1;
}

/* is there a card in this slot (chan 0x00 = slot 1, 0x10 = slot 2)? */
int mc_present(u32 chan)
{
    if (chan & 0x10)
        return 0;
    load_card();
    return 1;
}
