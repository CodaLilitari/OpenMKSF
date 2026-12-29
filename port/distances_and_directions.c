/* How far, and in which direction: small sums about places, and what the game does with them.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "distances_and_directions.h"

#include "character_movement.h"
#include "controllers.h"
#include "follow_camera.h"
#include "game_sounds.h"
#include "lengths_and_blends.h"
#include "picture_buffers.h"
#include "process.h"
#include "vector_math.h"

/* ---- sums -------------------------------------------------------------------------------------------------------------- */

static int32_t squared(int32_t n) { return n * n; }

uint32_t flat_distance_squared(int32_t x, int32_t z, int32_t other_x, int32_t other_z) {
    return squared(other_x - x) + squared(other_z - z);
}

uint32_t distance_squared(const struct point *from, const struct point *to) {
    return squared(to->x - from->x) + squared(to->y - from->y) + squared(to->z - from->z);
}

int32_t flat_length(int32_t x, int32_t z) { return SquareRoot0(x * x + z * z); }

int32_t flat_direction(int32_t from_x, int32_t from_z, int32_t to_x, int32_t to_z) {
    return ratan2(to_x - from_x, to_z - from_z);
}

void flat_vector(int32_t length, int16_t angle, struct point *result) {
    result->x = length * rsin(angle) >> 12;
    result->z = length * rcos(angle) >> 12;
}

void flat_short_vector(int32_t length, int16_t angle, struct short_vector *result) {
    result->x = (int16_t)(length * rsin(angle) >> 12);
    result->z = (int16_t)(length * rcos(angle) >> 12);
}

int32_t absolute_difference(int32_t a, int32_t b) { return b >= a ? b - a : a - b; }

int32_t random_away_from_zero(int16_t least, int16_t most) {
    int16_t number = (int16_t)(random_below(2 * most) - most);
    if (number > 0 && number < least) return least;
    if (number < 0 && number > -least) return (int16_t)-least;
    return number;
}

/* ---- where a character faces ------------------------------------------------------------------------------------------- */

int32_t place_in_front(const struct character *character, const struct point *place) {
    enum { NEAR = 250, ASIDE = 341, ASIDE_IF_NEAR = 682 };
    const struct object *object = object_of(character);
    int32_t aside = yaw_between(object->angles[1], flat_direction(object->place.x, object->place.z, place->x, place->z));
    uint32_t distance = flat_distance_squared(object->place.x, object->place.z, place->x, place->z);
    int32_t most = distance <= NEAR * NEAR ? ASIDE_IF_NEAR : ASIDE;
    return aside >= -most && aside <= most;
}

int32_t character_faces_axis(const struct character *character) {
    static const int8_t axes[4] = {FACES_PLUS_Z, FACES_PLUS_X, FACES_MINUS_Z, FACES_MINUS_X};
    return axes[((object_of(character)->angles[1] + 512) & 4095) / 1024];
}

/* ---- turning and stepping ---------------------------------------------------------------------------------------------- */

void character_turn_by(struct character *character, int16_t angle) {
    character_take_angles(character);
    character->turning[1] = angle;
}

static void player_turn_to(int32_t direction) {
    enum { MOST = 256 };
    int32_t turn = yaw_between(object_of(the_player())->angles[1], direction);
    character_turn_by(the_player(), (int16_t)(turn > MOST ? MOST : turn < -MOST ? -MOST : turn));
}

/* The camera does not count here, as it does when he walks: up on the stick is always toward growing x. */
void player_turn_with_stick(void) { player_turn_to(2048 - g_stick_angle); }

void player_turn_to_aim(void) {
    const struct character *player = the_player();
    const struct object *object = object_of(player);
    player_turn_to(flat_direction(object->place.x, object->place.z, player->aim.x, player->aim.z));
}

/* To find the nearest of the eight directions it would have to add 256, half of what is between two of them. */
void player_step_with_stick(void) {
    int32_t angle = (int16_t)(g_stick_angle + 128);
    if (angle < 0) angle += 4096;
    const int16_t *step = g_stick_steps[angle >> 9];
    character_move_by(the_player(), step[0], 0, step[1]);
}

void character_move_by(struct character *character, int16_t x, int16_t y, int16_t z) {
    struct object *object = object_of(character);
    object->place.x += x;
    object->place.y += y;
    object->place.z += z;
    object_place_to_fixed(object);
    object_place_to_drawn(object);
}

/* ---- who is near ------------------------------------------------------------------------------------------------------- */

int32_t player_is_near(const struct point *place) {
    enum { NEAR = 256 };
    return distance_squared(place, &object_of(the_player())->place) < NEAR * NEAR;
}

void player_wait_until_near(int32_t x, int32_t z) {
    enum { NEAR = 150 };
    for (;;) {
        const struct point *place = &object_of(the_player())->place;
        if (flat_distance_squared(place->x, place->z, x, z) < NEAR * NEAR) return;
        process_sleep(1);
    }
}

CHECK_WITH(character_exists, "character=g_player")
int32_t character_exists(ref character) {
    for (ref at = ADDRESS(&g_characters); at; at = AT(struct character, at)->next)
        if (at == character) return 1;
    return 0;
}

int32_t alert_enemy_distance_squared(void) {
    enum { SAME_HEIGHT = 256 };
    int32_t nearest = 0x7F00000;
    for (ref at = g_characters; at; at = AT(struct character, at)->next) {
        const struct character *character = AT(struct character, at);
        if (character->played_by == PLAYED_BY_PLAYER || !character->health || character->alert != 1) continue;
        const struct point *place = &object_of(character)->place, *player = &object_of(the_player())->place;
        if (absolute_difference(place->y, player->y) >= SAME_HEIGHT) continue;
        int32_t distance = (int32_t)flat_distance_squared(player->x, player->z, place->x, place->z);
        if (distance < nearest) nearest = distance;
    }
    return nearest;
}

/* There may have been two tunes to choose from once: a random number is drawn, and not used. */
void fight_music_process(void) {
    enum { FIGHT_MUSIC = 264, NEAR = 640, FAR = 1920, CAMERA_NEAR = 512, CAMERA_USUAL = 768 };
    for (;;) {
        if (alert_enemy_distance_squared() < NEAR * NEAR) {
            random_up_to(2);
            music_play_loud(FIGHT_MUSIC);
            int32_t from_camera = (int32_t)distance_squared(&object_of(the_player())->place, &g_camera.place);
            if (SquareRoot0(from_camera) > CAMERA_USUAL) g_camera_distance = CAMERA_NEAR;
            do process_sleep(60);
            while (alert_enemy_distance_squared() < FAR * FAR);
            music_play_loud(FIGHT_MUSIC);
            g_camera_distance = CAMERA_USUAL;
            process_sleep(150);
        }
        process_sleep(15);
    }
}
