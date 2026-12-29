/* How far, and in which direction: small sums about places, and what the game does with them.
 *
 * Most look only at x and z, as if everything lay on one floor. An angle is that of ratan2(x, z): 0 is toward growing z, 1024
 * toward growing x.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKSF_DISTANCES_AND_DIRECTIONS_H
#define MKSF_DISTANCES_AND_DIRECTIONS_H

#include "game.h"
#include "library.h"

/* ---- sums ------------------------------------------------------------------------------------------------------------------------ */

/* 80067ca4 */ uint32_t flat_distance_squared(int32_t x, int32_t z, int32_t other_x, int32_t other_z);
/* 80067cc8 */ uint32_t distance_squared(const struct point *from, const struct point *to);
/* 80066400 */ int32_t flat_length(int32_t x, int32_t z);
/* 80066510 */ int32_t flat_direction(int32_t from_x, int32_t from_z, int32_t to_x, int32_t to_z);
/* 80066438 */ void flat_vector(int32_t length, int16_t angle, struct point *result);  /* leaves y as it is */
/* 800664a4 */ void flat_short_vector(int32_t length, int16_t angle, struct short_vector *result);  /* and so does this */
/* 80066608 */ int32_t absolute_difference(int32_t a, int32_t b);
/* 80066624 */ int32_t random_away_from_zero(int16_t least, int16_t most);      /* from -most to most, but not nearer to 0 than `least`, except for 0 itself. Nothing calls it. */

/* ---- characters ------------------------------------------------------------------------------------------------------------------ */

/* 80066534 */ int32_t place_in_front(const struct character *character, const struct point *place);  /* within 30 degrees of where it faces, or 60 if nearer than 250 */
enum { FACES_PLUS_X = 0, FACES_MINUS_X = 1, FACES_MINUS_Z = 2, FACES_PLUS_Z = 3 };
/* 80067e30 */ int32_t character_faces_axis(const struct character *character); /* FACES_...: the nearest one */

/* 80066870 */ void character_turn_by(struct character *character, int16_t angle);  /* in this frame */
/* 80066724 */ void player_turn_with_stick(void);       /* to where it points, by up to 256 in a frame: while he aims or blocks */
/* 80063c20 */ void player_turn_to_aim(void);           /* the same to his `aim`. Nothing calls it, */
/* 800666c0 */ void player_step_with_stick(void);       /* nor this: one of g_stick_steps, */
/* 800667f0 */ void character_move_by(struct character *character, int16_t x, int16_t y, int16_t z);  /* which was all that needed this */
DATA(800ab214, int16_t g_stick_steps[8][2])             /* x and z: 20 in each of eight directions, 45 degrees apart */

/* 8006ca14 */ int32_t player_is_near(const struct point *place);               /* nearer than 256 */
/* 8006ca68 */ void player_wait_until_near(int32_t x, int32_t z);               /* for a process: sleeps until he is nearer than 150 */
/* 8006aeb0 */ int32_t character_exists(ref character); /* is it on g_characters? Nothing calls it. */

/* Perhaps meant for another music while one of the computer's is after the player and near, 640 at first and 1920 at last. It
 * also brings the camera nearer meanwhile. Nothing starts this process. */
/* 8006cc84 */ void fight_music_process(void);
/* 8006cba8 */ int32_t alert_enemy_distance_squared(void);                      /* of the nearest one less than 256 higher or lower; 7F00000h if there is none */

#endif
