/* Sinkiang, the Tunnels and the Gateway: what happens in level8.ovr to level10.ovr and with Tremor, beside the usual.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "sinkiang_to_gateway.h"

#include "blood_and_debris.h"
#include "controllers.h"
#include "disc_streams.h"
#include "distances_and_directions.h"
#include "game_sounds.h"
#include "level_triggers.h"
#include "levels_in_common.h"
#include "process.h"
#include "screen_messages.h"
#include "vector_math.h"
#include "walls_and_floors.h"

/* ---- how each begins and ends -------------------------------------------------------------------------------------- */

void sinkiang_begin(void) {}
void sinkiang_leave_process(void) { leave_level(); }

void tunnels_begin(void) {
    static const uint8_t hidden[] = {16, 18, 20, 21, 22};
    g_tunnels_lift = LIFT_DOWN;
    process_start_with(LEVEL_PROCESS, FUNCTION(tunnels_lift_process), LARGE_STACK, LIFT_UP_AT_FIRST, 0, 0, 0);
    computer_textures_find();
    green_gem_light_place(-6955, -150, 1011);
    red_gem_light_place(6830, -662, 3731);
    purple_gem_light_place(18640, -662, 24);
    carried_gem_light_begin();
    process_start_with(LEVEL_PROCESS, FUNCTION(tunnels_switch_process), SMALL_STACK, 12, 23, 0, 0);
    process_start_with(LEVEL_PROCESS, FUNCTION(tunnels_switch_process), SMALL_STACK, 13, 11, 0, 0);
    process_start(LEVEL_PROCESS, FUNCTION(chunks_process), SMALL_STACK);
    for (unsigned i = 0; i < sizeof hidden; i++) fixture_numbered(hidden[i])->flags = FIXTURE_HIDDEN;
}

void tunnels_leave_process(void) { leave_level(); }

void gateway_begin(void) { process_start(LEVEL_PROCESS, FUNCTION(gateway_leave_process), LARGE_STACK); }

void gateway_leave_process(void) {
    enum { HUM = 236, BEHIND_GATE = 16617 };
    process_sleep(30);
    const struct point gate = {16331, -768, -1038};
    g_sounds_broken_off = 0;
    play_sound(HUM, NULL);
    for (;; process_sleep(1)) {
        sound_goes_on(HUM, quieter_farther_away(&gate, 5));
        if (object_of(the_player())->place.x >= BEHIND_GATE) break;
    }
    leave_level();
}

void gateway_boss_begin(void) { process_start(LEVEL_PROCESS, FUNCTION(gateway_boss_process), LARGE_STACK); }

void gateway_boss_process(void) {
    wait_for_boss_fight(15);
    player_wait_until_near(1840, 0);
    picture_goes_dark();
    keep_for_next_level();
    leave_level_with_movie("trans4.str", 1692);
}

/* ---- in the Tunnels ------------------------------------------------------------------------------------------------ */

static void computer_says(ref text) {
    process_start_with(LEVEL_PROCESS, FUNCTION(computer_begin), LARGE_STACK, text, 0, 0, 0);
}

void tunnels_lift_process(int32_t to) {
    enum { LIFT = 0, FRAMES = 96, STEP = 8 };
    if (!to == !g_tunnels_lift) return;                 /* It is there already. */
    g_tunnels_lift = to;
    if (to == LIFT_DOWN) computer_says(ADDRESS(&g_tunnels_lift_down_text));
    else if (to != LIFT_UP_AT_FIRST) computer_says(ADDRESS(&g_tunnels_lift_up_text));

    const struct point place = fixture_numbered(LIFT)->place;
    play_sound(SOUND_OF_MACHINE, &place);
    int32_t volume = 0;
    for (int i = 0; i < FRAMES; i++) {
        volume = louder_farther_away(&place);
        machine_volume(volume);
        struct fixture *lift = fixture_numbered(LIFT);
        lift->place.y += to == LIFT_DOWN ? STEP : -STEP;
        solid_follows(floor_numbered(lift->solid), lift);
        process_sleep(1);
    }
    machine_stops(&place, volume);
}

void tunnels_switch_process(int32_t handle, int32_t door) {
    enum { SOUND = 251, NEAR = 256, FRAMES = 16, TURNED_BY = 512, DOOR_GOES_UP = 512 };
    struct short_vector angles = angles_of(fixture_numbered(handle));
    angles.z += TURNED_BY / 2;
    RotMatrix(&angles, &fixture_numbered(handle)->placed);
    for (;; process_sleep(1)) {
        const struct point *player = &object_of(the_player())->place;
        if (SquareRoot0(distance_squared(player, &fixture_numbered(handle)->place)) >= NEAR) continue;
        g_prompt_can_be_done = 1;
        g_prompt = ADDRESS(g_tunnels_switch_text);
        g_prompt_frames = 2;
        if (g_pressed & BUTTON_CROSS) break;
    }
    g_pressed &= ~BUTTON_CROSS;
    const struct point place = fixture_numbered(handle)->place;
    g_prompt_can_be_done = 0;
    play_sound(SOUND, &place);
    for (int i = 0; i < FRAMES; i++) {
        struct fixture *moves = fixture_numbered(door);
        moves->place.y -= DOOR_GOES_UP / FRAMES;
        wall_numbered(moves->solid)->place.y -= DOOR_GOES_UP / FRAMES;
        angles.z -= TURNED_BY / FRAMES;
        RotMatrix(&angles, &fixture_numbered(handle)->placed);
        process_sleep(1);
    }
    stop_sound(SOUND);
    process_sleep(30);
}

/* ---- at the Gateway ------------------------------------------------------------------------------------------------ */

void gateway_plank_process(void) {
    enum { PLANK = 4, FRAMES = 32, STEP = 16 };
    const struct point place = fixture_numbered(PLANK)->place;
    play_sound(SOUND_OF_MACHINE, &place);
    g_sounds_broken_off = 0;
    const int32_t floor = fixture_numbered(PLANK)->solid, wall = fixture_numbered(PLANK)->other_solid;
    int32_t volume = 0;
    for (int i = 0; i < FRAMES; i++) {
        volume = quieter_farther_away(&place, 7);
        sound_goes_on(SOUND_OF_MACHINE, volume);
        fixture_numbered(PLANK)->place.x += STEP;
        wall_numbered(wall)->place.x += STEP;
        floor_numbered(floor)->place.x += STEP;
        solid_moved(wall_numbered(wall));
        solid_moved(floor_numbered(floor));
        process_sleep(1);
    }
    machine_stops(&place, volume);
}

/* ---- nothing calls these ------------------------------------------------------------------------------------------- */

int32_t tunnels_distance(const struct point *a, const struct point *b) { return SquareRoot0(distance_squared(a, b)); }

void tunnels_sayings_process(void) {
    enum { SAYINGS = 8 };
    for (;; process_sleep(30)) {
        if (random_up_to(20) < 16) continue;
        g_tunnels_saying_unread = 0;
        speech_play("jaxspch.str", g_tunnels_saying);
        g_tunnels_saying = (g_tunnels_saying + 1) % SAYINGS;
        process_sleep(60);
    }
}
