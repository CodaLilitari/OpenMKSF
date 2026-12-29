/* Processes: functions that take turns.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKSF_PROCESS_H
#define MKSF_PROCESS_H

#include "game.h"

DATA(801044f0, REF(struct process) g_processes)         /* the first one. The place itself stands for "nobody" in g_running. */
DATA(801044f4, ref g_before_processes)                  /* 0 */
DATA(800b4c08, int32_t g_running_ids)                   /* only processes whose id has one of these bits run */
DATA(800b4c0c, REF(struct process) g_running)           /* the one that has the CPU */
DATA(800b4c10, ref g_small_stack)                       /* where a process's own stack was */
DATA(800b4c14, uint32_t g_gave_up_at)                   /* when the last one went to sleep */
DATA(800b4c18, REF(struct process) g_next_process)
DATA(800b4c1c, int32_t g_most_processes)
DATA(800b4c20, ref g_big_stack)
DATA(800b4c24, int32_t g_process_count)
DATA(800b4d60, int32_t g_processes_run)                 /* it is their part of the frame */
DATA(800b441c, REF(struct process) g_free_processes_124)    /* those that ended, by the size of their stack */
DATA(800b4420, REF(struct process) g_free_processes_248)
DATA(800b4424, REF(struct process) g_free_processes_500)
DATA(800b442c, int32_t g_made_62)                       /* how many of each size were ever made */
DATA(800b4430, int32_t g_made_124)
DATA(800b4434, int32_t g_made_248)
DATA(800b4438, int32_t g_made_500)
DATA(800b443c, int32_t g_made_1000)
DATA(800b4440, int32_t g_made_2000)

enum { MOST_PROCESSES = 100 };

/* 80016844 */ void processes_reset(void);
/* 80016894 */ void process_sleep(int32_t frames);
/* 80016948 */ void process_sleep_sixteenths(int32_t sixteenths, int32_t *left);
/* 8001699c */ void processes_end(int32_t id);
/* 80016a10 */ void processes_end_masked(int32_t id, int32_t mask);
/* 80016a98 */ void processes_end_all(void);
/* 80016b04 */ void process_to_pool(REF(struct process) *pool, struct process *process);
/* 80016b5c */ void process_free(struct process *process);
/* 80016c08 */ void process_start(int32_t id, ref entry, int32_t stack_words);  // stack_words: 0 to 4000
/* 80016cbc */ struct process *process_start_with(int32_t id, ref entry, int32_t stack_words, uint32_t a, uint32_t b, uint32_t c, uint32_t d);  // stack_words: 0 to 4000
/* 80016d9c */ void process_start_last(int32_t id, ref entry, int32_t stack_words, uint32_t a, uint32_t b, uint32_t c, uint32_t d);  // stack_words: 0 to 4000
/* 80016e7c */ void process_restart(int32_t id, ref entry, int32_t stack_words);  // stack_words: 0 to 4000
/* 80016ec8 */ struct process *process_restart_with(int32_t id, ref entry, int32_t stack_words, uint32_t a, uint32_t b, uint32_t c, uint32_t d);  // stack_words: 0 to 4000
/* 80016f54 */ void process_start_once(int32_t id, ref entry, int32_t stack_words);  // stack_words: 0 to 4000
/* 80016fa8 */ void process_start_once_with(int32_t id, ref entry, int32_t stack_words, uint32_t a, uint32_t b, uint32_t c, uint32_t d);  // stack_words: 0 to 4000
/* 80017024 */ void process_pools_reset(void);
/* 80017050 */ void process_pools_free(void);
/* 800170f4 */ struct process *process_from_pool(REF(struct process) *pool, int32_t stack_words);  // stack_words: 0 to 4000
/* 800171e0 */ struct process *process_new(int32_t stack_words);  // stack_words: 0 to 4000
/* 80017344 */ struct process *process_find(int32_t id);
/* 80017394 */ void process_end(void);
/* 800173f0 */ void process_returned(void);
/* 8001744c */ void processes_run_only(int32_t ids);
/* 80017458 */ int32_t processes_running_ids(void);
/* 80017464 */ void processes_tick(void);
/* 80016538 */ void process_carry_on(void);                 /* native: lets the next one run (src/process_kernel.c) */
/* 80016720 */ void stack_big(void);
/* 80016738 */ void stack_small(void);

/* Checks that find a mistake while the game is made. */
/* 8001c408 */ void fault(void);                         /* something is wrong: starts the console again */
/* 8001c2dc */ void process_check_asleep(void);
/* 8001c350 */ void process_check_end(void);
/* 8001c3a4 */ void process_check_returned(void);

GONE(800166a0, "gives the gp register for a new process")
GONE(800166ac, "gives the fp register for a new process")
GONE(800166b8, "gives the stack pointer of a process that goes to sleep")
GONE(800166cc, "gives the address at which a process goes on after its sleep")
GONE(800166e4, "keeps the registers of a process that goes to sleep")

#endif
