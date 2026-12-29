/* Limb places: where the limbs of a body are in the world, at this moment of its move.
 *
 * A body is an object with parts that hang on each other; an animation only turns them. To know where a hand is, one sets
 * part.spot_wanted, and spots_find goes down from the pelvis to all for which that is set. It puts the answer in part.spot_found.
 * Which point of the limb is meant can be set in part.spot before; spots_forget makes it the joint again.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKSF_LIMB_PLACES_H
#define MKSF_LIMB_PLACES_H

#include "game.h"
#include "library.h"

/* Finds the joints of one limb, or of two if `other` is not -1. 0 if the body has no such limb. */
/* 800566f8 */ int32_t limbs_locate(struct object *object, int32_t in_world, int32_t limb, int32_t other);  // limb: 0 to 29, other: -1 to 29
/* 8005665c */ int32_t limbs_locate_as_process(struct object *object, int32_t in_world, int32_t limb, int32_t other);  // limb: 0 to 29, other: -1 to 29

/* 800567ac */ void spots_forget(struct object *object);
/* 800567f0 */ void part_spots_forget(struct part *part);
/* 80056870 */ void spots_find(struct object *object);
/* 8005683c */ void spots_find_as_process(struct object *object);
/* For a part and all that hangs on it. `on` is the matrix of what it hangs on itself. */
/* 80056afc */ int32_t part_spots_wanted(struct part *part);                    /* answers what of SPOT_IN_WORLD and SPOT_IN_OBJECT is wanted there */
/* 80056980 */ void part_spots_in_world(struct part *part, const struct matrix *on);
/* 80056a54 */ void part_spots_in_object(struct part *part, const struct matrix *on);

/* The whole matrix of a limb: how it is turned as well. 0 if there is no such limb. */
/* 80056bb4 */ int32_t limb_matrix(struct object *object, int32_t limb, struct matrix *result);  // limb: 0 to 29
/* 80056c9c */ void limb_matrix_below(struct part *part, int32_t limb, const struct matrix *on, struct matrix *result);  // limb: 0 to 29

#endif
