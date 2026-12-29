/* Bearings: how far it is from one character to another and which way, who sees whom, and how one gets somewhere.
 *
 * All of it is flat: heights do not count, but for what somebody sees. A direction is an angle of 4096 to a turn, 0 along z.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKSF_BEARINGS_H
#define MKSF_BEARINGS_H

#include "floor_plans.h"
#include "game.h"

/* The rough ones take the longer of the two ways along x and z, and half of the other. */
/* 8005560c */ int32_t distance_roughly(const struct point *a, const struct point *b);
/* 80055590 */ int32_t distance_exactly(const struct point *a, const struct point *b);
/* 800555e0 */ int32_t characters_apart(const struct character *a, const struct character *b);  /* roughly */
/* 80055538 */ int32_t characters_apart_exactly(const struct character *a, const struct character *b);
/* 80055660 */ int32_t character_direction(const struct character *from, const struct character *to);

/* 80055380 */ int32_t character_cannot_see(const struct character *who, const struct character *whom);
/* 800554cc */ int32_t character_can_hear(const struct character *who, const struct character *whom);  /* near, and no wall between */

/* ---- turning --------------------------------------------------------------------------------------------------------------- */

/* The first two answer 1 when it faces that way already, and else turn it on the spot. */
/* 8005568c */ int32_t character_turn(struct character *character, int32_t heading);
/* 8005573c */ int32_t character_turn_to(struct character *character, const struct point *place);
/* 80055814 */ void character_turn_about(struct character *character, const struct point *place);  /* in one jerk */

/* ---- going somewhere --------------------------------------------------------------------------------------------------------- */

/* These two set what it does until it is asked again. They answer how far it still is, or CANNOT_GO if a wall stops it or it lies
 * on the floor. */
enum { CANNOT_GO = -1 };
/* 800558e0 */ int32_t character_walk_to(struct character *character, const struct point *place);
/* 80055d14 */ int32_t character_run_to(struct character *character, const struct point *place);  /* the last bit it walks */

/* The same at leisure, for those who are calm. It stops when it is `near` enough, or farther away than the last time. */
/* 80055ba8 */ void character_stroll_to(struct character *character, const struct point *place, int32_t distance, uint16_t near);

DATA(800b4858, int32_t g_turn_first_angle)              /* 680: one on a way turns on the spot first if it has to turn by more */
DATA(800b485c, uint16_t g_run_distance)                 /* 96: from farther away it runs, on a floor plan with small cells */

#endif
