/* The Sewers: what happens in level2.ovr to level4.ovr and in the hall of Tasia, beside the usual.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "sewers.h"

#include "blows.h"
#include "codes_and_clues.h"
#include "distances_and_directions.h"
#include "follow_camera.h"
#include "game_sounds.h"
#include "inventory.h"
#include "items_taken_and_used.h"
#include "level_start.h"
#include "levels_in_common.h"
#include "process.h"
#include "shooting.h"
#include "texture_files.h"
#include "vector_math.h"
#include "walls_and_floors.h"

/* ---- how each begins and ends -------------------------------------------------------------------------------------- */

/* Waits until he stands near a place. Its height has to be just right, so he has to have come down there. */
static void wait_until_he_is_at(int32_t x, int32_t y, int32_t z) {
    enum { NEAR = 250 };
    for (;; process_sleep(1)) {
        const struct point *place = &object_of(the_player())->place;
        if (place->y == y && flat_distance_squared(place->x, place->z, x, z) < NEAR * NEAR) return;
    }
}

void sewers_begin(void) {
    computer_textures_find();
    g_keypad_in_use = 0;
    g_computer_notice = 0;
}

void sewers_leave_process(void) {
    wait_until_he_is_at(25520, 768, 9999);
    leave_level();
}

void sewer_2_begin(void) {}
void sewer_2_leave_process(void) { leave_level(); }

void sewer_3_begin(void) {
    g_film_frames = 4;
    process_start(LEVEL_PROCESS, FUNCTION(sewer_3_leave_process), LARGE_STACK);
}

void sewer_3_leave_process(void) {
    wait_until_he_is_at(10183, -1024, -6457);
    leave_level();
}

void sewer_boss_begin(void) {
    process_start(LEVEL_PROCESS, FUNCTION(sewer_boss_process), LARGE_STACK);
    process_start(LEVEL_PROCESS, FUNCTION(sewer_boss_detonators_process), SMALL_STACK);
}

void sewer_boss_process(void) {
    wait_for_boss_fight(30);
    picture_goes_dark();
    keep_for_next_level();
    leave_level_with_movie("trans2.str", 1047);
}

/* ---- what moves in the third level --------------------------------------------------------------------------------- */

/* The places in the texture go on along x. None gets below 0 or above 255 here: then the original would spoil what is beside it. */
static uint32_t slid(uint32_t uv, int32_t by) { return (uv & ~0xFFu) | ((uv & 0xFF) + by); }

static void slide_word(uint16_t *uv, int32_t by) {
    uint32_t word;
    memcpy(&word, uv, sizeof word);
    word = slid(word, by);
    memcpy(uv, &word, sizeof word);
}

void sewer_3_fixture_slide_texture(int32_t fixture, int32_t by) {
    const struct fixture *slides = fixture_numbered(fixture);
    struct level_face *face = AT(struct level_face, slides->faces);
    for (int32_t i = 0; i < slides->face_count; i++, face++) {
        slide_word(&face->uv_0, by);
        slide_word(&face->uv_1, by);
        face->uv_2 = slid(face->uv_2, by);
        face->uv_3 = slid(face->uv_3, by);
    }
}

/* The leaves themselves stay where they are. Only their textures slide, and the walls that go with them. */
void sewer_3_leaves_slide_process(const struct door *leaf, const struct door *other) {
    enum { SOUND = 70, FRAMES = 32 };
    const int32_t one = leaf->fixture, two = other->fixture;
    struct short_vector way = g_sewer_3_leaf_way;
    play_sound(SOUND, &fixture_numbered(two)->place);
    short_vector_turn(fixture_numbered(two)->angles[1], &way);
    way.x >>= 4;
    way.y >>= 4;
    way.z >>= 4;
    for (int i = 0; i < FRAMES; i++) {
        if (g_press_goes_on) the_player()->flags |= FLAGS_OF_PRESS_USED;
        if (i < FRAMES - 1) {
            sewer_3_fixture_slide_texture(one, -1);
            sewer_3_fixture_slide_texture(two, -1);
        }
        struct solid *wall_one = wall_numbered(fixture_numbered(one)->solid);
        struct solid *wall_two = wall_numbered(fixture_numbered(two)->solid);
        wall_two->place.x += way.x;
        wall_two->place.z += way.z;
        wall_one->place.x -= way.x;
        wall_one->place.z -= way.z;
        solid_moved(wall_two);
        solid_moved(wall_one);
        process_sleep(1);
        wall_tests_forget();
    }
}

void sewer_3_wall_take_away(int32_t wall) {
    enum { UP = 1000 };
    wall_numbered(wall)->place.y -= UP;
    solid_moved(wall_numbered(wall));
}

void sewer_3_bridge_turn_process(const struct door *bridge) {
    enum { FRAMES = 32, FIRST_BRIDGE = 15 };
    static const uint8_t walls_before[3] = {31, 17, 18};                        /* each keeps him from where the bridge will be */
    const struct point place = fixture_numbered(bridge->fixture)->place;
    play_sound(SOUND_OF_MACHINE, &place);
    struct short_vector angles = angles_of(fixture_numbered(bridge->fixture));
    g_sounds_broken_off = 0;
    const int32_t wall = fixture_numbered(bridge->fixture)->other_solid, floor = fixture_numbered(bridge->fixture)->solid;
    int32_t volume = 0;
    for (int i = 0; i < FRAMES; i++) {
        volume = louder_farther_away(&place);
        sound_goes_on(SOUND_OF_MACHINE, volume);
        angles.y -= 1024 / FRAMES;
        struct fixture *fixture = fixture_numbered(bridge->fixture);
        RotMatrix(&angles, &fixture->placed);
        solid_follows(wall_numbered(wall), fixture);
        solid_follows(floor_numbered(floor), fixture);
        process_sleep(1);
    }
    machine_stops(&place, volume);
    const int32_t number = bridge->fixture - FIRST_BRIDGE;
    if (number >= 0 && number < 3) sewer_3_wall_take_away(walls_before[number]);
}

/* ---- in the hall of Tasia ------------------------------------------------------------------------------------------ */

void sewer_boss_detonator_place(void) {
    const int32_t x = 550 + random_below(900), z = random_below(1300) - 820;
    item_place(ITEM_DETONATOR, 0, x, -96, z);
    g_detonator_taken = 0;
}

void sewer_boss_detonators_process(void) {
    sewer_boss_detonator_place();
    for (;; process_sleep(90))
        if (g_ammunition[AMMUNITION_DETONATORS] <= 0 && g_detonator_taken) sewer_boss_detonator_place();
}

/* ---- nothing calls these ------------------------------------------------------------------------------------------- */

void sewer_boss_skip(void) { level_finish(); }

void sewer_boss_blast_process(const struct shot *shot) {
    enum { REACH_SQUARED = 500 * 500, BLOW = 0x2002 };
    const struct point *place = (const struct point *)&shot->place;
    process_sleep(2);
    camera_shake(1, 0);
    /* It begins with the head of the list, as if that were a character, too: a mistake. */
    for (ref at = ADDRESS(&g_characters); at; at = AT(struct character, at)->next) {
        struct character *character = AT(struct character, at);
        if (character->health <= 0) continue;
        struct object *object = object_of(character);
        if (is_player(character)) {
            blast_hurts(character, distance_squared(&object->place, place), shot->ammunition, shot);
            continue;
        }
        const uint32_t far = flat_distance_squared(object->place.x, object->place.z, place->x, place->z);
        if (far >= REACH_SQUARED) continue;
        blow_lands(object_of(the_player()), object, 0, (const struct short_vector *)object->angles, BLOW + shot->ammunition,
                   (REACH_SQUARED - far) / 50);
    }
}
