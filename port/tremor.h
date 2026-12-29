/* How Tremor fights, the boss of the Gateway.
 *
 * He runs to one of four places away from the player, and on the way strikes him if he meets him. From there he throws gravel if the
 * player is far off, or makes the earth quake. Then he runs to the next place. If the player lies, he also runs off.
 *
 * Unlike the other bosses he uses most of the common behaviors (behaviors.h) when he is alert. tremor_go_on puts both into one number:
 * the behavior, and whether he is to be alert.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKSF_TREMOR_H
#define MKSF_TREMOR_H

#include "behaviors.h"
#include "game.h"
#include "library.h"
#include "no_face.h"                                    /* g_boss_place */

enum {                                                  /* what tremor_go_on is given */
    TREMOR_BEGINS, TREMOR_RUNS_OFF, TREMOR_QUAKES,      /* behaviors 0 to 2, calm */
    TREMOR_WAITS, TREMOR_FOLLOWS, TREMOR_TURNS_AWAY, TREMOR_SEARCHES, TREMOR_APPROACHES, TREMOR_FIGHTS, TREMOR_KEEPS_OFF,
    TREMOR_THROWS                                       /* 0 to 7, alert; the second, the fourth and the seventh are the common ones */
};
enum { SPECIAL_TREMOR_THROWS = 25, SPECIAL_TREMOR_QUAKES = 26 };                /* his special moves */

DATA(800ac028, struct vector g_tremor_places[4])        /* g_boss_place says which; the first is 2 */

/* 8007ccdc */ void tremor_go_on(struct character *tremor, int32_t with);       /* TREMOR_...; any other number is as TREMOR_BEGINS */
/* 8007cedc */ void tremor_choose_place(const struct character *tremor);        /* as jarek_choose_place */
/* 8007cd1c */ void tremor_begin(struct character *tremor);
/* 8007cd4c */ void tremor_run_off(struct character *tremor);
/* 8007d4c8 */ void tremor_quake(struct character *tremor);
/* 8007cff8 */ void tremor_wait(void);                  /* does nothing, for ever */
/* 8007cfb0 */ void tremor_turn_away(struct character *tremor);                 /* to another place */
/* 8007d30c */ void tremor_approach(struct character *tremor);
/* 8007d000 */ void tremor_fight(struct character *tremor);                     /* nearly brawler_fights (behaviors_by_kind.h) */
/* 8007d408 */ void tremor_throw(struct character *tremor);                     /* gravel */

/* ---- something else ------------------------------------------------------------------------------------------------------ */

/* The last function of the program itself: behind it are the libraries. The compiler has game_main call it first of all, to run what
 * has to be done before the program begins. There is nothing: it is empty. */
/* 8007d588 */ void program_prepare(void);

#endif
