/* What is around a character: the floor under it, the walls beside it, and others in its way.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "footing.h"

#include <stdlib.h>

#include "character_movement.h"
#include "process.h"
#include "vector_math.h"
#include "walls_and_floors.h"

/* ---- floors ------------------------------------------------------------------------------------------------------------ */

int32_t character_floor_near(struct character *character, struct point *at, const struct point *from, int32_t below,
                             int32_t above, int32_t unused, int32_t radius, int32_t *height) {
    if (character->flags2 & FLAG2_KEEPS_HEIGHT) {
        *height = AT(struct object, character->object)->place.y;
        return 1;
    }
    return floor_near(at, from, below, above, unused, radius, height);
}

int32_t floor_near(struct point *at, const struct point *from, int32_t below, int32_t above, int32_t unused, int32_t radius,
                   int32_t *height) {
    (void)unused, (void)radius;
    int32_t found, flags = floor_at(at, from, below, above, &found);
    if (flags) *height = found;
    return flags;
}

int32_t ceiling_near(struct point *at, const struct point *from, int32_t below, int32_t above, int32_t unused, int32_t radius,
                     int32_t *height) {
    (void)unused, (void)radius;
    int32_t found;
    g_ceilings_too = 1;
    int32_t flags = floor_at(at, from, below, above, &found);
    g_ceilings_too = 0;
    if (!flags) return 0;
    *height = found;
    return 1;
}

void floor_carries(int32_t floor, struct character *character, int32_t height) {
    if (!(floor & FLOOR_CARRIES)) return;
    struct object *object = AT(struct object, character->object);
    const struct point way = g_floor_carries;
    object->place.x += way.x;
    object->place.y = height + way.y;
    object->place.z += way.z;
    object->fixed_place.x += way.x << 12;
    object->fixed_place.y = (height + way.y) << 12;
    object->fixed_place.z += way.z << 12;
    object->drawn_place.x += way.x << 12;
    object->drawn_place.y = (height + way.y) << 12;
    object->drawn_place.z += way.z << 12;
}

/* With a margin of 0 only the middle of the cross counts. */
int32_t floor_crossed(struct point *at, const struct point *from, int32_t reach, int32_t margin) {
    const struct flat_point cross[] = {{0, 0}, {reach, 0}, {-reach, 0}, {0, reach}, {0, -reach}};
    if (at->y < from->y) return 0;
    int32_t height = 0;
    for (int i = 0; i < (margin ? 5 : 1); i++) {
        struct vector end = {at->x + cross[i].x, at->y + margin, at->z + cross[i].z, 0}, met;
        struct point start = {from->x + cross[i].x, from->y - margin, from->z + cross[i].z};
        if (!fall_meets(&end, &start, &met)) return 0;
        if (i == 0) height = met.y;
    }
    at->y = height;
    return 1;
}

/* ---- walls ------------------------------------------------------------------------------------------------------------- */

int32_t wall_between(struct character *character, const struct point *at, const struct point *from) {
    return wall_meets(at, from, AT(struct object, character->object)->radius) ? 1 : -1;
}

int32_t wall_ahead(struct character *character, const struct vector *offset) {
    const struct object *object = AT(struct object, character->object);
    struct point from = {object->place.x, object->place.y + offset->y, object->place.z};
    struct point to = {offset->x, offset->y, offset->z};
    vector_turn_with_object(object, &to);
    to.x += object->place.x;
    to.y += object->place.y;
    to.z += object->place.z;
    return wall_between(character, &to, &from);
}

int32_t character_keep_out_of_walls(struct character *character, const struct point *at, struct point *result) {
    struct object *object = AT(struct object, character->object);
    int32_t height;
    character_push_out_of_walls(character, at, result);
    if (character->mode != MODE_GROUND) return 1;
    if (floor_near(result, &object->place, 200, -200, 0, object->radius, &height)) {
        object->place.y = result->y = height;
        return 1;
    }
    *result = object->place;
    return 0;
}

/* How far a distance along `direction` goes on one axis. The original wants to round it to the nearest whole number, but >>
 * rounds down: what is below 0 comes out one too low. */
static int32_t part_of_way(int32_t direction, int32_t distance) {
    int32_t way = direction * distance;
    return (way > 0 ? way + 2048 : way < 0 ? way - 2048 : 0) >> 12;
}

/* The test for a wall has to have been made. Being pushed out of one wall can lead into another, so it is made again. */
void character_push_out_of_walls(struct character *character, const struct point *at, struct point *result) {
    enum { MOST_WALLS = 4, FARTHEST = 128 };
    const struct object *object = AT(struct object, character->object);
    int32_t x = at->x - object->place.x, z = at->z - object->place.z, away = object->radius, meets;
    if (x * x + z * z > away * away) {
        away = SquareRoot0(x * x + z * z);
        if (away > FARTHEST) away = FARTHEST;
    }
    *result = *at;
    int count = 0;
    do {
        if (g_wall_met_x <= NO_WALL_MET || g_wall_met_z <= NO_WALL_MET) {
            *result = object->place;
            fault(32121);
            return;
        }
        g_wall_places[count] = (struct flat_point){g_wall_met_x, g_wall_met_z};
        g_wall_directions[count] = (struct flat_point){g_wall_direction_x, g_wall_direction_z};
        result->x = g_wall_met_x - part_of_way(g_wall_direction_x, away);
        result->z = g_wall_met_z - part_of_way(g_wall_direction_z, away);
        count++;
        meets = wall_meets(result, &object->place, object->radius);
    } while ((meets == 1 || meets == WALL_CAN_BE_PUSHED) && count < MOST_WALLS);
    g_walls_met_count = count;
}

static int32_t yaw_into(const struct flat_point *wall) { return ratan2(wall->x, wall->z); }

int32_t walls_turn_along(int32_t direction, int32_t *turn, int32_t limit) {
    enum { STRAIGHT_INTO = 300, QUARTER = 1024 };
    int32_t result = 0, by = 0;
    for (int i = 0; i < g_walls_met_count; i++) {
        const struct flat_point *wall = &g_wall_directions[i];
        by = yaw_between(yaw_into(wall), direction);
        if (abs(by) < STRAIGHT_INTO) {
            result = -1;
            break;
        }
        int32_t right = yaw_into(wall) + QUARTER;
        by = yaw_between(right, direction);
        if (by <= -limit || by >= limit) by = yaw_between(right + 2 * QUARTER, direction);
        result = by > -limit && by < limit;
        if (!result) break;
    }
    if (result) *turn = by;
    return result;
}

int32_t walls_faced(int32_t direction, int32_t *turn, int32_t limit) {
    for (int i = 0; i < g_walls_met_count; i++) {
        int32_t by = yaw_between(yaw_into(&g_wall_directions[i]), direction);
        if (by <= -limit || by >= limit) continue;
        *turn = by;
        return -1;
    }
    return 0;
}

/* ---- room for somebody ------------------------------------------------------------------------------------------------- */

int32_t spot_free(struct point *at, const struct point *from, int32_t radius, int32_t *height) {
    int32_t floor;
    if (!floor_near(at, from, 180, -180, 0, radius, &floor)) return 0;
    struct point place = {at->x, floor, at->z};
    if (wall_meets(&place, from, radius)) return 0;
    *height = floor;
    return 1;
}

int32_t spot_free_fixed(const struct point *at, const struct point *from, int32_t radius, int32_t *height) {
    struct point place = {at->x >> 12, at->y >> 12, at->z >> 12};
    return spot_free(&place, from, radius, height);
}

static int is_another_one(const struct object *it, const struct object *object) {
    return (it->id & 0xFFFF0000u) == CHARACTER_OBJECTS && it != object && AT(struct character, it->character)->health > 0;
}

/* Squared. `at` has 12 bits behind the point. */
static int32_t distance_from(const struct object *it, const struct point *at) {
    int32_t x = it->place.x - (at->x >> 12), y = it->place.y - (at->y >> 12), z = it->place.z - (at->z >> 12);
    return x * x + y * y + z * z;
}

/* Two may overlap by a little. */
static int32_t distance_to_touch(const struct object *a, const struct object *b) {
    int32_t reach = a->radius + b->radius - 25;
    return reach * reach;
}

int32_t others_nearest(struct character *character, const struct point *at) {
    const struct object *object = AT(struct object, character->object), *it;
    int32_t nearest = 0;
    for (ref next = g_objects; next; next = it->next) {
        it = AT(struct object, next);
        if (!is_another_one(it, object) || !it->radius) continue;
        int32_t distance = distance_from(it, at);
        if (distance < distance_to_touch(object, it) && (!nearest || distance < nearest)) nearest = distance;
    }
    return nearest;
}

struct object *others_touched(struct object *object, const struct point *at) {
    struct object *it;
    for (ref next = g_objects; next; next = it->next) {
        it = AT(struct object, next);
        if (is_another_one(it, object) && distance_from(it, at) < distance_to_touch(object, it)) return it;
    }
    return NULL;
}

void others_make_room(struct character *character) {
    struct object *object = AT(struct object, character->object);
    struct point at = character->fixed_place;
    struct object *other = others_touched(object, &at);
    if (!other) return;
    for (int tries = 0; other && tries < 5; tries++) {
        struct point place = {other->place.x << 12, other->place.y << 12, other->place.z << 12};
        struct point way = {0, 0, (object->radius + other->radius - 15) << 12};
        vector_turn(yaw_toward(&at, &place), &way);
        character->fixed_place.x = place.x - way.x;
        character->fixed_place.z = place.z - way.z;
        at = character->fixed_place;
        other = others_touched(object, &at);
    }
    int32_t height;
    if (!spot_free_fixed(&at, &object->place, object->radius, &height)) return;
    character->fixed_place.y = height << 12;
    character_put_place(character);
}
