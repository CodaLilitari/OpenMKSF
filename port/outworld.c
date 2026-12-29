/* Outworld: what happens in level5.ovr to level7.ovr and with Kano, beside the usual.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "outworld.h"

#include "disc_files.h"
#include "disc_streams.h"
#include "game_loop.h"
#include "game_sounds.h"
#include "gte_matrices.h"
#include "level_drawing.h"
#include "level_start.h"
#include "level_triggers.h"
#include "levels_in_common.h"
#include "process.h"
#include "walls_and_floors.h"

/* ---- how each begins and ends -------------------------------------------------------------------------------------- */

void outworld_gem_lights_place(void) {
    red_gem_light_place(11446, 640, 4682);
    purple_gem_light_place(-729, 2200, -3529);
    carried_gem_light_begin();
}

void outworld_begin(void) {
    fixture_numbered(PORTAL_OPEN)->flags |= FIXTURE_HIDDEN;
    fixture_numbered(PORTAL_CLOSED)->flags &= ~FIXTURE_HIDDEN;
    outworld_gem_lights_place();
}

void outworld_leave_process(void) { leave_level(); }

void outworld_2_begin(void) {}
void outworld_2_leave_process(void) { leave_level(); }

/* These movies are louder than the others. */
enum { LOUDER = 32 };

void outworld_3_begin(void) {}

void outworld_3_leave_process(void) {
    keep_for_next_level();
    picture_goes_dark();
    level_end_as_process();
    movie_region_load("movilib.ovr");
    g_music_volume += LOUDER;
    movie_play("bossroom.str", 1102, 1, 1);
    g_music_volume -= LOUDER;
    movie_region_load("mot_base.ovr");
    level_finish();
}

void outworld_boss_begin(void) {
    process_start(LEVEL_PROCESS, FUNCTION(outworld_boss_light_process), SMALL_STACK);
    process_start(LEVEL_PROCESS, FUNCTION(outworld_boss_process), LARGE_STACK);
}

void outworld_boss_process(void) {
    wait_for_boss_fight(30);
    picture_goes_dark();
    keep_for_next_level();
    level_end_as_process();
    movie_region_load("movilib.ovr");
    g_music_volume += LOUDER;
    movie_play("ending.str", 897, 1, 1);
    g_music_volume -= LOUDER;
    movie_play("credits.str", 1030, 1, 0);
    movie_region_load("mot_base.ovr");
    game_finish();
}

void outworld_boss_light_process(void) {
    process_sleep(1);
    struct moving_light *light = moving_light_new();
    if (!light) return;
    light->place.x = 768;
    light->place.y = -288;
    light->place.z = 0;
    light->red = 3072;
    light->green = light->blue = 0;
    light->reach = 750;
    light->flicker = 255;
    light->frames = 0;
}

/* ---- in the first level -------------------------------------------------------------------------------------------- */

void outworld_portal_open(void) {
    fixture_numbered(PORTAL_CLOSED)->flags |= FIXTURE_HIDDEN;
    fixture_numbered(PORTAL_OPEN)->flags &= ~FIXTURE_HIDDEN;
}

void outworld_bridge_turn(void) {
    process_start_with(LEVEL_PROCESS, FUNCTION(outworld_bridge_turn_process), SMALL_STACK, ADDRESS(&g_outworld_bridge), 0, 0, 0);
}

void outworld_bridge_turn_process(const struct door *bridge) {
    enum { SOUND = 227, FRAMES = 32, WALL_BEFORE = 40, UP = 4096 };
    wall_numbered(WALL_BEFORE)->place.y -= UP;
    solid_moved(wall_numbered(WALL_BEFORE));
    struct short_vector angles = angles_of(fixture_numbered(bridge->fixture));
    play_sound(SOUND, &object_of(the_player())->place);
    for (int i = 0; i < FRAMES; i++) {
        angles.y += 1024 / FRAMES;
        struct fixture *fixture = fixture_numbered(bridge->fixture);
        RotMatrix(&angles, &fixture->placed);
        gte_load_matrix(&fixture->placed);
        solid_follows(floor_numbered(fixture->solid), fixture);
        process_sleep(1);
    }
    stop_sound(SOUND);
}
