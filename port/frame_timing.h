/* What the makers of the game looked at: how long the parts of a frame take, and lists of everything there is. All of it is
 * measured, but what showed it is empty now.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKSF_FRAME_TIMING_H
#define MKSF_FRAME_TIMING_H

#include "game.h"

/* ---- times ----------------------------------------------------------------------------------------------------------------------------- */

/* In lines of the picture: when a part began, and once it is over how long it took. Nobody reads that. */
DATA(800b4d74, int32_t g_time_of_processes)             /* the start is also that of the first process */
DATA(800b4d88, int32_t g_time_of_animations)
DATA(800b4d84, int32_t g_time_of_sounds)
DATA(800b4d54, int32_t g_time_of_drawing)
DATA(800b4d5c, int32_t g_gpu_began)
DATA(800b4d80, int32_t g_time_of_gpu)
DATA(800b4d68, uint32_t g_packets_made)                 /* for this picture */
DATA(80106c68, int32_t g_pictures_then[30])             /* how many pictures there had been in each of the last 30 frames */
DATA(800b4d78, int32_t g_pictures_then_next)
DATA(800b4d50, int32_t g_pictures_a_second)
DATA(800b4d58, int32_t g_timing_page)                   /* what would show, 0 to 5 */
DATA(800b4d7c, int32_t g_timing_has_page_1)             /* only ever 0 */
DATA(800b4d70, int32_t g_timing_unused)                 /* only ever set to 1 */
DATA(80106ab8, int32_t g_timing_unused_2[8])            /* and these to 0 */

/* 8001c018 */ void timing_reset(void);
/* 8001c088 */ void timing_processes_begin(void);       /* sets g_processes_run too */
/* 8001c0b0 */ void timing_processes_end(void);
/* 8001c0e0 */ void timing_animations_begin(void);
/* 8001c100 */ void timing_animations_end(void);
/* 8001c1f0 */ void timing_sounds_begin(void);
/* 8001c210 */ void timing_sounds_end(void);
/* 8001c12c */ void timing_drawing_begin(void);
/* 8001c14c */ void timing_drawing_end(void);
/* 8001c1a4 */ void timing_gpu_begin(void);
/* 8001c1c4 */ void timing_gpu_end(void);
/* 8001c23c */ void timing_count_pictures(void);
/* 8001c288 */ void timing_page_next(void);
/* 8001c2d4 */ void timing_show(void);                  /* empty */

/* ---- lists -------------------------------------------------------------------------------------------------------------------------------- */

struct block_group { int16_t first, count; };           /* blocks of the heap of the same size, asked for at the same place */
DATA(80106ad8, struct block_group g_block_groups[100])

/* Nothing calls these but each other. What would write a line is empty. */
/* 8001c428 */ void processes_print(void);
/* 8001c474 */ void process_print(const struct process *process);                       /* empty. A process that broke its guard gets here too. */
/* 8001c47c */ void objects_print(void);
/* 8001c4c0 */ void object_print(const struct object *object);                          /* empty */
/* 8001c4d0 */ void object_print_with_parts(const struct object *object);
/* 8001c51c */ void part_print_with_parts(const struct part *part, int32_t depth);
/* 8001c57c */ void part_print(const struct part *part, int32_t room);                  /* empty. It got 8 less the depth. */
/* 8001c594 */ void blocks_print(void);
/* 8001c58c */ void block_group_print(int32_t first, int32_t count);                    /* empty */
/* 8001c46c */ void debug_empty_1(void);
/* 8001c4c8 */ void debug_empty_2(void);
/* 8001c584 */ void debug_empty_3(void);
/* 8001c6b0 */ void debug_empty_4(void);
/* 8001c6b8 */ void debug_empty_5(void);
/* 8001ca08 */ void debug_empty_6(void);

/* ---- where the player is -------------------------------------------------------------------------------------------------------------------- */

enum { POSITION_TEXT_OBJECT = 0x140008 };

/* 8001c9c0 */ void position_text_add(void);            /* nothing calls it */
/* 8001c700 */ void position_text_draw(struct object *object);
/* 8001c6c0 */ void hexadecimal_text(char *text, int32_t number);                       /* " 0x1f", or " -0x1f" */

#endif
