/* PC runtime: RAM, function lookup, and main(), which loads the game's executable from disc/ and starts it. */
#include "runtime.h"
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>

#include "main_funcs.h"
#include "vars.h"
#include <windows.h>

u32 rt_watch = 0xFFFFFFFF;
void rt_dump_trace(void);

CPU *rt_cpu;

void rt_watch_hit(u32 addr, u32 value)
{
    fprintf(stderr, "watch: store %08X to %08X\n", value, addr);
    if (rt_cpu)
        for (int i = 0; i < 32; i += 4)
            fprintf(stderr, "  r%-2d %08X %08X %08X %08X\n", i, rt_cpu->r[i], rt_cpu->r[i + 1],
                    rt_cpu->r[i + 2], rt_cpu->r[i + 3]);
    rt_dump_trace();
}

extern const FuncEntry main_func_table[];
extern const int main_func_count;

/* ---- tracing: ring buffer of the last functions entered -------------------- */
#define TRACE_N 1024
static u32 trace_buf[TRACE_N];
static unsigned trace_pos;
int rt_verbose = 1;

void rt_tick(u32 cycles);

/* CB2_COUNT=addr,addr,... counts calls of those functions (printed at the end) */
static u32 count_addr[16];
static unsigned long count_n[16];
static int count_len = -1;

static void count_init(void)
{
    count_len = 0;
    const char *e = getenv("CB2_COUNT");
    while (e && *e && count_len < 16) {
        count_addr[count_len++] = (u32)strtoul(e, (char **)&e, 16);
        if (*e == ',')
            e++;
    }
}

void rt_print_counts(void)
{
    extern u32 rt_last_loop;
    fprintf(stderr, "last loop jump at %08X\n", rt_last_loop);
    for (int i = 0; i < count_len; i++)
        fprintf(stderr, "count %08X: %lu\n", count_addr[i], count_n[i]);
}

void rt_fn_enter(u32 addr)
{
    trace_buf[trace_pos++ % TRACE_N] = addr;
    rt_tick(120);
    if (count_len) {
        if (count_len < 0)
            count_init();
        for (int i = 0; i < count_len; i++)
            if (count_addr[i] == addr)
                count_n[i]++;
    }
}

extern const OverlayInfo *const rt_overlays[];
extern const int rt_overlay_count;

static const FuncEntry *search(const FuncEntry *t, int n, u32 addr)
{
    int lo = 0, hi = n - 1;
    while (lo <= hi) {
        int mid = (lo + hi) / 2;
        u32 a = t[mid].addr;
        if (a == addr)
            return &t[mid];
        if (a < addr)
            lo = mid + 1;
        else
            hi = mid - 1;
    }
    return NULL;
}

/* which overlay is in RAM now: compare its signature windows */
const OverlayInfo *rt_current_overlay(void)
{
    static const OverlayInfo *last;
    if (last) {
        int ok = 1;
        for (int k = 0; k < 3 && ok; k++)
            ok = !memcmp(rt_ptr(last->sig_addr[k], 1), last->sig[k], 64);
        if (ok)
            return last;
    }
    for (int i = 0; i < rt_overlay_count; i++) {
        const OverlayInfo *o = rt_overlays[i];
        int ok = 1;
        for (int k = 0; k < 3 && ok; k++)
            ok = !memcmp(rt_ptr(o->sig_addr[k], 1), o->sig[k], 64);
        if (ok) {
            if (o != last && rt_verbose)
                fprintf(stderr, "overlay %s is loaded\n", o->name);
            return last = o;
        }
    }
    return NULL;
}

static const FuncEntry *find_func(u32 addr)
{
    addr |= 0x80000000u;
    if (addr >= 0x8005AB68u && addr < 0x80200000u) {
        const OverlayInfo *o = rt_current_overlay();
        return o ? search(o->table, o->count, addr) : NULL;
    }
    return search(main_func_table, main_func_count, addr);
}

const char *rt_func_name(u32 addr)
{
    const FuncEntry *f = find_func(addr);
    return f ? f->name : "?";
}

void rt_dump_trace(void)
{
    unsigned n = trace_pos < TRACE_N ? trace_pos : TRACE_N;
    fprintf(stderr, "last %u functions entered (oldest first):\n", n);
    for (unsigned i = trace_pos - n; i != trace_pos; i++) {
        u32 a = trace_buf[i % TRACE_N];
        fprintf(stderr, "  %08X %s\n", a, rt_func_name(a));
    }
}

/* the PS1's memory, with the main program's variables where they were */
void rt_dump_ram(FILE *f)
{
    const VarBlock *b = &var_blocks[0];
    u32 at = b->start & 0x1FFFFF;
    fwrite(rt_ram, 1, at, f);
    fwrite(b->at, 1, b->size, f);
    fwrite(rt_ram + at + b->size, 1, RAM_SIZE - at - b->size, f);
}

void rt_fatal(CPU *c, const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    fprintf(stderr, "FATAL: ");
    vfprintf(stderr, fmt, ap);
    fprintf(stderr, "\n");
    va_end(ap);
    if (c) {
        for (int i = 0; i < 32; i += 4)
            fprintf(stderr, "  r%-2d %08X %08X %08X %08X\n", i, c->r[i], c->r[i + 1], c->r[i + 2],
                    c->r[i + 3]);
    }
    rt_dump_trace();
    if (getenv("CB2_DUMP")) {
        FILE *d = fopen(getenv("CB2_DUMP"), "wb");
        if (d) {
            rt_dump_ram(d);
            fclose(d);
        }
    }
    exit(1);
}

/* addresses outside the PS1's memory: its hardware, which the PC does not have */
u32 rt_io_read(u32 phys, int size)
{
    if (rt_verbose)
        fprintf(stderr, "read of %d bytes at %08X\n", size, phys);
    return 0;
}

void rt_io_write(u32 phys, u32 value, int size)
{
    if (rt_verbose)
        fprintf(stderr, "write of %d bytes at %08X: %08X\n", size, phys, value);
}

void rt_break(CPU *c, u32 pc, u32 code)
{
    rt_fatal(c, "break 0x%X at %08X", code, pc);
}

void rt_fell_off(CPU *c, u32 addr)
{
    rt_fatal(c, "ran off the end of a function into %08X", addr);
}

u32 rt_enter_c(void *fn, const uptr *args);

void rt_call(CPU *c, u32 addr)
{
    if (HOST_ADDR(addr)) {
        /* a hand-decompiled C function (passed around as a callback): call it
           with the argument registers and the stack arguments */
        u32 sp = c->r[29];
        uptr a[16] = {c->r[4], c->r[5], c->r[6], c->r[7], MEM_LW(sp + 16), MEM_LW(sp + 20),
                     MEM_LW(sp + 24), MEM_LW(sp + 28), MEM_LW(sp + 32), MEM_LW(sp + 36),
                     MEM_LW(sp + 40), MEM_LW(sp + 44), MEM_LW(sp + 48), MEM_LW(sp + 52),
                     MEM_LW(sp + 56), MEM_LW(sp + 60)};
        c->r[2] = rt_enter_c((void *)(uintptr_t)addr, a);
        return;
    }
    const FuncEntry *f = find_func(addr);
    if (f) {
        f->fn(c);
        return;
    }
    rt_fatal(c, "call to unknown address %08X", addr);
}

/* ---- hand-decompiled C <-> recompiled code ---------------------------------
 * C functions called from game code run on the game's own stack in PS1 RAM,
 * as on the console: their local arrays (primitive buffers, ordering tables)
 * get PS1 addresses, which the GPU's 24-bit links need. The runtime and the
 * recompiled code run on the PC stack; rt_host_esp is where they continue
 * while C code is running. */
u32 rt_host_esp;

/* call fn(args[0..15]) with the stack pointer at `top` (aligned down) */
u32 rt_call_on_stack(void *fn, const uptr *args, u32 top);
__asm__(".text\n"
        ".globl rt_call_on_stack\n"
        "rt_call_on_stack:\n"
        "    pushq %rbp\n"
        "    movq %rsp, %rbp\n"
        "    pushq %rsi\n"
        "    pushq %rdi\n"
        "    movq %rcx, %rax\n"
        "    movl %r8d, %edi\n"
        "    andq $-16, %rdi\n"
        "    subq $128, %rdi\n"
        "    movq %rdi, %rsp\n"
        "    movq %rdx, %rsi\n"
        "    movl $16, %ecx\n"
        "    cld\n"
        "    rep movsq\n"
        "    movq (%rsp), %rcx\n"
        "    movq 8(%rsp), %rdx\n"
        "    movq 16(%rsp), %r8\n"
        "    movq 24(%rsp), %r9\n"
        "    callq *%rax\n"
        "    leaq -16(%rbp), %rsp\n"
        "    popq %rdi\n"
        "    popq %rsi\n"
        "    popq %rbp\n"
        "    ret\n");

static inline u32 current_esp(void)
{
    uptr r;
    __asm__ volatile("movq %%rsp, %0" : "=r"(r));
    return (u32)r;
}

#define STACK_TOP ((u32)(uintptr_t)game_stack + GAME_STACK)
static int on_guest_stack(u32 esp)
{
    return esp - (u32)(uintptr_t)game_stack < GAME_STACK;
}

/* recompiled code -> C function fn: run it on the game's stack, below sp */
u32 rt_enter_c(void *fn, const uptr *args)
{
    CPU *c = rt_cpu;
    u32 saved = rt_host_esp;
    u32 top = (u32)(uintptr_t)rt_ptr(c->r[29] - 4, 4) + 4; /* sp may be the end of RAM */
    rt_host_esp = current_esp() - 256;
    u32 r = rt_call_on_stack(fn, args, top - 0x100);
    rt_host_esp = saved;
    return r;
}

static u32 guest_call_addr;
static uptr guest_call_args[16];
static u32 guest_call_sp;
static void *guest_call_native; /* a PC function to call instead of addr, or NULL */

static u32 guest_call_thunk(void)
{
    CPU *c = rt_cpu;
    u32 addr = guest_call_addr, sp = c->r[29], ra = c->r[31];
    void *native = guest_call_native;
    uptr a[16];
    memcpy(a, guest_call_args, sizeof a);
    c->r[29] = guest_call_sp;
    if (native) {
        FN_ENTER(addr); /* time passes, as it does in recompiled code */
        /* they take u32 or s32: the rest of a 64-bit register can be anything */
#define A(i) (uptr)(u32)a[i]
        u32 result = ((u32 (*)(uptr, uptr, uptr, uptr, uptr, uptr, uptr, uptr, uptr, uptr, uptr, uptr, uptr, uptr, uptr, uptr))native)(
            A(0), A(1), A(2), A(3), A(4), A(5), A(6), A(7), A(8), A(9), A(10), A(11), A(12), A(13), A(14), A(15));
#undef A
        c->r[29] = sp;
        return result;
    }
    for (int i = 0; i < 4; i++)
        c->r[4 + i] = (u32)a[i];
    for (int i = 4; i < 16; i++)
        MEM_SW(c->r[29] + 4 * i, (u32)a[i]);
    c->r[31] = 0;
    rt_call(c, addr);
    c->r[29] = sp;
    c->r[31] = ra;
    return c->r[2];
}

static u32 leave_c(void *native, u32 addr, const uptr *args)
{
    CPU *c = rt_cpu;
    u32 esp = current_esp();
    guest_call_native = native;
    guest_call_addr = addr;
    memcpy(guest_call_args, args, sizeof guest_call_args);
    if (on_guest_stack(esp)) {
        /* the guest stack continues below the C frames; the call itself runs
           on the PC stack */
        uptr none[16] = {0};
        guest_call_sp = (esp - 0x100) & ~7u;
        return rt_call_on_stack((void *)guest_call_thunk, none, rt_host_esp);
    }
    guest_call_sp = c->r[29] - 0x40;
    return guest_call_thunk();
}

/* hand-decompiled C calls recompiled code (or a library function) at addr;
   returns v0. Callee-saved registers are kept by the recompiled callee. */
u32 rt_c_to_guest(u32 addr, const uptr *args) { return leave_c(NULL, addr, args); }

/* hand-decompiled C calls a function of port/ with ordinary arguments (native.txt) that
   replaces the PS1's function at addr */
u32 rt_c_to_pc(void *fn, u32 addr, const uptr *args) { return leave_c(fn, addr, args); }

/* Time passes while C code runs on the game's stack. What has become due (the vertical blank, a
 * sector from the disc) runs on the PC stack; callbacks then get the game's stack below the C code. */
static void run_due(u32 addr)
{
    static const uptr none[16];
    if (rt_irq_pending)
        leave_c((void *)rt_service_irq, addr, none);
}

/* C code of an overlay calls the C function of src/game.c that the PS1 has at addr */
void rt_c_to_c(u32 addr)
{
    rt_fn_enter(addr);
    run_due(addr);
}

/* one round of a busy-wait loop in C code (PORT_WAIT in src/ovl/shared.h) */
void _port_wait(void)
{
    rt_tick(16);
    run_due(0);
}

/* ---- start-up ------------------------------------------------------------- */
extern u8 disc_exe[]; /* disc.c: the game's program, from the disc image */
int disc_start(const char *dropped);

static void load_exe(void)
{
    u32 addr, size;
    memcpy(&addr, disc_exe + 0x18, 4);
    memcpy(&size, disc_exe + 0x1C, 4);
    vars_start(disc_exe + 0x800, addr, size);
    /* nothing uses the place of the main program in the PS1's memory: a mistake stops here */
    DWORD old;
    VirtualProtect((void *)0x80010000u, 0x40000, PAGE_NOACCESS, &old);
}

/* ---- memory map and stack (see runtime.h) ---------------------------------- */

static void map_memory(void)
{
    HANDLE m = CreateFileMappingA(INVALID_HANDLE_VALUE, NULL, PAGE_READWRITE, 0, RAM_SIZE, NULL);
    void *a = m ? MapViewOfFileEx(m, FILE_MAP_ALL_ACCESS, 0, 0, RAM_SIZE, (void *)0x80000000u) : NULL;
    void *b = m ? MapViewOfFileEx(m, FILE_MAP_ALL_ACCESS, 0, 0, RAM_SIZE, (void *)0xA0000000u) : NULL;
    void *s = VirtualAlloc((void *)0x1F800000u, 0x10000, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
    if (a != (void *)0x80000000u || b != (void *)0xA0000000u || s != (void *)0x1F800000u) {
        fprintf(stderr, "cannot map PS1 memory at its addresses (%p %p %p)\n", a, b, s);
        exit(1);
    }
}

static int main_result;
static int game_main(void);

static void game_main_thunk(void)
{
    main_result = game_main();
}

/* run f on a stack at 0x6F000000 (inside the PC-memory window) */
enum { STACK = 16 << 20 };
static u8 *host_stack;

static void alloc_host_stack(void)
{
    host_stack = VirtualAlloc((void *)0x6E000000u, STACK, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
    if (!host_stack) {
        fprintf(stderr, "cannot allocate the stack at 0x6E000000\n");
        exit(1);
    }
}

static void run_on_host_stack(void (*f)(void))
{
    static const uptr none[16];
    /* Windows wants to know where the stack is, as it does for fibers: the C library and exceptions look there.
     * The game's stack is below this one, so tell it that all from there is the stack */
    NT_TIB *tib = (NT_TIB *)NtCurrentTeb(), before = *tib;
    void **whole = (void **)((u8 *)tib + 0x1478), *whole_before = *whole; /* DeallocationStack */
    tib->StackBase = host_stack + STACK;
    tib->StackLimit = game_stack;
    *whole = game_stack;
    rt_call_on_stack((void *)f, none, (u32)(uintptr_t)(host_stack + STACK - 64));
    tib->StackBase = before.StackBase;
    tib->StackLimit = before.StackLimit;
    *whole = whole_before;
}

static LONG WINAPI on_crash(EXCEPTION_POINTERS *e);

/* Hand-decompiled C that calls a PS1 code address through a pointer (an overlay
 * entry, a callback the game stored) jumps into PS1 RAM, which is not
 * executable: the fault is caught here and the call is redirected to
 * guest_call_trampoline, entered exactly as if it had been called (return
 * address and arguments on the stack), which runs the recompiled code. */
static volatile u32 trampoline_target;

static uptr guest_call_trampoline(uptr a0, uptr a1, uptr a2, uptr a3, uptr a4, uptr a5, uptr a6, uptr a7,
                                  uptr a8, uptr a9, uptr a10, uptr a11, uptr a12, uptr a13, uptr a14, uptr a15)
{
    u32 addr = trampoline_target;
    uptr a[16] = {a0, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15};
    return rt_c_to_guest(addr, a);
}

static LONG WINAPI on_guest_jump(EXCEPTION_POINTERS *e)
{
    EXCEPTION_RECORD *r = e->ExceptionRecord;
    uptr at = (uptr)r->ExceptionAddress;
    if (r->ExceptionCode == EXCEPTION_ACCESS_VIOLATION && r->NumberParameters >= 2 &&
        r->ExceptionInformation[0] == 8 && ((at >> 28) == 8 || (at >> 28) == 0xA)) {
        trampoline_target = (u32)at;
        e->ContextRecord->Rip = (uptr)guest_call_trampoline;
        return EXCEPTION_CONTINUE_EXECUTION;
    }
    /* While the game's stack is in use, Windows ends the program without calling on_crash: call it here
     * for faults in the program's own code (all DLLs are above 4 GB) */
    if (at >> 32 == 0 && (r->ExceptionCode & 0xF0000000u) == 0xC0000000u) {
        static int crashed;
        if (!crashed++)
            on_crash(e);
        TerminateProcess(GetCurrentProcess(), r->ExceptionCode);
    }
    return EXCEPTION_CONTINUE_SEARCH;
}

/* a crash (for example in hand-decompiled C): say where, then the call trace */
static LONG WINAPI on_crash(EXCEPTION_POINTERS *e)
{
    EXCEPTION_RECORD *r = e->ExceptionRecord;
    if (!getenv("CB2_HEADLESS")) /* playing: keep the report */
        freopen("crash_log.txt", "w", stderr);
    fprintf(stderr, "CRASH: exception %08lX at %p", r->ExceptionCode, r->ExceptionAddress);
    if (r->ExceptionCode == EXCEPTION_ACCESS_VIOLATION && r->NumberParameters >= 2)
        fprintf(stderr, " (%s %08lX)", r->ExceptionInformation[0] == 8 ? "execute" :
                r->ExceptionInformation[0] ? "write" : "read", (unsigned long)r->ExceptionInformation[1]);
    fprintf(stderr, "\n");
    rt_dump_trace();
    fflush(stderr);
    return EXCEPTION_EXECUTE_HANDLER;
}

int main(int argc, char **argv)
{
    SetUnhandledExceptionFilter(on_crash);
    AddVectoredExceptionHandler(1, on_guest_jump);
    map_memory();
    alloc_host_stack(); /* before disc_start: the file dialog loads many DLLs */
    extern int port_course_picked; /* platform.c: cb2pick.exe */
    if (argc > 2 && !strcmp(argv[1], "--course")) {
        port_course_picked = atoi(argv[2]);
        argc -= 2, argv += 2;
    }
    if (!disc_start(argc > 1 ? argv[1] : NULL))
        return 1;
    run_on_host_stack(game_main_thunk);
    return main_result;
}

void ovr_main(CPU *c); /* main() of src/game.c */

/* For state.c: main() of the game begins again, on empty stacks. What ran until now is left for good */
static void main_again(void)
{
    rt_cpu->r[29] = rt_cpu->r[30] = STACK_TOP;
    ovr_main(rt_cpu);
    exit(0);
}

void rt_start_again(void)
{
    static const uptr none[16];
    extern int rt_crit; /* hw.c */
    rt_crit = 0;
    rt_call_on_stack((void *)main_again, none, (u32)(uintptr_t)(host_stack + STACK - 64));
}

static int game_main(void)
{
    static CPU cpu;
    CPU *c = &cpu;
    rt_cpu = c;
    if (getenv("CB2_WATCH"))
        rt_watch = (u32)strtoul(getenv("CB2_WATCH"), NULL, 16) & 0x1FFFFC;
    if (getenv("CB2_VERBOSE"))
        rt_verbose = atoi(getenv("CB2_VERBOSE"));

    load_exe();
    void plat_init(void);
    plat_init();
    c->r[29] = c->r[30] = STACK_TOP;
    ovr_main(c);
    fprintf(stderr, "game returned from main\n");
    rt_dump_trace();
    return 0;
}
