/* The keypads in the Sewers and in Towers, and where the player finds out what to type.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "codes_and_clues.h"

#include "controllers.h"
#include "experience.h"
#include "flat_drawing.h"
#include "game_loop.h"
#include "game_sounds.h"
#include "level_triggers.h"
#include "objects.h"
#include "packets.h"
#include "pause_menus.h"
#include "process.h"
#include "screen_drawing.h"
#include "sewers.h"
#include "text_fonts.h"
#include "texture_files.h"

enum { PROCESS_WORDS = 500, PAGE_BYTES = 128 };
enum { SOUND_KEY = 202, SOUND_CODE_RIGHT = 203, SOUND_CODE_WRONG = 233 };

/* What he sees while the game waits */
static struct object *page_open(ref draw) {
    struct object *page = object_new(PAGE_BYTES);
    page->draw = page->draws_as = draw;
    page->id = COMPUTER_OBJECT;
    object_add(page);
    return page;
}

/* He can open the menu of the pause over a page. Afterwards the page is still there. */
static void page_wait_for_menu(void) {
    if (g_pause != PAUSE_MENU) return;
    do process_sleep(1); while (g_pause == PAUSE_MENU);
    pause_game(PAUSE_FOR_PAGE);
}

/* ---- a keypad ----------------------------------------------------------------------------------------------------------- */

static void keypad_clear(void) {
    g_keypad_key = 5;
    g_typed_code[0] = 0;
}

static void keypad_check(const int16_t *code) {
    g_keypad_answer = typed_code_is_right(code);
    play_sound(g_keypad_answer == CODE_IS_RIGHT ? SOUND_CODE_RIGHT : SOUND_CODE_WRONG, NULL);
    do process_sleep(1); while (!g_pressed);
    if (g_keypad_answer == CODE_IS_RIGHT) {
        g_keypad_key = KEYPAD_EXIT;
    } else if (g_keypad_answer == CODE_IS_WRONG) {
        g_keypad_answer = CODE_NOT_COMPLETE;
        g_typed_code[0] = 0;
    }
}

/* From EXIT, below the middle of the last row, up and down go to that row and to the first. */
static void keypad_move(void) {
    if (g_pressed & BUTTON_UP) g_keypad_key = g_keypad_key == KEYPAD_EXIT ? 9 : g_keypad_key - 3;
    else if (g_pressed & BUTTON_DOWN) g_keypad_key = g_keypad_key == KEYPAD_EXIT ? 1 : g_keypad_key + 3;
    else if (g_pressed & BUTTON_RIGHT) g_keypad_key++;
    else if (g_pressed & BUTTON_LEFT) g_keypad_key--;
}

/* Lets him type until the code is right or he leaves. With EXIT chosen the page is not busy, and Cross ends the pause. */
static void keypad_serve(const int16_t *code, int32_t digits, int32_t busy) {
    int32_t typed = 0;
    while (g_pause == PAUSE_FOR_PAGE || g_game_state == GAME_MENU) {
        process_sleep(1);
        if (g_keypad_answer == CODE_IS_RIGHT || g_game_state == GAME_MENU) continue;
        if (g_pressed & BUTTON_CROSS) {
            play_sound(SOUND_KEY, NULL);
            if (g_keypad_key != KEYPAD_EXIT) {
                g_typed_code[typed++] = '0' + g_keypad_key;
                g_typed_code[typed] = 0;
            }
            if (typed == digits) {
                keypad_check(code);
                typed = 0;
            }
        } else {
            keypad_move();
        }
        if (g_keypad_key < 1 || g_keypad_key > 9) g_keypad_key = KEYPAD_EXIT;
        g_page_busy = g_keypad_key == KEYPAD_EXIT ? 0 : busy;
        page_wait_for_menu();
    }
}

/* The textures of "keypad", counted from its first. 1 to 9 are these keys as they shine, and serve as digits, too. */
enum {
    KEYPAD = 0, KEYPAD_EXIT_SHINES = 10, KEYPAD_SAYS_RIGHT = 11, KEYPAD_SAYS_WRONG = 12, KEYPAD_GREEN_LAMP = 13,
    KEYPAD_RED_LAMP = 14
};

/* Gives where the next one goes that shall stand beside it. */
static int32_t keypad_texture_draw(int32_t number, int32_t x, int32_t y, int32_t depth) {
    enum { BRIGHTNESS = 128 };
    flat_texture_draw(ADDRESS(packet_new()), number, number, &x, &y, BRIGHTNESS, BRIGHTNESS, BRIGHTNESS, order_entry(depth));
    return x;
}

static void keypad_draw(int32_t top, int32_t depth) {
    enum { LEFT = 221, KEY_WIDTH = 20, KEY_HEIGHT = 14 };
    keypad_texture_draw(KEYPAD, LEFT, top, depth + 1);

    if (g_keypad_key == KEYPAD_EXIT) {
        keypad_texture_draw(KEYPAD_EXIT_SHINES, LEFT + 18, top + 60, depth);
    } else {
        const int32_t row = (g_keypad_key - 1) / 3, column = (g_keypad_key - 1) % 3;
        keypad_texture_draw(g_keypad_key, LEFT + 10 + column * KEY_WIDTH, top + 18 + row * KEY_HEIGHT, depth);
    }

    if (g_keypad_answer == CODE_NOT_COMPLETE) {
        int32_t x = LEFT + 8;
        for (const uint8_t *digit = (const uint8_t *)g_typed_code; *digit; digit++)
            x = keypad_texture_draw(*digit - '0', x, top + 76, depth) + 2;
    } else if (g_keypad_answer == CODE_IS_WRONG) {
        keypad_texture_draw(KEYPAD_RED_LAMP, LEFT + 11, top + 5, depth);
        keypad_texture_draw(KEYPAD_SAYS_WRONG, LEFT + 4, top + 74, depth);
    } else if (g_keypad_answer == CODE_IS_RIGHT) {
        keypad_texture_draw(KEYPAD_GREEN_LAMP, LEFT + 51, top + 5, depth);
        keypad_texture_draw(KEYPAD_SAYS_RIGHT, LEFT + 4, top + 74, depth);
    }
}

static void door_open(const struct door *door) {
    process_start_with(LEVEL_PROCESS, FUNCTION(door_open_process), PROCESS_WORDS, ADDRESS(door), 0, 0, 0);
}

/* ---- in the Sewers ------------------------------------------------------------------------------------------------------ */

void sewers_keypad_use(uint32_t unused, REF(struct trigger) trigger) {
    (void)unused;
    if (g_keypad_in_use) return;
    g_keypad_in_use = 1;
    process_start_with(COMPUTER_PROCESS, FUNCTION(sewers_keypad_process), PROCESS_WORDS, trigger, 0, 0, 0);
}

/* With 5555 as the code, and with a button that he presses again and again. Without the sounds the check gets farther. */
CHECK_WITH(sewers_keypad_process, "g_pressed=0x40", "g_buttons=0", "0x8012344c=0x50005", "0x80123450=0x50005", "0x80123454=-1",
           "g_sounds[202].way=-1", "g_sounds[203].way=-1")
CHECK_WITH(sewers_keypad_process, "g_pressed=0x40", "g_buttons=0", "0x8012344c=0x50004")
CHECK_WITH(sewers_keypad_process, "g_pressed=0x1000", "g_buttons=0x40")
CHECK_WITH(sewers_keypad_process, "g_pressed=0x1000", "g_buttons=0")
CHECK_WITH(sewers_keypad_process, "g_pressed=0x2000", "g_buttons=0")
CHECK_WITH(sewers_keypad_process, "g_pressed=0x4000", "g_buttons=0")
CHECK_WITH(sewers_keypad_process, "g_pressed=0x8000", "g_buttons=0")
void sewers_keypad_process(struct trigger *trigger) {
    enum { DIGITS = 4, FRAMES_AFTER = 30 };
    keypad_clear();
    g_keypad_answer = CODE_NOT_COMPLETE;
    g_keypad_there = 1;
    g_computer_letters = 0;
    struct object *keypad = page_open(FUNCTION(sewers_keypad_draw));
    g_computer_text = g_sewers_keypad_text;
    g_page_busy = PAGE_HAS_KEYPAD;
    pause_game(PAUSE_FOR_PAGE);
    do process_sleep(1); while (g_buttons & BUTTON_CROSS);
    keypad_serve(g_sewers_code, DIGITS, PAGE_HAS_KEYPAD);

    if (g_keypad_answer == CODE_IS_RIGHT) {
        door_open(&g_sewer_gates[0]);
        door_open(&g_sewer_gates[1]);
        trigger_remove(trigger);
        process_start(LEVEL_PROCESS, FUNCTION(sewers_leave_process), PROCESS_WORDS);
    }
    object_free(keypad);
    g_keypad_there = 0;
    process_sleep(FRAMES_AFTER);
    g_keypad_in_use = 0;
}

CHECK_WITH(sewers_keypad_draw, "g_computer_text=g_sewers_keypad_text", "g_computer_notice=0", "g_pause=4", "g_keypad_answer=-1",
           "g_keypad_key=0", "0x800b5400=0x393231")
CHECK_WITH(sewers_keypad_draw, "g_computer_text=g_sewers_keypad_text", "g_computer_notice=0", "g_pause=4", "g_keypad_answer=0",
           "g_keypad_key=6")
void sewers_keypad_draw(const struct object *keypad) {
    (void)keypad;
    if (g_pause == PAUSE_MENU) return;
    texture_find("keypad", &g_sewers_keypad_first_texture, &g_sewers_keypad_first_palette);
    const int16_t texture = g_first_texture, palette = g_first_palette;
    g_first_texture = g_sewers_keypad_first_texture;
    g_first_palette = g_sewers_keypad_first_palette;
    keypad_draw(78, -4);
    computer_draw(NULL);
    g_first_texture = texture;
    g_first_palette = palette;
}

/* The first two together unlock a door: `other` is the mark of the one that he has to use as well, 0 if there is none. */
static void sewers_computer_use(int32_t number, uint32_t mark, uint32_t other) {
    if (g_level_marks & other) g_computer_notice = ADDRESS(g_sewers_door_unlocked_text);
    process_start_with(LEVEL_PROCESS, FUNCTION(computer_begin), PROCESS_WORDS, ADDRESS(&g_sewer_code_texts[number]), mark, 0, 0);
    message_add(ADDRESS(&g_sewers_code_messages[number]), 0);
}

CHECK_WITH(sewers_computer_1_use, "g_level_marks=2")
CHECK_WITH(sewers_computer_2_use, "g_level_marks=1")
void sewers_computer_1_use(void) { sewers_computer_use(0, 1, 2); }
void sewers_computer_2_use(void) { sewers_computer_use(1, 2, 1); }
void sewers_computer_3_use(void) { sewers_computer_use(2, 4, 0); }

/* ---- in Towers ---------------------------------------------------------------------------------------------------------- */

void towers_keypad_use(REF(int16_t) code, REF(struct trigger) trigger) {
    if (g_keypad_in_use) return;
    g_keypad_in_use = 1;
    process_start_with(COMPUTER_PROCESS, FUNCTION(towers_keypad_process), PROCESS_WORDS, code, trigger, 0, 0);
}

/* The same with 55555 */
CHECK_WITH(towers_keypad_process, "a0=0x801234b0", "g_pressed=0x40", "0x801234b0=0x50005", "0x801234b4=0x50005",
           "0x801234b8=0xffff0005", "g_sounds[202].way=-1", "g_sounds[203].way=-1")
CHECK_WITH(towers_keypad_process, "a0=0x801234bc", "g_pressed=0x40", "0x801234bc=0x50005", "0x801234c0=0x50005",
           "0x801234c4=0xffff0005", "g_sounds[202].way=-1", "g_sounds[203].way=-1")
CHECK_WITH(towers_keypad_process, "g_pressed=0x1000")
CHECK_WITH(towers_keypad_process, "g_pressed=0x2000")
CHECK_WITH(towers_keypad_process, "g_pressed=0x4000")
CHECK_WITH(towers_keypad_process, "g_pressed=0x8000")
void towers_keypad_process(const int16_t *code, struct trigger *trigger) {
    enum { DIGITS = 5, FRAMES_AFTER = 30 };
    static const uint32_t marks[2] = {4, 8};            /* for the doors, in the same order as the codes */
    struct object *keypad = page_open(FUNCTION(towers_keypad_draw));
    g_keypad_answer = CODE_NOT_COMPLETE;
    g_page_busy = PAGE_IS_BUSY;
    pause_game(PAUSE_FOR_PAGE);
    keypad_clear();
    keypad_serve(code, DIGITS, PAGE_IS_BUSY);

    object_free(keypad);
    if (g_keypad_answer == CODE_IS_RIGHT) {
        trigger_remove(trigger);
        for (int i = 0; i < 2; i++) {
            if (code != g_towers_codes[i]) continue;
            door_open(&g_towers_code_doors[i]);
            level_marks_set(marks[i]);
        }
    } else {
        process_sleep(FRAMES_AFTER);
    }
    the_player()->flags |= FLAGS_OF_PRESS_USED;
    g_keypad_in_use = 0;
}

CHECK_WITH(towers_keypad_draw, "g_pause=4", "g_keypad_key=0", "g_keypad_answer=-1", "0x800b5400=0x393231")
CHECK_WITH(towers_keypad_draw, "g_pause=4", "g_keypad_key=6", "g_keypad_answer=0")
void towers_keypad_draw(const struct object *keypad) {
    (void)keypad;
    if (g_pause == PAUSE_MENU) return;
    texture_find("keypad", &g_towers_keypad_first_texture, &g_towers_keypad_first_palette);
    const int16_t texture = g_first_texture, palette = g_first_palette;
    g_first_texture = g_towers_keypad_first_texture;
    g_first_palette = g_towers_keypad_first_palette;
    keypad_draw(70, 0);
    g_first_texture = texture;
    g_first_palette = palette;
}

/* ---- license plates ----------------------------------------------------------------------------------------------------- */

void license_plate_use(REF(struct message) plate, int32_t tells) {
    process_start_with(COMPUTER_PROCESS, FUNCTION(license_plate_process), PROCESS_WORDS, plate, tells, 0, 0);
}

void license_plate_process(REF(struct message) plate, int32_t tells) {
    enum { WHITE = 255 };
    g_computer_letters = 0;
    struct object *page = page_open(FUNCTION(license_plate_draw));
    g_computer_text = AT(struct message, plate)->text;
    struct license_plate *shown = (struct license_plate *)page;
    shown->red = shown->green = shown->blue = WHITE;
    pause_game(PAUSE_FOR_PAGE);
    while (g_pause == PAUSE_FOR_PAGE || g_game_state == GAME_MENU) {
        process_sleep(1);
        page_wait_for_menu();
    }
    object_free(page);
    message_add(plate, tells);
}

static void text_begin(int16_t x, int16_t y, uint8_t brightness) {
    g_text_x = g_text_left = x;
    g_text_y = y;
    g_text_red = g_text_green = g_text_blue = brightness;
}

void license_plate_draw(const struct license_plate *plate) {
    if (g_pause == PAUSE_MENU) return;
    text_begin(185, 85, 0);
    text_draw_thin(AT(const char, g_computer_text));
    screen_box_draw(170, 80, 160, 23, (uint8_t)plate->red, (uint8_t)plate->green, (uint8_t)plate->blue, 0);
    text_begin(205, 110, 128);
    text_draw_red(g_towers_plate_exit_text);
}
