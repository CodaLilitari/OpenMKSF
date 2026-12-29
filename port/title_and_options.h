/* The title screen and its options: controller, sound, game settings, saved games. And the lines of text that other menus put
 * on the screen as objects.
 *
 * Each screen has a function that runs it, in the process of the title, and one that draws it, as an object. What they share
 * is the line that is chosen.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKSF_TITLE_AND_OPTIONS_H
#define MKSF_TITLE_AND_OPTIONS_H

#include "flat_drawing.h"                               /* struct text_object */
#include "game.h"
#include "library.h"

/* ---- what all menus here and those for saved games have ------------------------------------------------------------------------ */

enum { MENU_LIGHT = 128, MENU_DARK = 80 };              /* how bright the chosen line is, and all others */

void menu_object_add(int32_t id, ref draw);             /* an object that does nothing but draw */
void menu_line_draw(int32_t x, int32_t y, int chosen, const char *text);        /* always in the middle: `x` is only noted */

/* ---- the title ---------------------------------------------------------------------------------------------------------- */

enum { TITLE_OPTIONS, TITLE_START_GAME };
enum { TITLE_WAIT_FRAMES = 900 };                       /* without a button, until the demo comes */

/* title_begin (game_loop.h) calls the first two, before the movie and after it. */
/* 8005b6f8 */ void title_load(void);                   /* its textures and sounds */
/* 8005b6d0 */ void title_screen_begin(void);           /* only the next one, and no ammunition is left from the game before */
/* 8005b4dc */ void title_process_start(void);
/* 8005b1b4 */ void title_process(void);                /* to the options, a new game, or the demo */
/* 8005ac04 */ void title_draw(void);
/* 8005a738 */ void title_small_letters(void);

/* A grid of green lines over the title and the options. Now and then one of them lights up at one end; from there the light
 * goes over to the other end and fades. */
/* 8005a9c4 */ void title_grid_reset(void);
/* 8005a77c */ void title_grid_draw(void);
/* 8005aa40 */ void title_grid_change(void);

DATA(800b5300, int16_t g_title_ready)                   /* -1 until its textures are found: no text is drawn before */
DATA(800b5302, int16_t g_title_first_palette)           /* the first of the set `title` */
DATA(800b5304, int16_t g_title_first_texture)
DATA(800b5326, int16_t g_title_choice)                  // 0 to 1: TITLE_...
DATA(800b531e, int16_t g_title_leftover)                /* 3 when a game starts; nothing reads it */
DATA(800b48a4, int16_t g_title_logo_x)                  /* 0 and -30: how far the logo is moved */
DATA(800b48a6, int16_t g_title_logo_y)
DATA(80116090, uint8_t g_grid_light_end[16])            /* how bright each line is at its end, 64 to 160. The upright lines and those */
DATA(801160b0, uint8_t g_grid_light_start[16])          /* across share these; every other line runs the other way */
DATA(80116080, uint8_t g_grid_other_end[16])            /* these change in the same way, but no line is drawn with them */
DATA(801160a0, uint8_t g_grid_other_start[16])
DATA(801160c0, int32_t g_grid_leftover[9])              /* 0; nothing reads them */

/* ---- the options ------------------------------------------------------------------------------------------------------------- */

enum { OPTIONS_CONTROLLER, OPTIONS_SOUND, OPTIONS_GAME, OPTIONS_LOAD, OPTIONS_EXIT };

/* 8005bce0 */ void options_run(void);                  /* until the player goes back to the title, or a saved game begins */
/* 8005ba2c */ void options_draw(void);
/* 8005b754 */ void options_draw_background(void);      /* for all of them */

DATA(800b530e, int16_t g_options_choice)                // 0 to 4: OPTIONS_...

/* ---- which button does what -------------------------------------------------------------------------------------------------- */

enum { CONTROLLER_RESET = 8, CONTROLLER_EXIT = 9 };     /* the lines after those of the eight buttons */

/* 8005cbd4 */ void controller_options_run(void);
/* 8005c604 */ void controller_options_draw(void);

DATA(800b531c, int16_t g_controller_choice)             // 0 to 9: a button, or CONTROLLER_...
DATA(800b530c, int16_t g_controller_changes)            /* set while the chosen button is given another action */
DATA(800aaee8, REF(char) g_action_names[8])
DATA(800aaf08, int16_t g_button_textures[8])            /* counted from g_title_first_texture */
DATA(800aaf18, int16_t g_button_palettes[8])

/* ---- sound ------------------------------------------------------------------------------------------------------------------------ */

enum { SOUND_OPTION_MUSIC, SOUND_OPTION_EFFECTS, SOUND_OPTION_EXIT };
enum { LOUDEST = 127 };

/* 8005cf58 */ void sound_options_run(void);
/* 8005bf20 */ void sound_options_draw(void);

DATA(800b5316, int16_t g_sound_choice)                  // 0 to 2: SOUND_OPTION_...

/* ---- game settings ------------------------------------------------------------------------------------------------------------------ */

/* Without the line for the cheats, the way out is the third. */
enum { SETTING_DIFFICULTY, SETTING_VIBRATION, SETTING_CHEATS_OR_EXIT, SETTING_EXIT_AFTER_CHEATS };

/* 8005d1ec */ void game_options_run(void);             /* plays all movies in a row as well, if a code asks for them */
/* 8005c29c */ void game_options_draw(void);

DATA(800b5308, int16_t g_setting_choice)                // 0 to 3: SETTING_...
DATA(800aaed4, REF(char) g_difficulty_names[3])
DATA(800aaee0, REF(char) g_off_and_on[2])               /* those two words */

/* ---- saved games ----------------------------------------------------------------------------------------------------------------------- */

/* 8005d670 */ void load_options_run(void);
/* 8005ca4c */ void load_options_draw(void);

DATA(800b530a, int16_t g_load_choice)                   /* a saved game (saved_games.h), the newest first, or g_loadable_games for the way out */
DATA(800b5324, int16_t g_loadable_games)

/* ---- left over from development --------------------------------------------------------------------------------------------------------- */

/* 8005b508 */ void level_choice_draw(void);            /* SELECT LEVEL, with a cursor. Nobody calls it. */

DATA(800b489a, int16_t g_level_choice)
DATA(800aae60, REF(char) g_old_level_names[20])

/* ---- a line of text as an object -------------------------------------------------------------------------------------------------------------- */

/* text_object_new (flat_drawing.h) makes them, for the menus of the pause and for CONTROLLER DISCONNECTED. */
/* 80059e84 */ void text_object_draw(const struct text_object *line);
/* 80059fac */ int32_t text_object_width(const char *text);                     /* with g_text_letter_width and g_text_space_width */

#endif
