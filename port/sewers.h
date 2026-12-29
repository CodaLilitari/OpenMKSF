/* The Sewers: what happens in level2.ovr to level4.ovr and in the hall of Tasia, level4b.ovr, beside the usual (level_triggers.h).
 *
 * In the first level the computers and the keypad are what counts: they are in codes_and_clues.h. In the second one he needs two key
 * cards. In the third one, doors in two halves slide apart, and three bridges have to be turned.
 *
 * All that is called ..._process here is one. Those that a trigger starts get its door, and as a second argument the `then` of the
 * trigger. The tables of the levels are in level_tables.h.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKSF_SEWERS_H
#define MKSF_SEWERS_H

#include "level_tables.h"
#include "shooting.h"                                   /* struct shot */

/* ---- how each begins and ends -------------------------------------------------------------------------------------------- */

/* What ends a level keeps his health and his weapons (g_health_at_end, g_weapons_at_end), and after 32 frames in which the picture
 * goes dark it calls level_finish. That is the same in all levels but the last; the bosses' have a movie in between. */

/* level2:80123098 */ void sewers_begin(void);
/* level2:80123264 */ void sewers_leave_process(void);  /* waits until he has gone through the gates and jumped down behind them */
/* level3:801226cc */ void sewer_2_begin(void);         /* does nothing */
/* level3:801226d4 */ void sewer_2_leave_process(void);
/* level4:80122efc */ void sewer_3_begin(void);         /* also lets the films of the textures run half as fast */
/* level4:80123040 */ void sewer_3_leave_process(void); /* waits until he is where it goes on to Tasia */
/* level4b:80122800 */ void sewer_boss_begin(void);
/* level4b:801226dc */ void sewer_boss_process(void);   /* When Tasia has come and is dead the level ends, with a movie. */

/* ---- what moves in the third level ---------------------------------------------------------------------------------------- */

DATA(level4:801226bc, struct short_vector g_sewer_3_leaf_way)                   /* 64, 0, 0: turned as the door is, twice that in 32 frames */
/* level4:801226c4 */ void sewer_3_leaves_slide_process(const struct door *leaf, const struct door *other);  /* and the textures on them, too */
/* A bridge turns by a quarter. Then a wall is taken away that has kept him from falling: fixture.other_solid. */
/* level4:80122acc */ void sewer_3_bridge_turn_process(const struct door *bridge);

/* ---- in the hall of Tasia ------------------------------------------------------------------------------------------------------ */

/* A detonator lies about somewhere by chance, and as soon as he has none left, another one. */
/* level4b:801229e4 */ void sewer_boss_detonators_process(void);

/* ---- nothing calls these in the original ------------------------------------------------------------------------------ */

/* These three are written out once more in the processes above. */
/* level4:80122f34 */ void sewer_3_wall_take_away(int32_t wall);                /* 1000 up */  // wall: 0 to 31
/* level4:80122f84 */ void sewer_3_fixture_slide_texture(int32_t fixture, int32_t by);  /* as in the Warehouse */  // fixture: 0 to 17
/* level4b:80122988 */ void sewer_boss_detonator_place(void);

/* level4b:80122840 */ void sewer_boss_skip(void);      /* the level is done */
/* level4b:80122860 */ void sewer_boss_blast_process(const struct shot *shot);  /* perhaps an earlier detonator: hurts everybody near, others than him as a blow of his */

#endif
