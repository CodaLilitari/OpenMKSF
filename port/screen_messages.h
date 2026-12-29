/* What is written over the game while it is played: ammunition, the health of the others, experience, what was picked up, kombos,
 * what can be done at a place; and texts that appear letter by letter.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKSF_SCREEN_MESSAGES_H
#define MKSF_SCREEN_MESSAGES_H

#include "experience.h"
#include "game.h"
#include "library.h"
#include "screen_drawing.h"

/* ---- while he fights --------------------------------------------------------------------------------------------------------------------- */

/* All of this section but the kombos. The player's own health and energy are drawn by status_draw (inventory_screen.h). */
/* 80068210 */ void fight_display_draw(void);           /* It would show the ammunition as well, and HEAD SHOT, but never does. */
/* 8006816c */ void experience_draw(void);              /* not while a boss is there: his health is in the same place */
/* 8006d5a4 */ void enemies_health_draw(void);          /* a line for each one on the same storey, and a large one for a boss */
/* 8006d57c */ int32_t character_kind_model(uint8_t who);                       /* g_character_kinds[who].model. Nothing calls it. */  // who: 0 to 45

DATA(800b49e8, int16_t g_boss_shown_health)             /* follows what he has a quarter of the way in each frame */
DATA(800b4984, uint16_t g_message_sign_blinks)          /* 0 to 10: the sign for a new message is there for the first five */

/* The name of what he has picked up comes in from the right, stays for a while in the middle and goes out to the left. */
DATA(801185c8, char g_item_name[40])
DATA(800b4972, int16_t g_item_name_frames)              /* 0: there is none. It jumps from 90 to 2000, when it begins to leave, and ends at 2030. */
enum { ITEM_NAME_PLACES = 34 };                         /* so many letters have room */
/* 80067f0c */ void item_name_show(const char *name);
/* 80067f3c */ void item_name_draw(void);

/* What can be done where he stands, or what is missing for it, and the sign for Cross if it can */
DATA(800b5408, ref g_prompt)                            /* the text */
DATA(800b53fa, int16_t g_prompt_can_be_done)
DATA(800b49d0, int16_t g_prompt_frames)                 /* whoever wants it to stay sets this to 2 in every frame */
DATA(80118670, char g_prompt_line[256])
/* 8006c994 */ void prompt_begin(void);                 /* with a level: makes the object that draws it */
/* 8006c8c0 */ void prompt_draw(struct object *object);

/* ---- kombos --------------------------------------------------------------------------------------------------------------------------------- */

/* COMBO HITS and their number, as one is over. The text slides in from the left, swings a little and slides out again. Its object is
 * a struct text_object (flat_drawing.h), as is the one below. */
DATA(801185f0, char g_kombo_line[128])
DATA(800b53a4, int32_t g_kombo_was_whole)
/* 8006a8b4 */ void kombo_message_show(int32_t hits, int32_t whole, int16_t kombo);  /* `whole`: he did all of it, and gets the energy for that; `kombo` is its number */  // hits: 0 to 100, kombo: 0 to 10
/* 8006a6f8 */ void kombo_message_process(void);
/* 8006a6a8 */ void kombo_message_draw(struct object *object);

/* The signs of the buttons pressed so far, with a space after each. They are gone 60 frames after the last one. */
DATA(801185b0, char g_kombo_presses[24])                /* up to 16 letters are used */
DATA(800b53b0, int16_t g_kombo_presses_length)
DATA(800b53d0, int16_t g_kombo_presses_frames)
/* 8006ab70 */ void kombo_presses_begin(void);          /* with a level */
/* 8006a970 */ void kombo_presses_clear(void);
/* 8006a9d0 */ void kombo_press_add(uint32_t wants);    /* move.wants: one of FLAGS_OF_BLOWS */
/* 8006aadc */ void kombo_presses_draw(struct object *object);

/* ---- a text letter by letter ---------------------------------------------------------------------------------------------------------------- */

/* The inventory tells in this way what an item is. The text is a chain of pages with @ in between. Two letters come in each frame.
 * A line has less than 39 letters and ends between two words, or at a line feed. Four lines have room: the player can move them. */
DATA(800b53ac, ref g_told_text)                         /* the page that is being told */
DATA(800b53b8, ref g_told_text_top)                     /* where the first line begins that is shown */
DATA(800b53ca, int16_t g_told_letters)                  /* how many have come */
DATA(800b49f4, int32_t g_told_page_read)                /* he has pressed Cross at its end; nobody asks */
DATA(800b498e, uint16_t g_told_text_frames)             /* the cursor blinks with it, and the text moves every fourth frame */
DATA(8009ef50, struct placed_texture g_told_text_arrow_up)                      /* there is more above, */
DATA(8009ef64, struct placed_texture g_told_text_arrow_down)                    /* and below */
enum { TOLD_LINE_LETTERS = 39, TOLD_LINES = 4, TOLD_PAGE_END = '@' };

/* 800684d8 */ void told_text_begin(void);              /* from the start of g_told_text */
/* 80068634 */ void told_text_process(void);
/* 800687b0 */ void told_text_draw(int32_t x, int32_t y);                       /* its lines begin at 64, whatever `x` is */
/* 80068520 */ int32_t told_line_length(const char *line);
/* 800685ac */ int32_t told_line_length_before(ref line);                       /* that of the line above */

/* ---- other messages ----------------------------------------------------------------------------------------------------------------------------- */

/* LOADING..., and below it DEMO MODE if that is next. It has to be on the screen before the disc is read, so this waits for that
 * and sets g_picture_cleared to 0. */
/* 8006ac88 */ void loading_message_show(void);
/* 8006abe4 */ void loading_message_draw(struct object *object);
/* "You Win." in the same way. Nothing calls it. */
/* 8006ad44 */ void you_win_message_show(void);
/* 8006ace4 */ void you_win_message_draw(struct object *object);

/* A text in green in the middle of the screen, for so many frames. Nothing calls this either. */
struct big_message {                                    /* an object of 0x6C bytes */
    union {
        SIZE(0x6C)
        FIELD(0x64, ref text)
        FIELD(0x6A, int16_t y)
    };
};
/* 80069288 */ void big_message_show(ref text, int32_t frames);
/* 8006907c */ void big_message_draw(struct object *object);

#endif
