/* Processes: functions that take turns.
 *
 * Each has a stack of its own and runs until it goes to sleep for some frames, or ends. Then the next one on the list gets
 * its turn, and when all have had theirs the frame goes on. src/process_kernel.c lets them run, each on a fiber: that keeps
 * the place where a process sleeps, so its registers are not saved here as the original does.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "process.h"

#include "heap.h"
#include "library.h"
#include "lists.h"

#define NOBODY ADDRESS(&g_processes)

static struct process *running(void) { return AT(struct process, g_running); }

void processes_reset(void) {
    g_before_processes = 0;
    g_processes = 0;
    g_running = NOBODY;
    g_most_processes = 0;
    g_process_count = 0;
    processes_run_only(-1);
    g_big_stack = 0x80104C98u;
    process_pools_reset();
}

/* ---- taking turns ----------------------------------------------------------------------------------------------------- */

/* Lets the others run. It comes back when that many frames have begun. */
void process_sleep(int32_t frames) {
    struct process *me = running();
    me->sleeps = frames;
    process_check_asleep();
    g_next_process = me->next;
    g_gave_up_at = VSync(1);
    if (g_gave_up_at > me->began) me->took = (g_gave_up_at - me->began) & 0x7FFF;
    if (me->took > me->longest) me->longest = me->took;
    process_carry_on();
}

/* The same in sixteenths of a frame. What is left of a frame is kept for the next time. */
void process_sleep_sixteenths(int32_t sixteenths, int32_t *left) {
    int32_t time = sixteenths + *left;
    if (time & ~15) {
        process_sleep(time >> 4);
        time &= 15;
    }
    *left = time;
}

/* As a frame begins: those that sleep are a frame nearer to their turn. */
void processes_tick(void) {
    for (ref at = g_processes; at; at = AT(struct process, at)->next) {
        struct process *process = AT(struct process, at);
        if (process->id & g_running_ids && process->sleeps) process->sleeps--;
    }
}

void processes_run_only(int32_t ids) { g_running_ids = ids; }
int32_t processes_running_ids(void) { return g_running_ids; }

/* ---- the end of a process ------------------------------------------------------------------------------------------------- */

static void end(void) {
    g_next_process = running()->next;
    stack_big();
    process_free(running());
    g_gave_up_at = VSync(1);
    process_carry_on();
}

/* A process ends itself. */
void process_end(void) {
    process_check_end();
    end();
}

/* The function that it began with has returned. */
void process_returned(void) {
    process_check_returned();
    end();
}

/* Ends all others with an id. */
void processes_end(int32_t id) {
    for (ref at = g_processes, next; at; at = next) {
        next = AT(struct process, at)->next;
        if (AT(struct process, at)->id == id && at != g_running) process_free(AT(struct process, at));
    }
}

void processes_end_masked(int32_t id, int32_t mask) {
    for (ref at = g_processes, next; at; at = next) {
        next = AT(struct process, at)->next;
        if ((AT(struct process, at)->id & mask) == (id & mask) && at != g_running) process_free(AT(struct process, at));
    }
}

/* All others but the few that belong to no level */
void processes_end_all(void) {
    enum { FIRST_OF_A_LEVEL = 16 };
    for (ref at = g_processes, next; at; at = next) {
        next = AT(struct process, at)->next;
        if (AT(struct process, at)->id >= FIRST_OF_A_LEVEL && at != g_running) process_free(AT(struct process, at));
    }
}

struct process *process_find(int32_t id) {
    for (ref at = g_processes; at; at = AT(struct process, at)->next)
        if (AT(struct process, at)->id == id && at != g_running) return AT(struct process, at);
    return NULL;
}

/* ---- new processes ------------------------------------------------------------------------------------------------------------ */

static struct process *begin(int32_t id, ref entry, int32_t stack_words) {
    struct process *process = process_new(stack_words);
    if (!process) return NULL;
    process->id = id;
    process->entry = entry;
    process->sleeps = -1;
    return process;
}

static void prepare(struct process *process, int32_t stack_words) {
    process->after = FUNCTION(process_returned);
    process->stack = ADDRESS(process) + 4 * (uint32_t)stack_words + offsetof(struct process, longest) - 8;
    process->guard = PROCESS_GUARD;
    process->global_pointer = port_cpu->r[28];              /* for what is still recompiled */
    process->frame_pointer = port_cpu->r[30];
}

/* It gets its first turn right after the one that starts it, in the same frame. */
void process_start(int32_t id, ref entry, int32_t stack_words) {
    struct process *process = begin(id, entry, stack_words);
    if (!process) return;
    list_insert(process, running());
    prepare(process, stack_words);
    process->longest = 0;
}

static struct process *start_with(int32_t id, ref entry, int32_t stack_words, const uint32_t arguments[4], int last) {
    struct process *process = begin(id, entry, stack_words);
    if (!process) return NULL;
    if (last) list_append(process, running());
    else list_insert(process, running());
    prepare(process, stack_words);
    for (int i = 0; i < 4; i++) process->arguments[i] = arguments[i];
    return process;
}

struct process *process_start_with(int32_t id, ref entry, int32_t stack_words, uint32_t a, uint32_t b, uint32_t c, uint32_t d) {
    return start_with(id, entry, stack_words, (const uint32_t[4]){a, b, c, d}, 0);
}

/* The same, but it gets its turn after all others. Nothing calls it. */
void process_start_last(int32_t id, ref entry, int32_t stack_words, uint32_t a, uint32_t b, uint32_t c, uint32_t d) {
    start_with(id, entry, stack_words, (const uint32_t[4]){a, b, c, d}, 1);
}

/* In place of those with the same id */
void process_restart(int32_t id, ref entry, int32_t stack_words) {
    processes_end(id);
    process_start(id, entry, stack_words);
}

struct process *process_restart_with(int32_t id, ref entry, int32_t stack_words, uint32_t a, uint32_t b, uint32_t c, uint32_t d) {
    processes_end(id);
    return process_start_with(id, entry, stack_words, a, b, c, d);
}

/* Unless there is one with the same id */
void process_start_once(int32_t id, ref entry, int32_t stack_words) {
    if (!process_find(id)) process_start(id, entry, stack_words);
}

void process_start_once_with(int32_t id, ref entry, int32_t stack_words, uint32_t a, uint32_t b, uint32_t c, uint32_t d) {
    if (!process_find(id)) process_start_with(id, entry, stack_words, a, b, c, d);
}

/* ---- their memory ----------------------------------------------------------------------------------------------------------------- */

/* Most processes have a stack of one of a few sizes. Those of three of them are kept for the next one when they end. */
static REF(struct process) *pool_for(int32_t stack_words) {
    switch (stack_words) {
    case 124: return &g_free_processes_124;
    case 248: return &g_free_processes_248;
    case 500: return &g_free_processes_500;
    default: return NULL;
    }
}

static int32_t bytes_for(int32_t stack_words) { return (int32_t)offsetof(struct process, longest) + 4 * stack_words; }

void process_pools_reset(void) {
    g_made_62 = g_made_124 = g_made_248 = g_made_500 = g_made_1000 = g_made_2000 = 0;
    g_free_processes_124 = g_free_processes_248 = g_free_processes_500 = 0;
}

static void pool_free(REF(struct process) *pool) {
    while (*pool) {
        struct process *process = AT(struct process, *pool);
        ref next = process->next;
        heap_free(process);
        *pool = next;
    }
}

void process_pools_free(void) {
    pool_free(&g_free_processes_124);
    pool_free(&g_free_processes_248);
    pool_free(&g_free_processes_500);
}

struct process *process_from_pool(REF(struct process) *pool, int32_t stack_words) {
    struct process *process = AT(struct process, *pool);
    if (process) {
        *pool = process->next;
        if (process->next) AT(struct process, process->next)->previous = 0;
        return process;
    }
    process = heap_allocate(bytes_for(stack_words));
    if (stack_words == 124) g_made_124++;
    else if (stack_words == 248) g_made_248++;
    else if (stack_words == 500) g_made_500++;
    return process;
}

void process_to_pool(REF(struct process) *pool, struct process *process) {
    if (*pool) {
        list_insert(process, AT(struct process, *pool));
    } else {
        process->next = process->previous = 0;
        *pool = ADDRESS(process);
    }
}

struct process *process_new(int32_t stack_words) {
    if (g_process_count >= MOST_PROCESSES) return NULL;
    REF(struct process) *pool = pool_for(stack_words);
    struct process *process;
    if (pool) {
        process = process_from_pool(pool, stack_words);
    } else {
        if (stack_words == 62) g_made_62++;
        else if (stack_words == 1000) g_made_1000++;
        else if (stack_words == 2000) g_made_2000++;
        process = heap_allocate(bytes_for(stack_words));
    }
    if (process) {
        process->stack_words = stack_words;
        g_process_count++;
    }
    if (g_process_count > g_most_processes) g_most_processes = g_process_count;
    return process;
}

void process_free(struct process *process) {
    REF(struct process) *pool = pool_for(process->stack_words);
    list_remove(process);
    if (pool) process_to_pool(pool, process);
    else heap_free(process);
    g_process_count--;
}

/* ---- stacks ------------------------------------------------------------------------------------------------------------------------- */

/* A process with a small stack takes another one for a while. That is only of use to what is still recompiled. */
void stack_big(void) {
    g_small_stack = port_cpu->r[29];
    port_cpu->r[29] = g_big_stack;
}

void stack_small(void) { port_cpu->r[29] = g_small_stack; }

/* ---- checks --------------------------------------------------------------------------------------------------------------------------------- */

void fault(int32_t number) {
    (void)number;
    WarmBoot();
}

static void check_running(int32_t number) {
    if (!g_processes_run) fault(number);
    if (running()->guard != PROCESS_GUARD) fault(number + 1);
}

void process_check_asleep(void) {
    check_running(9);
    if (!heap_block_whole((const uint32_t *)running())) fault(11);
}

void process_check_end(void) { check_running(12); }

void process_check_returned(void) {
    if (g_processes_run) bios_rand();
    check_running(14);
}
