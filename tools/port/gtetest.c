/* Runs the original (recompiled) and the PC version of each libgte function with the same random
 * input and compares the result, the memory and all GTE registers. Built by gtetest.sh. */
#include <windows.h>
#include "../../port/gte.c"
#include "gtetest.h"
/* both versions use the variables at their PS1 addresses here */
#define AT_(p, name, place) __asm__(".globl " #p #name "\n.set " #p #name ", " place "\n")
#define AT(p, name, place) AT_(p, name, place)
AT(__USER_LABEL_PREFIX__, main_vars, "0x80010000");
AT(__USER_LABEL_PREFIX__, g_NextPrim, "0x80058ACC");
AT(__USER_LABEL_PREFIX__, g_FileQueue, "0x800502E8");
#include <stdio.h>
#include <stdlib.h>

u64 rt_cycles, rt_next_due = ~0ull;
u32 rt_last_loop, rt_watch;
volatile int rt_irq_pending;
/* libgpu is not tested here: both versions call these, which note what they get */
static u32 calls;
static void note(int what, u32 a, u32 b, int env_size)
{
    calls = calls * 31 + what;
    calls = calls * 31 + a;
    calls = calls * 31 + b;
    for (int i = 0; i < env_size; i++)
        calls = calls * 31 + *(u8 *)(uintptr_t)(a + i);
}
void pc_ClearOTagR(u32 ot, s32 n) { note(1, ot, n, 0); }
void pc_ResetGraph(s32 mode) { note(2, mode, 0, 0); }
void pc_PutDrawEnv(u32 env) { note(3, env, 0, 25); }
void pc_PutDispEnv(u32 env) { note(4, env, 0, 19); }
void pc_DrawOTag(u32 ot) { note(6, ot, 0, 0); }
int pc_GetGraphType(void) { return 3; }
void pc_SetDispMask(s32 on) { note(5, on, 0, 0); }
void rt_fn_enter(u32 a) { (void)a; }
void rt_service_irq(void) {}
void rt_loop_check(void) {}
void rt_watch_hit(u32 a, u32 v) { (void)a; (void)v; }
u32 rt_io_read(u32 a, int n) { (void)a; (void)n; return 0; }
void rt_io_write(u32 a, u32 v, int n) { (void)a; (void)v; (void)n; }
void rt_call(CPU *c, u32 a) /* the PS1's BIOS, or a function from GsSortObject4's table */
{
    u32 *r = c->r;
    u8 *to = (u8 *)(uintptr_t)r[4], *from = (u8 *)(uintptr_t)r[5];
    for (int i = 0; i < drawer_count; i++)
        if (drawers[i].addr == a) {
            drawers[i].fn(c);
            return;
        }
    switch (a == 0xA0 ? r[9] : 0) {
    case 0x1B: r[2] = strlen((char *)to); break;
    case 0x2A: case 0x2C: memmove(to, from, r[6]); r[2] = r[4]; break;
    case 0x2B: memset(to, r[5], r[6]); r[2] = r[4]; break;
    default: printf("call to %08X\n", a);
    }
}
void rt_fell_off(CPU *c, u32 a) { (void)c; printf("fell off at %08X\n", a); }
void rt_break(CPU *c, u32 pc, u32 code) { (void)c; (void)pc; (void)code; }
void rt_syscall(CPU *c, u32 pc) { (void)c; (void)pc; }
u32 rt_cop0_read(CPU *c, int r) { (void)c; (void)r; return 0; }
void rt_cop0_write(CPU *c, int r, u32 v) { (void)c; (void)r; (void)v; }
void rt_bad_insn(CPU *c, u32 pc, u32 w) { (void)c; (void)pc; (void)w; }

/* what the parts of libgpu.c, cdrom.c and bios.c that are not tested ask for */
#define NONE(name) void name(void) { printf(#name " called\n"); }
NONE(gpu_reset) NONE(gpu_gp0) NONE(gpu_fill) NONE(gpu_load) NONE(gpu_store) NONE(gpu_show) NONE(gpu_set_display)
NONE(gm_File_OnSector) NONE(rt_time_changed) NONE(rt_call_guest2) NONE(rt_tick) NONE(rt_fatal)
CPU *rt_cpu;
NONE(gm_Sound_OnSector) NONE(sound_music_playing) NONE(sound_music_stop) NONE(sound_movie) NONE(sound_music_play) NONE(sound_cd_volume) NONE(port_endless_carry)
NONE(mc_present) NONE(mc_close) NONE(mc_lseek) NONE(mc_read) NONE(mc_write) NONE(mc_open) NONE(mc_format)
int rt_verbose, rt_crit, gpu_race_list;
u8 game_packets[16];
u64 rt_next_sector;
u16 rt_pad_buttons;

#define BUF 0x80100000u
enum { SLOT = 0x40, BUF_SIZE = SLOT * 16, SP_AT = 0x1F0000, AREA = 0x4000, /* the special arguments' place */
       G_AT = 0x54C00, G_SIZE = 0x6000, /* libgs's variables */
       FRAME = 0x5AB38, ACTIVE = 0x5AB3C, GPU_OFFSET = 0x5AB44, VIDEO = 0x4F3B4 };

static u32 seed = 1;
static u32 rnd(void)
{
    seed ^= seed << 13;
    seed ^= seed >> 17;
    seed ^= seed << 5;
    return seed;
}
static u32 any_size(void) /* a number of any magnitude and sign */
{
    u32 v = rnd() >> (rnd() & 31);
    return rnd() & 1 ? -v : v;
}

static void load_elf(const char *path)
{
    FILE *f = fopen(path, "rb");
    static u8 b[4 << 20];
    if (!f || !fread(b, 1, sizeof b, f))
        exit(printf("cannot read %s\n", path));
    u32 ph = *(u32 *)(b + 28);
    for (int i = 0; i < *(u16 *)(b + 44); i++) {
        u32 *p = (u32 *)(b + ph + 32 * i);
        if (p[0] == 1)
            memcpy(rt_ram + (p[2] & 0x1FFFFF), b + p[1], p[4]);
    }
    fclose(f);
}

static void random_state(int wild)
{
    for (int i = 0; i < 31; i++)
        gte_write_data(0, i, rnd());
    for (int i = 0; i < 31; i++)
        gte_write_ctrl(0, i, rnd());
    u16 *m = (u16 *)(rt_ram + 0x100000);
    for (int i = 0; i < BUF_SIZE / 2; i++)
        m[i] = wild ? rnd() : (s32)(rnd() % 4000) - 2000;
    if (!wild) { /* a camera that sees the points */
        for (int i = 0; i < 5; i++)
            gte_write_ctrl(0, i, i % 2 ? 0 : 4096);
        for (int i = 5; i < 8; i++)
            gte_write_ctrl(0, i, i == 7 ? 3000 + rnd() % 8000 : 0);
        gte_write_ctrl(0, 24, 160 << 16);
        gte_write_ctrl(0, 25, 120 << 16);
        gte_write_ctrl(0, 26, 200 + rnd() % 300);
        gte_write_ctrl(0, 29, 341);
        gte_write_ctrl(0, 30, 256);
    } else if (rnd() & 1) { /* words of any size */
        for (int i = 0; i < BUF_SIZE / 4; i++)
            ((u32 *)m)[i] = any_size();
    }
}

/* The model functions: some random faces, then the packets up to the returned end, the ordering
 * table and the GTE registers must be the same. Not compared: the colour registers (6, 20-22),
 * which the PS1 versions also load for faces they do not draw. */
enum { FACES = 8, T_FACE = 0x100000, T_VERT = 0x110000, T_NORM = 0x110008, T_OUT = 0x103000,
       T_OTS = 0x104000, T_OT = 0x105000, OT_SIZE = 0x2000, T_SIZE = T_OT + OT_SIZE - T_FACE };

static int test_model(const Test *f, int rounds)
{
    static CPU start, a, b;
    static u32 d0[32], k0[32], da[32], ka[32];
    static u8 m0[T_SIZE], ma[T_SIZE];
    u8 *mem = rt_ram + T_FACE;
    int bad = 0, drawn = 0, faces = 0, lit = f->sig[0] == 'L';
    for (int i = 0; i < 0x40004; i++) /* every vertex number is a good one */
        ((s16 *)(rt_ram + T_VERT))[i] = (s32)(rnd() % 4000) - 2000;
    for (int n = 0; n < rounds; n++) {
        random_state(n % 8 == 0);
        for (int i = 0; i < T_SIZE / 4; i++)
            ((u32 *)mem)[i] = rnd();
        u32 *ots = (u32 *)(rt_ram + T_OTS);
        ots[1] = 0x80000000u + T_OT;
        ots[2] = rnd() % 3 ? 0 : rnd() % 64;
        *(u32 *)(rt_ram + 0x5A7A8) = rnd() & 1;
        memset(&start, 0, sizeof start);
        u32 count = rnd() % (FACES + 1), args[7] = { 0x80000000u + T_FACE, 0x80000000u + T_VERT };
        int i = 2;
        if (lit)
            args[i++] = 0x80000000u + T_NORM;
        args[i++] = 0x80000000u + T_OUT;
        args[i++] = count;
        args[i++] = 5 + rnd() % 4;
        args[i++] = 0x80000000u + T_OTS;
        start.r[29] = 0x80000000u + SP_AT;
        while (i--)
            if (i < 4)
                start.r[4 + i] = args[i];
            else
                MEM_SW(start.r[29] + 4 * i, args[i]);
        memcpy(d0, d, sizeof d0);
        memcpy(k0, k, sizeof k0);
        memcpy(m0, mem, T_SIZE);
        a = b = start;
        f->orig(&a);
        memcpy(da, d, sizeof da);
        memcpy(ka, k, sizeof ka);
        memcpy(ma, mem, T_SIZE);
        memcpy(d, d0, sizeof d0);
        memcpy(k, k0, sizeof k0);
        memcpy(mem, m0, T_SIZE);
        f->ours(&b);
        u32 end = a.r[2] - 0x80000000u, why = a.r[2] != b.r[2];
        if (!why && end > T_OUT)
            why |= (memcmp(rt_ram + T_OUT, ma + T_OUT - T_FACE, end - T_OUT) != 0) << 1;
        why |= (memcmp(rt_ram + T_OT, ma + T_OT - T_FACE, OT_SIZE) != 0) << 2;
        for (int r = 0; r < 32; r++)
            if (k[r] != ka[r] || (d[r] != da[r] && r != 6 && (r < 20 || r > 22)))
                why |= 8;
        drawn += end - T_OUT;
        faces += count;
        if (why && !bad++) {
            printf("%s: round %d differs in%s%s%s%s; %u faces, end %08X, ours %08X\n", f->name, n, why & 1 ? " result" : "",
                   why & 2 ? " packets" : "", why & 4 ? " table" : "", why & 8 ? " GTE" : "", count, a.r[2], b.r[2]);
            for (u32 x = T_OUT; x < end && x < T_OUT + 0x60; x += 4)
                printf("  %02X: %08X %08X\n", x - T_OUT, *(u32 *)(ma + x - T_FACE), *(u32 *)(rt_ram + x));
            for (int r = 0; r < 32; r++)
                if (d[r] != da[r] || k[r] != ka[r])
                    printf("  reg %d: data %08X ours %08X, control %08X ours %08X\n", r, da[r], d[r], ka[r], k[r]);
        }
    }
    printf("%-28s %s", f->name, bad ? "DIFFERENT" : "ok");
    if (bad)
        printf(" %d of %d", bad, rounds);
    printf(" (%d faces, %d bytes drawn)\n", faces, drawn);
    return bad != 0;
}

/* The functions for faces near the camera. One area of memory has everything they read and write;
 * only the packets behind the returned end and the return addresses that the PS1 code keeps in
 * the work area are not compared. */
void orig_InitClip(CPU *c);
void ovr_InitClip(CPU *c);
enum { N_FACE = 0x100000, N_WORK = 0x100800, N_OTS = 0x100E00, N_OT = 0x101000, N_OUT = 0x103000,
       N_SIZE = 0x8000, N_VERT = 0x110000, WORK_LEVELS = 4 };

static int test_near(const Test *f, int rounds)
{
    static CPU start, a, b;
    static u32 d0[32], k0[32], da[32], ka[32];
    static u8 m0[N_SIZE], ma[N_SIZE];
    u8 *mem = rt_ram + N_FACE;
    int bad = 0, kind = f->sig[0];
    long long total = 0;
    for (int i = 0; i < 0x40004; i++)
        ((s16 *)(rt_ram + N_VERT))[i] = (s32)(rnd() % 4000) - 2000;
    if (rounds > 20000)
        rounds = 20000;
    for (int n = 0; n < rounds; n++) {
        u32 args[10], count, screen = 200 + rnd() % 300;
        random_state(0);
        gte_write_ctrl(0, 26, screen);
        for (int i = 0; i < N_SIZE / 4; i++)
            ((u32 *)mem)[i] = rnd();
        memset(&start, 0, sizeof start);
        start.r[28] = 0x80050274; /* gp */
        start.r[29] = 0x80000000u + SP_AT;
        *(u32 *)(rt_ram + 0x5A7A8) = rnd() & 1;
        if (kind == 'C') {
            count = f->sig[1] - '0';
            u32 init[6] = { 0x80000000u + N_WORK, 320, 240, screen, rnd() % 1000, 2000 + rnd() % 8000 };
            gte_write_ctrl(0, 7, rnd() % 3000);
            for (int i = 0; i < 6; i++)
                if (i < 4)
                    start.r[4 + i] = init[i];
                else
                    MEM_SW(start.r[29] + 4 * i, init[i]);
            a = b = start;
            orig_InitClip(&a);
            ovr_InitClip(&b);
            for (u32 i = 0; i < count; i++)
                args[i] = i < 3 ? 0x80000000u + N_VERT + 8 * (rnd() & 0xFFFF) : 0x80000000u + N_FACE + 16 * i;
        } else {
            u32 *w = (u32 *)(rt_ram + N_WORK), *ots = (u32 *)(rt_ram + N_OTS);
            count = kind == 'D' ? 2 : 8;
            w[0] = 1 + rnd() % 3;
            w[1] = 320;
            w[2] = 240;
            ots[1] = 0x80000000u + N_OT;
            ots[2] = rnd() % 64;
            if (rnd() % 4 == 0)
                gte_write_ctrl(0, 7, rnd() % 3000);
            if (kind == 'D') {
                args[0] = 0x80000000u + N_OUT;
                args[1] = 0x80000000u + N_WORK;
                w[5] = 0x80000000u + N_OT;
                for (int i = 0; i < 3; i++) {
                    u32 *v = w + 6 + 6 * i;
                    for (int j = 0; j < 4; j++)
                        ((s16 *)v)[j] = (s32)(rnd() % 4000) - 2000;
                    ((s16 *)v)[8] = (s32)(rnd() % 700) - 200;
                    ((s16 *)v)[9] = (s32)(rnd() % 600) - 200;
                    v[5] = rnd() % 1000;
                    w[24 + 18 + i] = 0x80000000u + N_WORK + 24 + 24 * i;
                }
            } else {
                args[0] = 0x80000000u + N_FACE;
                args[1] = 0x80000000u + N_VERT;
                args[2] = 0x80000000u + N_VERT + 8;
                args[3] = 0x80000000u + N_OUT;
                args[4] = rnd() % 3;
                args[5] = 5 + rnd() % 4;
                args[6] = 0x80000000u + N_OTS;
                args[7] = 0x80000000u + N_WORK;
            }
        }
        for (u32 i = 0; i < count; i++)
            if (i < 4)
                start.r[4 + i] = args[i];
            else
                MEM_SW(start.r[29] + 4 * i, args[i]);
        memcpy(d0, d, sizeof d0);
        memcpy(k0, k, sizeof k0);
        memcpy(m0, mem, N_SIZE);
        a = b = start;
        f->orig(&a);
        memcpy(da, d, sizeof da);
        memcpy(ka, k, sizeof ka);
        memcpy(ma, mem, N_SIZE);
        memcpy(d, d0, sizeof d0);
        memcpy(k, k0, sizeof k0);
        memcpy(mem, m0, N_SIZE);
        f->ours(&b);
        if (kind != 'C')
            for (int i = 0; i < WORK_LEVELS; i++) {
                u32 at = N_WORK + 96 + 88 * i + 84;
                memcpy(rt_ram + at, ma + at - N_FACE, 4);
            }
        u32 why = a.r[2] != b.r[2], x = 0;
        while (x < N_SIZE && mem[x] == ma[x])
            x++;
        why |= (x < N_SIZE) << 1;
        why |= (memcmp(d, da, sizeof da) || memcmp(k, ka, sizeof ka)) << 2;
        total += kind == 'C' ? a.r[2] : a.r[2] - 0x80000000u - N_OUT;
        if (why && !bad++) {
            printf("%s: round %d differs in%s%s%s; result %08X, ours %08X\n", f->name, n, why & 1 ? " result" : "",
                   why & 2 ? " memory" : "", why & 4 ? " GTE" : "", a.r[2], b.r[2]);
            if (why & 2)
                printf("  first at %06X (work area + %X): %08X %08X\n", N_FACE + x, x - (N_WORK - N_FACE),
                       *(u32 *)(ma + (x & ~3)), *(u32 *)(mem + (x & ~3)));
            for (int r = 0; r < 32; r++)
                if (d[r] != da[r] || k[r] != ka[r])
                    printf("  reg %d: data %08X ours %08X, control %08X ours %08X\n", r, da[r], d[r], ka[r], k[r]);
        }
    }
    printf("%-28s %s", f->name, bad ? "DIFFERENT" : "ok");
    if (bad)
        printf(" %d of %d", bad, rounds);
    printf(kind == 'C' ? " (%lld corners)\n" : " (%lld bytes drawn)\n", total);
    return bad != 0;
}

/* GsSortObject4: an object whose model has groups of random faces, of the kinds and with the
 * attributes the game uses. Compared: the packets, the ordering table, libgs's variables and the
 * GTE registers, except colours (as in test_model) and SZ0, which a subdivided face leaves. */
enum { S_SIZE = 0x20000, S_WORK = 0x1C0000 };
static int test_object(const Test *f, int rounds)
{
    static const u8 codes[] = { 0x20, 0x21, 0x24, 0x25, 0x28, 0x29, 0x2C, 0x2D, 0x30, 0x31, 0x34, 0x35, 0x38, 0x39, 0x3C, 0x3D };
    static const u8 sizes[] = { 16, 16, 24, 28, 20, 16, 32, 32, 20, 24, 28, 36, 24, 28, 36, 44 };
    static CPU start, a, b;
    static u32 d0[32], k0[32], da[32], ka[32];
    static u8 m0[S_SIZE], ma[S_SIZE], g0[G_SIZE], ga[G_SIZE];
    u8 *mem = rt_ram + T_FACE;
    int bad = 0;
    long long total = 0;
    for (int i = 0; i < 0x40004; i++)
        ((s16 *)(rt_ram + 0x130000))[i] = (s32)(rnd() % 4000) - 2000;
    if (rounds > 20000)
        rounds = 20000;
    for (int n = 0; n < rounds; n++) {
        random_state(0);
        if (rnd() % 4 == 0)
            gte_write_ctrl(0, 7, rnd() % 3000);
        for (int i = 0; i < S_SIZE / 4; i++)
            ((u32 *)mem)[i] = rnd();
        u32 *w = (u32 *)mem, *ots = w + 16, *tmd = w + 32, left = 0;
        w[0] = (rnd() & 1) << 30 | (rnd() & 3) << 9 | (rnd() & 7) << 3 | (rnd() % 16 == 0) << 31;
        w[2] = 0x80000000u + T_FACE + 128;
        ots[1] = 0x80000000u + T_FACE + 0x2000;
        ots[2] = rnd() % 64;
        tmd[0] = 0x80130000;
        tmd[2] = 0x80130008;
        tmd[4] = 0x80000000u + T_FACE + 0x400;
        u8 *face = mem + 0x400;
        for (int g = rnd() % 5, kind = 0; g; g--) {
            u32 count = 1 + rnd() % 3;
            left += count;
            kind = rnd() & 15;
            for (u32 i = 0; i < count; i++, face += sizes[kind]) {
                if (i == 0)
                    *(u16 *)face = count;
                face[2] = rnd() & 3; /* no colours that change over a lit face */
                face[3] = codes[kind] | (rnd() & 1) << 1;
            }
        }
        tmd[5] = left;
        *(u32 *)(rt_ram + 0x5AB18) = rnd() % 2;
        *(u32 *)(rt_ram + 0x58E10) = 320;
        *(u32 *)(rt_ram + 0x58E18) = 240;
        *(u32 *)(rt_ram + 0x58ACC) = 0x80000000u + T_FACE + 0x4000;
        memset(&start, 0, sizeof start);
        start.r[28] = 0x80050274;
        start.r[29] = 0x80000000u + SP_AT;
        start.r[4] = 0x80000000u + T_FACE;
        start.r[5] = start.r[4] + 64;
        start.r[6] = 5 + rnd() % 4;
        start.r[7] = 0x80000000u + S_WORK;
        memcpy(d0, d, sizeof d0);
        memcpy(k0, k, sizeof k0);
        memcpy(m0, mem, S_SIZE);
        memcpy(g0, rt_ram + G_AT, G_SIZE);
        a = b = start;
        memset(rt_ram + S_WORK, 0, 0x1000);
        f->orig(&a);
        memcpy(da, d, sizeof da);
        memcpy(ka, k, sizeof ka);
        memcpy(ma, mem, S_SIZE);
        memcpy(ga, rt_ram + G_AT, G_SIZE);
        memcpy(d, d0, sizeof d0);
        memcpy(k, k0, sizeof k0);
        memcpy(mem, m0, S_SIZE);
        memcpy(rt_ram + G_AT, g0, G_SIZE);
        memset(rt_ram + S_WORK, 0, 0x1000);
        f->ours(&b);
        u32 end = *(u32 *)(ga + 0x58ACC - G_AT) - 0x80000000u - T_FACE;
        int why = memcmp(mem, ma, 0x4000) != 0;
        why |= (memcmp(mem + 0x4000, ma + 0x4000, end - 0x4000) != 0) << 1;
        why |= (memcmp(rt_ram + G_AT, ga, G_SIZE) != 0) << 2;
        for (int r = 0; r < 32; r++)
            if (k[r] != ka[r] || (d[r] != da[r] && r != 6 && r != 16 && (r < 20 || r > 22)))
                why |= 8;
        total += end - 0x4000;
        if (why && bad++ < 3) {
            printf("%s: round %d differs in%s%s%s%s; attribute %08X, %u faces, first %02X\n", f->name, n, why & 1 ? " table" : "",
                   why & 2 ? " packets" : "", why & 4 ? " variables" : "", why & 8 ? " GTE" : "", w[0], left, mem[0x403]);
            for (u32 x = 0x4000; x < end; x += 4)
                if (*(u32 *)(ma + x) != *(u32 *)(mem + x)) {
                    printf("  packets + %X: %08X ours %08X\n", x - 0x4000, *(u32 *)(ma + x), *(u32 *)(mem + x));
                    break;
                }
            for (int r = 0; r < 32; r++)
                if (d[r] != da[r] || k[r] != ka[r])
                    printf("  reg %d: data %08X ours %08X, control %08X ours %08X\n", r, da[r], d[r], ka[r], k[r]);
        }
    }
    printf("%-28s %s", f->name, bad ? "DIFFERENT" : "ok");
    if (bad)
        printf(" %d of %d", bad, rounds);
    printf(" (%lld bytes drawn)\n", total);
    return bad != 0;
}

/* A special argument of a libgs function, in the area behind the buffers. */
static u32 special(int letter)
{
    u32 *w = (u32 *)(rt_ram + 0x100000 + BUF_SIZE), at = BUF + BUF_SIZE;
    static const u8 codes[] = { 0x20, 0x21, 0x24, 0x25, 0x28, 0x29, 0x2C, 0x2D, 0x30, 0x31, 0x34, 0x35, 0x38, 0x39, 0x3C, 0x3D };
    if (letter == 'c') { /* up to 5 coordinate systems of 80 bytes, some with a ready result */
        int n = 1 + rnd() % 5;
        u32 frame = *(u32 *)(rt_ram + FRAME) = 5;
        for (int i = 0; i < n; i++) {
            w[i * 20] = rnd() % 3 == 0 ? 0 : rnd() & 1 ? frame : 4;
            for (int j = 1; j < 18; j++)
                w[i * 20 + j] = rnd();
            w[i * 20 + 18] = i + 1 < n ? at + 80 * (i + 1) : 0;
        }
    }
    if (letter == 'f') { /* a format like the game's, for two values */
        char *s = (char *)w;
        for (int i = 0; i < 2; i++) {
            static const char *const size[] = { "", "", "1", "3", "04", "08", "-5", "12", ".3", "7.2", "+", "+6" };
            const char *z = size[rnd() % (i ? 10 : 12)];
            s += sprintf(s, "%s%%%s%c", i ? "," : "a ", z, "ddduxXdc"[rnd() % (*z == '0' ? 7 : 8)]);
        }
    }
    if (letter == 't') { /* ReadTMD's variables and a face of a known kind */
        static const u32 header[16] = { 0x20000304, 0x30000406, 0x24000507, 0x34000609, 0x21010304, 0x31010506,
            0x25010607, 0x35010809, 0x28000405, 0x38000508, 0x2C000709, 0x3C00080C, 0x29010305, 0x39010608, 0x2D010709, 0x3D010A0C };
        u32 *v = (u32 *)(rt_ram + 0x54C0C);
        for (int i = 0; i < 16; i++)
            w[i] = rnd();
        w[0] = header[rnd() & 15] | (rnd() & 1) << 25;
        v[0] = at + 8 * (rnd() & 63);
        v[1] = at + 8 * (rnd() & 63);
        v[2] = at;
        return BUF;
    }
    if (letter == 'v') { /* a camera, sometimes fixed to a coordinate system */
        int big = rnd() % 4 == 0, close = rnd() % 8 == 0;
        special('c');
        for (int i = 0; i < 8; i++) /* GsIDMATRIX */
            ((u32 *)(rt_ram + 0x58E20))[i] = i % 4 == 0 ? 4096 : i == 2 ? 4096 : 0;
        w += 0x200, at += 0x800;
        for (int i = 0; i < 6; i++)
            w[i] = big ? any_size() : (s32)(rnd() % 60000) - 30000;
        for (int i = 0; i < 3 && close; i++)
            w[3 + i] = w[i] + rnd() % 3;
        w[6] = rnd() & 1 ? 0 : (s32)(rnd() % (720 * 4096)) - 360 * 4096;
        w[7] = rnd() & 1 ? 0 : at - 0x800;
    }
    if (letter == 'o') { /* an ordering table, with 2048 entries */
        w += 0x400, at += 0x1000;
        w[1] = at + 0x1000;
        w[4] = at + 0x1000 + 4 * (rnd() & 0x7FF);
        for (int i = 0x400; i < 0xC00; i++)
            w[i] = rnd();
    }
    if (letter == 'x') { /* an object with up to 3 groups of ready-made packets */
        static const u8 size[8] = { 32, 40, 40, 52, 20, 24, 28, 36 };
        for (int i = 0; i < 0x400; i++)
            w[i] = rnd();
        w[0] = (rnd() & 0x7FFFFEFF) | (rnd() & 1) << 8 | (rnd() % 16 == 0) << 31;
        w[2] = at;
        w[3] = at + 0x40;
        w[4] = at + 0x800;
        w[16] = rnd() % 4;
        for (int i = 0; i < 64 * 4; i++)
            ((s16 *)(w + 0x200))[i] = (s32)(rnd() % 4000) - 2000;
        for (int g = 0; g < 3; g++) {
            u32 *face = w + 0x40 + 0x80 * g, kind = rnd() & 15, corners = kind & 1 ? 4 : 3;
            w[17 + g] = (0x100 + 0x200 * g) | (rnd() & 3);
            *face++ = rnd() % 4 | (kind | (rnd() & 0xFFF0)) << 16;
            for (int i = 0; i < 3; i++) {
                face += size[kind & 7] / 2;
                for (u32 j = 0; j < corners; j++)
                    if (kind & 8) {
                        *face++ = 8 * (rnd() & 63);
                    } else {
                        for (int x = 0; x < 4; x++)
                            ((s16 *)face)[x] = (s32)(rnd() % 4000) - 2000;
                        face += 2;
                    }
            }
        }
    }
    if (letter == 'w')
        for (int i = 0; i < AREA / 4; i++)
            w[i] = rnd() % 3;
    if (letter == 'm') {
        w[4] = w[11] = w[18] = at + 0x80; /* the faces of three objects */
        w[5] = rnd() % 20, w[12] = rnd() % 20, w[19] = rnd() % 20;
        u32 code = 0x20, flags = 0;
        for (int i = 0x20; i < AREA / 4; i++) {
            if (rnd() % 12 == 0)
                code = codes[rnd() & 15] | (rnd() & 2), flags = rnd() & 0xFF;
            w[i] = code << 24 | flags << 16 | (rnd() & 0xFFFF);
        }
    }
    return at;
}

int main(int argc, char **argv)
{
    int rounds = argc > 2 ? atoi(argv[2]) : 100000, failed = 0;
    static CPU start, a, b;
    static u32 d0[32], k0[32], da[32], ka[32];
    static u8 m0[BUF_SIZE + AREA], ma[BUF_SIZE + AREA], g0[G_SIZE], ga[G_SIZE];
    if (VirtualAlloc((void *)0x80000000u, RAM_SIZE, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE) != rt_ram)
        return printf("no memory at 0x80000000\n");
    load_elf(argv[1]);
    for (int t = 0; t < test_count; t++) {
        const Test *f = &tests[t];
        if (f->sig[0] == 'U' || f->sig[0] == 'L') {
            failed += test_model(f, rounds);
            continue;
        }
        if (f->sig[0] == 'S') {
            failed += test_object(f, rounds);
            continue;
        }
        if (strchr("CDT", f->sig[0])) {
            failed += test_near(f, rounds);
            continue;
        }
        int bad = 0, want_v0 = strchr(f->sig, 'r') != 0, globals = strchr(f->sig, 'g') != 0, front = 0, drew = 0;
        for (int n = 0; n < rounds; n++) {
            random_state(n % 2);
            if (globals)
                for (int i = 0; i < G_SIZE / 4; i++)
                    ((u32 *)(rt_ram + G_AT))[i] = rnd();
            *(u16 *)(rt_ram + ACTIVE) = rnd() & 1;
            *(u16 *)(rt_ram + GPU_OFFSET) = rnd() & 4;
            *(u32 *)(rt_ram + VIDEO) = rnd() % 2;
            if (rnd() % 8 == 0)
                *(u32 *)(rt_ram + FRAME) = -1;
            memset(&start, 0, sizeof start);
            for (int i = 1; i < 32; i++)
                start.r[i] = rnd();
            start.r[29] = 0x80000000u + SP_AT;
            for (int i = 0; f->sig[i] && f->sig[i] != 'r' && f->sig[i] != 'g' && f->sig[i] != '-'; i++) {
                u32 v = BUF + SLOT * i;
                switch (f->sig[i]) {
                case 'q': if (rnd() % 4 == 0) v = BUF; break;
                case 'a': v = n < 65536 ? (u32)(n - 32768) : any_size(); break;
                case 'k': v = rnd() % 3; break;
                case 'b': v = rnd() & 3; break;
                case 'y': v = rnd() & 1; break;
                case 'h': v = 5 + rnd() % 4; break;
                case 'c': case 'm': case 'w': case 'v': case 'o': case 'x': case 't': case 'f': v = special(f->sig[i]); break;
                case 'i': v = any_size(); break;
                case 'n': v = any_size() & 0x7FFFFFFF; break;
                case 's': v = (s16)any_size(); break;
                }
                if (i < 4)
                    start.r[4 + i] = v;
                else
                    MEM_SW(start.r[29] + 4 * i, v);
            }
            memcpy(d0, d, sizeof d0);
            memcpy(k0, k, sizeof k0);
            memcpy(m0, rt_ram + 0x100000, BUF_SIZE + AREA);
            if (globals)
                memcpy(g0, rt_ram + G_AT, G_SIZE);
            a = b = start;
            calls = 0;
            u32 video = *(u32 *)(rt_ram + VIDEO);
            f->orig(&a);
            *(u32 *)(rt_ram + VIDEO) = video;
            u32 orig_calls = calls;
            calls = 0;
            memcpy(da, d, sizeof da);
            memcpy(ka, k, sizeof ka);
            memcpy(ma, rt_ram + 0x100000, BUF_SIZE + AREA);
            if (globals) {
                memcpy(ga, rt_ram + G_AT, G_SIZE);
                memcpy(rt_ram + G_AT, g0, G_SIZE);
            }
            memcpy(d, d0, sizeof d0);
            memcpy(k, k0, sizeof k0);
            memcpy(rt_ram + 0x100000, m0, BUF_SIZE + AREA);
            f->ours(&b);
            if (strchr(f->sig, 'v')) { /* the unused number in a matrix: PS1 code leaves rubbish there */
                d[1] = (d[1] & 0xFFFF) | (da[1] & 0xFFFF0000);
                for (int i = 0; i < 2; i++) {
                    static const u32 unused[2] = { 0x58EE0 + 18, 0x58AE0 + 18 };
                    *(u16 *)(rt_ram + unused[i]) = *(u16 *)(ga + unused[i] - G_AT) = 0;
                }
            }
            if (f->sig[0] == 'x') { /* PS1 code has already loaded the corners of the next face */
                drew += memcmp(rt_ram + 0x100000, m0, BUF_SIZE + AREA) != 0;
                memcpy(d, da, 6 * 4);
            }
            front += (s32)a.r[2] > 0;
            int why = (want_v0 && a.r[2] != b.r[2]) | (memcmp(d, da, sizeof da) != 0) << 1
                    | (memcmp(k, ka, sizeof ka) != 0) << 2
                    | (memcmp(rt_ram + 0x100000, ma, BUF_SIZE + AREA)
                       || (globals && memcmp(rt_ram + G_AT, ga, G_SIZE))) << 3 | (calls != orig_calls) << 4;
            if (why && !bad++) {
                printf("%s: round %d differs in%s%s%s%s%s; args %08X %08X %08X; v0 %08X, ours %08X\n", f->name,
                       n, why & 1 ? " result" : "", why & 2 ? " GTE-data" : "", why & 4 ? " GTE-control" : "",
                       why & 8 ? " memory" : "", why & 16 ? " calls" : "", start.r[4], start.r[5], start.r[6], a.r[2], b.r[2]);
                if (strchr(f->sig, 'f'))
                    printf("  \"%s\": \"%s\" ours \"%s\"\n", (char *)(m0 + BUF_SIZE), (char *)ma, (char *)(rt_ram + 0x100000));
                for (int i = 0, n = 0; globals && i < G_SIZE && n < 12; i += 4)
                    if (*(u32 *)(ga + i) != *(u32 *)(rt_ram + G_AT + i) && ++n)
                        printf("  %08X: %08X ours %08X\n", 0x80000000u + G_AT + i, *(u32 *)(ga + i), *(u32 *)(rt_ram + G_AT + i));
                for (int i = 0; i < 32; i++)
                    if (d[i] != da[i] || k[i] != ka[i])
                        printf("  reg %d: data %08X ours %08X, control %08X ours %08X\n", i, da[i], d[i], ka[i], k[i]);
            }
        }
        printf("%-28s %s", f->name, bad ? "DIFFERENT" : "ok");
        if (bad)
            printf(" %d of %d", bad, rounds);
        if (strstr(f->name, "Nclip"))
            printf(" (%d%% front faces)", (int)(100.0 * front / rounds));
        if (f->sig[0] == 'x')
            printf(" (%d%% draw something)", (int)(100.0 * drew / rounds));
        printf("\n");
        failed += bad != 0;
    }
    printf("%d functions, %d different\n", test_count, failed);
    return failed != 0;
}
