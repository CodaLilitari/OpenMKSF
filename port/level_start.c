/* How levels begin and end, and what is kept of the game meanwhile.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "level_start.h"

#include "animation_scripts.h"
#include "arms_glow.h"
#include "behaviors.h"
#include "character_making.h"
#include "controllers.h"
#include "disc_files.h"
#include "disc_streams.h"
#include "enemy_posts.h"
#include "enemy_presence.h"
#include "experience.h"
#include "floor_plans.h"
#include "follow_camera.h"
#include "game_loop.h"
#include "game_sounds.h"
#include "inventory.h"
#include "inventory_screen.h"
#include "level_drawing.h"
#include "level_geometry.h"
#include "level_triggers.h"
#include "numbered_models.h"
#include "objects.h"
#include "pause_menus.h"
#include "picture_buffers.h"
#include "process.h"
#include "saved_games.h"
#include "screen_messages.h"
#include "shooting.h"
#include "text_fonts.h"
#include "texture_files.h"
#include "walls_and_floors.h"
#include "warehouse.h"

static const struct level *level_now(void) { return AT(const struct level, AT(struct level_file, g_level)->level); }

/* ---- what is kept of the game ------------------------------------------------------------------------------------------ */

enum { FULL_ENERGY = 180, FADE_FRAMES = 34 };

void game_new(void) {
    g_lives = g_difficulty == DIFFICULTY_EASY ? 5 : g_difficulty == DIFFICULTY_HARD ? 1 : 3;
    g_level_number = LEVEL_WAREHOUSE;
    g_kept.area = 0;
    g_kept.start = g_warehouse.start;                   /* whatever is there now: that level's program comes later */
    g_kept.health = 5000;
    g_kept.experience_level = g_experience_level = 0;
    g_kept.experience = g_experience = 0;
    for (int i = 0; i < 6; i++) g_kept.ammunition[i] = g_ammunition[i] = 0;
    for (int i = 0; i < 4; i++) g_kept.medipaks[i] = g_medipaks[i] = 0;
    g_kept.weapons = g_weapons_at_end = 1 << WEAPON_NONE;
    g_kept.level_marks = 1;
    g_kept.items[0] = -1;
    g_kept.item_marks[0] = 0;
}

/* Whether somebody who came from a post of this area is still alive */
static int is_alive(int32_t post) {
    for (int i = 0; i < 30; i++)
        if (g_enemy_notes[i].health > 0 && g_enemy_notes[i].post == post) return 1;
    return 0;
}

/* A bit for each post of an area whose enemy has not come yet, or is alive. The bits of the others are lost with this. */
static uint32_t enemies_left_in(const struct enemy_area *area) {
    const struct enemy_post *posts = AT(struct enemy_post, area->posts);
    uint32_t left = 0;
    for (int32_t i = 0; i < area->post_count; i++)
        if (posts[i].made == 0 || (posts[i].made == 1 && is_alive(i))) left |= 1u << i;
    return left;
}

void game_keep(int32_t x, int32_t y, int32_t z, int16_t checkpoint) {
    if (checkpoint) {
        process_start(LEVEL_PROCESS, FUNCTION(checkpoint_text_process), 124);
        g_kept.health = the_player()->health;
        g_kept.weapons = the_player()->weapons | 1 << WEAPON_NONE;
    } else {
        g_kept.health = g_health_at_end;
        g_kept.weapons = g_weapons_at_end;
    }
    broken_fixtures_keep();
    g_start_place.x = x;
    g_start_place.y = y;
    g_start_place.z = z;
    g_start_angles.x = g_start_angles.y = g_start_angles.z = 0;
    g_kept.area = g_area;
    g_kept.level_marks = g_level_marks;

    for (int i = 0; i < 6; i++) g_kept.ammunition[i] = g_ammunition[i];
    for (int i = 0; i < 4; i++) g_kept.medipaks[i] = g_medipaks[i];
    int32_t count = 0;
    for (; count < g_carried_count; count++) {
        g_kept.items[count] = g_carried[count].item;
        g_kept.item_marks[count] = g_carried[count].marks;
    }
    g_kept.items[count] = -1;

    const struct enemy_area *areas = AT(struct enemy_area, AT(struct enemy_posts, level_now()->posts)->areas);
    for (int32_t i = 0; i < 4; i++)
        g_kept.enemies_left[i] = i == g_area ? enemies_left_in(&areas[i]) : g_enemies_left_elsewhere[i];
    g_kept.items_left = g_items_left;
    g_kept.experience_level = g_experience_level;
    g_kept.experience = g_experience;
    g_kept.energy = g_energy;
}

/* The program of the next level is not there yet, so this place is only whatever the old one has there. level_load puts it
 * right. */
void game_keep_for_next_level(void) {
    const struct point start = AT(struct level, g_level_files[g_level_number].level)->start;
    g_area = 0;
    g_level_marks = 0;
    g_items_left = 0xFFFFFFFF;
    game_keep(start.x, start.y, start.z, 0);
}

CHECK_WITH(player_take_kept, "g_cheats_on=1")
void player_take_kept(void) {
    the_player()->weapons = g_weapons_at_end = g_kept.weapons;
    for (int i = 0; i < 6; i++) g_ammunition[i] = g_kept.ammunition[i];
    for (int i = 0; i < 4; i++) g_medipaks[i] = g_kept.medipaks[i];
    int32_t count = 0;
    for (; g_kept.items[count] != -1; count++)
        g_carried[count] = (struct carried_item){g_kept.items[count], g_kept.item_marks[count]};
    g_carried_count = count;
    g_experience_level = g_kept.experience_level;
    g_experience = g_kept.experience;
    g_energy = g_kept.energy;
    experience_level_apply();
    the_player()->health = g_kept.health;
    if (g_cheats_on) {
        cheat_experience();
        cheat_weapons();
    }
}

void level_begin_at_checkpoint(void) {
    broken_fixtures_take_kept();
    g_from_checkpoint = 1;
    g_area = g_kept.area;
    level_load();
    g_level_marks = g_kept.level_marks;
    g_kept.energy = FULL_ENERGY;
    g_kept.health = g_experience_levels[g_kept.experience_level].health;
    player_take_kept();
    floor_plans_load(0);
    g_from_checkpoint = 0;
}

/* ---- what is broken ------------------------------------------------------------------------------------------------------ */

void broken_fixtures_keep(void) { memcpy(g_broken_fixtures_kept, g_broken_fixtures, sizeof g_broken_fixtures); }
void broken_fixtures_take_kept(void) { memcpy(g_broken_fixtures, g_broken_fixtures_kept, sizeof g_broken_fixtures); }

void broken_fixtures_apply(void) {
    enum { MOST_FIXTURES = 256, OUT_OF_THE_WAY = 32000 };
    struct fixture *fixtures = AT(struct fixture, g_fixtures);
    for (int32_t i = 0; i < MOST_FIXTURES; i++) {
        if (!(g_broken_fixtures[g_area][i / 8] >> i % 8 & 1)) continue;
        struct fixture *fixture = &fixtures[i];
        if (fixture->broken == -1) {
            fixture->face_count = 0;
        } else {
            fixture->face_count = fixtures[fixture->broken].face_count;
            fixture->faces = fixtures[fixture->broken].faces;
        }
        struct solid *wall = &AT(struct solid, g_walls)[fixture->solid];
        wall->place.y = OUT_OF_THE_WAY;
        solid_moved(wall);
    }
}

/* ---- a level begins ------------------------------------------------------------------------------------------------------ */

/* Its program, and all in it as at the beginning */
static void load_anew(void) {
    const struct level_file *file = &g_level_files[g_level_number];
    g_level = ADDRESS(file);
    level_program_load(AT(const char, file->program));
    const struct point start = level_now()->start, angles = level_now()->start_angles;
    g_start_place.x = start.x;
    g_start_place.y = start.y;
    g_start_place.z = start.z;
    g_start_angles.x = angles.x;
    g_start_angles.y = angles.y;
    g_start_angles.z = angles.z;
    for (int i = 0; i < 4; i++) g_kept.enemies_left[i] = g_enemies_left_elsewhere[i] = 0xFFFFFFFF;
    g_triggers_left = 0xFFFFFFFF;
    g_kept.items_left = 0xFFFFFFFF;
    g_area = 0;
    g_level_marks = 0;
    memset(g_broken_fixtures, 0, sizeof g_broken_fixtures);
    broken_fixtures_keep();
}

/* It plays by itself: the buttons come from a file. */
static void begin_demo(void) {
    g_demo = 1;
    g_demo_over = 0;
    g_demo_buttons = ADDRESS(level_archive_find("demo_1.bin"));
    g_demo_tick = 0;
    g_demo_asked_for = 0;
    process_start(LEVEL_PROCESS, FUNCTION(demo_process), 124);
}

void level_load(void) {
    if (!g_from_checkpoint) load_anew();
    level_set_defaults();
    level_load_files();
    level_sequences_load();
    broken_fixtures_apply();
    level_load_models();
    level_load_motions();
    if (g_level_number == LEVEL_WAREHOUSE) {
        g_level_numbers_unread[1] = 512;
        g_level_numbers_unread[2] = 250;
    }
    CALL(level_now()->begin);
    level_faces_find_textures();
    enemy_posts_start();
    wall_tests_forget();
    if (g_kept.area) {                                  /* The Warehouse, at a checkpoint */
        g_area_is_loaded = 1;
        process_start(LEVEL_PROCESS, FUNCTION(triggers_process), 124);
        floor_plans_load(0);
        process_start(LEVEL_PROCESS, FUNCTION(area_begin_again_process), 124);
        warehouse_area_enter(g_kept.area);
    } else {
        triggers_begin();
        level_object_add();
    }
    level_items_place();
    prompt_begin();
    arms_glow_find_textures();
    fonts_find();
    camera_start();
    g_camera_mode = 1;
    status_begin();
    kombo_presses_begin();
    g_music_allowed = 1;
    music_play(level_now()->music);
    disc_rest();
    process_start_with(LEVEL_PROCESS, FUNCTION(fade_in_process), 124, 0, 0, 0, 0);
    effects_begin_anew();
    if (g_demo_asked_for) begin_demo();
}

void level_set_defaults(void) {
    g_level_light_red = g_level_light_green = g_level_light_blue = 32;
    g_fog_near = 8000;
    g_fog_far = 12000;
    g_picture_cleared = 1;
    g_view_kept = 0;
    g_tints_palettes = 0;
    g_game_state = GAME_PLAY;
    level_samples_load();
    g_level_numbers_unread[0] = 0;
    g_level_numbers_unread[1] = 1024;
    g_level_numbers_unread[2] = 400;
    g_level_zero_unread = 0;
    g_level_zero_unread_2 = 0;
    g_level_zero_unread_3 = 0;
    g_draw_fixtures = FUNCTION(fixtures_draw);
    g_draw_leaves = FUNCTION(leaves_draw);
    g_draw_after_level = FUNCTION(draw_after_level_nothing);
    g_camera_mode = 0;
    g_background_red = g_background_green = g_background_blue = 0;
    alarm_end();
}

void level_load_files(void) {
    enum { TEXTURE_BYTES = 530000 };
    const struct level *level = level_now();
    const ref *geometry = AT(const ref, level->geometry);
    int32_t geometry_bytes = disc_files_largest(geometry, level->areas);
    speech_stop();
    if (!g_from_checkpoint) {                           /* else they are still there */
        textures_reset();
        textures_load(AT(const char, level->textures), TEXTURE_BYTES);
    }
    level_geometry_load(AT(const char, geometry[g_kept.area]), &g_level_nodes, &g_geometry_file_unused, geometry_bytes);
    if (level->texture_films) texture_films_start(AT(const char, level->texture_films));
    level_archive_load(AT(const char, level->archive));
    player_make(WHO_JAX);
}

void level_load_models(void) {
    for (const int16_t *number = g_models_always; *number != -1; number++) numbered_model(*number);
    for (const int16_t *number = AT(const int16_t, level_now()->models); *number != -1; number++) numbered_model(*number);
}

void level_load_motions(void) {
    for (const int16_t *bank = AT(const int16_t, level_now()->motion_banks); *bank != -1; bank++) motion_bank_load(*bank);
}

void level_items_place(void) {
    const struct placed_item *items = AT(const struct placed_item, level_now()->items);
    if (!items) return;
    for (int32_t i = 0; items[i].item != NO_MORE_ITEMS; i++) {
        const struct placed_item *item = &items[i];
        if (!(g_kept.items_left >> i & 1)) continue;
        if (item->only_for && item->only_for != the_player()->model) continue;
        item_place(item->item, item->marks, item->place.x, item->place.y, item->place.z);
    }
    g_items_left = g_kept.items_left;
}

void level_item_taken(const struct object *item) {
    const struct placed_item *items = AT(const struct placed_item, level_now()->items);
    for (int32_t i = 0; items[i].item != NO_MORE_ITEMS; i++) {
        const struct point *place = &items[i].place;
        if (place->x != item->place.x || place->y != item->place.y || place->z != item->place.z) continue;
        g_items_left &= ~(1u << i);
        return;
    }
}

void area_begin_again_process(void) {
    process_sleep(5);
    warehouse_area_enter(g_kept.area);
    g_area_is_loaded = 0;
}

/* ---- and ends ------------------------------------------------------------------------------------------------------------ */

static void leave_to(int32_t where) {
    g_game_state = GAME_LEAVES;
    g_goes_to = where;
}

void level_finish(void) {
    level_end_as_process();
    process_sleep(2);
    g_kept.area = 0;
    g_level_number++;
    inventory_drop_keys();
    game_keep_for_next_level();
    permanent_sequences_load();
    save_between_levels();
    loading_message_show();
    pause_game(PAUSE_LEAVING);
    level_end_as_process();
    leave_to(TO_NEXT_LEVEL);
}

void game_finish(void) {
    level_end_as_process();
    permanent_sequences_load();
    g_level_number = GAME_IS_WON;
    save_between_levels();
    g_level_number = LEVEL_WAREHOUSE;
    g_kept.area = 0;
    inventory_drop_keys();
    process_start_with(LEVEL_PROCESS, FUNCTION(fade_out_process), 124, 0, 0, 0, 0);
    process_sleep(FADE_FRAMES);
    level_end_as_process();
    loading_message_show();
    pause_game(PAUSE_LEAVING);
    leave_to(TO_TITLE);
}

/* ---- texts over the game ------------------------------------------------------------------------------------------------- */

static struct object *screen_message_new(int32_t bytes, ref draw) {
    struct object *object = object_new(bytes);
    if (!object) return NULL;
    object->id = SCREEN_MESSAGE_OBJECT;
    object->draw = object->draws_as = draw;
    return object;
}

static void text_set(struct object *object, const char *text) {
    memcpy(((struct text_object *)object)->text, text, strlen(text) + 1);
}

/* "checkpoint" blinks at the top of the screen. */
void checkpoint_text_process(void) {
    enum { TIMES = 20, FRAMES = 5 };
    struct object *object = screen_message_new(138, FUNCTION(checkpoint_text_draw));
    if (!object) return;
    text_set(object, g_text_line);                      /* What was written last, by whomever: nobody ever sees it here. */
    object_add(object);
    for (int i = 0; i < TIMES; i++) {
        text_set(object, " ");
        process_sleep(FRAMES);
        text_set(object, "checkpoint");
        process_sleep(FRAMES);
    }
    process_sleep(30);
    object_free(object);
}

void checkpoint_text_draw(const struct text_object *text) {
    g_text_red = g_text_green = g_text_blue = 128;
    g_text_x = g_text_left = 200;
    g_text_y = 35;
    text_draw_thin_centered(text->text);
}

void demo_process(void) {
    object_add(screen_message_new(128, FUNCTION(demo_text_draw)));
    while (!g_demo_over) process_sleep(1);
    process_start_with(PAUSE_PROCESS, FUNCTION(fade_out_process), 124, 0, 0, 0, 0);
    process_sleep(FADE_FRAMES);
    level_end_as_process();
    loading_message_show();
    level_end_as_process();
    enemies_start_over();
    g_demo = 0;
    leave_to(TO_TITLE);
}

void demo_text_draw(void) {
    g_text_letter_width = 11;
    g_text_line_height = 15;
    g_text_cell_width = g_text_cell_height = 11;
    g_text_depth = 0;
    g_text_red = g_text_green = g_text_blue = 128;
    g_text_x = g_text_left = 0;
    g_text_y = 206;
    text_draw_thin_centered("DEMO MODE");
}

/* ---- cheats -------------------------------------------------------------------------------------------------------------- */

void cheat_weapons(void) {
    for (const int16_t *item = g_cheat_items; *item != -1; item++) inventory_take(*item, 0);
    for (int i = 0; i < 6; i++) g_ammunition[i] = 999;
    g_item_name_frames = 0;                             /* Nothing is said about all that. */
    g_message_is_new = -1;
}

void cheat_experience(void) {
    uint32_t enough = g_experience_levels[LAST_EXPERIENCE_LEVEL - 1].next;
    if (g_experience < enough) g_experience = enough;
    g_experience_level = LAST_EXPERIENCE_LEVEL;
    experience_level_apply();
}

void cheat_lives(void) { g_lives = 99; }
void cheat_invisible(void) { g_player_is_invisible = 1; }
void cheat_level_marks(void) { g_level_marks = 0xFF; }
