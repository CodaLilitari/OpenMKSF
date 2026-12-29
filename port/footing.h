/* What is around a character: the floor under it, the walls beside it, and others in its way.
 *
 * The tests themselves are in walls_and_floors.h; these put the questions for a character and act on the answer. An answer is 0
 * for nothing, else the flags of the surface that was found: WALL_LADDER, FLOOR_CARRIES and so on.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKSF_FOOTING_H
#define MKSF_FOOTING_H

#include "game.h"
#include "walls_and_floors.h"

DATA(80113f70, struct flat_point g_wall_places[4])      /* where the walls were met that a character has been pushed out of: */
                                                        /* g_walls_met_count and g_wall_directions belong to them */
DATA(80114cf0, struct vector g_ledge_probe[2])          /* ledge_above looks for a floor between these */

/* Is there a floor near a place? They look from `above` it, which is below 0, to `below` it, and answer its flags and its height.
 * `at` is changed meanwhile and put right again. floor_near and ceiling_near make no use of the fifth and sixth argument. */
/* 8004a9e0 */ int32_t character_floor_near(struct character *character, struct point *at, const struct point *from, int32_t below, int32_t above, int32_t unused, int32_t radius, int32_t *height);
/* 8004aa54 */ int32_t floor_near(struct point *at, const struct point *from, int32_t below, int32_t above, int32_t unused, int32_t radius, int32_t *height);
/* 8004aa94 */ int32_t ceiling_near(struct point *at, const struct point *from, int32_t below, int32_t above, int32_t unused, int32_t radius, int32_t *height);

/* A floor that moves takes a character along. floor_crossed says whether the way down from `from` leads through a floor, at all
 * five points of a cross, and puts `at` on that. Nothing calls it. */
/* 8004a8fc */ void floor_carries(int32_t floor, struct character *character, int32_t height);
/* 8004a740 */ int32_t floor_crossed(struct point *at, const struct point *from, int32_t reach, int32_t margin);

/* Walls on the way to a place: 1, or -1 if it is free. For wall_ahead the place is given as the character sees it. */
/* 8004aae8 */ int32_t wall_between(struct character *character, const struct point *at, const struct point *from);
/* 8004ab28 */ int32_t wall_ahead(struct character *character, const struct vector *offset);

/* character_push_out_of_walls puts a place as far from up to four walls as the character is wide. character_keep_out_of_walls does
 * so too, and looks for the floor there; without one it answers 0 and the place it comes from. */
/* 8004d700 */ int32_t character_keep_out_of_walls(struct character *character, const struct point *at, struct point *result);
/* 8004d7d0 */ void character_push_out_of_walls(struct character *character, const struct point *at, struct point *result);

/* How a direction has to turn to lead along the walls met last. walls_turn_along answers 1 and by how much, no more than `limit`;
 * or -1 if it leads straight into one, and what is missing to face that; or 0. walls_faced only knows -1 and 0. */
/* 8004ac04 */ int32_t walls_turn_along(int32_t direction, int32_t *turn, int32_t limit);
/* 8004ad78 */ int32_t walls_faced(int32_t direction, int32_t *turn, int32_t limit);         /* nothing calls it */

/* Is there room for somebody: a floor, and no wall on the way? The place for spot_free_fixed has 12 bits behind the point. */
/* 8004afb4 */ int32_t spot_free(struct point *at, const struct point *from, int32_t radius, int32_t *height);
/* 8004af68 */ int32_t spot_free_fixed(const struct point *at, const struct point *from, int32_t radius, int32_t *height);

/* Others who are alive and would touch the character at a place, which has 12 bits behind the point: how far away the nearest
 * one is, squared, or 0; the first one; and how it steps aside from all of them. */
/* 8004b1f8 */ int32_t others_nearest(struct character *character, const struct point *at);
/* 8004b2f4 */ struct object *others_touched(struct object *object, const struct point *at);
/* 8004b060 */ void others_make_room(struct character *character);                           /* nothing calls it */

#endif
