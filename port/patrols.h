/* What enemies do as long as they have not noticed the player: they follow orders.
 *
 * A level has a script for each of them (level.orders). It is made of commands of two halfwords, the number of the command and an
 * argument, and what else a command needs behind them. His note (character.enemy) has the place of the next one, `order`, and a
 * `count`, which is all it can count with. An enemy who is there as a character takes a command when he has nothing else to do: his
 * behavior is BEHAVIOR_ORDERS then (behaviors.h). The functions here carry them out. (enemy_posts.h has a second set, for those who
 * are not there.)
 *
 * Commands can also call functions, with the enemy and numbers from the script. Most levels only use two, to turn him around and to
 * have him take a pose. In the offices some have fires and smoke beside them.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKSF_PATROLS_H
#define MKSF_PATROLS_H

#include "enemy_posts.h"
#include "game.h"
#include "library.h"

/* ---- commands ---------------------------------------------------------------------------------------------------------- */

enum {                                                  /* What the levels use of these: 1, 2, 4, 5, 8, 9, 17 and 18 */
    ORDER_DIE, ORDER_COUNT_0, ORDER_STAND, ORDER_COUNT_RANDOM, ORDER_WAIT, ORDER_WALK_TO_CELL, ORDER_WALK_TO_XZ, ORDER_COUNT_CELL,
    ORDER_CALL, ORDER_JUMP, ORDER_JUMP_PLUS, ORDER_JUMP_IF, ORDER_JUMP_IF_NOT, ORDER_JUMP_IF_LESS, ORDER_JUMP_IF_MORE,
    ORDER_JUMP_IF_NOT_MORE, ORDER_JUMP_IF_NOT_LESS, ORDER_WALK_TO, ORDER_CALL_3, ORDER_CALL_6, ORDER_COMMANDS
};
DATA(800abe00, ref g_patrol_commands[20])               /* the functions, in this order */
DATA(800b4852, int16_t g_patrol_command_now)            /* the number of the last one; nothing reads it */

/* They are called with the character, the argument and the command, by calm_follows_orders. g_script leads to what is behind the two
 * halfwords. Nobody looks at what they give back. */
/* 80076d7c */ void patrol_die(struct character *character);                    /* no level has it: it ends the program first */
/* 80076db8 */ void patrol_count_0(struct character *character);
/* 80076dd8 */ void patrol_stand(struct character *character);
/* 80076e00 */ void patrol_count_random(struct character *character, int16_t below);
/* 80076e4c */ void patrol_wait(struct character *character, int16_t frames);   /* 0 and below: as long as the count says */
/* 80076ea0 */ void patrol_walk_to_cell(struct character *character, uint8_t storey);  /* two halfwords: row and column */  // storey: 0 to 2
/* 80076fa4 */ void patrol_walk_to_xz(struct character *character, uint8_t storey);  /* two halfwords: z and x */  // storey: 0 to 2
/* 8007733c */ void patrol_walk_to(struct character *character, int16_t storey);  /* three words: x, y, z */  // storey: 0 to 2
/* 80077090 */ void patrol_count_cell(struct character *character, uint16_t storey);  /* two halfwords: column and row. The count is 1 if that cell is free. */  // storey: 0 to 2
/* 80077108 */ void patrol_call(struct character *character, int16_t argument); /* a word: the function. It gets the character and the argument. */
/* 80077428 */ void patrol_call_3(struct character *character, int16_t argument);  /* the function gets character.enemy, the argument and three words more */
/* 800774a4 */ void patrol_call_6(struct character *character, int16_t argument);  /* or six */
/* 8007714c */ void patrol_jump(struct character *character);                   /* a word: where to, for all jumps */
/* 80077170 */ void patrol_jump_plus(struct character *character, int16_t bytes);
/* 800771ac */ void patrol_jump_if(struct character *character, int16_t count);
/* 800771ec */ void patrol_jump_if_not(struct character *character, int16_t count);
/* 8007722c */ void patrol_jump_if_less(struct character *character, int16_t count);
/* 80077270 */ void patrol_jump_if_more(struct character *character, int16_t count);
/* 800772b4 */ void patrol_jump_if_not_more(struct character *character, int16_t count);
/* 800772f8 */ void patrol_jump_if_not_less(struct character *character, int16_t count);

/* ---- what ORDER_CALL calls --------------------------------------------------------------------------------------------- */

enum { POSE_SMOKES = 6, POSE_THINKS = 7, POSE_LOOKS_AT_WATCH = 8, POSE_STANDS_ABOUT = 11, POSE_NONE = 12 };           /* some of them */

/* Poses are what somebody does who has nothing to do: 0 to 10 are the animations 138 to 148. POSE_STANDS_ABOUT is animation 137, for
 * which he also begins to wait; with POSE_NONE he only stands, and with any other number he takes one by chance. The behaviors of
 * alert enemies call this as well. */
/* 80076200 */ void enemy_take_pose(struct character *character, int16_t pose); // pose: -1 to 13
/* 80076340 */ void patrol_turn_to(struct character *character, int16_t angle);

/* No level calls these. */
/* 80076384 */ void patrol_walk_to_player(struct character *character);
/* 800763f8 */ void patrol_nothing(void);
/* 80076400 */ void patrol_stop(struct character *character);
/* 80076418 */ void patrol_leave_item(const struct character *character, int16_t number);  /* that line of level.drops, where he stands */

/* ---- what ORDER_CALL_3 calls ------------------------------------------------------------------------------------------- */

/* Fire and smoke at a place. Each has a process whose number the script gives, 90 to 93, and takes the place of the one that has the
 * same number. The first argument is his note; none of them looks at it. */
/* 80076ae8 */ void fire_start(const struct enemy *enemy, int16_t process_id, int32_t x, int32_t y, int32_t z);
/* 80076830 */ void fire_process(int32_t unused, int32_t x, int32_t y, int32_t z);  /* burns for 17 seconds, smokes for two more */
/* 80076be0 */ void smoke_start(const struct enemy *enemy, int16_t process_id, int32_t x, int32_t y, int32_t z);
/* 800768bc */ void smoke_process(int32_t unused, int32_t x, int32_t y, int32_t z);  /* 25 seconds */
/* 80076b64 */ void smoke_start_short(const struct enemy *enemy, int16_t process_id, int32_t x, int32_t y, int32_t z);
/* 80076914 */ void smoke_short_process(int32_t unused, int32_t x, int32_t y, int32_t z);  /* 2 seconds: so it goes out */
/* 80076cd8 */ void smoke_start_loud(const struct enemy *enemy, int16_t process_id, int32_t x, int32_t y, int32_t z);
/* 8007696c */ void smoke_loud_process(int32_t unused, int32_t x, int32_t y, int32_t z);  /* 25 seconds, thick, with a sound that is the louder the nearer the player is */
/* 80076c5c */ void smoke_end_loud(const struct enemy *enemy, int16_t process_id, int32_t x, int32_t y, int32_t z);
/* 80076a88 */ void smoke_loud_end_process(int32_t unused, int32_t x, int32_t y, int32_t z);  /* 2 seconds more without the sound */
enum { SMOKE_SOUND = 210 };

/* No level calls the rest. `number` is a line of level.drops. The item is there with a puff of smoke, and gone with one. */
/* 8007647c */ void item_appears(const struct enemy *enemy, int16_t number, int32_t x, int32_t y, int32_t z);  /* unless it is there already */
/* 800765c8 */ void item_vanishes(const struct enemy *enemy, int16_t number, int32_t x, int32_t y, int32_t z);
/* 80076d54 */ void patrol_play_sound(const struct enemy *enemy, int16_t sound);        /* where he is */

/* For a script to call: what the functions of the same names in particles.h do, at a place given in numbers */
/* 80076704 */ void smoke_puff_at(const struct enemy *enemy, int16_t size, int32_t x, int32_t y, int32_t z);
/* 8007673c */ void flash_put_at(const struct enemy *enemy, int16_t kind, int32_t x, int32_t y, int32_t z);
/* 80076774 */ void flash_put_drifting_at(const struct enemy *enemy, int16_t kind, int32_t x, int32_t y, int32_t z);
/* 800767ac */ void particle_put_at(const struct enemy *enemy, int16_t kind, int32_t x, int32_t y, int32_t z);
/* 800767e4 */ void flame_throw_at(const struct enemy *enemy, int32_t unused, int32_t x, int32_t y, int32_t z, int16_t way_x, int16_t way_y, int16_t way_z);

#endif
