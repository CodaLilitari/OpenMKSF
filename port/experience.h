/* What the player gains on his way: experience, kombos, and messages that he can read again.
 *
 * Everybody he beats gives him points. With enough of them he gets to the next of eleven levels, and that says how much health
 * he can have and which kombos he knows. A message is a title and a text. The inventory keeps them; a new one is told by a sound
 * and by a sign in the corner of the picture.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKSF_EXPERIENCE_H
#define MKSF_EXPERIENCE_H

#include "flat_drawing.h"                               /* struct text_object */
#include "game.h"
#include "library.h"

/* ---- messages ---------------------------------------------------------------------------------------------------------- */

/* In the text, 1 to 6 stand for the buttons for a low punch, a high punch, a low kick, a high kick, to look, and for the weapon; the
 * others up to 12 are the signs LETTER_... (text_fonts.h). */
struct message {
    ref title, text;
    ref speech;                                         /* a file with sound (.str), 0 for nearly all. Nobody reads it. */
};

DATA(80118770, REF(struct message) g_messages[48])      /* those the player has got in this level, the oldest first */
DATA(800b542c, int16_t g_message_count)
DATA(800b49f0, int16_t g_message_is_new)                /* 1 while the sign is there: until the inventory is opened, or the time is over; else -1 */
DATA(800b542e, uint16_t g_message_sign_frames)          /* and for how long yet: 300 at first */
DATA(800b49ec, int16_t g_first_shown_message)
DATA(800b49ee, int16_t g_chosen_message)                /* in the inventory */
DATA(800abc58, REF(struct message) g_level_messages[18])                        /* what he is to do, by level */
DATA(800ab9e4, struct message g_level_up_message)       /* the first time he gets to a new level */

/* 8006dd14 */ void message_add(REF(struct message) message, int32_t tells);    /* if `tells` is 0 there is no sound and no sign */
/* 8006dd70 */ void messages_clear(void);               /* as a level begins */
/* 8006dd7c */ void messages_reset(void);               /* with a new player: also nothing is told any more */

/* ---- experience and kombos ---------------------------------------------------------------------------------------------- */

enum { MOST_PRESSES = 13 };
struct kombo {
    ref name;
    int16_t energy;                                     /* what he gets for it */
    int16_t presses[MOST_PRESSES];                      /* the buttons in turn as they are set at first, 0 at the end */
};
DATA(800ab7e4, struct kombo g_kombos[16])               /* 11 have a name */

struct experience_level {
    int32_t next;                                       /* the experience that leads on to the next level */
    int16_t health, zero_1;                             /* the most he can have */
    int16_t last_kombo, zero_2;                         /* he knows all up to this one; -1 for none */
};

DATA(800ab9f0, struct experience_level g_experience_levels[11])
DATA(800b5438, uint16_t g_experience_level)             /* 0 to 10; shown as 1 to 11 */
DATA(800b543c, uint32_t g_experience)
DATA(800b5430, uint32_t g_experience_needed)            /* for the next level */
DATA(800b5436, int16_t g_last_kombo)                    /* he knows all kombos up to this one, -1 for none */

enum { LAST_EXPERIENCE_LEVEL = 10 };

/* 8006e0f0 */ void experience_reset(void);
/* 8006e118 */ void experience_level_apply(void);       /* what the level gives him, and all of his health */
/* 8006e90c */ void experience_add(uint32_t points);    /* and the next level if that is enough, but never two at a time */

/* For somebody who has been beaten: a part of the health and of the strength of his kind, and what his weapon counts */
/* 8006e784 */ void beaten_points_process(int16_t who); // who: 0 to 45
/* 8006e71c */ void beaten_points_draw(const struct text_object *points);

/* Level ...!!! and below it the last of the kombos that he can do now, with its buttons */
/* 8006e344 */ void level_up_process(int32_t level);    // level: 2 to 11
/* 8006e17c */ void level_up_draw(const struct text_object *title);

/* ---- pages that nobody opens ------------------------------------------------------------------------------------------- */

/* They stop the game (PAUSE_FOR_PAGE) until they are closed, and cover it with a dark sheet. */
DATA(800b5434, int16_t g_page_width)                    /* of the sheet, in the middle of the picture */
DATA(800b543a, int16_t g_page_height)

/* What a new level brings, on a page of its own that opens slowly */
/* 8006e524 */ void level_up_page_draw(void);
/* 8006e434 */ void level_up_page_write_kombos(int32_t level, int32_t x, int32_t y);  /* those he did not know before */  // level: 0 to 10

/* Hints from Sonya, or from Jax if she is the player: a letter for whoever has not done something after so many seconds, and
 * again every four minutes. */
struct hint {
    int32_t wait;                                       /* seconds; -1 at the end of the list */
    REF(int32_t) unless;                                /* a word of the game. Once it is `done`, the next hint counts. */
    int32_t done;
    ref text;
};
DATA(800b5428, ref g_hint_text)
/* 8006e004 */ void hints_process(const struct hint *hints);
/* 8006dda0 */ void hint_page_process(void);
/* 8006de54 */ void hint_page_draw(void);

/* A title and a text that are written letter by letter. The letters of the title fall down to their line. */
DATA(800b54a0, REF(struct message) g_typed_page)
DATA(800b5498, uint32_t g_typed_title_letters)          /* so many are there */
DATA(800b549c, uint32_t g_typed_text_letters)
DATA(800b4aac, int32_t g_typed_letter_y)                /* where the one is that falls */
/* 80072094 */ void typed_page_process(REF(struct message) page);
/* 80071e64 */ void typed_page_draw_title(void);
/* 80071fb0 */ void typed_page_draw_text(void);

#endif
