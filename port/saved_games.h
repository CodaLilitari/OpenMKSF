/* Saved games, and the memory card they are on.
 *
 * All of them are in one file of one block, which is in memory as long as somebody works with it: eight slots, and what is common
 * to them. A slot has the state of the game as it was kept for the next level (level_start.h) and the settings. The game asks for
 * saving between two levels, each time a boss is beaten, and always uses the card in slot 1 of the console.
 *
 * What is said on the screen meanwhile is a note, which stays until it is taken away, or a question, for which the player has to
 * press Cross. Both have up to three lines and are objects of their own. \f in these texts is the picture of a memory card.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKSF_SAVED_GAMES_H
#define MKSF_SAVED_GAMES_H

#include "game.h"
#include "level_start.h"
#include "library.h"

/* ---- the file ---------------------------------------------------------------------------------------------------------- */

enum { SAVED_GAMES = 8, GAME_IS_WON = 18 /* what the level's number is after the last one */ };

struct saved_game {
    union {
        SIZE(0x154)
        FIELD(0x00, int32_t order)                      /* the last one that was saved has the highest */
        FIELD(0x38, int32_t button_actions[8])          /* g_button_actions */
        FIELD(0x58, int32_t difficulty)
        FIELD(0x5C, int32_t effects_volume)
        FIELD(0x60, int32_t music_volume)
        FIELD(0x68, int32_t number)                     /* how many of this level were saved before it: it stands behind the name */
        FIELD(0x70, int32_t vibration)
        FIELD(0x78, struct kept_game game)
    };
};

struct save_file {
    union {
        SIZE(0xD80)
        FIELD(0x000, uint8_t mark[4])                   /* these four are for the console: SC, one picture, one block */
        FIELD(0x004, uint16_t title[32])                /* in Shift-JIS */
        FIELD(0x060, uint16_t icon_palette[16])
        FIELD(0x080, uint8_t icon[128])                 /* 16 by 16, two dots in a byte */
        FIELD(0x200, int32_t next_order)
        FIELD(0x204, int32_t slot_free[8])              /* 1 or 0 */
        FIELD(0x224, int32_t saved_of_level[20])
        FIELD(0x274, uint32_t checksum)                 /* all words of the file but this one, combined with ^ */
        FIELD(0x278, struct saved_game games[8])
        FIELD(0xD18, int16_t cheats_unlocked)
    };
};

DATA(80118830, struct save_file g_save_file)
DATA(800b489e, uint8_t g_cheats_unlocked)               /* the options have a line for them */
DATA(800aba74, REF(const char) g_level_names[20])       /* as the player sees them; the last two cannot be played */
DATA(800abac4, uint8_t g_save_icon[128])
DATA(800abb44, uint16_t g_save_icon_palette[16])

/* 8006f7e0 */ void save_file_make(struct save_file *file);                     /* a new one, with all slots free */
/* 8006f7a8 */ uint32_t save_file_checksum(const struct save_file *file);       /* does not look at the one it has */
/* 8006f8ec */ int32_t save_free_slot(void);            /* the first one, -1 if there is none */

/* The player chooses from a list that has the newest game first: `place` is that in the list, not the slot. */
/* 8007028c */ void save_take(int32_t place);           /* into g_kept */  // place: 0 to 7
/* 8007037c */ void save_delete(int32_t place);         /* only its slot is free then; nothing is written yet */  // place: 0 to 7
/* 8007054c */ void save_write_list(int32_t chosen);    /* on the screen, all but the chosen one darker */  // chosen: 0 to 8

/* The title of the file is written twice as wide as the letters of the screen, in the console's own way. */
struct shift_jis_start { uint16_t code, letter; };
DATA(800abb64, struct shift_jis_start g_shift_jis_starts[3])                    /* for 0, A and a: all others follow these */
DATA(800abb70, uint16_t g_shift_jis_signs[33])          /* for all that is neither a digit nor a letter, from the space on */
/* 80070fa8 */ int16_t shift_jis_of(uint8_t letter);    /* its two bytes in the order in which they are written; 0 if there is none */
/* 800710d4 */ void shift_jis_write(uint16_t *to, const char *text);            /* without an end */

/* ---- the card ---------------------------------------------------------------------------------------------------------- */

enum { CARD_FINE, CARD_MISSING, CARD_NOT_FORMATTED, CARD_FULL, CARD_FILE_DAMAGED }; /* what the four functions below answer */
DATA(80012f6c, char g_save_file_name[16])               /* BASLUS-00824 */

/* 8006f128 */ void card_start(void);
/* 8006f150 */ void card_stop(void);                    /* nobody calls it */
/* 8006f178 */ int32_t card_look(void);                 /* until the console knows: it holds everything up */
/* 8006f290 */ int32_t card_read(struct save_file *file);                       /* makes a new one if the card has none. Tries seven times. */
/* 8006f490 */ int32_t card_write(const struct save_file *file);                /* and makes the file on the card if it is not there */
/* 8006f708 */ int32_t card_format(void);               /* 0 if it worked, else 1 */

/* 80070724 */ void settings_from_card(void);           /* as the program begins: those of the newest game, if there is one */
/* 80070414 */ int32_t saves_for_loading(void);         /* reads the card and gives their number; if that is 0 it has said why */

/* ---- saving between two levels ------------------------------------------------------------------------------------------ */

enum {                                                  /* what save_ask_all is at. The functions below answer what comes next. */
    SAVE_LOOKS,                                         /* reads the card */
    SAVE_DELETES,                                       /* no slot is free */
    SAVE_WRITES,
    SAVE_ASKS,                                          /* whether the player wants to: that is the beginning */
    SAVE_STANDS_STILL,                                  /* never */
    SAVE_IS_OVER,
    SAVE_FORMATS,
    SAVE_LEAVES                                         /* asks whether he is sure that he does not want to save */
};
DATA(800b5440, int16_t g_save_chosen)                   /* a line of the list: 8 is EXIT */
DATA(800b5468, uint8_t g_saving_between_levels)         /* then there is no note while the card is read */

/* 80070e90 */ void save_between_levels(void);          /* if it is offered now. After that g_kept has all health and energy again. */
/* 80070e54 */ int32_t save_is_offered(int32_t level);  /* before levels 2, 6, 10 and 14, and after the last one */  // level: 0 to 18
/* 80070024 */ void save_ask_all(void);
/* 80070190 */ int32_t save_look(void);
/* 8006fb28 */ int32_t save_ask_to_delete(void);
/* 8006fcec */ int32_t save_write(void);                /* after the last level it only notes that the cheats are unlocked */
/* 8006f928 */ int32_t save_ask_to_format(void);
/* 8006f9b4 */ int32_t save_format(void);
/* 8006fa1c */ void save_list_draw(void);               /* the one from which the player picks a game to delete */
/* 80070c14 */ void save_backdrop_draw(void);           /* the pattern of the inventory */

/* ---- notes and questions ------------------------------------------------------------------------------------------------ */

DATA(800b5450, ref g_note_lines[3])                     /* texts; 0 for none */
DATA(800b545c, int16_t g_note_x)                        /* does not count: the lines are centered */
DATA(800b545e, int16_t g_note_y)
DATA(800b5444, ref g_question_lines[3])
DATA(800b547e, uint8_t g_question_upper)                /* 1: the second line is chosen, 0: the third */
DATA(800b5470, uint8_t g_question_stays)                /* until Cross is pressed, and says so */

/* 80070d90 */ void note_show(ref line_1, ref line_2, ref line_3, int32_t x, int32_t y);  /* -1 for the usual x and y */
/* 80070e20 */ void note_take_away(void);
/* 80070868 */ void note_draw(void);

/* The first line is the question, the others are the answers. Without a third line there is nothing to choose, only something to
 * read. With `frames` it goes away by itself after so many. It gives back whether the upper answer was chosen. */
/* 80070ad8 */ int32_t question_ask(ref line_1, ref line_2, ref line_3, int32_t upper, int32_t frames);
/* 80070944 */ void question_draw(void);

/* What they say: the functions keep only the addresses. The numbers are how much room each text has. */
DATA(800b4a70, char g_say_yes[4])
DATA(800b4a74, char g_say_no[4])
DATA(800b4a80, char g_say_press_cross[8])               /* PRESS and the picture of the button */
DATA(80012f9c, char g_say_the_card_in[20])              /* THE \f INSERTED IN */
DATA(80012fb0, char g_say_slot_not_formatted[28])       /* \f SLOT 1 IS NOT FORMATTED */
DATA(800b4a68, char g_say_format[8])                    /* FORMAT? */
DATA(80012fcc, char g_say_formatting[20])               /* FORMATTING THE \f */
DATA(80012fe0, char g_say_in_slot[12])                  /* IN \f SLOT 1 */
DATA(80012fec, char g_say_saved_games[12])
DATA(80012ff8, char g_say_no_free_save[24])             /* THERE IS NO FREE SAVE */
DATA(80013010, char g_say_game_slot[12])
DATA(8001301c, char g_say_delete_a_slot[24])            /* DELETE A SLOT TO SAVE */
DATA(80013034, char g_say_this_new_game[16])
DATA(80013044, char g_say_are_you_sure[16])             /* ARE YOU SURE? */
DATA(80013078, char g_say_saving[24])                   /* SAVING... PLEASE DO NOT */
DATA(80013090, char g_say_remove_card[12])              /* REMOVE \f */
DATA(800b4a88, char g_say_game[8])
DATA(800b4a90, char g_say_saved[8])
DATA(8001309c, char g_say_there_is_no_card[16])         /* THERE IS NO \f */
DATA(800130ac, char g_say_inserted_in_slot[24])         /* INSERTED IN \f SLOT 1 */
DATA(800130c4, char g_say_the_card[12])                 /* THE \f IN */
DATA(800130d0, char g_say_slot_is_full[20])             /* \f SLOT 1 IS FULL */
DATA(800130e4, char g_say_make_sure_a_card[20])         /* MAKE SURE A \f IS */
DATA(800130f8, char g_say_is_inserted[16])              /* INSERTED IN \f */
DATA(800b4a98, char g_say_slot_1[8])
DATA(80013108, char g_say_save_game[12])                /* SAVE GAME? */
DATA(80013114, char g_say_are_you_sure_you[20])
DATA(80013128, char g_say_want_to_continue[20])
DATA(8001313c, char g_say_without_saving[16])           /* WITHOUT SAVING? */
DATA(8001314c, char g_say_loading[20])                  /* LOADING PREVIOUSLY */
DATA(80013160, char g_say_no_saved[12])
DATA(800b4aa0, char g_say_games[8])

#endif
