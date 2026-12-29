/* What the player gains on his way: experience, kombos, and messages that he can read again.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "experience.h"

#include <stdio.h>

#include "controllers.h"
#include "game_sounds.h"
#include "objects.h"
#include "pause_menus.h"
#include "process.h"
#include "screen_drawing.h"
#include "screen_messages.h"
#include "text_fonts.h"

enum { SOUND_HINT = 82, SOUND_NEW_MESSAGE = 155, SOUND_LEVEL_UP = 195 };

/* ---- helpers --------------------------------------------------------------------------------------------------------- */

static void text_at(int32_t x, int32_t y) {
    g_text_x = g_text_left = x;
    g_text_y = y;
}

static void text_color(uint8_t red, uint8_t green, uint8_t blue) {
    g_text_red = red;
    g_text_green = green;
    g_text_blue = blue;
}

static void text_gray(uint8_t brightness) { text_color(brightness, brightness, brightness); }

/* ---- messages ---------------------------------------------------------------------------------------------------------- */

void message_add(REF(struct message) message, int32_t tells) {
    enum { SIGN_FRAMES = 300 };
    g_messages[g_message_count] = message;
    if (tells) {
        play_sound(SOUND_NEW_MESSAGE, NULL);
        g_message_is_new = 1;
        g_message_sign_frames = SIGN_FRAMES;
    }
    g_chosen_message = g_message_count++;
}

void messages_clear(void) { g_message_count = 0; }

void messages_reset(void) {
    g_message_count = 0;
    g_message_is_new = -1;
    g_first_shown_message = g_chosen_message = 0;
    g_item_name_frames = 0;
}

/* ---- experience -------------------------------------------------------------------------------------------------------- */

void experience_reset(void) {
    g_experience = 0;
    g_experience_level = 0;
    experience_level_apply();
}

void experience_level_apply(void) {
    const struct experience_level *level = &g_experience_levels[g_experience_level];
    struct character *player = the_player();
    player->health = level->health;
    g_character_kinds[player->who].health = level->health;
    g_experience_needed = level->next;
    g_last_kombo = level->last_kombo;
}

void experience_add(uint32_t points) {
    g_experience += points;
    if (g_experience_level == LAST_EXPERIENCE_LEVEL || g_experience < g_experience_needed) return;
    g_experience_level++;
    if (g_experience_level == 1) message_add(ADDRESS(&g_level_up_message), 1);
    experience_level_apply();
    process_start_with(SHOTS_PROCESS, FUNCTION(level_up_process), 124, g_experience_level + 1, 0, 0, 0);
}

static void text_set(struct text_object *object, const char *text) { memcpy(object->text, text, strlen(text) + 1); }

/* An object for a text over the game. A later text can have three letters more. */
static struct text_object *screen_message_new(const char *text, ref draw) {
    struct object *object = object_new((int32_t)(sizeof(struct text_object) + strlen(text)));
    if (!object) return NULL;
    object->id = SCREEN_MESSAGE_OBJECT;
    object->draw = object->draws_as = draw;
    text_set((struct text_object *)object, text);
    return (struct text_object *)object;
}

static int32_t points_for(int16_t who) {
    const struct character_kind *kind = &g_character_kinds[who];
    int32_t damage = 0;
    for (int i = 0; i < 6; i++) damage += kind->damage[i];
    return (kind->health >> 5) + (damage >> 4) + g_weapon_kinds[kind->weapon].experience;
}

/* The number comes in from the right, rises a little and is gone. Only then do the points count. */
void beaten_points_process(int16_t who) {
    int32_t points = points_for(who);
    sprintf(g_text_line, "%d", points);
    struct text_object *shown = screen_message_new(g_text_line, FUNCTION(beaten_points_draw));
    if (shown) {
        memset(shown->color, 96, sizeof shown->color);
        shown->x = 512;
        shown->y = 28;
        object_add((struct object *)shown);
        for (int i = 0; i < 10; i++) {
            shown->x -= 10;
            process_sleep(1);
        }
        for (int i = 0; i < 5; i++) {
            shown->y--;
            process_sleep(1);
        }
        object_free((struct object *)shown);
    }
    experience_add(points);
}

void beaten_points_draw(const struct text_object *points) {
    text_at(points->x, points->y);
    text_color(points->color[0], points->color[1], points->color[2]);
    text_draw_small(points->text);
}

/* ---- a new level ------------------------------------------------------------------------------------------------------- */

void level_up_process(int32_t level) {
    enum { TIMES = 8, FRAMES = 10 };
    char text[24];
    sprintf(text, "Level %d !!!", level);
    play_sound(SOUND_LEVEL_UP, NULL);
    sprintf(g_text_line, "Level %d!!!", level);         /* only for how much room it needs */
    struct text_object *title = screen_message_new(g_text_line, FUNCTION(level_up_draw));
    if (!title) return;
    object_add((struct object *)title);
    for (int i = 0; i < TIMES; i++) {                   /* It blinks. */
        text_set(title, text);
        process_sleep(FRAMES);
        text_set(title, " ");
        process_sleep(FRAMES);
    }
    object_free((struct object *)title);
}

/* The sign for a button of a kombo, as the player has set them; `before` if it is none of the four. */
static char letter_for_press(int16_t press, char before) {
    switch (press) {
    case BUTTON_CROSS: return letter_for_button(g_button_low_punch);
    case BUTTON_SQUARE: return letter_for_button(g_button_high_punch);
    case BUTTON_CIRCLE: return letter_for_button(g_button_low_kick);
    case BUTTON_TRIANGLE: return letter_for_button(g_button_high_kick);
    default: return before;
    }
}

CHECK_WITH(level_up_draw, "g_experience_level=1")
CHECK_WITH(level_up_draw, "g_experience_level=8")
void level_up_draw(const struct text_object *title) {
    enum { X = 200, Y = 35, LINE = 9 };
    const struct kombo *kombo = &g_kombos[g_experience_levels[g_experience_level].last_kombo];
    text_gray(96);
    text_at(X, Y);
    text_draw_small_centered(title->text);
    text_at(X, Y + LINE);
    text_gray(128);
    text_draw_small_centered(AT(const char, kombo->name));

    char signs[2 * MOST_PRESSES + 1], letter = 0;       /* with a space after each */
    int count = 0;
    for (; count < MOST_PRESSES && kombo->presses[count]; count++) {
        text_at(X, Y + 2 * LINE);
        signs[2 * count] = letter = letter_for_press(kombo->presses[count], letter);
        signs[2 * count + 1] = ' ';
    }
    signs[2 * count] = 0;
    text_draw_small_centered(signs);
}

/* ---- pages that nobody opens ------------------------------------------------------------------------------------------- */

#define HELP_TO_CLOSE "START - EXIT"

static struct object *page_new(ref draw) {
    enum { PAGE_OBJECT_BYTES = 136 };
    struct object *page = object_new(PAGE_OBJECT_BYTES);
    page->id = PAGE_OBJECT;
    page->draw = draw;
    return page;
}

/* The dark sheet, in the middle of the picture */
static void draw_sheet(void) {
    screen_box_draw(256 - (g_page_width >> 1), 120 - (g_page_height >> 1), g_page_width, g_page_height, 0, 0, 32, 1);
}

/* There is something to read as soon as the sheet has grown to its full width. */
void level_up_page_draw(void) {
    enum { FULL_WIDTH = 360 };
    if (g_page_width < FULL_WIDTH) {
        g_page_width += 60;
        g_page_height += 24;
    } else {
        text_gray(128);
        text_at(80, 50);
        sprintf(g_text_line, "LEVEL %d GAINED!", g_experience_level + 1);
        text_draw_small(g_text_line);
        text_at(80, 65);
        sprintf(g_text_line, "MAX HEALTH %d", g_character_kinds[the_player()->who].health);
        text_draw_small(g_text_line);
        text_at(80, 80);
        sprintf(g_text_line, "NEXT LEVEL AT %d", (int32_t)g_experience_needed);
        text_draw_small(g_text_line);
        text_at(170, 105);
        text_draw_small("NEW KOMBOS LEARNED");
        text_at(208, 185);
        text_draw_small(HELP_TO_CLOSE);
        level_up_page_write_kombos(g_experience_level, 80, 120);
    }
    draw_sheet();
}

void level_up_page_write_kombos(int32_t level, int32_t x, int32_t y) {
    const struct experience_level *now = &g_experience_levels[level], *before = now - 1;
    text_gray(128);
    for (int32_t i = before->last_kombo + 1; i <= now->last_kombo; i++, y += 10) {
        text_at(x, y);
        text_draw_small(AT(const char, g_kombos[i].name));
    }
}

void hints_process(const struct hint *hints) {
    enum { A_SECOND = 30, AGAIN_AFTER = 240 };
    int32_t wait = hints->wait;
    while (hints->wait != -1) {
        if (*AT(const int32_t, hints->unless) == hints->done) {
            hints++;
            wait = hints->wait;
        }
        if (wait == 0) {
            g_hint_text = hints->text;
            process_start(LEVEL_PROCESS, FUNCTION(hint_page_process), 124);
            wait = AGAIN_AFTER;
        }
        while (g_pause) process_sleep(1);
        process_sleep(A_SECOND);
        wait--;
    }
}

void hint_page_process(void) {
    struct object *page = page_new(FUNCTION(hint_page_draw));
    page->draws_as = page->draw;
    g_page_width = 360;
    g_page_height = 144;
    object_add(page);
    pause_game(PAUSE_FOR_PAGE);
    play_sound(SOUND_HINT, NULL);
    while (g_pause == PAUSE_FOR_PAGE) process_sleep(1);
    object_free(page);
}

/* A letter to the player, signed by the other one of the two */
CHECK_WITH(hint_page_draw, "g_hint_text=&g_text_line")
void hint_page_draw(void) {
    text_gray(128);
    text_at(85, 52);
    text_draw_red("JAX....");
    text_at(85, 72);
    text_draw_red(AT(const char, g_hint_text));
    text_draw_red("\n");
    text_draw_red(the_player()->who == WHO_JAX ? "-SONYA" : "-JAX");
    text_at(208, 177);
    text_gray(128);
    text_draw_red(HELP_TO_CLOSE);
    draw_sheet();
}

void typed_page_process(REF(struct message) page) {
    g_typed_page = page;
    g_typed_title_letters = 1;
    g_typed_text_letters = 0;
    struct object *title = page_new(FUNCTION(typed_page_draw_title));
    struct object *text = page_new(FUNCTION(typed_page_draw_text));
    title->draws_as = text->draw;                       /* a mistake: it was to be text->draws_as, which stays unset */
    object_add(title);
    object_add(text);
    pause_game(PAUSE_FOR_PAGE);
    while (g_pause == PAUSE_FOR_PAGE) process_sleep(1);
    object_free(text);
    object_free(title);
}

CHECK_WITH(typed_page_draw_title, "g_typed_page=&g_level_up_message")
CHECK_WITH(typed_page_draw_title, "g_typed_page=&g_level_up_message", "g_typed_title_letters=1")
CHECK_WITH(typed_page_draw_title, "g_typed_page=&g_level_up_message", "g_typed_title_letters=100")
void typed_page_draw_title(void) {
    enum { X = 80, Y = 83, LETTER_WIDTH = 12, FALLS_BY = 10 };
    const char *title = AT(const char, AT(struct message, g_typed_page)->title);
    strcpy(g_text_line, title);
    text_color(32, 32, 128);
    if (g_typed_title_letters >= strlen(title)) {
        text_at(X, Y);
        text_draw_thin(title);
        return;
    }
    g_typed_letter_y += FALLS_BY;
    if (g_typed_letter_y >= Y) {
        g_typed_title_letters++;
        g_typed_letter_y = 0;
    }
    char *end = &g_text_line[g_typed_title_letters];
    text_at(X + LETTER_WIDTH * g_typed_title_letters, g_typed_letter_y);
    text_draw_thin((const char[]){end[-1], 0});
    *end = 0;
    text_at(X, Y);
    text_draw_thin(g_text_line);
}

CHECK_WITH(typed_page_draw_text, "g_typed_page=&g_level_up_message")
void typed_page_draw_text(void) {
    const char *text = AT(const char, AT(struct message, g_typed_page)->text);
    strcpy(g_text_line, text);
    if (g_typed_text_letters <= strlen(text)) g_text_line[g_typed_text_letters++] = 0;
    text_color(32, 160, 32);
    text_at(80, 100);
    text_draw_small(g_text_line);
    text_at(100, 200);
    text_draw_small("PRESS \001");                      /* the sign for Cross */
}
