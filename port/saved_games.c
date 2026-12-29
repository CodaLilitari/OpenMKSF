/* Saved games, and the memory card they are on.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "saved_games.h"

#include <stdio.h>

#include "controllers.h"
#include "game_loop.h"
#include "game_sounds.h"
#include "inventory_screen.h"
#include "objects.h"
#include "picture_buffers.h"
#include "process.h"
#include "sound_files.h"
#include "text_fonts.h"
#include "title_and_options.h"

/* ---- the file ---------------------------------------------------------------------------------------------------- */

void save_file_make(struct save_file *file) {
    memset(file, 0, sizeof *file);
    file->mark[0] = 'S';
    file->mark[1] = 'C';
    file->mark[2] = 0x11;                                       /* one picture, 16 by 16 */
    file->mark[3] = 1;                                          /* block */
    shift_jis_write(file->title, "MORTAL KOMBAT SPECIAL FORCES");
    memcpy(file->icon_palette, g_save_icon_palette, sizeof file->icon_palette);
    memcpy(file->icon, g_save_icon, sizeof file->icon);
    for (int i = 0; i < SAVED_GAMES; i++) file->slot_free[i] = 1;
    file->checksum = save_file_checksum(file);
}

uint32_t save_file_checksum(const struct save_file *file) {
    const uint32_t *words = (const uint32_t *)file;
    uint32_t sum = file->checksum;                              /* which is one of these words, and goes out again that way */
    for (unsigned i = 0; i < sizeof *file / sizeof *words; i++) sum ^= words[i];
    return sum;
}

int32_t save_free_slot(void) {
    for (int32_t i = 0; i < SAVED_GAMES; i++)
        if (g_save_file.slot_free[i]) return i;
    return -1;
}

enum { NEWER_THAN_ALL = 10000000 };                             /* a number that saved_game.order never gets to */

/* The slot of the newest game that was saved before `order`, and the order of that one; -1 if there is none. */
static int32_t next_older(int32_t *order) {
    int32_t slot = -1, newest = -1;
    for (int32_t i = 0; i < SAVED_GAMES; i++) {
        int32_t saved = g_save_file.games[i].order;
        if (g_save_file.slot_free[i] || saved <= newest || saved >= *order) continue;
        newest = saved;
        slot = i;
    }
    *order = newest;
    return slot;
}

static int32_t slot_at(int32_t place) {
    int32_t order = NEWER_THAN_ALL, slot = 0;
    for (int32_t i = 0; i <= place; i++) {
        int32_t older = next_older(&order);
        if (older >= 0) slot = older;
    }
    return slot;
}

void save_take(int32_t place) { g_kept = g_save_file.games[slot_at(place)].game; }
void save_delete(int32_t place) { g_save_file.slot_free[slot_at(place)] = 1; }

/* The level, and how many of it there were before */
static void write_name(char *name, const struct saved_game *game) {
    sprintf(name, "%s(%02d)", AT(const char, g_level_names[game->game.level]), (int)(game->number % 100));
}

/* The game itself leaves it to chance how far below the first line the second one is, but it always comes out as 16. */
void save_write_list(int32_t chosen) {
    int32_t order = NEWER_THAN_ALL, y = 48;
    for (int32_t line = 0, slot; (slot = next_older(&order)) >= 0; line++, y += 16) {
        char name[80];
        write_name(name, &g_save_file.games[slot]);
        menu_line_draw(0, y, line == chosen, name);
    }
    menu_line_draw(0, y, 1, NULL);                              /* nothing, but the place and the color stay */
}

/* ---- the title of the file --------------------------------------------------------------------------------------- */

static int is_between(uint8_t letter, uint8_t first, uint8_t last) { return letter >= first && letter <= last; }

int16_t shift_jis_of(uint8_t letter) {
    enum { DIGITS, CAPITALS, SMALL_LETTERS };                   /* rows of g_shift_jis_starts */
    uint16_t code;
    if (letter < ' ' || letter > '~') return 0;
    if (is_between(letter, '0', '9')) {
        code = g_shift_jis_starts[DIGITS].code + letter - g_shift_jis_starts[DIGITS].letter;
    } else if (is_between(letter, 'A', 'Z')) {
        code = g_shift_jis_starts[CAPITALS].code + letter - g_shift_jis_starts[CAPITALS].letter;
    } else if (is_between(letter, 'a', 'z')) {
        code = g_shift_jis_starts[SMALL_LETTERS].code + letter - g_shift_jis_starts[SMALL_LETTERS].letter;
    } else {                                                    /* the signs follow each other without what is above */
        int skipped = (letter > '9' ? 10 : 0) + (letter > 'Z' ? 26 : 0) + (letter > 'z' ? 26 : 0);
        code = g_shift_jis_signs[letter - ' ' - skipped];
    }
    return code << 8 | code >> 8;
}

void shift_jis_write(uint16_t *to, const char *text) {
    while (*text) *to++ = shift_jis_of(*text++);
}

/* ---- the card ---------------------------------------------------------------------------------------------------- */

enum { COMMAND_EXIST = 1, COMMAND_ACCEPT = 2 };                 /* what the library has done, by MemCardSync, */
enum {                                                          /* and how it went */
    RESULT_GOOD, RESULT_NO_CARD, RESULT_BROKEN_OFF, RESULT_NEW_CARD, RESULT_NOT_FORMATTED, RESULT_NO_FILE, RESULT_FILE_IS_THERE,
    RESULT_FULL
};
enum { TRIES = 7 };

void card_start(void) {
    MemCardInit(1);
    MemCardStart();
}

void card_stop(void) {
    MemCardStop();
    MemCardEnd();
}

/* Waits until one of the two is done. As long as nobody has asked for anything, it asks whether there is a card. */
static int32_t command_done(int32_t *result) {
    for (;;) {
        int32_t command, state = MemCardSync(1, &command, result);
        if (state == -1) MemCardExist(0);
        if (state == 1 && (command == COMMAND_EXIST || command == COMMAND_ACCEPT)) return command;
    }
}

int32_t card_look(void) {
    for (;;) {
        int32_t result, command = command_done(&result);
        if (command == COMMAND_ACCEPT && result == RESULT_GOOD) return CARD_FINE;
        if (command == COMMAND_ACCEPT && result == RESULT_NOT_FORMATTED) return CARD_NOT_FORMATTED;
        if (result != RESULT_GOOD && result != RESULT_NEW_CARD) return CARD_MISSING;
        MemCardAccept(0);
    }
}

int32_t card_read(struct save_file *file) {
    int looks = 1;
    for (int tries = 0;;) {
        int32_t command, result;
        if (looks) {
            int32_t answer = card_look();
            if (answer != CARD_FINE) return answer;
        }
        MemCardReadFile(0, ADDRESS(g_save_file_name), ADDRESS(file), 0, sizeof *file);
        MemCardSync(0, &command, &result);
        switch (result) {
        case RESULT_GOOD:
            return save_file_checksum(file) == file->checksum ? CARD_FINE : CARD_FILE_DAMAGED;
        case RESULT_NO_CARD:
            return CARD_MISSING;
        case RESULT_BROKEN_OFF:
            if (++tries == TRIES) return CARD_MISSING;
            looks = 1;
            break;
        case RESULT_NEW_CARD:
            looks = 1;
            break;
        case RESULT_NO_FILE:
            save_file_make(file);
            return CARD_FINE;
        default:                                                /* once more at once */
            looks = 0;
        }
    }
}

/* Like card_look, but a new card is as good, and it takes more to believe that one is not formatted. */
static int32_t look_before_writing(void) {
    for (int tries = 0;;) {
        int32_t result, command = command_done(&result);
        int good = result == RESULT_GOOD || result == RESULT_NEW_CARD;
        if (command == COMMAND_ACCEPT && good) return CARD_FINE;
        if (command == COMMAND_ACCEPT && result == RESULT_NOT_FORMATTED) {
            if (++tries == TRIES) return CARD_NOT_FORMATTED;
        } else if (!good) {
            return CARD_MISSING;
        }
        MemCardAccept(0);
    }
}

static int32_t file_create(void) {
    for (int tries = 0;;) {
        int32_t result = MemCardCreateFile(0, ADDRESS(g_save_file_name), 1);
        switch (result) {
        case RESULT_GOOD: case RESULT_FILE_IS_THERE:
            return CARD_FINE;
        case RESULT_NO_CARD:
            return CARD_MISSING;
        case RESULT_BROKEN_OFF: case RESULT_FULL: case RESULT_NOT_FORMATTED:
            if (++tries == TRIES) return result == RESULT_NOT_FORMATTED ? CARD_NOT_FORMATTED : CARD_FULL;
        }
    }
}

enum { FILE_IS_GONE = -1 };

static int32_t file_write(const struct save_file *file) {
    for (int tries = 0;;) {
        int32_t command, result;
        MemCardWriteFile(0, ADDRESS(g_save_file_name), ADDRESS(file), 0, sizeof *file);
        MemCardSync(0, &command, &result);
        if (result == RESULT_GOOD) return CARD_FINE;
        if (result == RESULT_NO_FILE) return FILE_IS_GONE;
        if (++tries == TRIES) return result == RESULT_NOT_FORMATTED ? CARD_NOT_FORMATTED : CARD_MISSING;
    }
}

int32_t card_write(const struct save_file *file) {
    int32_t answer = look_before_writing();
    while (answer == CARD_FINE) {
        answer = file_create();
        if (answer == CARD_MISSING) {                           /* somebody has taken it out meanwhile */
            answer = look_before_writing();
        } else if (answer == CARD_FINE) {
            answer = file_write(file);
            if (answer != FILE_IS_GONE) return answer;
            answer = CARD_FINE;
        }
    }
    return answer;
}

int32_t card_format(void) {
    for (int tries = 0; tries < TRIES; tries++) {
        int32_t result = MemCardFormat(0);
        if (result != RESULT_BROKEN_OFF) return result != RESULT_GOOD;
    }
    return 1;
}

/* ---- reading it -------------------------------------------------------------------------------------------------- */

#define SAY(text) ADDRESS(g_say_##text)

void settings_from_card(void) {
    g_difficulty = DIFFICULTY_NORMAL;
    g_vibration_on = 1;
    if (card_look() != CARD_FINE || card_read(&g_save_file) != CARD_FINE) return;
    int32_t order = INT32_MAX, slot = next_older(&order);
    if (slot >= 0) {
        const struct saved_game *game = &g_save_file.games[slot];
        g_vibration_on = game->vibration;
        g_difficulty = game->difficulty;
        g_effects_volume = game->effects_volume;
        g_music_volume = game->music_volume;
        for (int i = 0; i < 8; i++) g_button_actions[i] = game->button_actions[i];
        button_actions_use();
    }
    g_cheats_unlocked = g_save_file.cheats_unlocked;
}

static void say_that_it_loads(void) { note_show(SAY(loading), SAY(saved_games), 0, -1, -1); }

int32_t saves_for_loading(void) {
    enum { FRAMES = 150 };
    g_saving_between_levels = 0;
    int32_t card = card_look();
    if (card == CARD_NOT_FORMATTED) {
        question_ask(SAY(the_card_in), SAY(slot_not_formatted), 0, 1, FRAMES);
        return 0;
    }
    if (card == CARD_MISSING) {
        question_ask(SAY(there_is_no_card), SAY(inserted_in_slot), 0, 1, FRAMES);
        return 0;
    }
    say_that_it_loads();
    card = card_read(&g_save_file);
    note_take_away();
    if (card != CARD_FINE) save_file_make(&g_save_file);        /* A bad file is as good as none. */
    int32_t count = 0;
    for (int i = 0; i < SAVED_GAMES; i++) count += !g_save_file.slot_free[i];
    if (!count) question_ask(SAY(no_saved), SAY(games), 0, 1, FRAMES);
    return count;
}

/* ---- saving between two levels ----------------------------------------------------------------------------------- */

enum { STACK_WORDS = 124 };                                     /* of the processes that fade the picture */

int32_t save_is_offered(int32_t level) {
    switch (level) {
    case LEVEL_SEWERS: case LEVEL_TOWERS: case LEVEL_SINKIANG: case LEVEL_OUTWORLD: case GAME_IS_WON: return 1;
    default: return 0;
    }
}

void save_between_levels(void) {
    if (!save_is_offered(g_level_number)) return;
    process_start_with(LEVEL_PROCESS, FUNCTION(fade_in_process), STACK_WORDS, 0, 0, 0, 0);
    process_sleep(2);
    menu_object_add(SAVE_BACKDROP_OBJECT, FUNCTION(save_backdrop_draw));
    process_sleep(8);
    g_saving_between_levels = 1;
    save_ask_all();
    g_saving_between_levels = 0;
    g_kept.energy = FULL_ENERGY;
    g_kept.health = g_experience_levels[g_kept.experience_level].health;
    process_start_with(LEVEL_PROCESS, FUNCTION(fade_out_process), STACK_WORDS, 0, 0, 0, 0);
    process_sleep(30);
    objects_free(SAVE_BACKDROP_OBJECT);
    objects_free(FADE_OBJECT);
}

/* A note that is there for as long as the question */
static int32_t question_with_note(ref note_1, ref note_2, ref note_3, int32_t y, ref question, int32_t upper) {
    note_show(note_1, note_2, note_3, -1, y);
    int32_t yes = question_ask(question, SAY(yes), SAY(no), upper, 0);
    note_take_away();
    return yes;
}

void save_ask_all(void) {
    for (int32_t step = SAVE_ASKS; step != SAVE_IS_OVER; process_sleep(1)) {
        switch (step) {
        case SAVE_LOOKS: step = save_look(); break;
        case SAVE_DELETES: step = save_ask_to_delete(); break;
        case SAVE_WRITES: step = save_write(); break;
        case SAVE_ASKS:
            step = question_with_note(SAY(make_sure_a_card), SAY(is_inserted), SAY(slot_1), 172, SAY(save_game), 1)
                 ? SAVE_LOOKS : SAVE_LEAVES;
            break;
        case SAVE_FORMATS: step = save_ask_to_format(); break;
        case SAVE_LEAVES:
            step = question_with_note(SAY(are_you_sure_you), SAY(want_to_continue), 0, 68, SAY(without_saving), 0)
                 ? SAVE_IS_OVER : SAVE_ASKS;
            break;
        }
    }
}

int32_t save_look(void) {
    int32_t card = card_look();
    if (card == CARD_NOT_FORMATTED) return SAVE_FORMATS;
    if (card == CARD_MISSING) {
        question_ask(SAY(there_is_no_card), SAY(inserted_in_slot), 0, 1, 60);
        return SAVE_ASKS;
    }
    if (!g_saving_between_levels) say_that_it_loads();
    card = card_read(&g_save_file);
    if (!g_saving_between_levels) note_take_away();
    if (card != CARD_FINE) save_file_make(&g_save_file);
    /* A mistake: if all slots are used he has to delete a game after the last level as well, though none is saved then. */
    return save_free_slot() < 0 ? SAVE_DELETES : SAVE_WRITES;
}

int32_t save_ask_to_delete(void) {
    note_show(SAY(no_free_save), SAY(game_slot), SAY(press_cross), -1, 32);
    question_ask(SAY(delete_a_slot), SAY(this_new_game), 0, 1, 0);
    note_take_away();
    g_save_chosen = 0;
    menu_object_add(NOTE_OBJECT, FUNCTION(save_list_draw));
    for (;; process_sleep(1)) {
        if (g_pressed & BUTTON_DOWN && ++g_save_chosen > SAVED_GAMES) g_save_chosen = SAVED_GAMES;
        if (g_pressed & BUTTON_UP && --g_save_chosen < 0) g_save_chosen = 0;
        if (!(g_pressed & BUTTON_CROSS)) continue;
        note_take_away();                                       /* the list */
        if (g_save_chosen == SAVED_GAMES) return SAVE_ASKS;
        if (question_ask(SAY(are_you_sure), SAY(yes), SAY(no), 0, 0)) {
            save_delete(g_save_chosen);
            return SAVE_WRITES;
        }
        menu_object_add(NOTE_OBJECT, FUNCTION(save_list_draw));
    }
}

/* All but writing it on the card */
static void save_in_slot(int32_t slot, char *name) {
    struct saved_game *game = &g_save_file.games[slot];
    g_save_file.slot_free[slot] = 0;
    game->order = g_save_file.next_order++;
    game->number = g_save_file.saved_of_level[g_level_number]++;
    for (int i = 0; i < 8; i++) game->button_actions[i] = g_button_actions[i];
    game->game = g_kept;
    game->game.lives = g_lives;
    game->vibration = g_vibration_on;
    game->effects_volume = g_effects_volume;
    game->music_volume = g_music_volume;
    game->difficulty = g_difficulty;
    write_name(name, game);
}

int32_t save_write(void) {
    struct port_room room = port_room_begin();
    char *saved = port_room_for(&room, 64);                     /* what is said then: note_draw gets to it by its address */
    int32_t slot = save_free_slot(), next = SAVE_ASKS;
    g_kept.area = 0;
    if (g_level_number != GAME_IS_WON) {
        save_in_slot(slot, saved);
    } else {
        g_cheats_unlocked = 1;
        g_save_file.cheats_unlocked = 1;
        strcpy(saved, "CHEATS MENU ENABLED!");
    }
    g_save_file.checksum = save_file_checksum(&g_save_file);

    note_show(SAY(saving), SAY(remove_card), 0, -1, -1);
    process_sleep(1);
    int32_t answer = card_write(&g_save_file);
    note_take_away();
    switch (answer) {
    case CARD_FINE:
        note_show(ADDRESS(saved), 0, 0, -1, 172);
        question_ask(SAY(game), SAY(saved), 0, 1, 0);
        note_take_away();
        next = SAVE_IS_OVER;
        break;
    case CARD_NOT_FORMATTED:
        next = SAVE_FORMATS;
        break;
    case CARD_MISSING:
        question_ask(SAY(there_is_no_card), SAY(inserted_in_slot), 0, 1, 0);
        break;
    case CARD_FULL:
        question_ask(SAY(the_card), SAY(slot_is_full), 0, 1, 0);
        break;
    }
    port_room_end(&room);
    return next;
}

int32_t save_ask_to_format(void) {
    if (!question_with_note(SAY(the_card_in), SAY(slot_not_formatted), 0, 32, SAY(format), 0)) return SAVE_ASKS;
    save_file_make(&g_save_file);
    return save_format();
}

int32_t save_format(void) {
    if (card_look() != CARD_NOT_FORMATTED) return SAVE_ASKS;
    note_show(SAY(formatting), SAY(in_slot), 0, -1, -1);
    int32_t failed = card_format();
    note_take_away();
    return failed ? SAVE_ASKS : SAVE_WRITES;
}

/* ---- on the screen ----------------------------------------------------------------------------------------------- */

enum { LINE = 14 };

static void small_letters(void) {
    g_text_letter_width = g_text_line_height = 8;
    g_text_depth = 0;
}

void save_list_draw(void) {
    small_letters();
    g_text_cell_width = g_text_cell_height = 8;
    menu_line_draw(0, 24, 1, g_say_saved_games);
    menu_line_draw(0, 208, g_save_chosen == SAVED_GAMES, "EXIT");
    save_write_list(g_save_chosen);
}

void save_backdrop_draw(void) { inventory_draw_pattern(64); }

void note_show(ref line_1, ref line_2, ref line_3, int32_t x, int32_t y) {
    g_note_x = x == -1 ? 208 : x;
    g_note_y = y == -1 ? 96 : y;
    g_note_lines[0] = line_1;
    g_note_lines[1] = line_2;
    g_note_lines[2] = line_3;
    menu_object_add(NOTE_OBJECT, FUNCTION(note_draw));
}

void note_take_away(void) {
    process_sleep(1);
    objects_free(NOTE_OBJECT);
    process_sleep(1);
}

void note_draw(void) {
    small_letters();
    for (int i = 0; i < 3; i++) menu_line_draw(g_note_x, g_note_y + i * LINE, 1, AT(const char, g_note_lines[i]));
}

int32_t question_ask(ref line_1, ref line_2, ref line_3, int32_t upper, int32_t frames) {
    g_question_stays = !frames;
    g_question_upper = upper;
    g_question_lines[0] = line_1;
    g_question_lines[1] = line_2;
    g_question_lines[2] = line_3;
    menu_object_add(QUESTION_OBJECT, FUNCTION(question_draw));
    while (!(g_pressed & BUTTON_CROSS)) {
        uint8_t before = g_question_upper;
        if (line_3 && g_pressed & BUTTON_UP) g_question_upper = 1;
        if (line_3 && g_pressed & BUTTON_DOWN) g_question_upper = 0;
        if (g_question_upper != before) play_sound(SOUND_MENU_MOVES, NULL);
        if (frames && --frames == 0) break;
        process_sleep(1);
    }
    play_sound(SOUND_MENU_CHOSEN, NULL);
    objects_free(QUESTION_OBJECT);
    return g_question_upper;
}

void question_draw(void) {
    enum { TOP = 96 };
    small_letters();
    menu_line_draw(208, TOP, 1, AT(const char, g_question_lines[0]));
    menu_line_draw(232, TOP + LINE, g_question_upper, AT(const char, g_question_lines[1]));
    menu_line_draw(236, TOP + 2 * LINE, !g_question_upper, AT(const char, g_question_lines[2]));
    if (g_question_stays) menu_line_draw(0, 216, 1, "\001 - CONFIRM");                     /* \001 is the picture of Cross. */
}
