/* Pausing the game, with the menus for it and for the end of the game.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKSF_PAUSE_MENUS_H
#define MKSF_PAUSE_MENUS_H

#include "game.h"

/* ---- pausing ---------------------------------------------------------------------------------------------------------------------- */

enum {
    PAUSE_NOT,
    PAUSE_MENU,                                         /* the player pressed START */
    PAUSE_DARK,                                         /* nearly nothing is drawn. Nobody asks for it. */
    PAUSE_GAME_OVER,
    PAUSE_FOR_PAGE,                                     /* there is something to read, until he presses Cross */
    PAUSE_LEAVING                                       /* another level begins */
};
enum { PAUSE_PROCESS = 160, PAUSE_TEXT_OBJECT = 0xF005001, CONTROLLER_TEXT_OBJECT = 0xF005002 };
enum { PROCESSES_IN_PAUSE = 0x80, ANIMATED_IN_PAUSE = 0xF00000, DRAWN_IN_THE_DARK = 0xF000000 }; /* g_running_ids and the like meanwhile */

DATA(800b4f70, int32_t g_pause)                         /* PAUSE_... */
DATA(800b4556, uint8_t g_leaving_level)                 /* the menu is about to leave the level: the picture fades, and nothing may be paused */
DATA(800b4f6c, uint8_t g_no_speech[4])                  /* volumes for what comes from the disc: 0 */
DATA(800b541c, int32_t g_page_busy)                     /* the page is still being written: Cross has to wait */

/* 800239f4 */ void pause_reset(void);
/* 80023a28 */ void pause_game(int32_t how);  // how: 0 to 5
/* 80023c60 */ void pause_end(void);
/* 80023d1c */ void pause_menu_process(void);  /* one for each way to pause that needs it */
/* 80023d4c */ void pause_for_page_process(void);
/* 80023f78 */ void game_over_menu_process(void);
/* 8002449c */ void pause_controller_process(void);  /* writes CONTROLLER DISCONNECTED while there is none */

/* ---- menus ----------------------------------------------------------------------------------------------------------------------------- */

struct pause_menu {
    ref title;                                          /* a text */
    int16_t lines, first;                               /* `first` is the one that is chosen as it opens */
    int16_t title_x, title_y, title_color[3];
    int16_t x, y, step;                                 /* of the lines, and from one to the next */
    int16_t chosen_color[3], color[3];
    REF(ref) texts;                                     /* of the lines */
    uint32_t buttons;                                   /* those that end it */
};

/* What pause_menu_ask answers, if not the number of a line */
enum { MENU_BACK = -3 /* Triangle */, MENU_SELECT = -1 };

/* Menus lead to others, or to something that is done. `next` has the number of what comes after each answer, from MENU_BACK
 * on and counted from 1; with 0 the menu asks again. */
struct pause_menu_step {
    REF(struct pause_menu) menu;
    int16_t next[8];
    ref action;                                         /* the function to call instead of a menu */
};

DATA(8009d768, REF(const char) g_pause_lines[2])        /* CONTINUE MISSION, ABORT MISSION */
DATA(8009d770, struct pause_menu g_pause_2_menu)        /* nobody opens it */
DATA(8009d79c, struct pause_menu g_pause_menu)
DATA(8009d7d0, REF(const char) g_sure_lines[2])         /* YES, NO */
DATA(8009d7d8, struct pause_menu g_sure_menu)
DATA(8009d804, struct pause_menu_step g_pause_menu_steps[5])
DATA(8009d8a0, REF(const char) g_game_over_lines[1])    /* EXIT TO TITLE */
DATA(8009d8a4, struct pause_menu g_game_over_menu)
DATA(8009d8d0, struct pause_menu_step g_game_over_steps[4])
DATA(800b4f74, REF(struct pause_menu) g_open_menu)
DATA(800b4f68, int32_t g_menu_line)                     /* the one that is chosen */

/* 80023fa8 */ void pause_menus_go_through(const struct pause_menu_step *steps, int32_t first);  /* ends the process */  // first: 1 to 2
/* 800241ec */ int32_t pause_menu_ask(REF(struct pause_menu) menu);
/* 80024070 */ void pause_menu_stick_process(void);  /* the stick moves what is chosen */
/* 8002431c */ void pause_menu_draw(const struct pause_menu *menu, int32_t chosen, uint32_t id);

/* What the lines do. They leave the level and say what comes next. */
/* 80023c80 */ void pause_abort_mission(void);
/* 80023dcc */ void game_over_level_anew(void);  /* RELOAD LAST SAVE; no line leads to it */
/* 80023e48 */ void game_over_new_game(void);  /* nor to this */
/* 80023edc */ void game_over_to_title(void);

#endif
