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
DATA(800b441c, REF(struct process) g_free_processes_124)                        /* those that ended, by the size of their stack */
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

/* Something is wrong: starts the console again. Every caller gives a number, and nobody looks at it, so the pseudo-code does not
 * show it. In the order of the game's code they are: texture_find 1, palette_load 57005, texture_films_process 2,
 * heap_allocate 30 (too many) and 31 (no room), heap_free 32 and 33, process_check_asleep 9 to 11, process_check_end 12, 13,
 * process_check_returned 14, 15, animations_reset 12312, motion_bank_load 3, camera_areas_find 0, sequence_file_load 57005,
 * permanent_sequences_load and sequences_of 38, numbered_model 34, enemy_posts_process 3,
 * post_fill 1110, enemy_order_go_on 16, enemy_come_out 1110, inventory_object_new 27, status_object_add 28, thing_object_new 21,
 * sky_object_new 22, item_object_new 23, body_object_new 24, 25, text_object_new 26, pose_between_motions 41, 42,
 * character_animate 36, the three ways a character goes 300, character_push_out_of_walls 32121, sight_new 222, enemy_process 301,
 * calm_follows_orders 166, behavior_run 40, limbs_locate_as_process 45, spots_find 44, body_draw_near and body_draw_far 134,
 * prompt_begin 29, mind_reset 545, way_search_process 43, patrol_die 160. */
/* 8001c408 */ void fault(int32_t number);

/* Checks that find a mistake while the game is made */
/* 8001c2dc */ void process_check_asleep(void);
/* 8001c350 */ void process_check_end(void);
/* 8001c3a4 */ void process_check_returned(void);

GONE(800166a0, "gives the gp register for a new process")
GONE(800166ac, "gives the fp register for a new process")
GONE(800166b8, "gives the stack pointer of a process that goes to sleep")
GONE(800166cc, "gives the address at which a process goes on after its sleep")
GONE(800166e4, "keeps the registers of a process that goes to sleep")

#endif
