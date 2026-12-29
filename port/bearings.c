/* Bearings: how far it is from one character to another and which way, who sees whom, and how one gets somewhere.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "bearings.h"

#include <stdlib.h>

#include "floor_plans.h"
#include "library.h"
#include "vector_math.h"
#include "walls_and_floors.h"

static const struct point *place_of(const struct character *character) { return &object_of(character)->place; }
static const struct mind *mind_of(const struct character *character) { return AT(const struct mind, character->mind); }

/* ---- how far, and which way ---------------------------------------------------------------------------------------------- */

int32_t distance_roughly(const struct point *a, const struct point *b) {
    const int32_t x = abs(a->x - b->x), z = abs(a->z - b->z);
    return x > z ? x + (z >> 1) : z + (x >> 1);
}

int32_t distance_exactly(const struct point *a, const struct point *b) {
    const int32_t x = a->x - b->x, z = a->z - b->z;
    return SquareRoot0(x * x + z * z);
}

int32_t characters_apart(const struct character *a, const struct character *b) {
    return distance_roughly(place_of(a), place_of(b));
}

int32_t characters_apart_exactly(const struct character *a, const struct character *b) {
    return distance_exactly(place_of(a), place_of(b));
}

int32_t character_direction(const struct character *from, const struct character *to) {
    return yaw_toward(place_of(from), place_of(to));
}

/* How far to the right of a direction it faces; below 0 to the left */
static int32_t turned_from(const struct character *character, int32_t heading) {
    return yaw_between(heading, object_of(character)->angles[1]);
}

/* ---- what they notice ---------------------------------------------------------------------------------------------------- */

static struct point eyes_of(const struct character *character) {
    enum { HEIGHT_OF_EYES = 160 };
    struct point eyes = *place_of(character);
    eyes.y -= HEIGHT_OF_EYES;
    return eyes;
}

CHECK_WITH(character_cannot_see, "g_player_is_invisible=1")
int32_t character_cannot_see(const struct character *who, const struct character *whom) {
    if (g_player_is_invisible) return 1;
    const struct point from = eyes_of(who), to = eyes_of(whom);
    const int32_t distance = characters_apart(who, whom);
    const int32_t aside = abs(turned_from(who, character_direction(who, whom)));
    if (distance >= g_enemies_notice_within || aside > g_sight_angle) return 1;
    return line_is_blocked(&from, &to) && line_blocked(&from, &to);             /* The floor plan is the quicker one to ask. */
}

int32_t character_can_hear(const struct character *who, const struct character *whom) {
    return characters_apart(who, whom) < g_hearing_distance && !line_is_blocked(place_of(who), place_of(whom));
}

/* ---- turning ------------------------------------------------------------------------------------------------------------- */

static void face(struct character *character, int32_t heading) {
    character->state = STATE_STANDS;
    character->heading = heading;
    character->turns_to = (int16_t)heading;
    character->pace = PACE_NONE;
    character->side = 0;
    character->way = 0;
    character->turning[1] = 0;
}

static int faces(const struct character *character, int32_t heading) {
    return abs(turned_from(character, heading)) < g_facing_angle;
}

int32_t character_turn(struct character *character, int32_t heading) {
    if (faces(character, heading)) {
        face(character, heading);
        return 1;
    }
    character->state = STATE_TURNS;
    character->turns_to = (int16_t)heading;
    character->heading = heading;
    character->pace = PACE_FAST;
    character->way = 0;
    character->side = turned_from(character, heading) > 0 ? SIDE_LEFT : SIDE_RIGHT;
    return 0;
}

int32_t character_turn_to(struct character *character, const struct point *place) {
    return character_turn(character, yaw_toward(place_of(character), place));
}

void character_turn_about(struct character *character, const struct point *place) {
    const int32_t heading = yaw_toward(place_of(character), place);
    if (faces(character, heading)) {
        face(character, heading);
        return;
    }
    character->state = STATE_TURNS_ROUND;
    character->turns_to = (int16_t)heading;
    character->heading = heading;
    character->pace = PACE_FAST;
    character->way = 0;
    character->side = 0;
}

/* ---- going somewhere ------------------------------------------------------------------------------------------------------- */

enum { TURNED_AWAY = 1500 };                            /* The place is behind it rather than beside it. */

static void head_for(struct character *character, int32_t heading) { character->heading = character->turns_to = heading; }

static void stop(struct character *character) {
    character->pace = PACE_NONE;
    character->wants_way = 0;
    character->way = 0;
    character->state = STATE_STANDS;
    character->flags2 &= ~FLAG2_PASSES_WALLS;
}

static void go(struct character *character, int32_t heading, int32_t state, int32_t pace) {
    head_for(character, heading);
    character->state = state;
    character->pace = pace;
    character->way = WAY_FORWARDS;
    character->side = 0;
    character->flags2 &= ~FLAG2_PASSES_WALLS;
}

static int cannot_go(const struct character *character, const struct point *place) {
    return character->flags & FLAG_LIES || line_begins_blocked(place_of(character), place);
}

/* How wide the cells of its floor plan are */
static int32_t cell_size(const struct character *character) {
    return AT(const struct floor_plan, g_floor_plans)[mind_of(character)->storey].shift == 7 ? 128 : 256;
}

/* on a way, and close to the next spot of it */
CHECK_WITH(character_walk_to, "character->mind->way_length=3", "character->object->angles[1]=0",
           "character->object->place.x=1030", "character->object->place.z=1030", "place->x=1030", "place->z=1130")
int32_t character_walk_to(struct character *character, const struct point *place) {
    character->flags &= ~(FLAG_BLOCKS | FLAG_LOW_PUNCH);
    const int32_t cell = cell_size(character);
    const int32_t heading = yaw_toward(place_of(character), place), turned = turned_from(character, heading);
    if (cannot_go(character, place)) {
        stop(character);
        head_for(character, heading);
        character->flags2 &= ~FLAG2_KEEPS_HEIGHT;
        return CANNOT_GO;
    }
    const int32_t distance = distance_roughly(place_of(character), place);
    const int32_t side = turned < -g_turn_first_angle ? SIDE_RIGHT : turned > g_turn_first_angle ? SIDE_LEFT : 0;
    if (distance < cell / 4) {
        stop(character);
    } else if (!mind_of(character)->way_length || abs(turned) > TURNED_AWAY) {
        go(character, heading, STATE_WALKS, PACE_FAST);
    } else if (!side) {
        go(character, heading, STATE_WALKS, distance > cell * 3 / 4 ? PACE_FAST : PACE_SLOW);
    } else {                                            /* on the spot, half as far again as it has to turn */
        head_for(character, heading - turned / 2);
        character->pace = PACE_SLOW;
        character->state = STATE_TURNS;
        character->way = 0;
        character->side = side;
        character->flags2 &= ~FLAG2_PASSES_WALLS;
    }
    return distance;
}

int32_t character_run_to(struct character *character, const struct point *place) {
    character->flags &= ~(FLAG_BLOCKS | FLAG_LOW_PUNCH);
    const int32_t cell = cell_size(character), far = cell == 128 ? g_run_distance : cell * 3 / 4;
    const int32_t heading = yaw_toward(place_of(character), place);
    if (cannot_go(character, place)) {
        stop(character);
        head_for(character, heading);
        return CANNOT_GO;
    }
    const int32_t distance = distance_roughly(place_of(character), place);
    if (distance < cell / 4) stop(character);
    else if (distance < far) go(character, heading, STATE_WALKS, PACE_SLOW);
    else if (abs(turned_from(character, heading)) > TURNED_AWAY) go(character, heading, STATE_WALKS, PACE_FAST);
    else go(character, heading, STATE_RUNS, PACE_FAST);
    return distance;
}

void character_stroll_to(struct character *character, const struct point *place, int32_t distance, uint16_t near) {
    character->flags &= ~(FLAG_BLOCKS | FLAG_LOW_PUNCH);
    const int32_t heading = yaw_toward(place_of(character), place);
    if (distance < near || distance > character->goal_distance || line_begins_blocked(place_of(character), place)) {
        stop(character);
        return;
    }
    character->goal_distance = distance;
    go(character, heading, STATE_WALKS, PACE_SLOW);
}
