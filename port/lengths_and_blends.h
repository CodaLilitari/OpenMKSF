/* Small calculations that many others use: lengths, values between two others, the places of an object, and the stirring of
 * the random numbers.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKSF_LENGTHS_AND_BLENDS_H
#define MKSF_LENGTHS_AND_BLENDS_H

#include "game.h"
#include "library.h"

/* ---- chance ----------------------------------------------------------------------------------------------------------- */

/* A random number is drawn and thrown away in every frame, and one after the other while the game waits for the picture: so
 * those that follow depend on when something happens. */
/* 8005a014 */ void random_do_nothing(void);            /* nobody calls it */
/* 8005a01c */ void random_do_nothing_at_start(void);   /* perhaps this once set the first number */
/* 8005a024 */ void random_stir(void);                  /* once in every frame */
/* 8005a044 */ void random_stir_while_waiting(void);

/* ---- the places of an object -------------------------------------------------------------------------------------------- */

/* An object has three: `place`, the same with 12 bits behind the point (`fixed_place`), and one that follows them little by
 * little (`drawn_place`; character_smooth_place moves it). At that one the player is drawn. */
/* 8005a064 */ void object_place_to_drawn(struct object *object);               /* it is drawn at its place at once */
/* 8005a08c */ void object_place_to_fixed(struct object *object);
/* 8005a0b4 */ void object_place_from_fixed(struct object *object);

/* ---- values between two others -------------------------------------------------------------------------------------------- */

/* `part` is how far from the first to the second: 0 gives the first, 256 the second. */
/* 8005a0dc */ int32_t blend_numbers(int32_t from, int32_t to, int32_t part);
/* 8005a100 */ int32_t blend_numbers_to_the_end(int32_t from, int32_t to, int32_t part);  /* the same, but where that would not move any more, it gives `to` */
/* 8005a4ec */ int32_t blend_angles(int32_t from, int32_t to, int32_t part);    /* the short way round */

/* ---- lengths --------------------------------------------------------------------------------------------------------------- */

/* 8005a134 */ int32_t vector_length(const struct point *vector);
/* 8005a188 */ int32_t short_vector_length(const struct short_vector *vector);  /* nobody calls it */
/* 8005a1dc */ void vector_set_length(const struct point *vector, int32_t length, struct point *result);  /* one without a length stays as it is */
/* 8005a364 */ void short_vector_set_length(const struct short_vector *vector, int32_t length, struct short_vector *result);

/* ---- limbs ------------------------------------------------------------------------------------------------------------------- */

/* 8005a51c */ void matrix_transpose(const struct matrix *of, struct matrix *result);  /* of the rotation alone; the result may be the same matrix */
/* 8005a574 */ int32_t limb_angles_toward(struct object *object, int32_t limb, const struct point *place, int16_t angles[3]);  // limb: 0 to 29
/* 8005a670 */ int32_t limb_in_sight(const struct character *from, int32_t limb, const struct character *of, int32_t also);  // limb: 0 to 29

/* limb_angles_toward gives the angles, seen from what the limb hangs on, with which it points to a place; 0 if there is no such
 * limb. limb_in_sight gives the limb of the other one, waist or else pelvis, if nothing is in the way to it, and 0 if there is;
 * `also` goes on to limbs_locate as it is, as another limb whose place is wanted. Nobody calls either of them. */

#endif
