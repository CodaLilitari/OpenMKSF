/* Points, directions and turns, what is in the picture, and random numbers. game.h includes this for `struct quaternion`.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKSF_VECTOR_MATH_H
#define MKSF_VECTOR_MATH_H

#include "library.h"

/* Angles have 4096 to a turn. A yaw is one about the axis up, a pitch goes up and down. Down is the direction in which y grows. */

/* ---- turning vectors ---------------------------------------------------------------------------------------------------------------- */

/* The result goes where the vector was. */
/* 8001937c */ void vector_turn(int32_t yaw, struct point *vector);
/* 80019334 */ void short_vector_turn(int32_t yaw, struct short_vector *vector);
/* 800193c4 */ void short_vector_turn_both(int32_t pitch, int32_t yaw, struct short_vector *vector);
/* The same by the yaw of an object: what is ahead, to the side and above for the object, as the world has it */
/* 800192e8 */ void vector_turn_with_object(const struct object *object, struct point *vector);
/* 80019180 */ void short_vector_turn_with_object(const struct object *object, struct short_vector *vector);        /* rounds to both sides alike */
/* 8001967c */ void matrix_transform(const struct matrix *matrix, const struct point *point, struct point *result);
/* 80019628 */ void matrix_for_view(const int16_t angles[3], struct matrix *result);        /* the rotation from the world to a camera with these angles */

DATA(8009b4d4, struct matrix g_no_turn)                 /* nothing turned, nothing moved: 1 0 0, 0 1 0, 0 0 1 */
DATA(8009b4f4, struct matrix g_quarter_turn)            /* tips something over */

/* ---- directions --------------------------------------------------------------------------------------------------------------------------- */

/* How far one has to turn to get from one direction to another, the shorter way round: -2048 to 2047 */
static inline int32_t yaw_between(int32_t from, int32_t to) { return ((to - from + 2048) & 4095) - 2048; }

/* 80019544 */ int32_t yaw_toward(const struct point *from, const struct point *to);
/* Pitch and yaw */
/* 8001940c */ void angles_toward(const struct point *from, const struct point *to, int16_t angles[2]);
/* 800194a8 */ void angles_back(const struct point *from, const struct point *to, int16_t angles[2]);              /* from the second to the first */
/* 80019578 */ int32_t arc_cosine(int32_t of);          // of: 0 to 4096
/* 800195dc */ int32_t arc_sine(int32_t of);            // of: -4096 to 4096

DATA(800105fc, int16_t g_arc_cosines[513])              /* of every eighth number */

/* ---- quaternions -------------------------------------------------------------------------------------------------------------------------------- */

/* A turn as the motions have it: the axis times the sine of half the angle, and the cosine of that. 4096 is 1. */
struct quaternion { int16_t x, y, z, w; };

/* `part` is how far it is from the first to the second: 0 to 4096. */
/* 80018ffc */ void quaternion_between(const struct quaternion *from, const struct quaternion *to, int32_t part, struct quaternion *result);         // part: 0 to 4096
/* 80018dc4 */ void quaternion_between_as_given(const struct quaternion *from, const struct quaternion *to, int32_t part, struct quaternion *result);        // part: 0 to 4096
/* A quaternion and its negative are the same turn. This gives the one of the two that is nearer to `to`, which is the shorter way there. */
/* 80019050 */ void quaternion_nearer(const struct quaternion *to, const struct quaternion *quaternion, struct quaternion *result);

/* ---- what is in the picture ----------------------------------------------------------------------------------------------------------------------- */

enum { NOT_IN_VIEW = 0, PARTLY_IN_VIEW = 1, IN_VIEW = 2 };
enum { VIEW_DEPTH = 3073 };                             /* What is as far away as this is not drawn. */

/* For a sphere. The point is one as g_view gives it, but in the last function it is in the world, and the GTE has the view. */
/* 800196e8 */ int32_t sphere_out_of_view(const struct point *middle, int32_t radius);      /* 1 if nothing of it shows */
/* 800197cc */ int32_t sphere_in_view(const struct point *middle, int32_t radius);          /* one of the three. Nothing calls it. */
/* 80019940 */ int32_t sphere_in_view_from_world(const struct short_vector *middle, int32_t radius);

/* ---- random numbers -------------------------------------------------------------------------------------------------------------------------------- */

/* While the demo plays or is recorded these are always 0, 1 and 0. */
/* 8001a3e8 */ int32_t random_below(int32_t n);         /* from 0 on */
/* 8001a438 */ int32_t random_up_to(int32_t n);         /* from 1 on */
/* 8001a48c */ int32_t random_both_ways(int32_t n);     /* from 1 - n to n */

#endif
