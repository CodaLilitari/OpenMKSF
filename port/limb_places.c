/* Limb places: where the limbs of a body are in the world, at this moment of its move.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "limb_places.h"

#include "library.h"
#include "model_objects.h"
#include "process.h"
#include "vector_math.h"

static struct part *part_at(REF(struct part) part) { return AT(struct part, part); }

int32_t limbs_locate(struct object *object, int32_t in_world, int32_t limb, int32_t other) {
    const uint16_t wanted = in_world ? SPOT_IN_WORLD : SPOT_IN_OBJECT;
    spots_forget(object);
    if (!object->limbs[limb]) return 0;
    part_at(object->limbs[limb])->spot_wanted = wanted;
    if (other >= 0) part_at(object->limbs[other])->spot_wanted = wanted;
    spots_find(object);
    return 1;
}

int32_t limbs_locate_as_process(struct object *object, int32_t in_world, int32_t limb, int32_t other) {
    if (!object) {
        fault(45);
        return 0;
    }
    stack_big();
    const int32_t located = limbs_locate(object, in_world, limb, other);
    stack_small();
    return located;
}

/* ---- what is wanted ------------------------------------------------------------------------------------------------------ */

void spots_forget(struct object *object) {
    for (ref at = object->parts; at; at = part_at(at)->next) part_spots_forget(part_at(at));
}

void part_spots_forget(struct part *part) {
    part->spot_wanted = 0;
    memset(part->spot, 0, sizeof part->spot);
    for (ref at = part->parts; at; at = part_at(at)->next) part_spots_forget(part_at(at));
}

/* Notes in each part whether something is wanted of it or of one below, so that nobody has to look for it there in vain. */
int32_t part_spots_wanted(struct part *part) {
    int32_t wanted = 0;
    for (ref at = part->parts; at; at = part_at(at)->next) wanted |= part_spots_wanted(part_at(at));
    wanted = (wanted | part->spot_wanted) & (SPOT_IN_WORLD | SPOT_IN_OBJECT);
    if (wanted & SPOT_IN_WORLD) part->spot_wanted |= SPOT_BELOW_IN_WORLD;
    if (wanted & SPOT_IN_OBJECT) part->spot_wanted |= SPOT_BELOW_IN_OBJECT;
    return wanted;
}

static void note_wanted(struct object *object) {
    for (ref at = object->parts; at; at = part_at(at)->next) part_spots_wanted(part_at(at));
}

/* ---- finding it ---------------------------------------------------------------------------------------------------------- */

static void find_place(const struct object *object, struct matrix *place) {
    CALL_AS(object_matrix, object->find_matrix, object, &g_no_turn, place);
}

static void find_place_on(const struct part *part, const struct matrix *on, struct matrix *place) {
    CALL_AS(part_matrix_by_quaternion, part->find_matrix, part, on, place);
}

static void find_spot(struct part *part, const struct matrix *place) {
    const struct point spot = {part->spot[0], part->spot[1], part->spot[2]};
    matrix_transform(place, &spot, &part->spot_found);
}

/* The original stops if it is given FFFFFFFFh or A4A4A4A4h, marks for what is no address. A pointer here is never that. */
void spots_find(struct object *object) {
    note_wanted(object);
    for (ref at = object->parts; at; at = part_at(at)->next)
        if (part_at(at)->spot_wanted & SPOT_BELOW_IN_OBJECT) part_spots_in_object(part_at(at), &g_no_turn);
    struct matrix place;
    find_place(object, &place);
    for (ref at = object->parts; at; at = part_at(at)->next)
        if (part_at(at)->spot_wanted & SPOT_BELOW_IN_WORLD) part_spots_in_world(part_at(at), &place);
}

void spots_find_as_process(struct object *object) {
    stack_big();
    spots_find(object);
    stack_small();
}

void part_spots_in_world(struct part *part, const struct matrix *on) {
    struct matrix place;
    find_place_on(part, on, &place);
    if (part->spot_wanted & SPOT_IN_WORLD) {
        find_spot(part, &place);
        if (part->spot_wanted & SPOT_DIRECTION) part->spot_found.x = ratan2(-place.m[0][2], -place.m[2][2]);
    }
    for (ref at = part->parts; at; at = part_at(at)->next)
        if (part_at(at)->spot_wanted & SPOT_BELOW_IN_WORLD) part_spots_in_world(part_at(at), &place);
}

void part_spots_in_object(struct part *part, const struct matrix *on) {
    struct matrix place;
    find_place_on(part, on, &place);
    if (part->spot_wanted & SPOT_IN_OBJECT) find_spot(part, &place);
    for (ref at = part->parts; at; at = part_at(at)->next)
        if (part_at(at)->spot_wanted & SPOT_BELOW_IN_OBJECT) part_spots_in_object(part_at(at), &place);
}

/* ---- the matrix of a limb ------------------------------------------------------------------------------------------------ */

/* It is that in the world. SPOT_IN_OBJECT only shows the way to the limb. */
int32_t limb_matrix(struct object *object, int32_t limb, struct matrix *result) {
    spots_forget(object);
    if (!object->limbs[limb]) return 0;
    part_at(object->limbs[limb])->spot_wanted |= SPOT_IN_OBJECT;
    note_wanted(object);
    struct matrix place;
    find_place(object, &place);
    for (ref at = object->parts; at; at = part_at(at)->next)
        if (part_at(at)->spot_wanted & SPOT_BELOW_IN_OBJECT) limb_matrix_below(part_at(at), limb, &place, result);
    return 1;
}

void limb_matrix_below(struct part *part, int32_t limb, const struct matrix *on, struct matrix *result) {
    if (part->limb == limb) {
        find_place_on(part, on, result);
        return;
    }
    struct matrix place;
    find_place_on(part, on, &place);
    for (ref at = part->parts; at; at = part_at(at)->next)          /* The original forgets to look at the marks of these. */
        if (part->spot_wanted & SPOT_BELOW_IN_OBJECT) limb_matrix_below(part_at(at), limb, &place, result);
}
