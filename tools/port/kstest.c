/* Test of the second disc (port/killing_session.c with cdrom.c's reading), without the game:
 * sh tools/port/kstest.sh. Needs both images, in original_rom/usa and original_rom/japan. */
#include "../../port/cdrom.c"
#include "../../port/killing_session.c"
#include "../../port/units.c"

int rt_verbose;
u64 rt_cycles, rt_next_sector;
static u16 vram[512][1024];
static struct { int number; u32 start, count; } songs[25];
static int song_count, wrong;

void gpu_load(int x, int y, int w, int h, const u16 *p)
{
    for (int i = 0; i < h; i++)
        memcpy(&vram[y + i][x], p + i * w, (size_t)w * 2);
}
void gpu_store(int x, int y, int w, int h, u16 *p)
{
    for (int i = 0; i < h; i++)
        memcpy(p + i * w, &vram[y + i][x], (size_t)w * 2);
}
u32 sound_add_track(const DiscTrack *t, int number, u32 start)
{
    u32 count = t->count;
    songs[song_count].number = number;
    songs[song_count].start = start;
    songs[song_count++].count = count;
    return start + count;
}
void sound_track_place(int number, u32 *start, u32 *end)
{
    *start = *end = 0;
    for (int i = 0; i < song_count; i++)
        if (songs[i].number == number)
            *start = songs[i].start + 150, *end = songs[i].start + songs[i].count;
}
void sound_music_play(u32 lba, double delay) { (void)lba, (void)delay; }
void sound_music_stop(void) {}
void sound_movie(u32 lba, u32 end) { (void)lba, (void)end; }
int sound_music_playing(u32 *lba) { return *lba = 0; }
int32_t port_endless_carry(void) { return 0; }
void sound_cd_volume(s32 left, s32 right) { (void)left, (void)right; }
u32 rt_call_guest2(CPU *c, u32 addr, u32 a0, u32 a1) { (void)c, (void)addr, (void)a0, (void)a1; return 0; }
void rt_time_changed(void) {}
u32 rt_io_read(u32 a, int bytes) { (void)a, (void)bytes; return 0; }
void rt_io_write(u32 a, u32 v, int bytes) { (void)a, (void)v, (void)bytes; }
void rt_watch_hit(u32 a, u32 v) { (void)a, (void)v; }
u32 rt_watch;
u8 main_vars[0x100000];
void gm_File_OnSector(void) {}
void gm_Sound_OnSector(void) {}
__typeof__(g_FileQueue) g_FileQueue;

static void check(const char *what, int good)
{
    printf("%-60s %s\n", what, good ? "good" : "WRONG");
    wrong += !good;
}

static void save(const char *name, int x, int y, int w, int h, int cx, int cy) /* 256 colours; a .ppm */
{
    FILE *f = fopen(name, "wb");
    fprintf(f, "P6 %d %d 255\n", w, h);
    for (int i = 0; i < w * h; i++) {
        u16 two = vram[y + i / w][x + i % w / 2], c = vram[cy][cx + (i % w & 1 ? two >> 8 : two & 255)];
        u8 rgb[3] = {(u8)((c & 31) << 3), (u8)((c >> 5 & 31) << 3), (u8)((c >> 10 & 31) << 3)};
        fwrite(rgb, 1, 3, f);
    }
    fclose(f);
}

static void save16(const char *name, int x, int y, int w, int h, int cx, int cy) /* the same with 16 colours */
{
    FILE *f = fopen(name, "wb");
    fprintf(f, "P6 %d %d 255\n", w, h);
    for (int i = 0; i < w * h; i++) {
        u16 c = vram[cy][cx + (vram[y + i / w][x + i % w / 4] >> i % w % 4 * 4 & 15)];
        u8 rgb[3] = {(u8)((c & 31) << 3), (u8)((c >> 5 & 31) << 3), (u8)((c >> 10 & 31) << 3)};
        fwrite(rgb, 1, 3, f);
    }
    fclose(f);
}

static void load_all(const char *name, int other) /* a picture file as the game loads it */
{
    static u8 file[0xB0100];
    const u16 *h = (const u16 *)(const void *)(file + 4), *p = h + 8;
    other ? cd_read_second(name, file, sizeof file) : cd_read_file(name, file, sizeof file);
    for (int i = 0; i < 8; p += h[i + 2] * h[i + 3], i += 4)
        gpu_load(h[i], h[i + 1], h[i + 2], h[i + 3], p);
}

/* Both units with the pictures of both discs, and without the second disc */
static void units(void)
{
    static u16 right[2][512][1024];
    for (int i = 0; i < 2; i++) {
        load_all("\\TITLE\\MAIN_SEL.FBD;1", i);
        memcpy(right[i], vram, sizeof vram);
    }
    for (int i = 0; i < 5; i++) { /* 0, 1: feet, 2, 3: metres; odd: the other menus; 4: metres with one disc */
        char name[60];
        int good = 1;
        there = i < 4;
        opt_metres = i > 1;
        opt_ks_menus = i & 1;
        load_all("\\TITLE\\MAIN_SEL.FBD;1", i & 1);
        port_unit_labels();
        for (int y = 0; y < 70; y++)
            good &= !memcmp(&vram[y][0x180], &right[opt_metres][y][0x180], 0x1A * 2);
        for (int y = 4; y < 126; y++)
            good &= !memcmp(&vram[y][0x1B0], &right[opt_metres][y][0x1B0], 8);
        check("labels of the figures", i == 4 || good);
        snprintf(name, sizeof name, "build/kstest/race_labels%d.ppm", i);
        save16(name, 0x180, 0, 104, 70, 0x300, 0x1D4);
        snprintf(name, sizeof name, "build/kstest/pipe_labels%d.ppm", i);
        save16(name, 0x19A, 0, 104, 150, 0x330, 0x1D0);
    }
    for (int i = 0; i < 3; i++) {
        char name[60];
        there = i == 0; /* its file is read once */
        opt_metres = i < 2;
        load_all("\\DATA\\EFFECT\\EFCT_FR.FBD;1", 0);
        port_speed_picture();
        snprintf(name, sizeof name, "build/kstest/speed%d.ppm", i);
        save16(name, 0x16A, 0x190, 24, 16, 0x310, 0x1CC);
    }
    there = 1;
}

int main(void)
{
    static u8 a[0x80000];
    discs_find(NULL);
    cd_set_image(disc_data(DISC_US));
    ks_start();
    check("the disc is there", ks_there());
    u32 us = 150;
    for (int i = 0; i < discs[DISC_US].tracks; i++)
        us += discs[DISC_US].track[i].count;
    check("the game's disc ends before the other begins", us <= KS_FIRST);
    static u8 title[2][77332];
    opt_title = TITLE_EUROPE;
    for (int i = 0; i < 2; i++) {
        const char *us_name = i ? "\\ETC\\CB2T2A.FBD;1" : "\\ETC\\CB2T1A.FBD;1";
        check("the game's title is read", cd_read_file(us_name, title[i], sizeof title[i]) == sizeof title[i] && !ks_name(us_name));
        memcpy(a, title[i], sizeof title[i]);
        port_title_picture(title[i], i);
        check("the European title takes its place", !memcmp(a, title[i], 20) && memcmp(a, title[i], sizeof title[i]));
        const u16 *h = (const u16 *)(const void *)(title[i] + 4);
        gpu_load(h[0], h[1], h[2], h[3], h + 8);
        gpu_load(h[4], h[5], h[6], h[7], h + 8 + h[2] * h[3]);
        save(i ? "build/kstest/title_europe_link.ppm" : "build/kstest/title_europe.ppm", h[4], h[5], 320, 240, h[0], h[1]);
        memcpy(a, title[i], sizeof title[i]);
        opt_title = TITLE_OWN;
        port_title_picture(title[i], i);
        check("and the game's own stays", !memcmp(a, title[i], sizeof title[i]));
        opt_title = TITLE_EUROPE;
    }
    opt_title = TITLE_JAPAN;
    memset(vram, 0, sizeof vram);
    check("21 songs", song_count == 21);
    check("the European songs have a place", songs[0].start == EU_FIRST && songs[16].start + songs[16].count <= EU_LAST);
    check("Killing Session has a place", songs[17].start > KS_FIRST && songs[20].start + songs[20].count <= KS_LAST);
    printf("%u, songs from %u to %u\n", us, songs[0].start, songs[16].start + songs[16].count);

    /* every file that is taken from it: found, and its sectors say the right place */
    static const char *const names[] = {
        "\\SOUND\\FR\\FR1P0A.VB;1", "\\SOUND\\SBC\\SBC1ST0.VB;1", "\\SOUND\\SBC\\SBC2ND1.VB;1", "\\SOUND\\CS\\HP0.VB;1",
        "\\SOUND\\CS\\TM.VB;1", "\\ETC\\CB2T1A.FBD;1", "\\ETC\\CB2T2A.FBD;1", "\\MOVIE\\OPMOVIEA.STR;1",
        "\\MOVIE\\SBCMOVA.STR;1", "\\MOVIE\\STAFFA.STR;1", "\\TITLE\\MODE_SEL.FBD;1", "\\TITLE\\MAIN_SEL.FBD;1",
        "\\SOUND\\ETC\\SEL_VO.VB;1", "\\SOUND\\SBC\\SBC1SE.VB;1", "\\SOUND\\CS\\SEHP.VB;1"};
    opt_ks_menus = opt_ks_movies = 1;
    static u8 loc[0x20];
    for (unsigned i = 0; i < sizeof names / sizeof names[0]; i++) {
        u8 raw[RAW];
        int other = i < 13;
        u32 lba;
        pc_CdSearchFile((u32)(uintptr_t)loc, names[i]);
        lba = cd_loc_to_lba((u32)(uintptr_t)loc);
        int good = cd_read_raw(lba, raw) && cd_loc_to_lba((u32)(uintptr_t)(memcpy(loc + 24, raw + 12, 4), loc + 24)) == lba;
        check(names[i], good && (lba >= KS_FIRST) == other);
    }
    /* the sounds: the offsets end where the file ends */
    static s32 offsets[100];
    u32 us_table = 0x380D4, n = 0;
    int size = cd_read_file("\\SCUS_943.58;1", a, sizeof a), all = 1;
    for (int i = 0; i < 66; i++) {
        s32 e[4];
        memcpy(e, a + us_table + i * 16, sizeof e);
        if (port_sound_offsets(i, offsets, e[2])) {
            n++;
            all &= offsets[0] == 0 && offsets[e[2]] > 90000 && offsets[e[2]] < 260000;
            for (int k = 0; k < e[2]; k++)
                all &= offsets[k] < offsets[k + 1];
        }
    }
    check("offsets of the sounds", size == EXE_SIZE && n == 42 && all);
    static const u8 want[] = {22, 23, 26, 27, 28, 29, 30, 31, 32, 33, 34, 0, 14, 35, 37, 38, 39, 40, 36};
    static const s16 tracks[] = {2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 0, 0, 14, 15, 16, 17, 18, 19};
    int right = 1;
    for (int i = 0; i < 19; i++) { /* tunes 2 to 20, each with the track that it should play */
        u32 from = 0, to, want_from = 0, want_to;
        right &= port_tune(i + 2) == want[i];
        if (tracks[i]) {
            sound_track_place(200 + tracks[i], &want_from, &want_to);
            right &= port_other_tune(want[i] - 22, &from, &to) && from == want_from;
        }
    }
    check("only European music", port_europe_music() && right);
    opt_race_music = MUSIC_ALL;
    check("tunes in turns", port_tune(2) == 22 && port_tune(2) == 22 && port_tune(3) == 23 && port_tune(13) == 13 &&
          port_tune(16) == 25 && port_tune(16) == 37 && port_tune(16) == 16 && port_tune(16) == 25 && port_tune(4) == 26 && port_tune(4) == 4 && port_tune(30) == 30);

    check("boards", port_other_boards());
    for (int i = 0; i < BOARDS; i++)
        port_other_board_show(i, i, 1);
    for (int i = 0; i < BOARDS; i++) {
        char name[60];
        snprintf(name, sizeof name, "build/kstest/board%02d.ppm", i);
        save(name, 0x300 + i % 4 * 64, i / 4 * 64, 128, 64, 0x300, 0x1EB + i);
    }
    port_other_board_load(0, 4, 0x300, 0x1EF, 0x200, 0);
    check("no board of it without choosing one", vram[0][0x220] == 0);
    port_other_board_set(0, 1);
    port_other_board_load(0, 4, 0x300, 0x1EF, 0x200, 0);
    save("build/kstest/race.ppm", 0x200, 0, 128, 64, 0x300, 0x1EF);
    port_other_board_load(0, 18, 0x300, 0x1EF, 0x200, 0);

    check("loading picture", !port_other_loading(1) && port_other_loading(2 * (12 * 7 + 6)));
    save("build/kstest/rider.ppm", 0, 256, 120, 240, 0, 510);
    save("build/kstest/page.ppm", 64, 256, 200, 240, 0, 511);
    units();
    printf("%d wrong\n", wrong);
    return wrong != 0;
}
