/* How a character gets about: on its feet, through the air, on ledges and ladders, and behind a crate.
 *
 * Heights grow downwards. A `place` is in whole numbers, a fixed_place has 12 bits behind the point.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "character_movement.h"

#include <stdlib.h>

#include "bearings.h"
#include "blood_and_debris.h"
#include "controllers.h"
#include "distances_and_directions.h"
#include "fight_moves.h"
#include "follow_camera.h"
#include "footing.h"
#include "game_sounds.h"
#include "gun_sight.h"
#include "lengths_and_blends.h"
#include "level_geometry.h"
#include "limb_places.h"
#include "player_process.h"
#include "shooting.h"
#include "walls_and_floors.h"

enum {
    GRAVITY = 4 << 12,                                  /* so much faster in each frame */
    FASTEST_FALL = 80 << 12,
    STEP = 180,                                         /* the floor can be so much higher or lower for who walks or runs, */
    LITTLE_STEP = 90,                                   /* and for all others */
    FLOOR_BENEATH = 200,                                /* and for who stands */
    LEDGE_GAP = 16                                      /* between him and the wall below a ledge */
};

static const struct gait *gait_of(const struct character *character) { return AT(struct gait, character->gait); }

/* ---- the character's own copies of place, speed and angles ------------------------------------------------------------- */

void character_take_place(struct character *character) {
    const struct object *object = object_of(character);
    character->fixed_place = object->fixed_place;
    character->speed = object->speed;
}

void character_take_angles(struct character *character) {
    const struct object *object = object_of(character);
    for (int i = 0; i < 3; i++) character->angles[i] = object->angles[i];
}

void character_advance(struct character *character) {
    if (character->speed.y > FASTEST_FALL) character->speed.y = FASTEST_FALL;
    for (int i = 0; i < 3; i++) character->angles[i] += character->turning[i];
    character->fixed_place.x += character->speed.x + character->shove.x;
    character->fixed_place.y += character->speed.y + character->shove.y;
    character->fixed_place.z += character->speed.z + character->shove.z;
    character->shove = (struct point){0};
}

void character_put_place(struct character *character) {
    struct object *object = object_of(character);
    if (!is_player(character) && character->flags2 & FLAG2_FLUNG) return;
    object->fixed_place = character->fixed_place;
    object->speed = character->speed;
    for (int i = 0; i < 3; i++) {
        object->angles[i] = character->angles[i];
        object->turning[i] = character->turning[i];
    }
    object_place_from_fixed(object);
}

/* On the ground he is drawn a little behind, so that steps and edges do not shake him: half of the way there in each frame, and
 * three eighths of it up and down. */
void character_smooth_place(struct character *character) {
    struct object *object = object_of(character);
    struct point *drawn = &object->drawn_place;
    const struct point *place = &object->fixed_place;
    if (character->mode != MODE_GROUND) {
        *drawn = *place;
        return;
    }
    int32_t x = place->x - drawn->x, y = place->y - drawn->y, z = place->z - drawn->z;
    int32_t by_x = (abs(x) + 1) >> 1, by_y = ((abs(y) + 2) >> 2) + ((abs(y) + 2) >> 3), by_z = (abs(z) + 1) >> 1;
    drawn->x += x > 0 ? by_x : -by_x;
    drawn->y += y > 0 ? by_y : -by_y;
    drawn->z += z > 0 ? by_z : -by_z;
}

void nothing_as_character_begins(void) {}
void nothing_as_frame_ends(void) {}
void nothing_on_ground(void) {}

static struct point place_of(const struct character *character) {
    const struct point *fixed = &character->fixed_place;
    return (struct point){fixed->x >> 12, fixed->y >> 12, fixed->z >> 12};
}

static void set_place(struct character *character, const struct point *place) {
    character->fixed_place = (struct point){place->x << 12, place->y << 12, place->z << 12};
}

static void begin_step(struct character *character) {
    character_take_place(character);
    character_take_angles(character);
    character->turning[0] = character->turning[1] = character->turning[2] = 0;
}

/* A speed in the plane, as the character sees it */
static void set_speed(struct character *character, int32_t sideways, int32_t ahead) {
    struct point way = {sideways, 0, ahead};
    vector_turn_with_object(object_of(character), &way);
    character->speed = way;
}

static void turn(struct character *character, int32_t by) {
    character->turning[1] = by;
    character->angles[1] += by;
}

/* Gives 0 if the value was not within these limits. */
static int keep_within(int32_t *value, int32_t low, int32_t high) {
    int fits = 1;
    if (*value < low) *value = low, fits = 0;
    if (*value > high) *value = high, fits = 0;
    return fits;
}

/* A place in the world for one that is given as the object sees it */
static struct point place_from(const struct object *object, int32_t sideways, int32_t height, int32_t ahead) {
    struct point place = {sideways, height, ahead};
    vector_turn_with_object(object, &place);
    place.x += object->place.x;
    place.y += object->place.y;
    place.z += object->place.z;
    return place;
}

/* ---- how far the body reaches ------------------------------------------------------------------------------------------ */

static struct part *limb_of(const struct object *object, int32_t limb) { return AT(struct part, object->limbs[limb]); }

static void want_spot(const struct object *object, int32_t limb) {
    struct part *part = limb_of(object, limb);
    if (part) part->spot_wanted = SPOT_IN_OBJECT;
}

static void find_body(struct object *object) {
    spots_forget(object);
    for (const struct limb_size *it = g_limb_sizes; it->limb; it++) want_spot(object, it->limb);
    spots_find(object);
}

int32_t body_top(struct character *character) {
    struct object *object = object_of(character);
    int32_t top = 60000;
    find_body(object);
    for (const struct limb_size *it = g_limb_sizes; it->limb; it++) {
        const struct part *part = limb_of(object, it->limb);
        if (part && part->spot_found.y - it->radius < top) top = part->spot_found.y - it->radius;
    }
    return top;
}

int32_t body_bottom(struct character *character) {
    struct object *object = object_of(character);
    int32_t bottom = -60000;
    find_body(object);
    for (const struct limb_size *it = g_limb_sizes; it->limb; it++) {
        const struct part *part = limb_of(object, it->limb);
        if (part && part->spot_found.y + it->radius > bottom) bottom = part->spot_found.y + it->radius;
    }
    return bottom;
}

void body_extent(struct character *character, int32_t *top, int32_t *bottom) {
    struct object *object = object_of(character);
    int32_t highest = 60000, lowest = -60000;
    spots_forget(object);
    for (const struct limb_reach *it = g_limb_reaches; it->limb; it++) want_spot(object, it->limb);
    spots_find(object);
    for (const struct limb_reach *it = g_limb_reaches; it->limb; it++) {
        const struct part *part = limb_of(object, it->limb);
        if (!part) continue;
        if (part->spot_found.y - it->above < highest) highest = part->spot_found.y - it->above;
        if (part->spot_found.y + it->below > lowest) lowest = part->spot_found.y + it->below;
    }
    *top = highest;
    *bottom = lowest;
}

/* ---- ledges ------------------------------------------------------------------------------------------------------------ */

/* The direction into the wall that was met last: -2048 to 2047 */
static int32_t yaw_into_wall(void) { return yaw_between(0, ratan2(g_wall_direction_x, g_wall_direction_z)); }

int32_t ledge_face_wall(struct character *character, int32_t radius, int32_t gap) {
    const struct object *object = object_of(character);
    struct point chest = place_from(object, 0, -50, 80);
    if (!wall_meets(&chest, &object->place, object->radius)) return 0;
    int32_t by = yaw_between(character->angles[1], yaw_into_wall());
    if (abs(by) > 256) return 0;
    character->turning[1] = abs(by) <= 2 ? by : abs(by) <= 16 ? by >> 1 : (by >> 1) + (by >> 2);
    struct point way = {g_wall_direction_x, 0, g_wall_direction_z};
    vector_set_length(&way, radius + gap, &way);
    character->speed.x = (g_wall_met_x - way.x - object->place.x) << 10;        /* a quarter of the way in a frame */
    character->speed.z = (g_wall_met_z - way.z - object->place.z) << 10;
    return 1;
}

static struct point sum(struct point a, struct point b) { return (struct point){a.x + b.x, a.y + b.y, a.z + b.z}; }
static struct point difference(struct point a, struct point b) { return (struct point){a.x - b.x, a.y - b.y, a.z - b.z}; }

/* Where his fists are in the world, or a point beyond them */
static void find_fists(struct object *object, int32_t beyond) {
    spots_forget(object);
    for (int32_t fist = LIMB_LEFT_FIST; fist <= LIMB_RIGHT_FIST; fist++) {
        limb_of(object, fist)->spot_wanted = SPOT_IN_WORLD;
        if (beyond) limb_of(object, fist)->spot[2] = beyond;
    }
    spots_find(object);
}

/* Is there a floor where a fist would be so far to the side, somewhere from a little behind it to well ahead? */
static int edge_under(const struct object *object, struct point fist, int32_t sideways, int32_t *height) {
    for (int32_t ahead = -20; ahead < 90; ahead += 10) {
        struct point place = {sideways, 0, ahead};
        vector_turn_with_object(object, &place);
        place = sum(place, fist);
        if (floor_at(&place, &place, 10, -30, height)) return 1;
    }
    return 0;
}

int32_t ledge_holds_hands(struct character *character, int32_t left, int32_t right, int32_t pull) {
    struct object *object = object_of(character);
    find_fists(object, 0);
    struct point left_fist = limb_of(object, LIMB_LEFT_FIST)->spot_found;
    struct point right_fist = limb_of(object, LIMB_RIGHT_FIST)->spot_found, middle = sum(left_fist, right_fist);
    middle = (struct point){middle.x >> 1, middle.y >> 1, middle.z >> 1};

    /* There must be no wall above the edge. */
    struct point way = {0, -60, 50};
    vector_turn_with_object(object, &way);
    struct point from = difference(middle, way), to = sum(middle, way);
    if (walls_on_line(&to, &from, walls_near(&middle), NULL)) return 0;

    int32_t under_right, under_left;
    if (!edge_under(object, right_fist, right, &under_right) || !edge_under(object, left_fist, left, &under_left)) return 0;
    if (pull) {
        int32_t rise = middle.y - 10 - ((under_left + under_right) >> 1), part = rise >> 2;
        object->place.y -= part ? part : rise;
        object->fixed_place.y = character->fixed_place.y = object->place.y << 12;
    }
    return 1;
}

int32_t ledge_ahead_rise(struct character *character) {
    struct vector place = {0, 0, 85, 0};
    int32_t height;
    return ledge_ahead(character, &place, &height) ? object_of(character)->place.y - height : 0;
}

int32_t ledge_ahead(struct character *character, struct vector *place, int32_t *height) {
    struct point there = place_from(object_of(character), place->x, place->y, place->z);
    place->x = there.x;
    place->y = there.y;
    place->z = there.z;
    return ledge_above(place, height);
}

/* Lets something fall for 50, again and again from 50 higher up, until it lands above the place. */
int32_t ledge_above(const struct vector *place, int32_t *height) {
    enum { FALL = 50, TRIES = 15 };
    struct vector *end = &g_ledge_probe[0], *start = &g_ledge_probe[1], met;
    end->x = start->x = place->x;
    end->z = start->z = place->z;
    end->y = place->y;
    start->y = place->y - FALL;
    for (int i = 0; i < TRIES; i++) {
        if (fall_meets(end, (const struct point *)start, &met) && met.y < place->y) {
            *height = met.y;
            return 1;
        }
        end->y -= FALL;
        start->y -= FALL;
    }
    return 0;
}

/* ---- crates ------------------------------------------------------------------------------------------------------------ */

static struct solid *wall_met(void) { return &AT(struct solid, g_walls)[g_wall_met]; }

/* The Tunnels have another sound for things that are pushed. */
static int32_t sound_of_crate(void) { return g_level_number == LEVEL_TUNNELS; }

/* He turns to it, and when he looks straight at it he goes to it, and with the button takes hold. */
void crate_take_hold(struct character *character) {
    enum { LOOKS_AT_IT = 511, STRAIGHT = 32, TURNS_BY = 31 };
    struct object *object = object_of(character);
    struct fixture *crate = &AT(struct fixture, g_fixtures)[wall_met()->fixture];
    g_crate_moved = 0;
    g_crate_way = 0;
    crate->pushed_from.x = crate->place.x;
    crate->pushed_from.z = crate->place.z;
    int32_t into = yaw_into_wall();
    object->angles[1] = yaw_between(0, object->angles[1]);
    int32_t by = yaw_between(object->angles[1], into);
    if (abs(by) > LOOKS_AT_IT) return;
    if (abs(by) > STRAIGHT) {
        object->angles[1] += by >= 0 ? TURNS_BY : -TURNS_BY;
        return;
    }
    character->fixed_place.x += ((g_wall_direction_x << 3) >> 12) << 12;
    character->fixed_place.z += ((g_wall_direction_z << 3) >> 12) << 12;
    character_put_place(character);
    object->angles[1] = into;
    if (!(g_buttons & g_button_hold)) return;
    character->mode = MODE_HOLDS;
    character->state = STATE_PUSHES;
}

static void crate_let_go(struct character *character) {
    character->state = STATE_STANDS;
    character->mode = MODE_GROUND;
    sound_source_stop(sound_of_crate());
}

/* The wall that he has met, the floor on top and the thing that is drawn go together. Gives 0 if it cannot go any farther. */
static int crate_move(struct fixture *crate, int32_t x, int32_t z) {
    struct solid *wall = wall_met(), *floor = &AT(struct solid, g_floors)[crate->other_solid];
    struct point *const places[] = {&crate->place, &wall->place, &floor->place};
    for (int i = 0; i < 3; i++) {
        places[i]->x += x;
        places[i]->z += z;
    }
    int fits_x = keep_within(&crate->place.x, crate->low.x, crate->high.x);
    int fits_z = keep_within(&crate->place.z, crate->low.z, crate->high.z);
    if (!fits_x) wall->place.x = floor->place.x = crate->place.x;
    if (!fits_z) wall->place.z = floor->place.z = crate->place.z;
    solid_moved(wall);
    solid_moved(floor);
    return fits_x && fits_z;
}

/* He pushes with the stick towards it and pulls with any other way. A crate that is on its way goes on to the next 128th, even
 * without the button. */
void crate_push(struct character *character) {
    enum { REACH = 40, SPEED = 2, STOPS_AT = 128 };
    struct object *object = object_of(character);
    wall_tests_forget();
    character->flags |= FLAG_CAN_ACT;
    if (character->health <= 0) {
        crate_let_go(character);
        return;
    }
    begin_step(character);
    character->turns_to = character->heading;
    character->flags2 &= ~(FLAG2_PUSHES | FLAG2_PULLS);
    set_speed(character, 0, gait_of(character)->walks << 12);
    character->angles[1] += yaw_between(character->angles[1], character->turns_to);
    character_advance(character);
    struct point place = place_of(character), kept;
    int32_t wall = wall_meets(&place, &object->place, object->radius + REACH);
    if (character_keep_out_of_walls(character, &place, &kept)) set_place(character, &kept);
    int holds_on = g_buttons & g_button_hold || g_crate_moved & (STOPS_AT - 1);
    if (!(wall & WALL_CAN_BE_PUSHED) || !holds_on) {
        crate_let_go(character);
        return;
    }
    int32_t sound = sound_of_crate();
    if (!character->pace && !g_crate_way) {
        sound_source_stop(sound);
        return;
    }

    int32_t into = yaw_into_wall();
    int pushes = character->pace ? abs(yaw_between(character->angles[1], into)) < 1024 : g_crate_way > 0;
    character->flags2 |= pushes ? FLAG2_PUSHES : FLAG2_PULLS;
    g_crate_way = pushes ? 1 : -1;
    int32_t x = (g_crate_way * SPEED * g_wall_direction_x) >> 12, z = (g_crate_way * SPEED * g_wall_direction_z) >> 12;
    struct fixture *crate = &AT(struct fixture, g_fixtures)[wall_met()->fixture];
    int moves = crate_move(crate, x, z);
    character->fixed_place.x += x << 12;
    character->fixed_place.z += z << 12;
    character_put_place(character);
    g_crate_moved = g_wall_direction_x ? crate->place.x - crate->pushed_from.x : crate->place.z - crate->pushed_from.z;
    object->angles[1] = into;
    if (!moves) sound_source_stop(sound);
    else if (!sound_source_runs(sound)) sound_source_start(sound);
    sound_source_place(sound, &crate->place);
}

/* ---- ladders ----------------------------------------------------------------------------------------------------------- */

static void begin_to_fall_off(struct character *character) {
    object_of(character)->speed = (struct point){0};
    character_take_place(character);
    character->mode = MODE_AIR;
    character->state = STATE_FALLS;
}

/* The ladder must be before both his sides. */
void ladder_take_hold(struct character *character) {
    enum { TO_THE_SIDE = 40, REACH = 32, HIGHER = 16 };
    struct object *object = object_of(character);
    int32_t into = yaw_into_wall(), by = yaw_between(character->heading, into);
    object->angles[1] = yaw_between(0, object->angles[1]);
    if (by < -767 || by > 511) return;
    object->angles[1] = into;
    character_take_angles(character);
    for (int side = -1; side <= 1; side += 2) {
        struct point place = place_from(object, side * TO_THE_SIDE, 0, 35);
        if (!(wall_find_special(&place, &place, object->radius + REACH) & WALL_LADDER)) return;
    }
    if (character->mode == MODE_AIR) play_voice(1, character->model - 1, &object->place);
    object->angles[1] = into;
    character->mode = MODE_HOLDS;
    character->state = STATE_CLIMBS;
    character->fixed_place.y -= HIGHER << 12;
    character->flags |= FLAG_CAN_ACT;
    object->climbed = 0;
    character_put_place(character);
}

/* Is there a floor before one of his fists? Then he is at the top. */
static int top_of_ladder(struct object *object, int32_t *height) {
    enum { AHEAD = 95, LOWER = 25 };
    struct point ahead = {0, 0, AHEAD};
    vector_turn_with_object(object, &ahead);
    find_fists(object, 36);
    for (int32_t fist = LIMB_RIGHT_FIST; fist >= LIMB_LEFT_FIST; fist--) {
        struct point place = sum(ahead, limb_of(object, fist)->spot_found);
        place.y -= LOWER;
        if (floor_at(&place, &place, 20, -20, height)) return 1;
    }
    return 0;
}

/* Each step of the animation up or down makes its sound once. */
static void hear_ladder_step(const struct character *character) {
    enum { STEP_ON_LADDER = 53 };
    const struct object *object = object_of(character);
    int32_t frame = object->tracks[0].frame;
    int is_step;
    if (character->wants_way == WAY_FORWARDS) is_step = frame == 16 * 16 || frame == 38 * 16;
    else if (character->wants_way == WAY_BACKWARDS) is_step = frame == 16 || frame == 20 * 16;
    else return;
    if (!is_step) {
        g_ladder_step_heard = 0;
    } else if (!g_ladder_step_heard) {
        play_sound(STEP_ON_LADDER, &object->place);
        g_ladder_step_heard = 1;
    }
}

/* Up with the stick towards it, down with the stick away from it */
void ladder_climb(struct character *character) {
    enum { REACH = 48, SPEED = 6, ONE_FRAME = 16, HANDS_ABOVE_FEET = 350 };
    struct object *object = object_of(character);
    int32_t height;
    camera_look_at_him(character);
    struct point place = place_from(object, 0, 0, 35);
    object->speed.y = character->speed.y = 0;
    if (!(wall_find_special(&place, &place, object->radius + REACH) & WALL_LADDER)) {
        begin_to_fall_off(character);
        return;
    }
    int32_t into = yaw_into_wall();
    object->angles[1] = into;
    character_take_place(character);
    character_take_angles(character);
    object->climbed = 0;
    character->flags |= FLAG_CAN_ACT;
    int32_t by = yaw_between(character->heading, into);
    if (character->pace && by >= -767 && by <= 767) {
        character->fixed_place.y -= SPEED << 12;
        object->climbed = ONE_FRAME;
        if (top_of_ladder(object, &height)) {
            character->state = STATE_PULLS_UP;
            character->mode = MODE_HOLDS;
            character->fixed_place.y = (height + HANDS_ABOVE_FEET) << 12;
        }
    } else if (character->pace && (by > 1280 || by < -1280)) {
        character->fixed_place.y += SPEED << 12;
        object->climbed = -ONE_FRAME;
        place = place_of(character);
        int is_at_floor = floor_near(&place, &object->place, LITTLE_STEP, -LITTLE_STEP, 0, object->radius, &height);
        if (is_at_floor) begin_to_fall_off(character);
    }
    hear_ladder_step(character);
    character_put_place(character);
}

/* ---- on the ground ----------------------------------------------------------------------------------------------------- */

/* What stops a character that has gone into a wall: it stands with its face to that, */
struct halt {
    int at_wall;
    int ran;                                            /* and Jax turns there by half of the way in each frame, */
    int32_t yaw;                                        /* to this direction */
};

static int32_t wall_at(const struct character *character, const struct point *place, int32_t farther) {
    const struct object *object = object_of(character);
    return wall_meets_character(character, place, &object->place, object->radius + farther);
}

static int32_t floor_around(struct character *character, struct point *place, int32_t reach, int32_t *height) {
    const struct object *object = object_of(character);
    return character_floor_near(character, place, &object->place, reach, -reach, 0, object->radius, height);
}

/* Puts a character where the wall that it has met lets it be. Gives 0 if there is no floor. */
static int32_t keep_off_wall(struct character *character, const struct point *place, struct point *kept) {
    character->flags2 |= FLAG2_MET_WALL;
    int32_t is_floor = character_keep_out_of_walls(character, place, kept);
    if (is_floor) set_place(character, kept);
    return is_floor;
}

/* Is somebody in the way? One that it touched before is only if the step leads nearer to him, and not if it may pass. */
static int meets_somebody(struct character *character, int may_pass) {
    int32_t now = others_nearest(character, &character->fixed_place);
    if (!now) return 0;
    int32_t before = others_nearest(character, &object_of(character)->fixed_place);
    return !before || (now < before && !may_pass);
}

static void stop_before_somebody(struct character *character) {
    character->state = STATE_STANDS;
    character->flags |= FLAG_MET_SOMEBODY;
}

static void begin_to_fall(struct character *character) {
    character->state = STATE_FALLS;
    character->mode = MODE_AIR;
    character->speed.x >>= 1;
    character->speed.y >>= 1;
    character->speed.z >>= 1;
}

static void turn_round(struct character *character) {
    character->state = STATE_TURNS_ROUND;
    character->turns_to = character->heading;
}

/* The direction of the next step. As it sets off it turns at once, later by a part of the way in each frame; to go back it has
 * to turn round first, and then this gives 0. With the camera behind him, little moves of the stick do not turn Jax, and in the
 * first frames not even greater ones. */
static int find_direction(struct character *character, int runs, int32_t *direction) {
    int32_t by = yaw_between(character->angles[1], character->turns_to), much = abs(by);
    int sets_off = character->last_state == STATE_STANDS;
    if (much >= (sets_off ? 800 : 1600)) {
        turn_round(character);
        return 0;
    }
    if (is_player(character) && g_camera_mode == CAMERA_FOLLOWS) {
        int too_little;
        if (sets_off) too_little = !runs && much < 340;
        else if (runs) too_little = much < 130 || (much < 500 && character->frames_run < 10);
        else too_little = much < 80 || (much < 500 && character->frames_walked < 4);
        if (too_little) by = 0;
    }
    if (!sets_off) {
        by = blend_numbers(0, by, 80);
        if (runs) character->turns_to = character->heading;
    }
    *direction = character->angles[1] + by;
    return 1;
}

/* It is at a wall: it turns to go along it, or stops with its face to it. */
static void go_along_wall(struct character *character, int32_t limit, struct halt *halt) {
    int32_t by, along = walls_turn_along(character->angles[1], &by, limit);
    if (along > 0) {
        turn(character, -by >> gait_of(character)->turn_shift);
        character_put_place(character);
        return;
    }
    character->state = STATE_STANDS;
    if (!along) return;
    turn(character, -by);
    halt->at_wall = 1;
    halt->yaw = character->angles[1];
}

static void hold_on_to_wall(struct character *character, int32_t wall) {
    if (wall & WALL_LADDER) ladder_take_hold(character);
    if (wall & WALL_CAN_BE_PUSHED && character->state == STATE_STANDS) crate_take_hold(character);
}

static void go_to_floor(struct character *character, int32_t height) {
    character->fixed_place.y = height << 12;
    character_put_place(character);
}

/* It runs over an edge and falls. */
static void run(struct character *character, struct halt *halt) {
    enum { WANTS_TO_STRIKE = FLAGS_OF_BLOWS | FLAG_SMASH | FLAG_BIG_SMASH, WANTS_TO_CHARGE = FLAG2_CHARGE | FLAG2_BIG_CHARGE };
    const struct gait *gait = gait_of(character);
    int32_t direction, height;
    begin_step(character);
    if (!find_direction(character, 1, &direction)) return;
    set_speed(character, 0, gait->runs << 12);
    character->angles[1] = direction;
    character_advance(character);
    if (!character->passes_others && meets_somebody(character, 0)) {
        stop_before_somebody(character);
        return;
    }
    struct point place = place_of(character), kept;
    int32_t wall = wall_at(character, &place, 0);
    if (floor_around(character, &place, STEP, &height)) {
        if (!wall) go_to_floor(character, height);
        else if (keep_off_wall(character, &place, &kept)) go_along_wall(character, gait->slides_far, halt);
        else character->state = STATE_STANDS;
        halt->ran = 1;
        if (wall & (WALL_LADDER | WALL_CAN_BE_PUSHED)) {
            hold_on_to_wall(character, wall);
            return;
        }
    } else if (wall && !keep_off_wall(character, &place, &kept)) {
        character->state = STATE_STANDS;
    } else if (wall && floor_around(character, &kept, STEP, &height)) {
        character->fixed_place.y = height << 12;
        go_along_wall(character, gait->slides_near, halt);
        halt->ran = 1;
    } else {
        begin_to_fall(character);
        character_put_place(character);
    }
    /* To strike it has to stand. */
    if (character->state != STATE_RUNS || !(character->flags & FLAG_CAN_ACT)) return;
    if (!(character->flags & WANTS_TO_STRIKE) && !(character->flags2 & WANTS_TO_CHARGE)) return;
    character_take_place(character);
    character_take_angles(character);
    character->state = STATE_STANDS;
    character->turns_to = character->angles[1];
}

/* It stops at an edge. */
static void walk(struct character *character, struct halt *halt) {
    enum { NEAR_WALL = 40 };
    const struct gait *gait = gait_of(character);
    int32_t direction, height;
    begin_step(character);
    if (!find_direction(character, 0, &direction)) return;
    if (character->way == WAY_BACKWARDS) {
        set_speed(character, 0, -(gait->walks << 12));
    } else {
        set_speed(character, 0, gait->walks << 12);
        character->angles[1] = direction;
    }
    character_advance(character);
    if (meets_somebody(character, character->passes_others)) {
        stop_before_somebody(character);
        return;
    }
    struct point place = place_of(character), kept;
    int32_t wall = wall_at(character, &place, 0);
    int is_floor = floor_around(character, &place, STEP, &height);
    if (is_floor) is_floor = !walls_count(&place, &object_of(character)->place, NEAR_WALL);
    if (is_floor && !wall) {
        go_to_floor(character, height);
    } else if (!wall || !keep_off_wall(character, &place, &kept)) {
        character->state = STATE_STANDS;
    } else if (is_floor) {
        go_along_wall(character, gait->slides_near, halt);
    } else if (floor_around(character, &kept, STEP, &height)) {
        character->fixed_place.y = height << 12;
        go_along_wall(character, gait->slides_near, halt);
    } else {
        character->state = STATE_STANDS;
    }
    if (is_floor) hold_on_to_wall(character, wall);
}

static void sidestep(struct character *character) {
    enum { MODEL_OF_JAX = 1 };
    int is_right = character->side == SIDE_RIGHT;
    int32_t height, by;
    begin_step(character);
    if (!is_right && character->side != SIDE_LEFT) {
        if (character->way != WAY_FORWARDS && character->way != WAY_BACKWARDS) return;
        character->state = STATE_WALKS;
        character->turns_to = character->angles[1];
        return;
    }
    int in_stance = character->animations[0] == (is_right ? ANIMATION_STANCE_STEPS_RIGHT : ANIMATION_STANCE_STEPS_LEFT);
    int32_t frame = object_of(character)->tracks[0].frame;
    int32_t speed = stride_speed(frame, in_stance ? g_stance_sidestep_strides : g_sidestep_strides);
    if (!is_right) speed = -speed;
    if (character->model == MODEL_OF_JAX) speed = (speed * 800) >> 10;
    set_speed(character, speed, 0);
    character_advance(character);
    if (meets_somebody(character, 0)) {
        stop_before_somebody(character);
        return;
    }
    struct point place = place_of(character), kept;
    int32_t wall = wall_at(character, &place, 0);
    if (floor_around(character, &place, LITTLE_STEP, &height)) {
        if (!wall) {
            go_to_floor(character, height);
            return;
        }
        if (keep_off_wall(character, &place, &kept) &&
            walls_turn_along((character->angles[1] + 1024) & 4095, &by, gait_of(character)->slides_far) > 0) {
            turn(character, -by >> 1);
            character_put_place(character);
            return;
        }
    }
    character->state = STATE_STANDS;
    character->side = 0;
}

static void turn_on_the_spot(struct character *character, const struct halt *halt) {
    enum { FASTEST = 40, ROUND = 160 };
    int32_t by;
    if (character->flags2 & FLAG2_AIMS) player_lock_on();
    if (character->flags2 & FLAG2_AIMS ||
        (character->state == STATE_STANDS && character->flags & FLAG_BLOCKS && character->flags & FLAG_CAN_ACT)) {
        if (character->pace) player_turn_with_stick();
        else character->turning[1] = 0;
        return;
    }
    switch (character->state) {
    case STATE_TURNS:
        by = character->side == SIDE_RIGHT ? 400 : character->side == SIDE_LEFT ? -400 : 0;
        by = character->pace ? blend_numbers(object_of(character)->turning[1], by, 3) : 0;
        keep_within(&by, -FASTEST, FASTEST);
        character->turning[1] = by;
        return;
    case STATE_TURNS_ROUND: {
        /* Not `who` but `model` is compared with the number of the first boss: others turn at once instead of the bosses. */
        int at_once = character->played_by < PLAYED_BY_COMPUTER || character->model >= WHO_FIRST_BOSS;
        if (at_once) character->angles[1] = character->heading;
        else character->turning[1] = character->turns_to < character->angles[1] ? -ROUND : ROUND;
        return;
    }
    default:
        if (is_player(character)) character_take_angles(character);
        character->turning[1] = is_player(character) ? 0 : yaw_between(character->angles[1], character->turns_to);
        if (!halt->ran || !halt->at_wall) return;
        by = yaw_between(character->angles[1], halt->yaw);
        character->turning[1] = by >> 1 ? by >> 1 : by;
    }
}

/* With the stick ahead he jumps up to a ledge that is at the right height, if no wall stands on it. */
static void jump_to_ledge(struct character *character) {
    enum { AHEAD = 100, LOWEST = 221, HIGHEST = 259 };
    int32_t height;
    if (!(character->flags & FLAG_CAN_ACT) || !(character->flags & FLAG_STICK_AHEAD)) return;
    struct vector ahead = {0, 0, AHEAD, 0};
    if (!ledge_ahead(character, &ahead, &height)) return;
    int32_t rise = object_of(character)->place.y - height;
    if (rise < LOWEST || rise > HIGHEST) return;
    struct vector above = {0, -rise - 3, AHEAD, 0};
    if (wall_ahead(character, &above) > 0) return;
    character->mode = MODE_HOLDS;
    character->state = STATE_JUMPS_UP;
}

static void stand(struct character *character, const struct halt *halt) {
    int32_t height;
    if (character->flags & (FLAG_LOW_KICK | FLAG_LOW_PUNCH)) character->state = STATE_STANDS;
    character_take_place(character);
    if (!halt->at_wall) character_take_angles(character);
    character->speed = (struct point){0};
    character->turning[0] = character->turning[2] = 0;
    turn_on_the_spot(character, halt);
    character_advance(character);
    struct point place = place_of(character), kept;
    int32_t wall = wall_at(character, &place, 0), is_floor = floor_around(character, &place, FLOOR_BENEATH, &height);
    if (wall) {
        character->flags2 |= FLAG2_MET_WALL;
        character_keep_out_of_walls(character, &place, &kept);
        set_place(character, &kept);
        if (!is_floor && !floor_around(character, &kept, LITTLE_STEP, &height)) begin_to_fall(character);
    } else if (is_floor) {
        character->fixed_place.y = height << 12;
    } else {
        begin_to_fall(character);
    }
    character_put_place(character);
    if (character->mode == MODE_GROUND && character->state == STATE_STANDS) jump_to_ledge(character);
}

/* Its animation takes it along, but not into anything. */
enum { ROOM_FOR_ANIMATION = 50 };                       /* so much farther from a wall than else */

static void stay(struct character *character) {
    character_take_place(character);
    character_take_angles(character);
    character->speed = (struct point){0};
    character_advance(character);
}

static void go_with_animation(struct character *character) {
    int32_t height;
    character_take_place(character);
    character_take_angles(character);
    character_advance(character);
    if (meets_somebody(character, 0)) {
        character->flags |= FLAG_MET_SOMEBODY;
        stay(character);
    }
    struct point place = place_of(character);
    int32_t wall = wall_at(character, &place, ROOM_FOR_ANIMATION), is_floor = floor_around(character, &place, STEP, &height);
    if (is_floor) character->fixed_place.y = height << 12;
    if (wall || !is_floor) stay(character);
    character_put_place(character);
}

static void move_on_ground(struct character *character) {
    struct halt halt = {0};
    if (character->flags & FLAG_LIES) {
        character->pace = 0;
        character->turns_to = object_of(character)->angles[1];
    }
    if (character->flags & FLAG_BLOCKS && character->flags & FLAG_CAN_ACT) {
        character_take_place(character);
        character_take_angles(character);
        if (!character->pace) {
            character->state = STATE_STANDS;
            character->turns_to = character->angles[1];
        }
    }
    if (character->state == STATE_RUNS) run(character, &halt);
    int steps = character->state == STATE_WALKS || character->state == STATE_SIDESTEPS;
    if (steps && character->flags & (FLAG_LOW_KICK | FLAG_LOW_PUNCH)) {
        character->state = STATE_STANDS;
        character->flags |= FLAG_CAN_ACT;
    }
    if (character->state == STATE_SIDESTEPS) sidestep(character);
    if (character->state == STATE_WALKS) walk(character, &halt);
    if (character->state == STATE_STANDS || character->state == STATE_TURNS_ROUND || character->state == STATE_TURNS)
        stand(character, &halt);
    if (character->state == STATE_THROWN || character->state == STATE_SPECIAL) go_with_animation(character);
}

/* ---- in the air -------------------------------------------------------------------------------------------------------- */

/* Gives how high above its feet the character reaches. */
static int32_t rise_or_fall(struct character *character) {
    enum { BUMPS_HEAD = 33 };
    const struct object *object = object_of(character);
    int32_t height;
    character_take_place(character);
    character_take_angles(character);
    character->angles[2] = 0;
    character->turning[0] = character->turning[1] = 0;
    character->speed.y += GRAVITY;
    character_advance(character);
    int32_t top = body_top(character);
    struct point head = place_of(character), above = head;
    head.y += top + 40;
    above.y += top - 30;
    if (ceiling_near(&head, &above, 0, -10, 0, object->radius, &height) && character->speed.y < 0) {
        character->speed.y = 0;
        character_advance(character);
        character->flags &= ~FLAG_HOLDS_ON;
        play_sound(BUMPS_HEAD, &object->place);
    }
    return top;
}

/* Does it come down on the floor that was found? Not while it rises, unless it is lower than where that began. */
static int lands_on(const struct character *character, int32_t height) {
    const struct object *object = object_of(character);
    if (object->place.y < height) return 0;
    return character->thrown_from < object->place.y || object->speed.y >= 0;
}

static void land(struct character *character, int32_t height) {
    character->state = STATE_LANDS;
    character->mode = MODE_GROUND;
    character->fixed_place.y = height << 12;
}

static void fly(struct character *character) {
    int32_t height;
    rise_or_fall(character);
    if (meets_somebody(character, 0)) {
        character->flags |= FLAG_MET_SOMEBODY;
        stay(character);
    }
    struct point place = place_of(character);
    int32_t wall = wall_at(character, &place, ROOM_FOR_ANIMATION);
    int lands = floor_around(character, &place, STEP, &height) && lands_on(character, height);
    if (wall) {
        character->flags2 |= FLAG2_MET_WALL;
        character_take_place(character);
        character_take_angles(character);
        if (!lands) character->speed.y += GRAVITY;
    }
    if (lands) character->fixed_place.y = height << 12;
    if (wall) {
        character->speed.x = character->speed.z = 0;
        character_advance(character);
    }
    character_put_place(character);
}

/* He holds on to a ledge when he comes down past it. */
static void catch_ledge(struct character *character) {
    if (!(character->flags & FLAG_BIG_SMASH) || !(character->flags & FLAG_HOLDS_ON) || character->speed.y < 0) return;
    if (!ledge_face_wall(character, object_of(character)->radius, LEDGE_GAP) || !ledge_holds_hands(character, 0, 0, 0)) return;
    character->state = STATE_GRABS;
    character->mode = MODE_HOLDS;
}

/* Those it falls on are knocked down. */
static void fall_on_others(struct character *character) {
    enum { NEAR = 100, SAME_HEIGHT = 128 };
    const struct point *place = &object_of(character)->place;
    struct character *it;
    for (ref next = g_characters; next; next = it->next) {
        it = AT(struct character, next);
        if (it == character || characters_apart(character, it) >= NEAR) continue;
        if (abs(place->y - object_of(it)->place.y) >= SAME_HEIGHT) continue;
        it->reaction = REACTION_FALLS_BACK;
        it->hit_by = 0;
        character_hit_by_blast(it, place, 0, 0);
    }
}

static void fall(struct character *character) {
    const struct object *object = object_of(character);
    int32_t height, by, top = rise_or_fall(character);
    struct point place = place_of(character), kept;
    int32_t wall = wall_at(character, &place, 0);
    int is_floor = floor_around(character, &place, (object->speed.y >> 12) + LITTLE_STEP, &height);
    if (!wall) {                                        /* or does its head meet one? */
        struct point head = place, from = object->place;
        head.y += top;
        from.y += top;
        wall = wall_meets_character(character, &head, &from, object->radius);
    }
    if (wall) character->flags2 |= FLAG2_MET_WALL;
    if (is_floor && lands_on(character, height)) {
        land(character, height);
        character_put_place(character);
        return;
    }
    if (wall) {
        character_keep_out_of_walls(character, &place, &kept);
        set_place(character, &kept);
        int32_t along = walls_turn_along(character->angles[1], &by, gait_of(character)->slides_far);
        if (along) turn(character, -by >> (along < 0 ? 1 : gait_of(character)->turn_shift));
        if (floor_around(character, &kept, LITTLE_STEP, &height) && lands_on(character, height)) land(character, height);
        if (wall & WALL_LADDER && character->flags & FLAG_HOLDS_ON) ladder_take_hold(character);
    }
    if (character->mode == MODE_AIR) catch_ledge(character);
    if (character->mode != MODE_AIR) return;
    character_put_place(character);
    fall_on_others(character);
}

/* The end of a fall */
static void touch_down(struct character *character) {
    enum { SOUND_OF_LANDING = 4, IS_HARD = (64 << 12) + 256 };
    const struct object *object = object_of(character);
    if (character->speed.y > 256) {
        if (character->health > 0) play_step(SOUND_OF_LANDING, object->floor_kind, &object->place);
        vibration_for_character(character, character->speed.y > IS_HARD ? 4 : 1);
        character->landing_speed = (character->speed.y & ~15) | (character->landing_speed & 15);
    }
    struct point place = place_of(character), kept;
    if (wall_at(character, &place, 0)) {
        character->flags2 |= FLAG2_MET_WALL;
        character_keep_out_of_walls(character, &place, &kept);
        set_place(character, &kept);
    }
    character->speed.y = 0;
}

/* ---- holding on to something ------------------------------------------------------------------------------------------- */

static void let_go_of_ledge(struct character *character) {
    character->mode = MODE_AIR;
    character->state = STATE_FALLS;
}

static void grab_ledge(struct character *character) {
    if (character->flags & FLAG_HOLDS_ON) {
        begin_step(character);
        character->speed = (struct point){0};
        if (ledge_face_wall(character, object_of(character)->radius, LEDGE_GAP)) {
            ledge_holds_hands(character, 0, 0, 1);
            character_advance(character);
            character_put_place(character);
            return;
        }
    }
    let_go_of_ledge(character);
}

/* He can go hand over hand to both sides, or pull himself up. */
static void hang(struct character *character) {
    enum { ARM = 40, A_LITTLE = 5 };
    const struct object *object = object_of(character);
    int32_t side = !character->pace ? 0 : character->side == SIDE_RIGHT ? 1 : character->side == SIDE_LEFT ? -1 : 0, goes = 0;
    if (!(character->flags & FLAG_HOLDS_ON)) {
        let_go_of_ledge(character);
        return;
    }
    if (!side && character->flags & FLAG_STICK_AHEAD) {
        character->state = STATE_PULLS_UP;
        return;
    }
    if (side && ledge_holds_hands(character, side * ARM, side * ARM, 0)) {
        struct point place = place_from(object, side * A_LITTLE, 0, 0);
        if (!wall_at(character, &place, 0)) goes = side;
    }
    if (!goes) character->side = 0;
    begin_step(character);
    set_speed(character, goes * stride_speed(object->tracks[0].frame, g_ledge_strides), 0);
    character_advance(character);
    character_put_place(character);
}

static void hold_on(struct character *character) {
    switch (character->state) {
    case STATE_CLIMBS: ladder_climb(character); break;
    case STATE_GRABS: grab_ledge(character); break;
    case STATE_HANGS: hang(character); break;
    case STATE_PUSHES:
        if (character->health > 0) {
            crate_push(character);
        } else {
            character->state = STATE_STANDS;
            character->mode = MODE_GROUND;
        }
        break;
    }
}

/* ---- a frame of it all ------------------------------------------------------------------------------------------------- */

/* The button to fire makes him take the weapon out, and when that is in his hand he aims until he lets go of the button. */
static void aim_or_not(struct character *character) {
    if (character->flags2 & FLAG2_FIRES) {
        if (!(character->flags2 & FLAG2_AIMS)) {
            if (character->weapon_wait) character->weapon_wait--;
            if (character->weapon_wait <= 0) {
                character->weapon_wanted = character->weapon;
                if (!(character->flags2 & FLAG2_LOOKS)) character->flags2 |= FLAG2_AIMS;
            }
        }
        if (character->flags2 & FLAG2_AIMS) character->weapon_wait = character->shot_only = 0;
        character->flags2 |= FLAG2_FIRED;
    } else {
        if (character->flags2 & FLAG2_FIRED) {
            character->flags2 &= ~FLAG2_AIMS;
            if (character->shot_only == 1) character->weapon_wanted = WEAPON_NONE;
        }
        character->flags2 &= ~FLAG2_FIRED;
    }
    if (!character->weapon_wanted || character->weapon_in_hand != character->weapon_wanted) character->flags2 &= ~FLAG2_AIMS;
    if (character->flags2 & FLAG2_AIMS) character->flags &= ~(FLAG_LOW_KICK | FLAG_LOW_PUNCH | FLAG_STICK_AHEAD | FLAG_HOLDS_ON);
}

CHECK_WITH(character_move, "character->mode=3", "character->state=9", "character->flags|=2")            /* at a ledge */
CHECK_WITH(character_move, "character->mode=3", "character->state=10", "character->flags|=2", "character->pace=1",
           "character->side=2")
CHECK_WITH(character_move, "character->mode=2", "character->state=16")                                  /* thrown into the air */
void character_move(struct character *character) {
    enum { HAS_GONE_AWAY = 5 };
    character->flags &= ~FLAG_MET_SOMEBODY;
    character->flags2 &= ~FLAG2_MET_WALL;
    aim_or_not(character);
    if (character->flags2 & FLAG2_WANTS_LOOK) {
        if (!(character->flags2 & FLAG2_LOOKS)) look_begin(character);
        character->state = STATE_STANDS;
    } else if (character->flags2 & FLAG2_LOOKS) {
        look_end(character);
        return;
    }

    character_take_place(character);
    character_take_angles(character);
    int is_on_ground = character->mode == MODE_GROUND;
    character->frames_run = is_on_ground && character->state == STATE_RUNS ? character->frames_run + 1 : 0;
    character->frames_walked = is_on_ground && character->state == STATE_WALKS ? character->frames_walked + 1 : 0;
    if (character->frames_walked >= HAS_GONE_AWAY || character->frames_run >= HAS_GONE_AWAY) character->blows_at_target = 0;

    if (character->mode == MODE_GROUND) move_on_ground(character);
    if (character->mode == MODE_AIR && character->state == STATE_THROWN) fly(character);
    if (character->mode == MODE_AIR && character->state == STATE_FALLS) fall(character);
    if (character->mode == MODE_GROUND && character->state == STATE_LANDS) touch_down(character);
    if (character->mode == MODE_HOLDS) hold_on(character);
}
