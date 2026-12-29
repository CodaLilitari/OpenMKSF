/* Outworld: what happens in level5.ovr to level7.ovr and with Kano, level7b.ovr, beside the usual (level_triggers.h).
 *
 * In the first level teleporters take him from place to place. He finds the eyes of two dragons and lays them on the altars of the
 * kings (there as well); then the portal opens. A bridge has to be turned on the way.
 *
 * All that is called ..._process here is one. How a level ends is told in sewers.h, the tables of the levels are in level_tables.h.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKSF_OUTWORLD_H
#define MKSF_OUTWORLD_H

#include "level_tables.h"

/* ---- how each begins and ends -------------------------------------------------------------------------------------------- */

/* level5:80122938 */ void outworld_begin(void);
/* level5:801229d0 */ void outworld_leave_process(void);
/* level6:801226b0 */ void outworld_2_begin(void);      /* does nothing, nor does the next */
/* level6:801226b8 */ void outworld_2_leave_process(void);
/* level7:801226e8 */ void outworld_3_begin(void);
/* level7:801226f0 */ void outworld_3_leave_process(void);                      /* with a movie */
/* level7b:80122848 */ void outworld_boss_begin(void);
/* level7b:801226f0 */ void outworld_boss_process(void);                        /* When Kano has come and is dead the game is won: the last movie, the names, game_finish. */
/* level7b:80122888 */ void outworld_boss_light_process(void);                  /* a red light in the hall, at once and for good */

/* ---- in the first level ----------------------------------------------------------------------------------------------------------- */

/* The portal is there twice, one of the two is hidden. */
enum { PORTAL_CLOSED = 0, PORTAL_OPEN = 1 };            /* fixtures */
/* level5:80122a80 */ void outworld_portal_open(void);  /* gem_use calls it, by its address, when both eyes are laid */

DATA(level5:80122bac, struct door g_outworld_bridge)    /* the last of g_outworld_doors */
/* level5:80122a40 */ void outworld_bridge_turn(void);  /* starts the process. This is what the trigger calls. */
/* level5:801226f8 */ void outworld_bridge_turn_process(const struct door *bridge);  /* a quarter turn, and the wall is gone that has kept him from falling */

/* level5:80122aa8 */ void outworld_gem_lights_place(void);                     /* nothing calls it in the original: outworld_begin does the same */

/* ---- no functions ------------------------------------------------------------------------------------------------------------------- */

/* The lists of models of two levels begin with numbers that look like an instruction (jalr). They are in level_tables.h. */
GONE(level5:80122b1c, "no function: g_outworld_models")
GONE(level7b:801228f0, "no function: g_outworld_boss_models")

#endif
