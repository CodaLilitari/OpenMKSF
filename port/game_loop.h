/* From the start of the program to the title and into a level, and the loop that goes on all the while.
 *
 * The loop makes a turn for every sixtieth of a second: a tick. In every other one, 30 times a second, the game goes on by a
 * frame: the processes get their turns, everything animated moves, and a picture is drawn, unless the game is late.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKSF_GAME_LOOP_H
#define MKSF_GAME_LOOP_H

#include "game.h"

/* ---- time -------------------------------------------------------------------------------------------------------------------- */

DATA(800b4b7c, int32_t g_ticks)                         /* turns of the loop so far */
DATA(800b4bb0, int32_t g_frames)                        /* and frames of the game */
DATA(800b4be4, int32_t g_vblanks)                       /* where the clock is, in ticks. It waits when the game is 7 behind. */
DATA(800b4bec, int32_t g_vblanks_lost)                  /* how many it has waited for */
DATA(800b4bac, int32_t g_vblanks_this_tick)
DATA(800b4b9c, int32_t g_most_vblanks)                  /* the most that there ever were in one */

/* 80014248 */ void clock_reset(void);

/* ---- what the game is at ----------------------------------------------------------------------------------------------------- */

enum {                                                  /* g_game_state */
    GAME_TITLE = 0,
    GAME_PLAY = 2,
    GAME_MENU = 3,                                      /* items, kombos and messages, with Select */
    GAME_MOVIE = 4,
    GAME_STOPPED = 100,                                 /* no picture, no controller. Only game_stop does that. */
    GAME_LEAVES = 101                                   /* the next tick goes where g_goes_to says */
};
enum {                                                  /* g_goes_to */
    TO_TITLE = 1,
    TO_NEXT_LEVEL = 2,                                  /* whichever the level's number is now */
    TO_SAME_LEVEL = 3,                                  /* from its beginning */
    TO_CHECKPOINT = 4                                   /* a life is gone */
};

DATA(800b4cfc, int32_t g_game_state)
DATA(800b4b90, int32_t g_goes_to)
DATA(800b5478, int32_t g_from_checkpoint)               /* the level begins at one */
DATA(800b4458, uint8_t g_title_shown)                   /* 0 as the console is switched on, 1 while the first movies play, then 2 */
DATA(800b4459, uint8_t g_title_without_movie)           /* once */

/* 80014144 */ void game_main(void);                    /* what the start-up code calls. It does not return. */
/* 80014ad4 */ void disc_start(void);
/* 800145b4 */ void game_tick(void);
/* 80018a60 */ void title_begin(void);
/* 80018bfc */ void level_begin(void);                  /* the one whose number is set, instead of what there is now */
/* 8001a510 */ void level_end(void);                    /* frees all that belongs to a level */
/* 8001a4e0 */ void level_end_as_process(void);
/* 80018d5c */ void level_object_add(void);             /* the object that draws the level itself */
/* 80018c60 */ int32_t disc_files_largest(const ref *names, int32_t count);     /* how many bytes the largest of them has */

enum { LEVEL_OBJECT = 0x140002 };

/* Nothing calls these. */
/* 80018d38 */ void game_stop(void);
/* 80018d08 */ void game_stop_as_process(void);
/* 80018ce8 */ void unused_process_1(void);             /* it ends at once */
/* 80018da4 */ void unused_process_2(void);             /* so does this one */

/* ---- button codes ------------------------------------------------------------------------------------------------------------ */

DATA(80104e48, uint32_t g_last_presses[8])              /* the last eight presses, the oldest first */
DATA(800b489f, uint8_t g_movies_asked_for)              /* by its code: all movies in a row */
DATA(800b48a0, uint8_t g_cheats_asked_for)
DATA(800b4ab8, uint8_t g_cheats_on)

/* 800143bc */ void button_codes_check(void);

/* ---- the lists that every frame goes through ----------------------------------------------------------------------------------- */

DATA(800b4c28, ref g_dispatcher_stack)                  /* the stack pointer of processes_run */

/* 800164c0 */ void processes_run(void);                /* native: lets each one that is awake run until it sleeps (src/process_kernel.c) */
/* 8001aa8c */ void objects_reset(void);                /* there are none, and the camera is back at the origin */
/* 8001b364 */ void part_put_above(struct part *part, struct part *above);      /* `above` takes the place of the part, which hangs on it from then on */
/* 8001ca10 */ void animations_reset(void);
/* 8001ca68 */ void animations_run(void);

#endif
