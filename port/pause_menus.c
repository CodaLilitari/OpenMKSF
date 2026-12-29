/* Pausing the game, with the menus for it and for the end of the game.
 *
 * While the game is paused only a few processes run, and only what has to is animated and drawn: each has bits in its id for
 * that. A menu is asked by a process of its own, and another one has the stick move what is chosen.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "pause_menus.h"

#include "controllers.h"
#include "enemy_presence.h"
#include "flat_drawing.h"
#include "game_loop.h"
#include "game_sounds.h"
#include "level_start.h"
#include "library.h"
#include "objects.h"
#include "picture_buffers.h"
#include "process.h"
#include "screen_messages.h"
#include "sound_files.h"

enum { STACK_WORDS = 124 };                             /* for each of the processes here */

/* ---- pausing --------------------------------------------------------------------------------------------------------- */

static void go_on(int32_t processes, uint32_t animated, uint32_t drawn) {
    processes_run_only(processes);
    g_animated_ids = animated;
    g_drawn_ids = drawn;
}

static void hold_still(uint32_t drawn) { go_on(PROCESSES_IN_PAUSE, ANIMATED_IN_PAUSE, drawn); }

static void hush_speech(void) {
    memset(g_no_speech, 0, sizeof g_no_speech);
    CdMix(g_no_speech);
}

void pause_reset(void) {
    go_on(-1, -1, -1);
    g_pause = PAUSE_NOT;
}

/* Pauses in one of several ways, or ends that. */
void pause_game(int32_t how) {
    objects_free_as_process(PAUSE_TEXT_OBJECT);
    processes_end(PAUSE_PROCESS);
    process_start(PAUSE_PROCESS, FUNCTION(pause_controller_process), STACK_WORDS);
    switch (how) {
    case PAUSE_NOT:
        go_on(-1, -1, -1);
        objects_free_as_process(CONTROLLER_TEXT_OBJECT);
        processes_end(PAUSE_PROCESS);
        game_sequences_go_on();
        g_sounds_broken_off = 1;
        break;
    case PAUSE_MENU:
        hush_speech();
        hold_still(-1);
        game_sequences_hold();
        process_start(PAUSE_PROCESS, FUNCTION(pause_menu_process), STACK_WORDS);
        break;
    case PAUSE_DARK:
        hush_speech();
        hold_still(DRAWN_IN_THE_DARK);
        game_sequences_hold();
        break;
    case PAUSE_GAME_OVER:
        hush_speech();
        hold_still(-1);
        game_sequences_silence();
        process_start(PAUSE_PROCESS, FUNCTION(game_over_menu_process), STACK_WORDS);
        break;
    case PAUSE_FOR_PAGE:
        hold_still(-1);
        process_start(PAUSE_PROCESS, FUNCTION(pause_for_page_process), STACK_WORDS);
        break;
    case PAUSE_LEAVING:
        hold_still(-1);
        game_sequences_silence();
        break;
    }
    g_pause = how;
}

void pause_end(void) { pause_game(PAUSE_NOT); }

void pause_for_page_process(void) {
    do process_sleep(1);
    while (g_game_state == GAME_MENU || !(g_pressed & BUTTON_CROSS) || g_page_busy);
    process_sleep(1);
    pause_end();
    process_end();
}

static struct object *small_text(const char *text, int32_t x, int32_t y) {
    return text_object_new(text, x, y, TEXT_THIN_CENTERED, 11, 0, 0, 13, 10, 4);
}

void pause_controller_process(void) {
    for (int told = 0;; process_sleep(1)) {
        if (!g_pad_connected && !told) {
            struct object *text = small_text("CONTROLLER  DISCONNECTED", 256, 60);
            if (text) {
                text->id = CONTROLLER_TEXT_OBJECT;
                object_add(text);
            }
            told = 1;
        } else if (g_pad_connected && told) {
            process_sleep(5);
            if (!g_pad_connected) continue;
            objects_free_as_process(CONTROLLER_TEXT_OBJECT);
            told = 0;
        }
    }
}

/* ---- menus ----------------------------------------------------------------------------------------------------------- */

void pause_menu_process(void) {
    pause_menus_go_through(g_pause_menu_steps, 2);
    process_end();
}

void game_over_menu_process(void) {
    pause_menus_go_through(g_game_over_steps, 1);
    process_end();
}

CHECK_WITH(pause_menus_go_through, "steps=&g_pause_menu_steps", "first=2", "g_pause_menu.first=1", "g_pressed=0x40")
void pause_menus_go_through(const struct pause_menu_step *steps, int32_t first) {
    process_sleep(1);
    for (int32_t number = first;;) {
        const struct pause_menu_step *step = &steps[number - 1];
        if (step->action) {
            CALL(step->action);
            process_end();
        }
        if (!step->menu) process_end();
        do number = step->next[pause_menu_ask(step->menu) - MENU_BACK];
        while (!number);
    }
}

CHECK_WITH(pause_menu_ask, "menu=&g_sure_menu", "g_sure_menu.buttons=0x950", "g_pressed=0x100")
CHECK_WITH(pause_menu_ask, "menu=&g_sure_menu", "g_pressed=0x10")
CHECK_WITH(pause_menu_ask, "menu=&g_sure_menu", "g_pressed=0x800")
/* Start always counts, whatever buttons the menu has. */
int32_t pause_menu_ask(REF(struct pause_menu) menu) {
    enum { NOT_YET = -4, NOTHING = -1 };
    const struct pause_menu *it = AT(const struct pause_menu, menu);
    int32_t answer = NOT_YET, drawn = NOTHING;
    g_open_menu = menu;
    g_menu_line = it->first;
    process_start(PAUSE_PROCESS, FUNCTION(pause_menu_stick_process), STACK_WORDS);
    while (answer == NOT_YET) {
        if (g_menu_line != drawn && g_pause != PAUSE_FOR_PAGE) {
            if (drawn != NOTHING) play_sound(SOUND_MENU_MOVES, NULL);
            pause_menu_draw(it, g_menu_line, PAUSE_TEXT_OBJECT);
            drawn = g_menu_line;
        }
        uint32_t pressed = g_pressed & it->buttons;
        if (pressed & BUTTON_TRIANGLE) {
            answer = MENU_BACK;
        } else if (pressed & BUTTON_SELECT && !(pressed & BUTTON_START)) {
            answer = MENU_SELECT;
        } else if (pressed & BUTTON_CROSS || g_pressed & BUTTON_START) {
            play_sound(SOUND_MENU_CHOSEN, NULL);
            answer = g_menu_line;
        }
        process_sleep(1);
    }
    process_sleep(1);
    processes_end(PAUSE_PROCESS);
    return answer;
}

/* Is the stick pushed in a direction, or nearly there? */
static int stick_points(int32_t direction, int32_t nearly) {
    int32_t off = g_stick_angle_rounded - direction;
    return g_stick_step && off >= -nearly && off <= nearly;
}

/* Up and down go one line further. Then the stick has to turn away a little more before it counts again. */
void pause_menu_stick_process(void) {
    enum { UP = 1024, DOWN = -1024, NEARLY = 299, STILL_NEARLY = 399 };
    for (;; process_sleep(1)) {
        if (!g_stick_step) continue;
        if (stick_points(UP, NEARLY)) {
            if (g_menu_line > 0) g_menu_line--;
            while (stick_points(UP, STILL_NEARLY)) process_sleep(1);
        }
        while (!g_stick_step) process_sleep(1);
        if (stick_points(DOWN, NEARLY)) {
            if (g_menu_line < AT(const struct pause_menu, g_open_menu)->lines - 1) g_menu_line++;
            while (stick_points(DOWN, STILL_NEARLY)) process_sleep(1);
        }
    }
}

static void write_line(ref text, int32_t x, int32_t y, const int16_t color[3]) {
    struct object *object = small_text(AT(const char, text), x, y);
    if (!object) return;
    text_object_color(object, color[0], color[1], color[2]);
    object->id = PAUSE_TEXT_OBJECT;
    object_add(object);
}

void pause_menu_draw(const struct pause_menu *menu, int32_t chosen, uint32_t id) {
    objects_free_as_process(id);
    write_line(menu->title, menu->title_x, menu->title_y, menu->title_color);
    for (int32_t line = 0; line < menu->lines; line++)
        write_line(AT(const ref, menu->texts)[line], menu->x, menu->y + line * menu->step,
                   line == chosen ? menu->chosen_color : menu->color);
}

/* ---- what the lines do ----------------------------------------------------------------------------------------------- */

/* The picture fades, the level goes, and then what tells that something is loaded goes the same way. */
static void leave_level(int is_new_game) {
    enum { FRAMES_TO_FADE = 34 };
    process_start_with(PAUSE_PROCESS, FUNCTION(fade_out_process), STACK_WORDS, 0, 0, 0, 0);
    process_sleep(FRAMES_TO_FADE);
    level_end_as_process();
    loading_message_show();
    if (is_new_game) game_new();
    level_end_as_process();
    g_game_state = GAME_LEAVES;
}

void pause_abort_mission(void) {
    g_leaving_level = 1;
    vibration_stop();
    g_title_without_movie = 1;
    leave_level(0);
    enemies_start_over();
    g_goes_to = TO_TITLE;
    g_leaving_level = 0;
}

void game_over_to_title(void) { pause_abort_mission(); }

void game_over_level_anew(void) {
    g_leaving_level = 1;
    leave_level(0);
    g_goes_to = TO_SAME_LEVEL;
    g_leaving_level = 0;
}

void game_over_new_game(void) {
    g_leaving_level = 1;
    vibration_stop();
    leave_level(1);
    enemies_start_over();
    g_goes_to = TO_SAME_LEVEL;
    g_leaving_level = 0;
}
