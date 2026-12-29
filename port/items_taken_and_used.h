/* What happens when an item is taken or used: weapons, their ammunition, medipaks, the detonator.
 *
 * Every kind of item names two functions in g_item_kinds (inventory.h): one for when the player takes it, which gets its number,
 * and one for when it is chosen among what he carries, which gets its place there and its number.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKSF_ITEMS_TAKEN_AND_USED_H
#define MKSF_ITEMS_TAKEN_AND_USED_H

#include "experience.h"                                 /* struct message */
#include "game.h"
#include "inventory.h"
#include "library.h"

enum { SOUND_ITEM_TAKEN = 82, SOUND_MEDIPAK = 153, SOUND_THING_FALLS = 191, SOUND_DETONATOR_BEEPS = 196 };

/* 80063260 */ int32_t carried_item_amount(int32_t place);                      /* how many there are, for a weapon how many rounds; -1 if they are not counted */  // place: 0 to 31

/* ---- weapons ------------------------------------------------------------------------------------------------------------------- */

/* 800635c4 */ int32_t item_or_its_ammunition(int16_t item);                    /* a weapon that he has already is taken as ammunition, a quarter of it */
/* No weapon behind the grenade launcher lies anywhere, nor does somebody leave one: there are no messages for them, and no rows of
 * g_weapon_kinds. */
/* 80063688 */ void weapon_take(int32_t item);          // item: 2 to 6
/* 80063654 */ void jaxhammer_take(int32_t item);       /* it is a key as well */  // item: 12 to 12
/* 800631e8 */ void weapon_use(int32_t place);          // place: 0 to 31
/* 800631d8 */ void weapon_put_away(void);              /* the player's, when it is empty */
/* 80062e40 */ void weapon_falls_process(struct character *character);          /* one who is beaten or hurt lets go of it, and it can be taken where it lies */
/* 800630bc */ void weapon_taken_away(struct character *character);             /* the player gets it at once. Nobody calls it. */

DATA(800b5390, int16_t g_weapon_taken)                  /* WEAPON_... */
DATA(800ab124, struct message g_weapon_messages[6])     /* by WEAPON_...: what he is told when he takes one for the first time */

/* ---- ammunition ------------------------------------------------------------------------------------------------------------------ */

/* 8006353c */ void ammunition_take(int32_t item);      // item: 13 to 18
/* 80063110 */ void ammunition_add(int32_t kind);       // kind: 0 to 5

/* ---- medipaks and lives ------------------------------------------------------------------------------------------------------------- */

/* 800634b0 */ void medipak_take(int32_t item);         // item: 19 to 21
/* It does nothing if the player has `full_health`, but for a free life. The only call, in inventory_use, gives the place alone: what
 * the original has for the other two is left over from the sound before. Ours gives zeros. */
/* 80063348 */ void medipak_use(int32_t place, uint32_t full_health, int32_t item);  // place: 0 to 31
/* 80062dec */ int32_t medipak_is_wasted(int32_t item); /* on somebody who has all his health; 0 for all other items */
/* 80063328 */ void free_life_take(void);

/* ---- the detonator --------------------------------------------------------------------------------------------------------------------- */

/* It is put down a step before the player (detonator_use in shooting.h), flashes three times, and explodes: around the place that
 * the process is given, his own at that time. */
/* 800636f4 */ void detonator_process(int32_t x, int32_t y, int32_t z);
/* 80062a24 */ void detonator_comes_back(void);         /* the first one of the level lies there again: the player used his last */

DATA(800122e0, struct vector g_detonator_spark_speed)   /* this and the next are copied, but not used: it must have made sparks once */
DATA(800b4934, struct color g_detonator_spark_color)
DATA(800b538a, int16_t g_detonator_taken)               /* in the fight at the end of the sewers: the level waits for it, to put down another one */

#endif
