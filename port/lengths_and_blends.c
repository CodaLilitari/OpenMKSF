/* Small calculations that many others use: lengths, values between two others, the places of an object, and the stirring of
 * the random numbers.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "lengths_and_blends.h"

#include "limb_places.h"

/* ---- chance ------------------------------------------------------------------------------------------------------- */

void random_do_nothing(void) {}
void random_do_nothing_at_start(void) {}
void random_stir(void) { bios_rand(); }
void random_stir_while_waiting(void) { bios_rand(); }

/* ---- the places of an object -------------------------------------------------------------------------------------- */

static struct point to_fixed(struct point place) { return (struct point){place.x << 12, place.y << 12, place.z << 12}; }

void object_place_to_drawn(struct object *object) { object->drawn_place = to_fixed(object->place); }
void object_place_to_fixed(struct object *object) { object->fixed_place = to_fixed(object->place); }

void object_place_from_fixed(struct object *object) {
    const struct point fixed = object->fixed_place;
    object->place = (struct point){fixed.x >> 12, fixed.y >> 12, fixed.z >> 12};
}

/* ---- values between two others ------------------------------------------------------------------------------------ */

int32_t blend_numbers(int32_t from, int32_t to, int32_t part) { return (to * part + from * (256 - part)) >> 8; }

int32_t blend_numbers_to_the_end(int32_t from, int32_t to, int32_t part) {
    int32_t blend = blend_numbers(from, to, part);
    return blend == from ? to : blend;
}

int32_t blend_angles(int32_t from, int32_t to, int32_t part) { return (from + (yaw_between(from, to) * part >> 8)) & 4095; }

/* ---- lengths ------------------------------------------------------------------------------------------------------- */

static int32_t length_of(int32_t x, int32_t y, int32_t z) { return SquareRoot0(x * x + y * y + z * z); }

int32_t vector_length(const struct point *vector) { return length_of(vector->x, vector->y, vector->z); }
int32_t short_vector_length(const struct short_vector *vector) { return length_of(vector->x, vector->y, vector->z); }

void vector_set_length(const struct point *vector, int32_t length, struct point *result) {
    int32_t now = vector_length(vector);
    if (now) *result = (struct point){vector->x * length / now, vector->y * length / now, vector->z * length / now};
    else *result = *vector;
}

void short_vector_set_length(const struct short_vector *vector, int32_t length, struct short_vector *result) {
    int32_t now = short_vector_length(vector);
    result->x = now ? vector->x * length / now : vector->x;
    result->y = now ? vector->y * length / now : vector->y;
    result->z = now ? vector->z * length / now : vector->z;
}

/* ---- limbs ----------------------------------------------------------------------------------------------------------- */

void matrix_transpose(const struct matrix *of, struct matrix *result) {
    int16_t from[3][3];
    memcpy(from, of->m, sizeof from);
    for (int row = 0; row < 3; row++)
        for (int column = 0; column < 3; column++) result->m[row][column] = from[column][row];
}

/* The direction is known as the world has it. What the limb hangs on is turned as well, and that is taken off. */
int32_t limb_angles_toward(struct object *object, int32_t limb, const struct point *place, int16_t angles[3]) {
    if (!limbs_locate(object, 1, limb, LIMB_ROOT)) return 0;
    const struct part *part = AT(struct part, object->limbs[limb]);
    int16_t back[2];
    angles_back(&part->spot_found, place, back);
    const struct short_vector in_world = {.x = back[0], .y = back[1]};          /* the original forgets to set z */
    struct matrix turn = {0}, of_parent = {0};
    RotMatrixYXZ_gte(&in_world, &turn);
    if (!part->parent) return 0;
    limb_matrix(object, AT(struct part, part->parent)->limb, &of_parent);
    matrix_transpose(&of_parent, &of_parent);
    MulMatrix2(&of_parent, &turn);
    angles[0] = -arc_sine(turn.m[1][2]);
    angles[1] = ratan2(turn.m[0][2], turn.m[2][2]);
    angles[2] = 0;
    return 1;
}
