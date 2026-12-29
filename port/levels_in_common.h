/* What the programs of several levels have in common: how they end, and how things move that are built into them. In the original
 * each of these functions has it all for itself.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKSF_LEVELS_IN_COMMON_H
#define MKSF_LEVELS_IN_COMMON_H

#include "disc_files.h"
#include "disc_streams.h"
#include "distances_and_directions.h"
#include "follow_camera.h"
#include "game.h"
#include "game_loop.h"
#include "game_sounds.h"
#include "level_geometry.h"
#include "level_start.h"
#include "level_triggers.h"
#include "library.h"
#include "picture_buffers.h"
#include "process.h"
#include "texture_files.h"
#include "walls_and_floors.h"

/* By what they need of the stack */
enum { SMALL_STACK = 124, LARGE_STACK = 500 };

/* ---- how a level ends ---------------------------------------------------------------------------------------------- */

/* What he takes along into the next one */
static inline void keep_for_next_level(void) {
    g_weapons_at_end = the_player()->weapons | 1 << WEAPON_NONE;
    g_health_at_end = the_player()->health;
}

static inline void picture_goes_dark(void) {
    process_start_with(LEVEL_PROCESS, FUNCTION(fade_out_process), SMALL_STACK, 0, 0, 0, 0);
    process_sleep(32);
}

static inline void leave_level(void) {
    keep_for_next_level();
    picture_goes_dark();
    level_finish();
}

/* The movie needs the memory that the level has, and the place where the player's motions are. */
static inline void leave_level_with_movie(const char *movie, int32_t frames) {
    level_end_as_process();
    movie_region_load("movilib.ovr");
    movie_play(movie, frames, 1, 1);
    movie_region_load("mot_base.ovr");
    level_finish();
}

/* Waits until the boss has come, and then until he is dead. `frames` is how often it looks for him. */
static inline void wait_for_boss_fight(int32_t frames) {
    enum { MUSIC_OF_VICTORY = 266 };
    process_sleep(1);
    g_camera_mode = CAMERA_WATCHES_FIGHT;
    while (!g_boss) process_sleep(frames);
    do process_sleep(1); while (g_boss);
    music_play(MUSIC_OF_VICTORY);
    process_sleep(30);
}

/* ---- as it begins -------------------------------------------------------------------------------------------------- */

static inline void computer_textures_find(void) { texture_find("hud", &g_computer_texture, &g_computer_palette); }

/* The light of the gems that he carries. He has none yet. */
static inline void carried_gem_light_begin(void) {
    struct moving_light *light = moving_light_new();
    g_carried_gem_light = ADDRESS(light);
    light->frames = 0;
    light->red = light->green = light->blue = 0;
    light->reach = 0;
    light->flicker = 0;
    process_start(LEVEL_PROCESS, FUNCTION(carried_gem_light_process), SMALL_STACK);
}

/* ---- what is built in ---------------------------------------------------------------------------------------------- */

static inline struct fixture *fixture_numbered(int32_t number) { return AT(struct fixture, g_fixtures) + number; }
static inline struct solid *wall_numbered(int32_t number) { return AT(struct solid, g_walls) + number; }
static inline struct solid *floor_numbered(int32_t number) { return AT(struct solid, g_floors) + number; }

static inline struct short_vector angles_of(const struct fixture *fixture) {
    return (struct short_vector){fixture->angles[0], fixture->angles[1], fixture->angles[2], 0};
}

/* A wall or a floor goes where its fixture is now. */
static inline void solid_follows(struct solid *solid, const struct fixture *fixture) {
    solid->placed = fixture->placed;
    solid_moved(solid);
}

/* ---- the sound of machines ----------------------------------------------------------------------------------------- */

enum { SOUND_OF_MACHINE = 205, SOUND_AS_MACHINE_STOPS = 206, LOUDEST_MACHINE = 120 };

static inline int32_t player_distance_from(const struct point *place) {
    const struct point *player = &object_of(the_player())->place;
    return SquareRoot0(flat_distance_squared(player->x, player->z, place->x, place->z));
}

static inline void machine_volume(int32_t volume) { sound_group_volume(GROUP_MACHINES, 0, volume); }

/* The sound has to begin again after a menu has been open. */
static inline void sound_goes_on(int32_t sound, int32_t volume) {
    if (g_sounds_broken_off) {
        g_sounds_broken_off = 0;
        stop_sound(sound);
        play_sound(sound, NULL);
    }
    machine_volume(volume);
}

static inline void machine_stops(const struct point *place, int32_t volume) {
    stop_sound(SOUND_OF_MACHINE);
    play_sound(SOUND_AS_MACHINE_STOPS, place);
    machine_volume(volume);
}

/* A mistake, in all likelihood: the farther away he is, the louder. The Gateway has it the other way round. */
static inline int32_t louder_farther_away(const struct point *place) {
    const int32_t volume = player_distance_from(place) >> 3;
    return volume > LOUDEST_MACHINE ? LOUDEST_MACHINE : volume;
}

/* The loudest next to it, and a step quieter for every 1 << shift that he is away */
static inline int32_t quieter_farther_away(const struct point *place, int32_t shift) {
    const int32_t volume = LOUDEST_MACHINE - (player_distance_from(place) >> shift);
    return volume < 0 ? 0 : volume;
}

#endif
