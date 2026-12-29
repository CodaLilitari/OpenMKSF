/* OpenMKSF: Midway's process kernel on host fibers (docs/third-run.md has the guest code).
 *
 * The guest scheduler (0x800164C0) and its carry-on entry (0x80016538) switch stacks and jump
 * into the middle of functions, which one C function per guest function cannot follow. These
 * native versions keep the guest's bookkeeping exactly where it is — the process list, the
 * state word and the saved registers in each process structure, sleep (0x80016894) and the
 * create/kill helpers all stay guest code — and replace only the stack switch. The
 * May 1999 build's kernel (0x800151B0, carry-on 0x80015228) is the same code at other
 * addresses with its globals moved, so both builds share this file through a layout:
 *
 * - the dispatcher runs the guest's loop on the main fiber: for each process whose flags pass
 *   the mask at 0x800B4C08, a negative state starts it (registers from the structure, a0..a3
 *   from s0..s3, ra from s7) and a zero state resumes it (registers from the structure);
 * - each process runs on its own host fiber, so its chain of C calls stays where it stopped.
 *   Resuming restores the stack pointer and the registers as they were when the process
 *   yielded, not the ones in the structure, so sleep returns to its caller normally. They are
 *   kept here since sleep in C (port/process.c) has no registers to put into the structure;
 * - the carry-on entry, called at the end of sleep and of the two process-exit functions
 *   (0x80017394, 0x800173F0), yields to the dispatcher, which carries on from the next-process
 *   word at 0x800B4C18, exactly as the guest loop does;
 * - a process whose function returns would jump to its ra on hardware, which create
 *   (0x80016CBC) sets to the exit function 0x800173F0. Recompiled code returns instead, so the
 *   fiber's entry calls that exit function itself, and the process is disposed of by guest code;
 * - a process that is no longer in the list after a switch was killed, by itself or by another
 *   process: its fiber is destroyed. A structure handed out again shows a negative state, and
 *   starting it always takes a fresh fiber.
 */
#include <string.h>

#include "runtime.h"

/* The kernel's globals per build (retail: docs/third-run.md; p1999: read from its
 * generated dispatch at 0x800151B0 and carry-on at 0x80015228, whose instruction
 * layout matches the retail kernel's exactly, so a pc below written as a retail
 * address is shifted by the layout's dispatch base). */
typedef struct mksf_kernel_layout {
    uint32_t dispatch_pc;      /* the guest scheduler's entry; also the pc base */
    uint32_t carry_pc;         /* the guest carry-on entry */
    uint32_t list_head;        /* first process; the sentinel the current pointer starts at */
    uint32_t mask;             /* process flags must share a bit with this to run */
    uint32_t current;          /* the process running now */
    uint32_t stamp_yield;      /* the time stamp sleep and the exits leave for the carry-on */
    uint32_t next;             /* where the loop carries on after a process sleeps or dies */
    uint32_t saved_sp;         /* the scheduler's own stack pointer, for its exit */
    uint32_t stamp_dispatch;   /* the time stamp the scheduler's entry reads */
} mksf_kernel_layout;

static const mksf_kernel_layout us_layout = {
    0x800164C0u, 0x80016538u, 0x801044F0u, 0x800B4C08u, 0x800B4C0Cu,
    0x800B4C14u, 0x800B4C18u, 0x800B4C28u, 0x800B4D74u,
};
static const mksf_kernel_layout p1999_layout = {
    0x800151B0u, 0x80015228u, 0x800EF400u, 0x80095DC8u, 0x80095DCCu,
    0x80095DD4u, 0x80095DD8u, 0x80095DE8u, 0x80095F04u,
};

static const mksf_kernel_layout *K = &us_layout;
static uint32_t kpc(uint32_t retail_pc) { return K->dispatch_pc + (retail_pc - 0x800164C0u); }

enum {
    PROC_MAX = 128,                /* the guest allocator itself stops at 100 processes */
};

/* The process structure's fields the scheduler and sleep use. */
enum {
    P_NEXT = 0, P_ID = 8, P_STATE = 12, P_PC = 16, P_S0 = 20,
    P_FP = 52, P_GP = 56, P_SP = 60, P_STAMP = 64,
};

typedef struct proc_slot {
    uint32_t proc;                 /* the guest structure's address; 0 = free slot */
    psx_fiber *fiber;
    uint32_t yield_sp;             /* sp when the carry-on last yielded: where a resume goes back */
    uint32_t yield_kept[10];       /* and s0 to s7, gp and fp */
    uint32_t exit_to;              /* what ra (s7) named at the start: run when the entry returns */
    int finished;                  /* the fiber's entry returned */
} proc_slot;

static proc_slot proc_slots[PROC_MAX];
static proc_slot *running_slot;    /* the process on a fiber now, NULL in the dispatcher */
static psx_cpu *kernel_cpu;
static int dispatching;

static uint32_t rd(uint32_t address, uint32_t pc) { return psx_lw(kernel_cpu, address, pc); }
static void wr(uint32_t address, uint32_t value, uint32_t pc) { psx_sw(kernel_cpu, address, value, pc); }

static proc_slot *slot_for(uint32_t proc, int create) {
    proc_slot *free_slot = NULL;
    for (unsigned i = 0; i < PROC_MAX; i++) {
        if (proc_slots[i].proc == proc) return &proc_slots[i];
        if (!proc_slots[i].proc && !free_slot) free_slot = &proc_slots[i];
    }
    if (create && free_slot) {
        memset(free_slot, 0, sizeof *free_slot);
        free_slot->proc = proc;
        return free_slot;
    }
    return NULL;
}

static void slot_discard(proc_slot *slot) {
    if (slot->fiber) psx_fiber_destroy(slot->fiber);
    memset(slot, 0, sizeof *slot);
}

/* Is this structure still in the guest's process list? */
static int in_list(uint32_t proc) {
    uint32_t at = rd(K->list_head, kpc(0x8001652Cu));
    for (unsigned guard = 0; at && guard < 1000; guard++) {
        if (at == proc) return 1;
        at = rd(at + P_NEXT, kpc(0x800165C0u));
    }
    return 0;
}

/* Fibers of processes the guest has unlinked (killed, its own exit included) are of no use. */
static void sweep_dead(void) {
    for (unsigned i = 0; i < PROC_MAX; i++)
        if (proc_slots[i].proc && &proc_slots[i] != running_slot && !in_list(proc_slots[i].proc))
            slot_discard(&proc_slots[i]);
}

static void proc_fiber_entry(void *arg) {
    proc_slot *slot = arg;
    psx_cpu *c = kernel_cpu;
    uint32_t pc = rd(slot->proc + P_PC, kpc(0x8001661Cu));
    slot->exit_to = c->r[31];    /* the dispatcher loaded ra from s7 before the switch */
    psx_call(c, pc, kpc(0x8001661Cu));
    if (slot->exit_to) psx_call(c, slot->exit_to, 0);   /* jr ra, which recompiled code returns from */
    slot->finished = 1;
}

/* The registers that a function gives back as it found them */
static void keep_registers(const psx_cpu *c, proc_slot *slot) {
    memcpy(slot->yield_kept, &c->r[16], 8 * sizeof(uint32_t));
    slot->yield_kept[8] = c->r[28];
    slot->yield_kept[9] = c->r[30];
}

static void give_back_registers(psx_cpu *c, const proc_slot *slot) {
    memcpy(&c->r[16], slot->yield_kept, 8 * sizeof(uint32_t));
    c->r[28] = slot->yield_kept[8];
    c->r[30] = slot->yield_kept[9];
}

/* Load the registers a new process gets (0x8001657C), except sp. */
static void load_registers(psx_cpu *c, uint32_t proc) {
    c->r[30] = rd(proc + P_FP, kpc(0x8001658Cu));
    c->r[28] = rd(proc + P_GP, kpc(0x80016590u));
    for (unsigned i = 0; i < 8; i++) c->r[16 + i] = rd(proc + P_S0 + 4 * i, kpc(0x80016594u));
}

static void run_one(psx_cpu *c, uint32_t proc, int32_t state, uint32_t stamp) {
    wr(K->current, proc, kpc(0x80016580u));
    wr(proc + P_STAMP, stamp, kpc(0x800165B4u));
    proc_slot *slot = slot_for(proc, 1);
    if (!slot) psx_stop(PSX_STOP_ERROR, kpc(0x800165B8u), "more than %d guest processes with fibers", PROC_MAX);
    if (state < 0) {
        psx_trace_event(kpc(0x8001661Cu), "process %08x (id %d) starts at %08x", proc,
                        (int32_t)rd(proc + P_ID, kpc(0x80016554u)), rd(proc + P_PC, kpc(0x80016584u)));
        /* A start always takes a fresh fiber: a structure handed out again is a new process. */
        if (slot->fiber) slot_discard(slot);
        slot->proc = proc;
        slot->fiber = psx_fiber_create(proc_fiber_entry, slot);
        c->r[29] = rd(proc + P_SP, kpc(0x80016588u));
        load_registers(c, proc);
        c->r[4] = c->r[16];      /* a0..a3 from s0..s3, ra from s7, as at 0x80016608 */
        c->r[5] = c->r[17];
        c->r[6] = c->r[18];
        c->r[7] = c->r[19];
        c->r[31] = c->r[23];
    } else {
        psx_trace_event(kpc(0x800165B8u), "process %08x (id %d) resumes at %08x", proc,
                        (int32_t)rd(proc + P_ID, kpc(0x80016554u)), rd(proc + P_PC, kpc(0x80016584u)));
        if (!slot->fiber)
            psx_stop(PSX_STOP_ERROR, kpc(0x800165B8u),
                     "process at %08x is runnable (resume pc %08x) but has no host stack", proc,
                     rd(proc + P_PC, kpc(0x80016584u)));
        c->r[29] = slot->yield_sp;   /* back inside sleep, whose epilogue returns it to its caller */
        give_back_registers(c, slot);
        c->r[4] = proc;              /* a0 held the process in the guest loop */
    }
    running_slot = slot;
    psx_fiber_switch(slot->fiber);
    running_slot = NULL;
}

/* The guest loop, shared by the dispatcher and (through its continuation word) the carry-on. */
static void run_list(psx_cpu *c, uint32_t proc, uint32_t stamp) {
    uint32_t mask = rd(K->mask, kpc(0x8001654Cu));
    while (proc) {
        uint32_t next_before = rd(proc + P_NEXT, kpc(0x800165C0u));
        int32_t state = (int32_t)rd(proc + P_STATE, kpc(0x80016558u));
        psx_trace_event(kpc(0x80016550u), "kernel: process %08x id %d state %d next %08x", proc,
                        (int32_t)rd(proc + P_ID, kpc(0x80016554u)), (int)state, next_before);
        if ((rd(proc + P_ID, kpc(0x80016554u)) & mask) == 0 || state > 0) { proc = next_before; continue; }
        run_one(c, proc, state, stamp);
        sweep_dead();
        proc_slot *slot = slot_for(proc, 0);
        if (slot && slot->finished) {
            slot_discard(slot);
            proc = next_before;          /* it ended without setting the continuation word */
        } else {
            proc = rd(K->next, kpc(0x80016544u));
        }
        stamp = rd(K->stamp_yield, kpc(0x8001653Cu));   /* the carry-on stamps from sleep's word */
    }
}

static void dispatch(psx_cpu *c, const mksf_kernel_layout *layout) {
    K = layout;
    if (dispatching)
        psx_stop(PSX_STOP_ERROR, K->dispatch_pc, "the process scheduler was called from inside itself");
    dispatching = 1;
    kernel_cpu = c;
    c->cycles += 50;                 /* the guest entry's own block cost */
    /* The caller's registers go on its guest stack, as at 0x800164C0, and come back at the end. */
    uint32_t saved[11];
    for (unsigned i = 0; i < 11; i++) {
        static const unsigned order[11] = {16, 17, 18, 19, 20, 21, 22, 23, 30, 28, 31};
        saved[i] = c->r[order[i]];
        c->r[29] -= 4;
        psx_sw(c, c->r[29], saved[i], kpc(0x800164C4u));
    }
    uint32_t caller_sp = c->r[29] + 44;
    uint32_t stamp = rd(K->stamp_dispatch, kpc(0x8001651Cu));
    wr(K->saved_sp, c->r[29], kpc(0x80016524u));
    run_list(c, rd(K->list_head, kpc(0x8001652Cu)), stamp);
    /* The exit at 0x80016624: the caller's registers and stack back, the current process reset. */
    wr(K->current, rd(K->list_head, kpc(0x80016654u)), kpc(0x80016684u));
    for (unsigned i = 0; i < 11; i++) {
        static const unsigned order[11] = {16, 17, 18, 19, 20, 21, 22, 23, 30, 28, 31};
        c->r[order[i]] = saved[i];
    }
    c->r[29] = caller_sp;
    dispatching = 0;
}

void mksf_process_dispatch(psx_cpu *c) { dispatch(c, &us_layout); }
void mksf_p1999_process_dispatch(psx_cpu *c) { dispatch(c, &p1999_layout); }

static void carry_on(psx_cpu *c, const mksf_kernel_layout *layout) {
    K = layout;
    if (!dispatching || psx_fiber_current() == psx_fiber_main() || !running_slot)
        psx_stop(PSX_STOP_ERROR, K->carry_pc, "the process carry-on was reached outside a process");
    kernel_cpu = c;
    c->cycles += 18;
    psx_trace_event(K->carry_pc, "process %08x yields", running_slot->proc);
    running_slot->yield_sp = c->r[29];
    keep_registers(c, running_slot);
    psx_fiber_switch(psx_fiber_main());
    /* Resumed by the dispatcher with yield_sp and the saved registers back in place: return
     * into sleep (or the exit function), which finishes the guest's own bookkeeping. */
}

void mksf_process_carry_on(psx_cpu *c) { carry_on(c, &us_layout); }
void mksf_p1999_process_carry_on(psx_cpu *c) { carry_on(c, &p1999_layout); }

void mksf_process_kernel_reset(void) {
    for (unsigned i = 0; i < PROC_MAX; i++)
        if (proc_slots[i].proc) slot_discard(&proc_slots[i]);
    running_slot = NULL;
    dispatching = 0;
}
