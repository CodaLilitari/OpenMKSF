/* What is written over the game while it is played, and texts that appear letter by letter.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "screen_messages.h"

#include <stdio.h>
#include <string.h>

#include "bars.h"
#include "controllers.h"
#include "flat_drawing.h"
#include "floor_plans.h"
#include "game_sounds.h"
#include "gun_sight.h"
#include "inventory.h"
#include "objects.h"
#include "packets.h"
#include "pause_menus.h"
#include "process.h"
#include "screen_drawing.h"
#include "text_fonts.h"

/* ---- while he fights ------------------------------------------------------------------------------------------------- */

enum { BOSS_BAR = 44, AMMUNITION_FRAME, MESSAGE_SIGN }; /* textures of "invparts", each with the palette three before that */

static void draw_sign(int32_t texture, int32_t x, int32_t y) {
    flat_texture_draw(ADDRESS(packet_new()), texture, texture - 3, &x, &y, 128, 128, 128, order_entry(1));
}

static void draw_ammunition(const struct character *player) {
    if (g_look_on_head) {
        text_at(256, 120);
        text_draw_fixed("HEAD SHOT");
    }
    draw_sign(AMMUNITION_FRAME, 418, 206);
    char count[16];
    sprintf(count, "%04d", g_ammunition[g_weapon_kinds[player->weapon].ammunition]);
    text_style_reset();
    text_at(422, 213);
    text_draw_small(count);
}

/* It blinks until its time is over: five frames of ten it is there. */
static void draw_message_sign(void) {
    int is_there = 1;
    if (g_pause == PAUSE_NOT) {
        g_message_sign_blinks++;
        is_there = g_message_sign_blinks < 6;
        if (g_message_sign_blinks >= 10) g_message_sign_blinks = 0;
    }
    if (is_there) draw_sign(MESSAGE_SIGN, 20, 192);
    if (g_pause != PAUSE_NOT) return;
    if (g_message_sign_frames != 0) g_message_sign_frames--;
    else g_message_is_new = -1;
}

void fight_display_draw(void) {
    const struct character *player = the_player();
    /* Nobody ever sees the ammunition here: everybody has the bit for bare hands. */
    if (!(player->weapons & 1 << WEAPON_NONE)) draw_ammunition(player);
    if (g_message_is_new != -1) draw_message_sign();
    if (g_pause != PAUSE_FOR_PAGE) {
        if (g_item_name_frames != 0) item_name_draw();
        enemies_health_draw();
    }
    if (!g_boss) experience_draw();
}

void experience_draw(void) {
    text_style_reset();
    text_gray(96);
    if (g_experience_level != LAST_EXPERIENCE_LEVEL)
        sprintf(g_text_line, "EXP %d / %d", (int32_t)g_experience, (int32_t)g_experience_needed);
    else
        sprintf(g_text_line, "EXP %d", (int32_t)g_experience);
    text_at(322, 20);
    text_draw_small(g_text_line);
}

static void draw_boss_health(const struct character *boss) {
    draw_sign(BOSS_BAR, 320, 17);
    if (boss->health <= 0) return;
    if (g_boss_shown_health < boss->health) g_boss_shown_health += (boss->health - g_boss_shown_health) >> 2;
    else g_boss_shown_health -= (g_boss_shown_health - boss->health) >> 2;
    int32_t most = g_character_kinds[boss->who].health;
    bar_draw(323, 18, g_boss_shown_health * HEALTH_BAR / most, health_bar_colors, HEALTH_BAR_LINES);
}

/* Four lines in the color of its kind, darker below. The first and the last one are a little shorter. */
static void draw_enemy_health(const struct character *enemy, int32_t y) {
    enum { LEFT = 400 };
    static const struct { uint8_t shorter, brightness; } lines[4] = {{1, 240}, {0, 208}, {0, 135}, {1, 135}};
    const struct character_kind *kind = &g_character_kinds[enemy->who];
    int32_t length = enemy->health >> kind->bar_shift;
    if (length == 0) length = 1;
    for (int i = 0; i < 4; i++) {
        int32_t brightness = lines[i].brightness;
        screen_box_draw(LEFT, y + i, length - lines[i].shorter, 1, kind->bar_color[0] * brightness >> 8,
                        kind->bar_color[1] * brightness >> 8, kind->bar_color[2] * brightness >> 8, 0);
    }
}

void enemies_health_draw(void) {
    int32_t y = 30, storey = storey_at(&object_of(the_player())->place);
    for (ref at = g_characters; at; at = AT(struct character, at)->next) {
        const struct character *character = AT(struct character, at);
        if (at == g_boss) {
            draw_boss_health(character);
        } else if (character->health > 0 && AT(struct mind, character->mind)->storey == storey && !is_player(character)) {
            draw_enemy_health(character, y);
            y += 6;
        }
    }
}

int32_t character_kind_model(uint8_t who) { return g_character_kinds[who].model; }

/* ---- what he has picked up ------------------------------------------------------------------------------------------- */

void item_name_show(const char *name) {
    g_item_name_frames = 1;
    strcpy(g_item_name, name);
}

static void copy_letters(char *to, const char *from, int32_t count) {
    for (int32_t i = 0; i < count; i++) to[i] = from[i];
}

void item_name_draw(void) {
    enum { STAYS_UNTIL = 90, LEAVES_AT = 2000, IS_GONE_AT = 2030 };
    int32_t length = strlen(g_item_name), middle = (ITEM_NAME_PLACES - length) >> 1, frames = g_item_name_frames;
    memset(g_text_line, ' ', ITEM_NAME_PLACES);
    g_text_line[ITEM_NAME_PLACES] = 0;
    text_style_reset();
    g_text_space_width = 9;
    text_color(2 * frames, 8 * frames, 16 * frames);
    if (frames < ITEM_NAME_PLACES - middle) {
        copy_letters(&g_text_line[ITEM_NAME_PLACES - frames], g_item_name, frames);
    } else if (frames < LEAVES_AT) {
        copy_letters(&g_text_line[middle], g_item_name, length);
    } else {
        int32_t left = middle + LEAVES_AT - frames;
        if (left + length < 0) g_text_line[0] = 0;
        else if (left < 0) copy_letters(g_text_line, g_item_name - left, length);
        else copy_letters(&g_text_line[left], g_item_name, length);
    }
    text_at(100, 213);
    text_draw_small(g_text_line);
    screen_box_draw(100, 212, 312, 9, 0, 0, 64, 1);
    if (g_pause == PAUSE_NOT) g_item_name_frames++;
    if (g_item_name_frames == STAYS_UNTIL) g_item_name_frames = LEAVES_AT;
    else if (g_item_name_frames == IS_GONE_AT) g_item_name_frames = 0;
}

/* ---- what can be done here ------------------------------------------------------------------------------------------- */

void prompt_begin(void) {
    struct object *object = object_new(sizeof(struct backdrop));
    if (!object) {
        fault(29);
        return;
    }
    struct backdrop *prompt = (struct backdrop *)object;
    object->draw = object->draws_as = FUNCTION(prompt_draw);
    prompt->x = 380;                                    /* None of this counts. */
    prompt->y = 24;
    prompt->texture = prompt->palette = prompt->depth = 0;
    for (int i = 0; i < 3; i++) prompt->color[i] = 0;
    object->id = STATUS_OBJECT;
    object_add(object);
}

CHECK_WITH(prompt_draw, "g_prompt=g_item_kinds[3].description", "g_prompt_frames=2")
void prompt_draw(struct object *object) {
    (void)object;
    if (g_prompt_frames == 0) return;
    g_prompt_frames--;
    const char *prompt = AT(const char, g_prompt);
    sprintf(g_prompt_line, g_prompt_can_be_done ? "\001 - %s" : "%s", prompt);
    text_at(strlen(prompt) >= 16 ? 120 : 200, 192);
    text_gray(128);
    text_draw_thin_centered(g_prompt_line);
}

/* ---- kombos ---------------------------------------------------------------------------------------------------------- */

/* A text over the game. Its letters follow it, so it needs more `bytes` than the structure has. */
static struct text_object *message_new(int32_t bytes, ref draw) {
    struct object *object = object_new(bytes);
    if (!object) return NULL;
    struct text_object *message = (struct text_object *)object;
    object->id = SCREEN_MESSAGE_OBJECT;
    object->draw = object->draws_as = draw;
    for (int i = 0; i < 3; i++) message->color[i] = 128;
    return message;
}

static void text_like(const struct text_object *message) {
    text_color(message->color[0], message->color[1], message->color[2]);
    text_at(message->x, message->y);
}

void kombo_message_show(int32_t hits, int32_t whole, int16_t kombo) {
    g_kombo_was_whole = whole;
    sprintf(g_kombo_line, whole ? "COMBO HITS %d!!" : "COMBO HITS %d", hits);
    if (whole) g_energy += g_kombos[kombo].energy;
    process_start_with(KOMBO_MESSAGE_PROCESS, FUNCTION(kombo_message_process), 124, ADDRESS(g_kombo_line), 0, 0, 0);
}

static void slide(struct text_object *message, int32_t frames, int32_t by) {
    for (int32_t i = 0; i < frames; i++) {
        message->x += by;
        process_sleep(1);
    }
}

void kombo_message_process(void) {
    enum { SOUND_WHOLE_KOMBO = 182, SOUND_LEVEL_UP = 195 };
    int32_t letters = strlen(g_kombo_line);
    struct text_object *message = message_new(letters + 128, FUNCTION(kombo_message_draw));
    if (!message) return;
    copy_letters(message->text, g_kombo_line, letters + 1);
    object_add((struct object *)message);
    message->x = -160;
    message->y = 32;
    if (g_kombo_was_whole == -1) play_sound(SOUND_LEVEL_UP, NULL);           /* Nobody says -1. */
    process_sleep(15);
    if (g_kombo_was_whole) play_sound(SOUND_WHOLE_KOMBO, NULL);
    slide(message, 18, 12);
    slide(message, 4, -6);
    slide(message, 3, 3);
    slide(message, 2, -1);
    process_sleep(36);
    slide(message, 8, 3);
    slide(message, 16, -12);
    object_free((struct object *)message);
}

void kombo_message_draw(struct object *object) {
    const struct text_object *message = (const struct text_object *)object;
    text_like(message);
    text_draw_small(message->text);
}

void kombo_presses_begin(void) {
    kombo_presses_clear();
    struct text_object *presses = message_new(128, FUNCTION(kombo_presses_draw));
    if (!presses) return;
    object_add((struct object *)presses);
    presses->x = 192;
    presses->y = 35;
}

void kombo_presses_clear(void) {
    g_kombo_presses_frames = 0;
    for (int i = 0; i < 3; i++) g_kombo_presses[i] = 0;
    g_kombo_presses_length = 0;
}

static int32_t letter_for_blow(uint32_t wants) {
    switch (wants) {
    case FLAG_LOW_PUNCH: return letter_for_button(g_button_low_punch);
    case FLAG_HIGH_PUNCH: return letter_for_button(g_button_high_punch);
    case FLAG_LOW_KICK: return letter_for_button(g_button_low_kick);
    case FLAG_HIGH_KICK: return letter_for_button(g_button_high_kick);
    default: return 0;
    }
}

void kombo_press_add(uint32_t wants) {
    enum { MOST_LETTERS = 15 };
    char letter = letter_for_blow(wants);
    g_kombo_presses_frames = 60;
    if ((uint16_t)g_kombo_presses_length >= MOST_LETTERS) return;
    g_kombo_presses[g_kombo_presses_length++] = letter;
    g_kombo_presses[g_kombo_presses_length++] = ' ';
    g_kombo_presses[g_kombo_presses_length] = 0;
}

void kombo_presses_draw(struct object *object) {
    text_like((const struct text_object *)object);
    text_draw_small_centered(g_kombo_presses);
    if (g_pause == PAUSE_NOT) g_kombo_presses_frames--;
    if (g_kombo_presses_frames < 0) kombo_presses_clear();
}

/* ---- a text letter by letter ----------------------------------------------------------------------------------------- */

void told_text_begin(void) {
    g_told_letters = 0;
    g_told_text_top = g_told_text;
    processes_end(TOLD_TEXT_PROCESS);
    g_told_page_read = 0;
    process_start(TOLD_TEXT_PROCESS, FUNCTION(told_text_process), 124);
}

/* Of an item only the first page is told. More of them are for the page of messages, which does not use this. */
CHECK_WITH(told_text_process, "g_told_text=g_item_kinds[3].description")
void told_text_process(void) {
    enum { SOUND_OF_LETTERS = 152 };
    const char *text = AT(const char, g_told_text);
    int32_t told = 0, rest = 0;
    for (;;) {
        if (*text && *text != TOLD_PAGE_END) {
            if (*text == ' ') play_sound(SOUND_OF_LETTERS, &object_of(the_player())->place);
            text++;
            g_told_letters++;
            process_sleep_sixteenths(8, &rest);
            told++;
            continue;
        }
        if (g_inventory_state != INVENTORY_MESSAGES) return;
        while (!(g_buttons & BUTTON_CROSS)) process_sleep(3);
        g_told_page_read = 1;
        g_message_is_new = -1;
        /* Here the original means to wait until Cross is let go. But it compares the bit with 1, and so it does not. */
        if (!*text) {
            g_told_page_read = 0;
            return;
        }
        text++;
        g_told_letters = 0;
        g_told_text += told + 1;
        g_told_text_top = g_told_text;
        told = 0;
    }
}

/* In every fourth frame while the button is down */
static int moves_with(uint32_t button) { return g_buttons & button && (g_told_text_frames & 3) == 1; }

CHECK_WITH(told_text_draw, "g_told_text=g_level_up_message.text", "g_told_text_top=g_level_up_message.text", "g_told_letters=297",
           "g_told_text_frames=1", "g_buttons=0x4000")
void told_text_draw(int32_t x, int32_t y) {
    enum { LEFT = 64, LINE_HEIGHT = 10 };
    const char *text = AT(const char, g_told_text_top);
    int32_t letters = g_told_letters, place = g_told_text_top - g_told_text;
    int is_all_there = letters == (int32_t)strlen(AT(const char, g_told_text));
    int16_t letter_x = x, line_y = y;
    text_gray(128);
    for (int line = 1; place < letters; line++) {
        int32_t length = told_line_length(text);
        if (length > letters - place) length = letters - place;
        letter_x = LEFT;
        for (int32_t i = 0; i < length; i++) {
            int16_t letter_y = line_y;
            if (text[i] != TOLD_PAGE_END && text[i] != LETTER_LINE_FEED)
                letter_draw_small(&letter_x, &letter_y, 0, 0, (uint8_t)text[i], 0);
            if (!is_all_there) text_gray(255);
        }
        text += length;
        place += length;
        line_y += LINE_HEIGHT;
        if (line < TOLD_LINES) continue;
        placed_texture_draw(&g_told_text_arrow_down, 0);
        if (moves_with(BUTTON_DOWN)) g_told_text_top += told_line_length(AT(const char, g_told_text_top));
        break;
    }
    if (g_told_text_top != g_told_text) {
        placed_texture_draw(&g_told_text_arrow_up, 0);
        if (moves_with(BUTTON_UP)) g_told_text_top -= told_line_length_before(g_told_text_top);
    }
    g_told_text_frames++;
    if (!(g_told_text_frames & 1)) return;
    text_gray(240);
    line_y -= 6;
    letter_draw_small(&letter_x, &line_y, 0, 0, '_', 0);
}

/* As many whole words as have room. The line feed that ends a line counts for the next one. */
int32_t told_line_length(const char *line) {
    for (int32_t length = 0;;) {
        int32_t end = length;
        if (line[end] && line[end] != ' ') {
            do end++;
            while (line[end] && line[end] != ' ' && line[end] != '\n');
        }
        if (line[end] != ' ') return end < TOLD_LINE_LETTERS ? end : length;
        if (end + 1 >= TOLD_LINE_LETTERS) return length;
        length = end + 1;
    }
}

/* The same words need not come together from this side, so the text may have other lines when it moves back. */
int32_t told_line_length_before(ref line) {
    const char *end = AT(const char, line), *first = AT(const char, g_told_text);
    for (int32_t length = 0;;) {
        int32_t more = length + 1;
        if (end[-more] != ' ') {
            while (end - more != first) {
                more++;
                if (end[-more] == ' ' || end[-more] == '\n') break;
            }
        }
        if (end[-more] != ' ') return more < TOLD_LINE_LETTERS ? more : length;
        if (more >= TOLD_LINE_LETTERS) return length;
        length = more;
    }
}

/* ---- other messages -------------------------------------------------------------------------------------------------- */

static void show_alone(ref draw) {
    struct object *object = object_new(128);
    object->id = NOTE_OBJECT;
    object->draw = object->draws_as = draw;
    object_add(object);
    process_sleep(1);
    g_picture_cleared = 0;
    process_sleep(1);
}

static void write_in_the_middle(const char *text) {
    g_text_letter_width = g_text_line_height = 8;
    g_text_cell_width = g_text_cell_height = 8;
    g_text_depth = 0;
    text_at(0, 112);
    text_gray(128);
    text_draw_thin_centered(text);
}

void loading_message_show(void) { show_alone(FUNCTION(loading_message_draw)); }

void loading_message_draw(struct object *object) {
    (void)object;
    write_in_the_middle("LOADING...");
    if (g_demo != 1 && !g_demo_asked_for) return;
    text_at(0, 206);
    text_draw_thin_centered("DEMO MODE");
}

void you_win_message_show(void) { show_alone(FUNCTION(you_win_message_draw)); }

void you_win_message_draw(struct object *object) {
    (void)object;
    write_in_the_middle("You Win.");
}

void big_message_show(ref text, int32_t frames) {
    struct object *object = object_new(sizeof(struct big_message));
    struct big_message *message = (struct big_message *)object;
    object->draw = object->draws_as = FUNCTION(big_message_draw);
    object->id = BIG_MESSAGE_OBJECT;
    message->text = text;
    message->y = 184;
    object_add(object);
    for (int32_t i = 0; i < frames; i++) process_sleep(1);
    objects_free(BIG_MESSAGE_OBJECT);
}

static void set_drawing_area(const struct draw_env *env, int32_t lower) {
    struct draw_mode *packet = packet_new();
    struct rect area = env->clip;
    area.y += lower;
    SetDrawArea(packet, &area);
    packet_hang(packet, order_entry(0));
}

/* What is hung in last is drawn first: so the text comes between the two areas. */
void big_message_draw(struct object *object) {
    const struct big_message *message = (const struct big_message *)object;
    const char *text = AT(const char, message->text);
    const struct draw_env *env = &g_draw_envs[g_draw_env == ADDRESS(&g_draw_envs[0])];
    int32_t length = strlen(text);
    g_text_letter_width = 11;
    g_text_line_height = 15;
    g_text_cell_width = g_text_cell_height = 11;
    g_text_depth = 0;
    g_text_texture = g_first_texture;
    g_text_palette = g_first_palette;
    text_color(0, 128, 0);
    text_at(256 - (length * 15 >> 1), message->y);      /* A letter is only 11 wide, so this is not the middle. */
    set_drawing_area(env, 0);
    text_draw_fixed(text);
    set_drawing_area(env, 32);
}
