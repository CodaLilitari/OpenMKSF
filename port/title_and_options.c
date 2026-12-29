/* The title screen and its options: controller, sound, game settings, saved games. And the lines of text that other menus put
 * on the screen as objects.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "title_and_options.h"

#include "controllers.h"
#include "disc_files.h"
#include "disc_streams.h"
#include "extras.h"
#include "flat_drawing.h"
#include "game_loop.h"
#include "game_sounds.h"
#include "inventory.h"
#include "level_start.h"
#include "objects.h"
#include "packets.h"
#include "picture_buffers.h"
#include "playing_sequences.h"
#include "process.h"
#include "saved_games.h"
#include "screen_messages.h"
#include "shooting.h"
#include "sound_files.h"
#include "text_fonts.h"
#include "texture_files.h"
#include "vector_math.h"

enum { STACK_WORDS = 124 };                                     /* of the processes that fade the picture */
enum { MUSIC_OF_THE_TITLE = 264 };
enum { SCREEN_WIDTH = 512, SCREEN_HEIGHT = 240 };

/* These letters are signs for the buttons (text_fonts.h). */
#define SIGN_CROSS "\001"
#define SIGN_TRIANGLE "\004"

/* ---- what all of them have --------------------------------------------------------------------------------------- */

void menu_object_add(int32_t id, ref draw) {
    struct object *object = object_new(128);
    object->id = id;
    object->draw = object->draws_as = draw;
    object_add(object);
}

void menu_line_draw(int32_t x, int32_t y, int chosen, const char *text) {
    g_text_x = g_text_left = x;
    g_text_y = y;
    g_text_red = g_text_green = g_text_blue = chosen ? MENU_LIGHT : MENU_DARK;
    text_draw_thin_centered(text);
}

/* Up and down, but not past the ends */
static void line_choose(int16_t *line, int32_t last) {
    if (g_pressed & BUTTON_UP && --*line < 0) *line = 0;
    if (g_pressed & BUTTON_DOWN && ++*line > last) *line = last;
}

static void sound_of_moving(void) { play_sound(SOUND_MENU_MOVES, NULL); }
static void sound_of_choosing(void) { play_sound(SOUND_MENU_CHOSEN, NULL); }

/* x and y move on to the far corner of the texture. */
static void draw(int32_t texture, int32_t palette, int32_t *x, int32_t *y, uint8_t brightness, int32_t depth) {
    flat_texture_draw(ADDRESS(packet_new()), texture, palette, x, y, brightness, brightness, brightness, order_entry(depth));
}

/* From which set the textures come */
struct texture_set { uint16_t first_texture, first_palette; };

static struct texture_set use_textures_of_title(void) {
    const struct texture_set before = {g_first_texture, g_first_palette};
    g_first_texture = g_title_first_texture;
    g_first_palette = g_title_first_palette;
    return before;
}

static void use_textures_again(struct texture_set before) {
    g_first_texture = before.first_texture;
    g_first_palette = before.first_palette;
}

/* All of the screen: eight textures in two rows */
static void background_draw(int32_t texture, int32_t palette) {
    enum { BRIGHTNESS = 96, DEPTH = 256 };
    for (int32_t top = 0; top < SCREEN_HEIGHT; top += 120) {
        int32_t x = 0;
        for (int i = 0; i < 4; i++) {
            int32_t y = top;
            draw(texture++, palette, &x, &y, BRIGHTNESS, DEPTH);
        }
    }
}

/* All of this is for the letters of one width. The menus are written in others, with a width of their own. */
static void letters_of_menus(void) {
    g_text_letter_width = 11;
    g_text_line_height = 15;
    g_text_cell_width = g_text_cell_height = 11;
    g_text_texture = g_first_texture;
    g_text_palette = g_first_palette;
}

static void fade_out_and_end_level(void) {
    process_start_with(LEVEL_PROCESS, FUNCTION(fade_out_process), STACK_WORDS, 0, 0, 0, 0);
    process_sleep(34);
    level_end_as_process();
}

/* ---- the title --------------------------------------------------------------------------------------------------- */

void title_load(void) {
    g_level = ADDRESS(&g_level_files[0]);
    level_samples_load();
    level_sequences_load();
    textures_reset();
    textures_load("attract.txd", 0x75E18);
    g_music_allowed = 1;
}

void title_screen_begin(void) {
    ammunition_reset();
    title_process_start();
}

void title_process_start(void) { process_start(LEVEL_PROCESS, FUNCTION(title_process), 1500); }

/* Until somebody has chosen, or nobody has touched a button for too long. Gives the frames that were left, or -1. */
static int32_t title_ask(void) {
    enum { FIRST_CONTROLLER = 0xFFFF };
    int32_t left = TITLE_WAIT_FRAMES;
    while (left >= 0) {
        process_sleep(1);
        if (g_pressed & (BUTTON_START | BUTTON_CROSS)) {
            sound_of_choosing();
            break;
        }
        int16_t before = g_title_choice;
        if (g_pressed & BUTTON_UP) g_title_choice = TITLE_START_GAME;
        else if (g_pressed & BUTTON_DOWN) g_title_choice = TITLE_OPTIONS;
        if (g_title_choice != before) sound_of_moving();
        left = g_pressed & FIRST_CONTROLLER ? TITLE_WAIT_FRAMES : left - 1;
    }
    return left;
}

void title_process(void) {
    g_text_space_width = 4;
    g_picture_cleared = 1;
    movie_region_load("mot_base.ovr");
    process_sleep(4);
    process_start_with(LEVEL_PROCESS, FUNCTION(fade_in_process), STACK_WORDS, 0, 0, 0, 0);
    g_title_ready = -1;
    texture_find("title", &g_title_first_texture, &g_title_first_palette);
    g_title_ready = 1;
    g_title_choice = TITLE_START_GAME;
    title_grid_reset();

    int32_t left;
    do {
        process_sleep(1);
        music_play(MUSIC_OF_THE_TITLE);
        menu_object_add(MENU_OBJECT, FUNCTION(title_draw));
        process_sleep(2);
        left = title_ask();
        /* A mistake: whoever chooses the options in the very last frame gets a new game. */
        if (g_title_choice != TITLE_OPTIONS || left <= 0) break;
        objects_free(MENU_OBJECT);
        processes_end(108);                                     /* no process has this id */
        options_run();
    } while (g_title_choice == TITLE_OPTIONS);

    if (left < 0) {
        g_title_without_movie = 1;
        g_level_number = LEVEL_WAREHOUSE;
        g_demo_asked_for = 1;
        fade_out_and_end_level();
        loading_message_show();
        level_begin();
        process_end();
        return;
    }
    game_new();
    g_title_leftover = 3;
    g_level_number = extra_first_level(LEVEL_WAREHOUSE);
    fade_out_and_end_level();
    process_sleep(2);
    movie_region_load("movilib.ovr");
    movie_play("intro.str", 2184, 1, 1);
    movie_region_load("mot_base.ovr");
    loading_message_show();
    level_begin();
}

static void logo_half_draw(int32_t texture, int32_t x, int32_t y, int32_t depth) {
    for (int i = 0; i < 2; i++) {
        int32_t top = y;
        draw(texture + i, 2, &x, &top, MENU_LIGHT, depth);
    }
}

void title_draw(void) {
    title_grid_draw();
    title_small_letters();
    struct texture_set before = use_textures_of_title();
    background_draw(0, 0);
    logo_half_draw(16, 49, g_title_logo_y + 73, 1);             /* It leaves out g_title_logo_x. */
    logo_half_draw(18, 49 + g_title_logo_x, g_title_logo_y + 120, 0);
    use_textures_again(before);
    if (g_title_ready == -1) return;
    letters_of_menus();
    g_text_depth = 0;
    menu_line_draw(0, 196, g_title_choice != TITLE_OPTIONS, "START GAME");
    menu_line_draw(0, 210, g_title_choice == TITLE_OPTIONS, "OPTIONS");
}

/* But nothing is written with these. */
void title_small_letters(void) {
    g_text_letter_width = g_text_line_height = 8;
    g_text_cell_width = g_text_cell_height = 8;
    g_text_depth = 768;
}

/* ---- the grid ---------------------------------------------------------------------------------------------------- */

enum { GRID_LINES = 16, GRID_DARK = 64 };

void title_grid_reset(void) {
    memset(g_grid_leftover, 0, sizeof g_grid_leftover);
    memset(g_grid_light_end, GRID_DARK, GRID_LINES);
    memset(g_grid_light_start, GRID_DARK, GRID_LINES);
    memset(g_grid_other_end, GRID_DARK, GRID_LINES);
    memset(g_grid_other_start, GRID_DARK, GRID_LINES);
}

/* A narrow surface whose upper edge is as light as one end of the line and whose lower edge is as light as the other */
static void grid_line_draw(int32_t number, int32_t left, int32_t top, int32_t right, int32_t bottom) {
    enum { DEPTH = 512 };
    int runs_back = number & 1;
    struct poly_g4 *packet = packet_new();
    PACKET_BEGIN(packet, POLY_G4);
    packet->r0 = packet->r1 = packet->r2 = packet->r3 = 0;
    packet->g0 = packet->g1 = runs_back ? g_grid_light_end[number] : g_grid_light_start[number];
    packet->g2 = packet->g3 = runs_back ? g_grid_light_start[number] : g_grid_light_end[number];
    packet->b0 = packet->b1 = packet->b2 = packet->b3 = 0;
    PACKET_RECTANGLE(packet, left, top, right, bottom);
    packet_hang(packet, order_entry(DEPTH));
}

/* Only one row of points of the lines across is seen, and that is their upper edge. So the light does not run along them: they
 * get lighter and darker as a whole. */
void title_grid_draw(void) {
    for (int32_t x = 0; x < SCREEN_WIDTH; x += 32) grid_line_draw(x / 32, x, 0, x + 2, SCREEN_HEIGHT);
    for (int32_t y = 0; y < SCREEN_HEIGHT; y += 18) grid_line_draw(y / 32, 0, y, SCREEN_WIDTH, y + 1);
    title_grid_change();
}

static void lights_change(uint8_t start[GRID_LINES], uint8_t end[GRID_LINES]) {
    enum { RUNS = 8, FADES = 4 };
    for (int i = 0; i < GRID_LINES; i++) {
        if (start[i] > GRID_DARK) {
            end[i] += RUNS;
            start[i] = start[i] - RUNS > GRID_DARK ? start[i] - RUNS : GRID_DARK;
        } else if (end[i] > GRID_DARK) {
            end[i] = end[i] - FADES > GRID_DARK ? end[i] - FADES : GRID_DARK;
        } else if (random_up_to(100) >= 95) {
            start[i] = random_up_to(64) + 96;
        }
    }
}

void title_grid_change(void) {
    lights_change(g_grid_light_start, g_grid_light_end);
    lights_change(g_grid_other_start, g_grid_other_end);
}

/* ---- the options ------------------------------------------------------------------------------------------------- */

static void screen_begin(int32_t y, const char *name) {
    letters_of_menus();
    g_text_depth = 0;
    menu_line_draw(0, y, 1, name);
}

#define HELP SIGN_CROSS " - SELECT                                           " SIGN_TRIANGLE " - BACK"
#define HELP_WITHOUT_CROSS SIGN_TRIANGLE " - BACK                                                       "

static void screen_end(int32_t y, int exit_is_chosen, const char *help) {
    menu_line_draw(0, y, exit_is_chosen, "EXIT");
    menu_line_draw(48, y, 1, help);
}

/* Whether a line was chosen, and not the way back */
static int options_ask(void) {
    for (;;) {
        process_sleep(1);
        int16_t before = g_options_choice;
        line_choose(&g_options_choice, OPTIONS_EXIT);
        if (g_options_choice != before) sound_of_moving();
        if (g_pressed & (BUTTON_CROSS | BUTTON_TRIANGLE)) {
            sound_of_choosing();
            return g_pressed & BUTTON_CROSS;
        }
    }
}

void options_run(void) {
    g_options_choice = OPTIONS_CONTROLLER;
    menu_object_add(MENU_BACKGROUND_OBJECT, FUNCTION(options_draw_background));
    for (int goes_on = 1; goes_on;) {
        menu_object_add(MENU_OBJECT, FUNCTION(options_draw));
        goes_on = options_ask();
        objects_free(MENU_OBJECT);
        if (!goes_on) break;
        sound_of_choosing();                                    /* once more */
        switch (g_options_choice) {
        case OPTIONS_CONTROLLER: controller_options_run(); break;
        case OPTIONS_SOUND: sound_options_run(); break;
        case OPTIONS_GAME: game_options_run(); break;
        case OPTIONS_LOAD: load_options_run(); break;
        case OPTIONS_EXIT: goes_on = 0; break;
        }
    }
    objects_free(MENU_BACKGROUND_OBJECT);
}

void options_draw(void) {
    screen_begin(24, "OPTIONS");
    menu_line_draw(0, 72, g_options_choice == OPTIONS_CONTROLLER, "CONTROLLER CONFIGURATION");
    menu_line_draw(0, 88, g_options_choice == OPTIONS_SOUND, "SOUND CONFIGURATION");
    menu_line_draw(0, 104, g_options_choice == OPTIONS_GAME, "GAME SETTINGS");
    menu_line_draw(0, 120, g_options_choice == OPTIONS_LOAD, "LOAD GAME");
    screen_end(208, g_options_choice == OPTIONS_EXIT, HELP);
}

void options_draw_background(void) {
    title_grid_draw();
    struct texture_set before = use_textures_of_title();
    background_draw(8, 1);
    use_textures_again(before);
}

/* ---- which button does what -------------------------------------------------------------------------------------- */

/* Left and right give the chosen button another action, and the one that had this gets the old one. The four on the right side of
 * the controller share the blows, those at the back share the rest. Gives whether left or right was pressed. */
static int action_change(void) {
    int32_t first = g_controller_choice < 4 ? 0 : 4, last = first + 3;
    int16_t *action = &g_button_actions[g_controller_choice], before = *action;
    if (g_pressed & BUTTON_LEFT && --*action < first) *action = first;
    if (g_pressed & BUTTON_RIGHT && ++*action > last) *action = last;
    for (int32_t i = first; i <= last && *action != before; i++) {
        if (i == g_controller_choice || g_button_actions[i] != *action) continue;
        g_button_actions[i] = before;
        break;
    }
    return (g_pressed & (BUTTON_LEFT | BUTTON_RIGHT)) != 0;
}

static int button_choose(void) {
    int16_t before = g_controller_choice;
    line_choose(&g_controller_choice, CONTROLLER_EXIT);
    return g_controller_choice != before;
}

void controller_options_run(void) {
    menu_object_add(MENU_OBJECT, FUNCTION(controller_options_draw));
    g_controller_choice = 0;
    g_controller_changes = 0;
    for (;;) {
        process_sleep(1);
        if (g_controller_changes ? action_change() : button_choose()) sound_of_moving();
        if (g_pressed & BUTTON_CROSS) {
            if (g_controller_choice == CONTROLLER_EXIT) break;
            if (g_controller_choice == CONTROLLER_RESET) button_actions_reset();
            else g_controller_changes = !g_controller_changes;
            sound_of_moving();
        }
        if (g_pressed & BUTTON_TRIANGLE) break;
    }
    sound_of_choosing();
    button_actions_use();
    objects_free(MENU_OBJECT);
}

void controller_options_draw(void) {
    enum { BUTTONS = 8, FIRST_LINE = 40, LINE = 19 };
    screen_begin(20, "CONTROLLER CONFIGURATION");
    struct texture_set before = use_textures_of_title();
    for (int32_t i = 0; i < BUTTONS; i++) {
        int32_t x = i < 4 ? 120 : 112, y = FIRST_LINE - 2 + i * LINE;
        draw(g_button_textures[i], g_button_palettes[i], &x, &y, g_controller_choice == i ? MENU_LIGHT : MENU_DARK, 255);
    }
    use_textures_again(before);
    for (int32_t i = 0; i < BUTTONS; i++) {
        g_text_x = g_text_left = 168;
        g_text_y = FIRST_LINE + i * LINE;
        g_text_red = g_text_green = g_text_blue = g_controller_choice == i ? MENU_LIGHT : MENU_DARK;
        text_draw_thin(AT(const char, g_action_names[g_button_actions[i]]));
    }
    menu_line_draw(168, FIRST_LINE + BUTTONS * LINE, g_controller_choice == CONTROLLER_RESET, "reset to default settings");
    if (g_controller_changes) {
        int32_t x = 112, y = FIRST_LINE - 3 + g_controller_choice * LINE;
        flat_tile_draw_translucent(&x, &y, 256, 18, 0, 0, 64, 24);
    }
    screen_end(212, g_controller_choice == CONTROLLER_EXIT, HELP);
}

/* ---- sound ------------------------------------------------------------------------------------------------------- */

/* By one step in each frame, for as long as a button is down. Every step of the effects can be heard. */
static void volume_change(int32_t by) {
    uint8_t *volume = g_sound_choice == SOUND_OPTION_MUSIC ? &g_music_volume
                    : g_sound_choice == SOUND_OPTION_EFFECTS ? &g_effects_volume : NULL;
    if (volume && (by < 0 ? *volume > 0 : *volume < LOUDEST)) *volume += by;
    if (g_sound_choice == SOUND_OPTION_EFFECTS) {
        effects_volume_set(g_effects_volume);
        sound_of_moving();
    }
    music_volume_set(g_music_volume);
}

void sound_options_run(void) {
    menu_object_add(MENU_OBJECT, FUNCTION(sound_options_draw));
    music_play(MUSIC_OF_THE_TITLE);
    g_sound_choice = SOUND_OPTION_MUSIC;
    for (;;) {
        process_sleep(1);
        int16_t before = g_sound_choice;
        if (g_buttons & BUTTON_LEFT) volume_change(-1);
        if (g_buttons & BUTTON_RIGHT) volume_change(1);
        line_choose(&g_sound_choice, SOUND_OPTION_EXIT);
        if (g_sound_choice != before) sound_of_moving();
        if (g_pressed & BUTTON_CROSS && g_sound_choice == SOUND_OPTION_EXIT) break;
        if (g_pressed & BUTTON_TRIANGLE) break;
    }
    sound_of_choosing();
    objects_free(MENU_OBJECT);
}

/* A green frame, and in it a bar in the color of the text above */
static void volume_draw(int32_t y, uint8_t volume) {
    int32_t left = 128, top = y;
    flat_outline_draw(&left, &top, 256, 7, 0, 32, 0, 33);
    left++, top++;
    flat_tile_draw(&left, &top, volume * 2, 6, g_text_red, g_text_green, 0, 32);
}

void sound_options_draw(void) {
    screen_begin(24, "SOUND CONFIGURATION");
    menu_line_draw(0, 72, g_sound_choice == SOUND_OPTION_MUSIC, "MUSIC VOLUME");
    volume_draw(92, g_music_volume);
    menu_line_draw(0, 120, g_sound_choice == SOUND_OPTION_EFFECTS, "SOUND EFFECTS VOLUME");
    volume_draw(140, g_effects_volume);
    screen_end(208, g_sound_choice == SOUND_OPTION_EXIT, HELP);
}

/* ---- game settings ----------------------------------------------------------------------------------------------- */

static int16_t setting_exit(void) { return g_cheats_unlocked ? SETTING_EXIT_AFTER_CHEATS : SETTING_CHEATS_OR_EXIT; }

/* Left is easier, or off; right is harder, or on. */
static void setting_change(int right) {
    switch (g_setting_choice) {
    case SETTING_DIFFICULTY:
        g_difficulty += right ? 1 : -1;
        if (g_difficulty < DIFFICULTY_EASY) g_difficulty = DIFFICULTY_EASY;
        if (g_difficulty > DIFFICULTY_HARD) g_difficulty = DIFFICULTY_HARD;
        break;
    case SETTING_VIBRATION:
        g_vibration_on = right;
        break;
    case SETTING_CHEATS_OR_EXIT:
        if (g_cheats_unlocked) g_cheats_on = right;
        break;
    }
}

static void all_movies_play(void) {
    process_sleep(2);
    movie_region_load("movilib.ovr");
    music_play(0);
    process_sleep(2);
    movie_play("intro.str", 2184, 1, 1);
    movie_play("trans1.str", 747, 1, 1);
    movie_play("trans2.str", 1047, 1, 1);
    movie_play("trans3.str", 928, 1, 1);
    movie_play("trans4.str", 1692, 1, 1);
    g_music_volume += 32;                                       /* These two are louder. */
    movie_play("bossroom.str", 1102, 1, 1);
    movie_play("ending.str", 897, 1, 1);
    g_music_volume -= 32;
    movie_play("credits.str", 1030, 1, 0);
    movie_region_load("mot_base.ovr");
    music_play(MUSIC_OF_THE_TITLE);
    process_sleep(2);
}

void game_options_run(void) {
    g_setting_choice = SETTING_DIFFICULTY;
    menu_object_add(MENU_OBJECT, FUNCTION(game_options_draw));
    process_sleep(1);
    g_movies_asked_for = 0;
    g_cheats_asked_for = 0;
    do {
        if (g_cheats_asked_for) {
            sound_of_choosing();
            g_cheats_unlocked = 1;
            g_cheats_asked_for = 0;
        }
        int16_t line = g_setting_choice, difficulty = g_difficulty;
        int32_t vibration = g_vibration_on, cheats = g_cheats_on;
        if (g_pressed & BUTTON_LEFT) setting_change(0);
        if (g_pressed & BUTTON_RIGHT) setting_change(1);
        line_choose(&g_setting_choice, setting_exit());
        if (g_setting_choice != line || g_difficulty != difficulty || g_vibration_on != vibration || g_cheats_on != cheats)
            sound_of_moving();
        if ((g_pressed & BUTTON_CROSS && g_setting_choice >= setting_exit()) || g_pressed & BUTTON_TRIANGLE) {
            sound_of_choosing();
            break;
        }
        process_sleep(1);
    } while (!g_movies_asked_for);
    objects_free(MENU_OBJECT);
    if (g_movies_asked_for) all_movies_play();
}

/* A setting and below it what it is set to */
static void setting_draw(int32_t y, int32_t line, const char *name, ref value) {
    enum { VALUE = 16 };
    menu_line_draw(0, y, g_setting_choice == line, name);
    menu_line_draw(0, y + VALUE, g_setting_choice == line, AT(const char, value));
}

void game_options_draw(void) {
    screen_begin(24, "GAME SETTINGS");
    setting_draw(64, SETTING_DIFFICULTY, "DIFFICULTY", g_difficulty_names[g_difficulty]);
    setting_draw(104, SETTING_VIBRATION, "VIBRATION", g_off_and_on[g_vibration_on]);
    if (g_cheats_unlocked) setting_draw(144, SETTING_CHEATS_OR_EXIT, "CHEATS", g_off_and_on[g_cheats_on]);
    screen_end(208, g_setting_choice == setting_exit(), HELP_WITHOUT_CROSS);
}

/* ---- saved games ------------------------------------------------------------------------------------------------- */

/* Leaves the line of the game to be loaded in g_load_choice, or that of the way out. */
static void load_ask(void) {
    for (;;) {
        int16_t before = g_load_choice;
        line_choose(&g_load_choice, g_loadable_games);
        if (g_load_choice != before) sound_of_moving();
        if (g_pressed & (BUTTON_CROSS | BUTTON_TRIANGLE)) {
            sound_of_choosing();
            if (!(g_pressed & BUTTON_CROSS)) g_load_choice = g_loadable_games;
            return;
        }
        process_sleep(1);
    }
}

void load_options_run(void) {
    g_loadable_games = 0;
    g_load_choice = 0;
    menu_object_add(MENU_OBJECT, FUNCTION(load_options_draw));
    process_sleep(1);
    g_loadable_games = saves_for_loading();
    if (g_loadable_games) load_ask();
    if (g_load_choice == g_loadable_games) {
        objects_free(MENU_OBJECT);
        return;
    }
    save_take(g_load_choice);
    fade_out_and_end_level();
    loading_message_show();
    level_begin();
    g_kept.health = 5000;                                       /* That is all of it only for a beginner. */
    g_kept.energy = FULL_ENERGY;
    g_lives = g_kept.lives;
    player_take_kept();
    process_end();
}

void load_options_draw(void) {
    screen_begin(24, "LOAD GAME");
    screen_end(208, g_load_choice == g_loadable_games, HELP);
    if (g_loadable_games) save_write_list(g_load_choice);
}

/* ---- left over from development ---------------------------------------------------------------------------------- */

void level_choice_draw(void) {
    enum { ROWS = 12, TOP = 48, LINE = 15, LEFT = 60, RIGHT = 300 };
    letters_of_menus();
    g_text_x = g_text_left = 180;
    g_text_y = 20;
    text_draw_mk("SELECT LEVEL\n");
    g_text_x = g_text_left = LEFT;
    g_text_y = TOP;
    for (int32_t i = 0; g_level_files[i].level != (ref)-1; i++) {
        text_draw_mk(AT(const char, g_old_level_names[i]));
        text_draw_mk("\n");
        if (i + 1 != ROWS) continue;
        g_text_x = g_text_left = RIGHT;
        g_text_y = TOP;
    }
    int on_the_right = g_level_choice >= ROWS;
    g_text_x = g_text_left = (on_the_right ? RIGHT : LEFT) - 18;
    g_text_y = TOP + (g_level_choice - (on_the_right ? ROWS : 0)) * LINE;
    text_draw_mk(SIGN_CROSS);
}

/* ---- a line of text as an object --------------------------------------------------------------------------------- */

void text_object_draw(const struct text_object *line) {
    g_text_cell_width = g_text_cell_height = line->cell;
    g_text_flags = 0;
    g_text_texture = line->texture + g_first_texture;
    g_text_palette = line->palette + g_first_palette;
    g_text_letter_width = line->letter_width;
    g_text_line_height = line->line_height;
    g_text_space_width = line->space_width;
    g_text_x = g_text_left = line->x - (line->how & TEXT_CENTERED ? text_object_width(line->text) >> 1 : 0);
    g_text_y = line->y;
    g_text_red = line->color[0];
    g_text_green = line->color[1];
    g_text_blue = line->color[2];
    if (line->how & TEXT_THIN_CENTERED) text_draw_thin_centered(line->text);
    else text_draw_mk(line->text);
}

int32_t text_object_width(const char *text) {
    int32_t width = 0;
    for (; *text; text++) {
        width += *text == ' ' ? g_text_space_width : g_text_letter_width;
        if (*text == '-') width--;
    }
    return width;
}
