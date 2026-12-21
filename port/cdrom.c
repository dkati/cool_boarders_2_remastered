/* CD-ROM: PC versions of the PsyQ libcd functions the game uses. Sectors come
 * from the user's own disc image (raw 2352-byte sectors, track 1). */
#include "lib.h"
#include "vars.h"
#include "killing_session.h"
#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>

u32 rt_call_guest2(CPU *c, u32 addr, u32 a0, u32 a1);
extern int rt_verbose;

#define RAW 2352
#define CD_RESULT_ADDR 0x80000E00u /* small result buffer in unused kernel RAM */

static FILE *disc, *second, *europe_disc; /* the game's, that of Killing Session, the European one */
extern u64 rt_cycles;
extern u64 rt_next_sector;
extern int skip_loading;
static u32 cur_lba;     /* next sector to read */
static u32 head_lba;    /* where the drive is */
static u32 loc_lba;     /* position set by Setloc: where the next read starts */
static u8 sector[RAW];  /* last sector read */
static u32 sector_pos;  /* read position in it (CdGetSector continues) */
static u32 cd_mode;     /* CdlSetmode value */
static int reading;     /* CdlReadN/ReadS in progress */
static u32 ready_cb, sync_cb;
static u32 read_left, read_dst; /* CdRead in progress */
static u64 seek_done;   /* when the drive has found the place */
static u64 next_report; /* music: the drive tells the game where it is */
static void schedule_next(void);

void sound_music_play(u32 lba, double delay); /* sound.c */
void sound_music_stop(void);
void sound_movie(u32 lba, u32 end);
int sound_music_playing(u32 *lba);
int32_t port_endless_carry(void); /* endless.c: the music goes on while the next course loads */
void sound_cd_volume(s32 left, s32 right);

/* About how long a PS1 drive needs to get to another place on the disc: an estimate, not measured */
static u32 seek_time(u32 from, u32 to)
{
    from -= from >= KS_FIRST ? KS_FIRST - 150 : 0;
    to -= to >= KS_FIRST ? KS_FIRST - 150 : 0;
    u32 way = from > to ? from - to : to - from;
    return way < 2 ? 0 : 33868800u / 10 + way * 80u; /* 0.1 s, and 0.8 s across the whole disc */
}

static int bcd(int v)
{
    return (v >> 4) * 10 + (v & 15);
}

static int tobcd(int v)
{
    return v / 10 * 16 + v % 10;
}

static int time_part(u32 lba, int part) /* minute, second, sector */
{
    return tobcd(part == 0 ? lba / (60 * 75) : part == 1 ? lba / 75 % 60 : lba % 75);
}

void cd_set_image(FILE *f) /* disc.c has opened and checked it */
{
    disc = f;
}

void cd_set_second(FILE *f) { second = f; }
void cd_set_europe(FILE *f) { europe_disc = f; }

int cd_read_raw(u32 lba, u8 *out)
{
    if (lba >= EU_DATA)
        return europe_disc && !fseek(europe_disc, (long)(lba - EU_DATA) * RAW, SEEK_SET) && fread(out, 1, RAW, europe_disc) == RAW;
    if (second && lba >= KS_FIRST) {
        if (fseek(second, (long)(lba - KS_FIRST) * RAW, SEEK_SET) || fread(out, 1, RAW, second) != RAW)
            return 0;
        for (int i = 0; i < 3; i++) /* the sector says where it is, and the game looks at it */
            out[12 + i] = (u8)time_part(lba, i);
        return 1;
    }
    if (!disc || lba < 150 || fseek(disc, (long)(lba - 150) * RAW, SEEK_SET))
        return 0;
    return fread(out, 1, RAW, disc) == RAW;
}

/* user data of a Mode 2 Form 1 sector */
static int read_data(u32 lba, u8 *out2048)
{
    u8 raw[RAW];
    if (!cd_read_raw(lba, raw))
        return 0;
    memcpy(out2048, raw + 24, 2048);
    return 1;
}

/* ---- ISO 9660 lookup ------------------------------------------------------ */
static int find_in_dir(u32 lba, u32 size, const char *name, u32 *out_lba, u32 *out_size, int *is_dir)
{
    u8 buf[2048];
    for (u32 off = 0; off < size; off += 2048) {
        if (!read_data(lba + off / 2048, buf))
            return 0;
        for (u32 p = 0; p < 2048 && buf[p];) {
            u8 *r = buf + p;
            int len = r[0], nlen = r[32];
            char nm[64];
            memcpy(nm, r + 33, nlen);
            nm[nlen] = 0;
            char *semi = strchr(nm, ';');
            if (semi)
                *semi = 0;
            if (!strcmp(nm, name)) {
                memcpy(out_lba, r + 2, 4);
                memcpy(out_size, r + 10, 4);
                *is_dir = (r[25] & 2) != 0;
                return 1;
            }
            p += len;
        }
    }
    return 0;
}

static int iso_find(u32 first, const char *path, u32 *lba, u32 *size) /* first: the disc's first sector */
{
    u8 pvd[2048];
    char part[64];
    int is_dir = 1;
    if (!read_data(first + 16, pvd) || memcmp(pvd + 1, "CD001", 5))
        return 0;
    memcpy(lba, pvd + 156 + 2, 4);
    memcpy(size, pvd + 156 + 10, 4);
    while (*path) {
        while (*path == '\\' || *path == '/')
            path++;
        if (!*path)
            break;
        int n = 0;
        while (*path && *path != '\\' && *path != '/' && *path != ';' && n < 63)
            part[n++] = (char)toupper((unsigned char)*path++);
        part[n] = 0;
        if (*path == ';')
            while (*path && *path != '\\')
                path++;
        if (!is_dir || !find_in_dir(*lba + first, *size, part, lba, size, &is_dir))
            return 0;
    }
    *lba += first; /* sector numbers on the disc start after the 2-second lead-in */
    return 1;
}

int cd_find_file(const char *name, u32 *lba, u32 *size) { return disc && iso_find(150, name, lba, size); }

static int read_file(u32 first, const char *name, u8 *out, u32 max) /* the size, or -1 */
{
    u32 lba, size;
    u8 buf[2048];
    if (!iso_find(first, name, &lba, &size) || size > max)
        return -1;
    for (u32 i = 0; i < size; i += 2048) {
        if (!read_data(lba + i / 2048, buf))
            return -1;
        memcpy(out + i, buf, size - i < 2048 ? size - i : 2048);
    }
    return (int)size;
}

int cd_read_file(const char *name, u8 *out, u32 max) { return read_file(150, name, out, max); }
int cd_read_second(const char *name, u8 *out, u32 max) { return second ? read_file(KS_FIRST, name, out, max) : -1; }
int cd_read_europe(const char *name, u8 *out, u32 max) { return europe_disc ? read_file(EU_DATA, name, out, max) : -1; }

/* ---- libcd ---------------------------------------------------------------- */

static void lba_to_loc(u32 lba, u32 addr)
{
    for (int i = 0; i < 3; i++)
        MEM_SB(addr + i, time_part(lba, i));
    MEM_SB(addr + 3, 0);
}

u32 cd_loc_to_lba(u32 addr)
{
    return bcd(MEM_LB(addr)) * 60 * 75 + bcd(MEM_LB(addr + 1)) * 75 + bcd(MEM_LB(addr + 2));
}

s32 pc_CdInit(void)
{
    return 1;
}

u32 pc_CdIntToPos(s32 sector, u32 pos)
{
    s32 n = sector + 150, part[3] = {n / 75 / 60, n / 75 % 60, n % 75};
    for (int i = 0; i < 3; i++)
        MEM_SB(pos + i, tobcd(part[i]));
    return pos;
}

s32 pc_CdPosToInt(u32 p)
{
    return (bcd(MEM_LB(p) & 0xFF) * 60 + bcd(MEM_LB(p + 1) & 0xFF)) * 75 + bcd(MEM_LB(p + 2) & 0xFF) - 150;
}

/* CdlFILE *CdSearchFile(CdlFILE *fp, char *name) */
u32 pc_CdSearchFile(u32 fp, const char *name)
{
    u32 lba, size;
    const char *other = name ? ks_name(name) : NULL;
    if (!name || (!(other && iso_find(KS_FIRST, other, &lba, &size)) && !iso_find(150, name, &lba, &size))) {
        if (rt_verbose)
            fprintf(stderr, "CdSearchFile: %s not found\n", name ? name : "?");
        return 0;
    }
    lba_to_loc(lba, fp);
    MEM_SW(fp + 4, size);
    for (int i = 0; i < 16; i++) {
        char ch = name[i];
        MEM_SB(fp + 8 + i, ch);
        if (!ch)
            break;
    }
    if (rt_verbose > 1)
        fprintf(stderr, "CdSearchFile %s -> lba %u size %u\n", name, lba, size);
    return fp;
}

static void control(u32 com, u32 param, u32 result)
{
    u32 lba;
    if (rt_verbose > 1)
        fprintf(stderr, "CdControl %02X param %02X %02X %02X (lba %u, mode %02X, ready_cb %08X)\n", com,
                param ? MEM_LB(param) : 0, param ? MEM_LB(param + 1) : 0,
                param ? MEM_LB(param + 2) : 0, cur_lba, cd_mode, ready_cb);
    switch (com) {
    case 0x02: /* Setloc */
        if (param)
            loc_lba = cur_lba = cd_loc_to_lba(param);
        break;
    case 0x03: /* Play: music */
        if (param)
            loc_lba = cd_loc_to_lba(param);
        sound_music_play(loc_lba, skip_loading ? 0 : seek_time(head_lba, loc_lba) / 33868800.0);
        cur_lba = head_lba = loc_lba;
        next_report = rt_cycles;
        reading = 0;
        break;
    case 0x06: /* ReadN */
    case 0x1B: /* ReadS */
        if (param) /* with a position: seek there first */
            loc_lba = cd_loc_to_lba(param);
        seek_done = rt_cycles + seek_time(head_lba, loc_lba);
        cur_lba = loc_lba;
        if (!port_endless_carry())
            sound_music_stop();
        reading = 1;
        schedule_next();
        break;
    case 0x08: /* Stop */
    case 0x09: /* Pause */
    case 0x0A: /* Init */
        if (port_endless_carry()) { /* the end of a file read */
            reading = 0;
            break;
        }
        if (sound_music_playing(&lba))
            loc_lba = cur_lba = head_lba = lba;
        sound_music_stop();
        reading = 0;
        break;
    case 0x0E: /* Setmode */
        if (param)
            cd_mode = MEM_LB(param);
        break;
    case 0x15: /* SeekL */
    case 0x16: /* SeekP */
        if (param)
            loc_lba = cd_loc_to_lba(param);
        cur_lba = head_lba = loc_lba;
        if (!port_endless_carry())
            sound_music_stop();
        reading = 0;
        break;
    case 0x10: /* GetlocL */
    case 0x11: /* GetlocP */
        sound_music_playing(&cur_lba);
        for (int i = 0; result && i < 3; i++)
            MEM_SB(result + 5 + i, time_part(cur_lba, i));
        break;
    default: /* Nop, Mute, Demute, Setfilter, GetTN... */
        break;
    }
    if (result)
        MEM_SB(result, sound_music_playing(&lba) ? 0x82 : 0x02); /* status: motor on, playing */
    schedule_next();
}

/* int CdControl(u_char com, u_char *param, u_char *result) and the B/F variants */
s32 pc_CdControl(u32 com, u32 param, u32 result)
{
    control(com & 0xFF, param, result);
    return 1;
}

s32 pc_CdControlB(u32 com, u32 param, u32 result)
{
    return pc_CdControl(com, param, result);
}

s32 pc_CdControlF(u32 com, u32 param)
{
    control(com & 0xFF, param, 0);
    return 1;
}

/* int CdRead(int sectors, u_long *buf, int mode): done at once */
s32 pc_CdRead(u32 sectors, u32 buf, u32 how)
{
    read_left = sectors;
    read_dst = buf;
    u32 mode = how & 0xFF;
    if (rt_verbose > 1)
        fprintf(stderr, "CdRead %u sectors at lba %u to %08X mode %02X\n", read_left, loc_lba,
                read_dst, mode);
    /* like libcd: the drive reads whole sectors (mode | 0x20) and the data part
       is copied out: 2048 bytes, or 2340 / 2328 with Size1 / "ignore" bits */
    int size = (mode & 0x30) == 0x20 ? 2340 : (mode & 0x30) ? 2328 : 2048;
    int off = (mode & 0x30) ? 12 : 24;
    cd_mode = mode | 0x20;
    cur_lba = loc_lba;
    while (read_left) {
        if (!cd_read_raw(cur_lba, sector))
            break;
        for (int i = 0; i < size; i++)
            MEM_SB(read_dst + i, sector[off + i]);
        read_dst += size;
        cur_lba++;
        read_left--;
    }
    loc_lba = cur_lba;
    return 1;
}

/* int CdReadSync(int mode, u_char *result): sectors still to read */
s32 pc_CdReadSync(s32 mode, u32 result)
{
    if (result)
        MEM_SB(result, 0x02);
    return 0;
}

u32 pc_CdReadyCallback(u32 func)
{
    u32 old = ready_cb;
    ready_cb = func;
    return old;
}

u32 pc_CdSyncCallback(u32 func)
{
    u32 old = sync_cb;
    sync_cb = func;
    return old;
}

/* int CdGetSector(void *madr, int size_in_words): copy from the current sector */
s32 pc_CdGetSector(u32 dst, u32 words)
{
    u32 off = ((cd_mode & 0x20) ? 12 : 24) + sector_pos;
    for (u32 i = 0; i < words * 4 && off + i < RAW; i++)
        MEM_SB(dst + i, sector[off + i]);
    sector_pos += words * 4;
    return 1;
}

/* int CdSync(int mode, u_char *result) */
s32 pc_CdSync(s32 mode, u32 result)
{
    if (result)
        MEM_SB(result, 0x02);
    return 2; /* CdlComplete */
}

void pc_CdFlush(void)
{
}

s32 pc_CdMix(u32 volumes) /* left to left, left to right, right to right, right to left: the game never crosses them */
{
    sound_cd_volume(MEM_LB(volumes), MEM_LB(volumes + 2));
    return 1;
}

/* The "sector ready" interrupt (hw.c calls this when the next sector is due):
   hand one sector to the ready callback. A 2x drive gives 150 sectors a second.
   CB2_FASTCD=n makes everything n times faster. With skip_loading=true in cb2.ini
   the game's files are there at once. */
void rt_time_changed(void);

#define SKIP_SPEED 40
void gm_File_OnSector(void);       /* src/game.c: the file loader's callback; movies use others */
void gm_Sound_OnSector(void);       /* the same for sound data, read before each ride and menu */
#define SOUND_WAITING MAIN_VAR(0x80050568u)  /* not 0 until that is done */
extern int skip_loading;              /* cb2.ini, read by disc.c */
static int load_frames, idle_frames = 1000;

static int file_loading(void)
{
    return reading && (ready_cb == (u32)(uintptr_t)gm_File_OnSector || ready_cb == (u32)(uintptr_t)gm_Sound_OnSector);
}

extern struct { /* FileRequest of src/game.c */
    void *cur, *dest, *arg2;
    s32 flags, index, size, lba, remaining;
} g_FileQueue[20];

static int files_waiting(void) /* sound data, or files in the game's list (g_FileQueue in src/game.c) */
{
    if (MEM_LH(SOUND_WAITING))
        return 1;
    for (int i = 0; i < 20; i++)
        if (g_FileQueue[i].flags)
            return 1;
    return 0;
}

/* Loading runs as fast as the PC can, without showing pictures. Files can also be left in the
   list while the game goes on, so something must have been read lately. */
int cd_skipping(void)
{
    return skip_loading && idle_frames < 5 && files_waiting();
}

void cd_frame(void) /* every vertical blank */
{
    static u32 frame;
    frame++;
    idle_frames = file_loading() ? 0 : idle_frames + 1;
    if (rt_verbose && idle_frames == 31)
        fprintf(stderr, "loading ended before frame %u, after %d frames\n", frame - 30, load_frames - 30);
    load_frames = idle_frames > 30 ? 0 : load_frames + 1; /* between two files there are a few frames */
}

static void schedule_next(void)
{
    static int speedup = -1;
    if (speedup < 0) {
        const char *e = getenv("CB2_FASTCD");
        speedup = e ? atoi(e) : 1;
        if (speedup < 1)
            speedup = 1;
    }
    u32 per_sec = (cd_mode & 0x80) ? 150 : 75;
    rt_next_sector = reading ? rt_cycles + 33868800u / per_sec / (skip_loading && file_loading() ? SKIP_SPEED : speedup) : ~0ull;
    if (!skip_loading && file_loading() && rt_next_sector < seek_done)
        rt_next_sector = seek_done;
    u32 lba;
    if (!reading && sound_music_playing(&lba)) {
        if (next_report < rt_cycles)
            next_report = rt_cycles;
        rt_next_sector = next_report;
    }
    rt_time_changed();
}

/* For state.c: the game that was loading something is gone */
void cd_stop(void)
{
    sound_music_stop();
    sound_movie(0, 0);
    reading = 0;
    read_left = 0;
    ready_cb = sync_cb = 0;
    schedule_next();
}

/* While music plays, the drive reports its place 7.5 times a second: in turns on the disc and in
   the track (the game only looks at the first) */
static void report(CPU *c)
{
    static int turn;
    u32 lba;
    next_report = rt_cycles + 33868800u * 2 / 15;
    if (sound_music_playing(&lba) != 1 || !(cd_mode & 4) || !ready_cb)
        return;
    MEM_SB(CD_RESULT_ADDR, 0x82);
    MEM_SB(CD_RESULT_ADDR + 1, 0);
    MEM_SB(CD_RESULT_ADDR + 2, 1);
    for (int i = 0; i < 3; i++)
        MEM_SB(CD_RESULT_ADDR + 3 + i, time_part(lba, i) | (i == 1 && turn ? 0x80 : 0));
    turn = !turn;
    rt_call_guest2(c, ready_cb, 1 /* CdlDataReady */, CD_RESULT_ADDR);
}

void cd_sector_irq(CPU *c)
{
    u64 due = rt_next_sector;
    if (!reading) {
        report(c);
        schedule_next();
        return;
    }
    for (;;) {
        if (!reading || !cd_read_raw(cur_lba, sector)) {
            reading = 0;
            break;
        }
        head_lba = ++cur_lba;
        sector_pos = 0;
        /* real-time (XA) mode: audio sectors go to the sound chip, not to the CPU */
        if ((cd_mode & 0x40) && (sector[18] & 0x04))
            continue;
        MEM_SB(CD_RESULT_ADDR, 0x22); /* status: motor on, reading */
        if (ready_cb) {
            rt_call_guest2(c, ready_cb, 1 /* CdlDataReady */, CD_RESULT_ADDR);
            if (rt_verbose > 2) {
                u32 slot = MEM_LW(MAIN_VAR(0x800570C0u));
                fprintf(stderr, "sector %u mode %02X pos %u: slot %08X:", cur_lba - 1, cd_mode,
                        sector_pos, slot);
                for (int i = 0; i < 16; i += 4)
                    fprintf(stderr, " %08X", MEM_LW(slot + i));
                fprintf(stderr, "\n");
            }
        }
        break;
    }
    schedule_next();
    /* Counted from now, a game that waits for the vertical blank would get one sector per picture;
       the PS1 drive goes on reading meanwhile */
    if (file_loading()) {
        u64 next = due + 33868800u / 150 / (skip_loading ? SKIP_SPEED : 1);
        rt_next_sector = skip_loading || next > seek_done ? next : seek_done;
        rt_time_changed();
    }
}
