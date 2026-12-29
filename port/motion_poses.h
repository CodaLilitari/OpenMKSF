/* Poses: how a motion has the limbs of a character at a moment, alone or on the way to another motion.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKSF_MOTION_POSES_H
#define MKSF_MOTION_POSES_H

#include "animation_scripts.h"
#include "game.h"

/* What a motion has for one limb, or for the place of the hips, at one of its frames: three numbers of 13 bits, x from the lowest
 * bit on, then y and z. For a limb they are the x, y and z of a quaternion; the top bit says that its w is below 0. */
struct motion_key {
    uint16_t low, middle;                               /* x and 3 bits of y; 10 bits of y and 6 of z */
    uint8_t frames;                                     /* until the next key */
    uint8_t high;                                       /* 7 bits of z, and the sign of w */
};

DATA(80011880, int32_t g_next_axis[3])                  /* 1, 2, 0 */
DATA(800a0d78, int8_t g_mirrored_limbs[16])             /* for each limb, both counted from 0, the one on the other side */
DATA(800a0d88, int16_t g_part_of[80])                   /* 4096 / n; the first one is 4096 as well */

/* Frames are in sixteenths. `travels` has those of the flags TRACK_TRAVELS, TRACK_TRAVELS_FLAT, TRACK_BLENDS_HEIGHT and
 * TRACK_HEIGHT_ONLY that are set, `mirrored` and `scaled` the flags of that name. `weight` is how much of the second motion there
 * is in it. */
/* 8003b100 */ void quaternion_from_matrix(const struct matrix *matrix, struct quaternion *result);
/* 8003b444 */ void pose_from_motion(struct object *object, const struct motion *motion, int32_t frame, int32_t track, int32_t mirrored, int32_t travels, int32_t scaled);
/* 8003b8fc */ void pose_between_motions(struct object *object, const struct motion *from, int32_t from_frame, const struct motion *to, int32_t to_frame, int32_t weight, int32_t track, int32_t from_mirrored, int32_t to_mirrored, int32_t travels, int32_t from_scaled, int32_t to_scaled);  // weight: 0 to 4096

/* What the keys of one limb give at a frame; `frames` is how many the motion has. If `scaled`, the limb goes through it at a speed
 * of its own (object.limb_scales) and is a little ahead of the others or behind them. */
/* 8003bd8c */ void motion_turn_at(const struct motion_key *keys, int32_t frame, int32_t frames, struct quaternion *result, int32_t scaled, int32_t scale);
/* 8003bf58 */ void motion_turn_at_mirrored(const struct motion_key *keys, int32_t frame, int32_t frames, struct quaternion *result, int32_t scaled, int32_t scale);
/* 8003bfa4 */ void motion_key_turn(const struct motion_key *key, struct quaternion *result);

/* The same for the place of the hips */
/* 8003c0b0 */ void motion_place_at(const struct motion_key *keys, int32_t frame, int32_t frames, int16_t result[3]);
/* 8003c1a8 */ void motion_place_at_mirrored(const struct motion_key *keys, int32_t frame, int32_t frames, int16_t result[3]);
/* 8003c1dc */ void motion_key_place(const struct motion_key *key, int16_t result[3]);
/* 8003c270 */ void motion_place_between(const int16_t from[3], const int16_t to[3], int32_t weight, int16_t result[3]);  // weight: 0 to 4096

/* 800400d8 */ void motion_place_print(int32_t number, int32_t frame, const char *name);     /* for whoever makes the game; nothing calls it */

#endif
