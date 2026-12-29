/* From the start of the program to the title and into a level, and the loop that goes on all the while.
 *
 * A turn of the loop is a tick, a sixtieth of a second. The vblanks are the clock: a tick waits until there have been as many of
 * them. The game itself only goes on in every other tick. If it is late, the picture of a frame is left out, but never two in a
 * row.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "game_loop.h"

#include "animation_scripts.h"
#include "behaviors.h"
#include "character_making.h"
#include "controllers.h"
#include "disc_files.h"
#include "disc_streams.h"
#include "experience.h"
#include "extras.h"
#include "floor_plans.h"
#include "frame_timing.h"
#include "game_sounds.h"
#include "heap.h"
#include "lengths_and_blends.h"
#include "level_drawing.h"
#include "level_start.h"
#include "numbered_models.h"
#include "objects.h"
#include "particles.h"
#include "pause_menus.h"
#include "picture_buffers.h"
#include "playing_sequences.h"
#include "process.h"
#include "saved_games.h"
#include "script_cues.h"
#include "sound_files.h"
#include "text_fonts.h"
#include "title_and_options.h"
#include "tremor.h"

/* ---- the start --------------------------------------------------------------------------------------------------- */

void game_main(void) {
    program_prepare();
    timing_reset();
    heap_reset();
    pictures_reset();
    disc_start();
    graphics_start();
    video_memory_clear();
    sound_start();
    processes_reset();
    objects_reset();
    characters_reset();
    numbered_models_reset();
    loading_picture_show();
    game_sounds_start();
    card_start();
    controllers_start();
    animations_reset();
    random_do_nothing_at_start();
    level_block_reset();
    title_begin();
    clock_reset();
    for (;;) game_tick();
}

void disc_start(void) { CdInit(); }

void clock_reset(void) {
    g_ticks = g_vblanks = 0;
    g_pictures_drawn = 0;
    g_picture_left_out = 0;
    g_left_out_lately = 0;
    g_vblanks_this_tick = g_most_vblanks = g_vblanks_lost = 0;
}

/* ---- a tick ------------------------------------------------------------------------------------------------------ */

static void go_where_it_goes(void) {
    g_running = ADDRESS(&g_processes);
    switch (g_goes_to) {
    case TO_NEXT_LEVEL:
        characters_reset();
        level_begin();
        player_take_kept();
        break;
    case TO_SAME_LEVEL:
        characters_reset();
        level_begin();
        break;
    case TO_CHECKPOINT:
        characters_reset();
        level_begin_at_checkpoint();
        break;
    case TO_TITLE:
        level_end_as_process();
        title_begin();
        break;
    default:
        title_begin();
    }
}

static void presses_note(void) {
    g_pressed = g_buttons & ~g_buttons_before;
    g_buttons_before = g_buttons;
    if (!g_pressed) return;
    for (int i = 0; i < 7; i++) g_last_presses[i] = g_last_presses[i + 1];
    g_last_presses[7] = g_pressed;
    button_codes_check();
}

static void frame_go_on(void) {
    enum { MOST_AHEAD = 2 };
    g_frames++;
    alarm_tick();
    random_stir();
    timing_processes_begin();
    processes_tick();
    presses_note();
    processes_run();
    timing_processes_end();
    timing_count_pictures();
    timing_animations_begin();
    animations_run();
    timing_animations_end();
    timing_sounds_begin();
    sound_sources_tick();
    timing_sounds_end();
    while (g_vblanks < g_ticks - MOST_AHEAD) random_stir_while_waiting();       /* The interrupts come during these calls. */
    if (g_game_state == GAME_STOPPED || (g_vblanks > g_ticks && !g_picture_left_out)) g_picture_left_out = 1;
    else picture_make();
    g_left_out_lately = g_left_out_lately << 1 | g_picture_left_out;
}

void game_tick(void) {
    if (g_game_state == GAME_LEAVES) {
        go_where_it_goes();
        return;
    }
    g_ticks++;
    controllers_read();
    presses_start_processes();
    if (g_ticks & 1) frame_go_on();
    /* It does not wait for a second after a picture that was left out: there is something to catch up with. */
    while (!g_left_out_lately && g_vblanks < g_ticks) random_stir_while_waiting();
    g_vblanks_this_tick = 0;
}

/* ---- button codes ------------------------------------------------------------------------------------------------ */

/* Whether these were the last eight presses. Then they do not count again. */
static int was_pressed(const uint16_t code[8]) {
    for (int i = 0; i < 8; i++)
        if (g_last_presses[i] != code[i]) return 0;
    g_last_presses[0] = 0;
    return 1;
}

void button_codes_check(void) {
    static const uint16_t health[8] = {BUTTON_CROSS, BUTTON_CROSS, BUTTON_CROSS, BUTTON_CROSS,
                                       BUTTON_SQUARE, BUTTON_SQUARE, BUTTON_SQUARE, BUTTON_SQUARE};
    static const uint16_t movies[8] = {BUTTON_UP, BUTTON_DOWN, BUTTON_LEFT, BUTTON_RIGHT,
                                       BUTTON_R1, BUTTON_R2, BUTTON_R1, BUTTON_R2};
    static const uint16_t cheats[8] = {BUTTON_LEFT, BUTTON_RIGHT, BUTTON_L1, BUTTON_L2,
                                       BUTTON_R1, BUTTON_R2, BUTTON_SQUARE, BUTTON_CIRCLE};
    if (g_game_state == GAME_PLAY && g_cheats_on && was_pressed(health)) {
        experience_level_apply();
        g_energy = 200;
    }
    if (was_pressed(movies)) g_movies_asked_for = 1;
    if (was_pressed(cheats)) g_cheats_asked_for = 1;
}

/* ---- the title and the levels ------------------------------------------------------------------------------------ */

void title_begin(void) {
    g_game_state = GAME_TITLE;
    game_new();
    if (!g_title_shown) {
        settings_from_card();
        effects_volume_set(g_effects_volume);
        music_volume_set(g_music_volume);
    }
    movie_region_load("movilib.ovr");
    level_program_load("level1.ovr");                           /* The title takes some things out of the first level. */
    title_load();
    ClearImage(&AT(struct draw_env, g_draw_env)->clip, 0, 0, 0);
    if (!g_title_shown) g_title_shown = 1;
    if (g_title_shown == 1) {
        movie_play("legal.str", 92, 1, 0);
        movie_play("midway.str", 101, 1, 0);
        g_title_shown++;
    }
    if (!g_title_without_movie) movie_play("title.str", 989, 1, 1);
    g_title_without_movie = 0;

    g_draw_env = ADDRESS(&g_draw_envs[0]);
    VSync(0);
    ClearImage(&g_draw_envs[0].clip, 0, 0, 0);
    g_draw_env = ADDRESS(&g_draw_envs[1]);
    ClearImage(&g_draw_envs[1].clip, 0, 0, 0);
    DrawSync(0);
    VSync(0);
    particles_find_textures();
    fonts_find();
    title_screen_begin();
}

void level_begin(void) {
    g_from_checkpoint = 0;
    level_end_as_process();
    level_load();
    if (g_cheats_on) {
        cheat_experience();
        cheat_weapons();
    }
    floor_plans_load(0);
    g_picture_cleared = 1;
}

void level_object_add(void) {
    struct object *object = object_new(136);
    if (!object) return;
    object->id = LEVEL_OBJECT;
    object->draw = FUNCTION(level_draw);
    object->find_matrix = 0;
    object_add(object);
}

static void objects_free_all(ref at) {
    for (ref next; at; at = next) {
        next = AT(struct object, at)->next;
        object_free(AT(struct object, at));
    }
}

static void characters_free_all(void) {
    for (ref at = g_characters, next; at; at = next) {
        next = AT(struct character, at)->next;
        character_free(AT(struct character, at));
    }
}

void level_end(void) {
    extra_level_ends();
    game_sounds_hush();
    processes_end_all();
    objects_free_all(g_objects);
    objects_free_all(g_other_objects);
    characters_free_all();
    spare_characters_free();
    process_pools_free();
    object_pools_free();
    for (int32_t i = 0; i < MOST_MODELS; i++) numbered_model_drop(i);
    game_sounds_free();
    motion_banks_free();
    level_archive_free();
    pause_reset();
    if (g_level_block) {
        heap_free(AT(void, g_level_block));
        g_level_block = 0;
    }
    free_parts_free();
    floor_plans_free();
    heap_free_all();
    objects_reset();
}

void level_end_as_process(void) {
    stack_big();
    level_end();
    stack_small();
}

void game_stop(void) {
    level_end();
    g_game_state = GAME_STOPPED;
}

void game_stop_as_process(void) {
    stack_big();
    game_stop();
    stack_small();
}

int32_t disc_files_largest(const ref *names, int32_t count) {
    int32_t largest = -1;
    archive_open("sf.cdf");
    for (int32_t i = 0; i < count; i++) {
        int32_t bytes = archive_file_bytes(AT(const char, names[i]));
        if (bytes > largest) largest = bytes;
    }
    return largest;
}

void unused_process_1(void) { process_end(); }
void unused_process_2(void) { process_end(); }

/* ---- the lists that every frame goes through --------------------------------------------------------------------- */

void objects_reset(void) {
    g_objects = g_before_objects = 0;
    g_other_objects = g_before_other_objects = 0;
    g_free_parts = g_before_free_parts = 0;
    g_free_characters = g_free_things = 0;
    g_free_part_count = 0;
    g_drawn_ids = -1;
    g_object_count = g_most_objects = 0;
    g_part_count = g_most_parts = 0;

    g_camera.place = g_camera.speed = (struct point){0};
    for (int i = 0; i < 3; i++) g_camera.angles[i] = g_camera.turning[i] = 0;
    object_place_to_fixed(&g_camera);
    g_camera.id = CAMERA_OBJECT;
    g_camera.draw = FUNCTION(draw_nothing);
    g_camera.next = g_camera.previous = 0;
    g_camera.parts = 0;
    g_camera.next_animated = g_camera.previous_animated = 0;
    g_camera.animate = 0;
}

/* The part keeps its place but for x, which `above` takes over. */
void part_put_above(struct part *part, struct part *above) {
    ref me = ADDRESS(part), it = ADDRESS(above);
    above->next = part->next;
    above->previous = part->previous;
    above->parts = me;
    above->parent = part->parent;
    above->object = part->object;
    if (part->parent && AT(struct part, part->parent)->parts == me) AT(struct part, part->parent)->parts = it;
    if (part->next) AT(struct part, part->next)->previous = it;
    if (part->previous) AT(struct part, part->previous)->next = it;
    part->next = part->previous = 0;
    part->parent = it;
    above->place[0] = part->place[0];
    above->place[1] = above->place[2] = 0;
    part->place[0] = 0;
}

void animations_reset(void) {
    motions_reset();
    g_animated.next_animated = g_animated.previous_animated = 0;
    g_animated_ids = -1;
    if (scripts_men_count() != scripts_women_count()) fault(0x3018);
}

void animations_run(void) {
    g_running = ADDRESS(&g_processes);
    for (ref at = g_animated.next_animated, next; at; at = next) {
        struct object *object = AT(struct object, at);
        next = object->next_animated;
        if (object->id & g_animated_ids && !(object->flags & OBJECT_STANDS_STILL)) CALL(object->animate, at);
    }
}
