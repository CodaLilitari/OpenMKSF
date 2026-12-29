/* Making characters: their bodies, the things in their hands, their shadows, and the pool they come from.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKSF_CHARACTER_MAKING_H
#define MKSF_CHARACTER_MAKING_H

#include "game.h"

DATA(800b524c, int32_t g_next_turn)                     /* 0 to 3: character.turn of the next one */

/* ---- what they hold --------------------------------------------------------------------------------------------------- */

/* Rows of g_model_files */
enum { SHADOW_MODEL = 0, TASIA_MODEL = 18, SKELETON_MODEL = 24, BAD_WORKER_MODEL = 58, WARRIOR_MODEL = 65 };

/* Things that some have in their hands or on their backs from the beginning */
struct hung_thing { int16_t limb, on; int32_t model; struct short_vector place, angles; }; /* LIMB_...: what it is, and the one it hangs on */
DATA(800a829c, struct hung_thing g_swords[3])           /* Tasia's, and the scabbard */
DATA(800a82e4, struct hung_thing g_wrench[1])
DATA(800a82fc, int16_t g_limbs_inward[18])              /* from fists and feet on, -1 at the end: where a thing hangs if its limb is gone */

/* ---- characters ------------------------------------------------------------------------------------------------------- */

enum { SPARE_CHARACTERS = 4, MEMORY_BYTES = 0x4000 };

DATA(80114a6c, ref g_before_characters)                 /* 0; g_characters is before it */

/* 80042290 */ void player_make(int32_t who);           // who: 0 to 45
/* 80042450 */ int32_t character_set_up(struct character *character, int32_t who);  // who: 0 to 45
/* 800423d0 */ void character_hang_things(struct character *character, int32_t count, const struct hung_thing *things);     // count: 0 to 3
/* 80042a1c */ struct character *character_new(void);
/* 80042a7c */ void character_add(struct character *character);
/* 80042af0 */ void character_free(struct character *character);

/* The pool: characters with a mind and 16 KB for it each. It is filled again when it is empty. */
/* 80042920 */ void characters_reset(void);
/* 800427f4 */ void characters_make_spare(void);
/* 800429d4 */ struct character *character_from_spare(void);
/* 80042aa0 */ void character_to_spare(struct character *character);
/* 8004294c */ void spare_characters_free(void);

/* ---- bodies ----------------------------------------------------------------------------------------------------------- */

/* 80042b14 */ struct object *body_make(int32_t model, int32_t without_pivot);      // model: 0 to 94
/* 80042c08 */ void body_add_pivot(struct object *object);
/* 80042c88 */ void pivot_reset(struct part *pivot);                                /* nobody calls it */
/* 80042ca4 */ void body_hang(struct character *character, int32_t model, int32_t limb, int32_t on, const struct short_vector *place, const struct short_vector *angles);  // model: 0 to 94, limb: 17 to 29, on: 0 to 22
/* 80042cd8 */ void body_hang_now(struct character *character, int32_t model, int32_t limb, int32_t on, const struct short_vector *place, const struct short_vector *angles);  // model: 0 to 94, limb: 17 to 29, on: 0 to 22
/* 80042ecc */ void body_take_off(struct character *character, int32_t limb);       // limb: 0 to 29
/* 80042eec */ void body_take_off_now(struct character *character, int32_t limb);   // limb: 0 to 29

/* ---- shadows ---------------------------------------------------------------------------------------------------------- */

struct shadow {                                         /* an object */
    union {
        SIZE(0x98)
        FIELD(0x24, struct point place)
        FIELD(0x8C, REF(struct mesh) mesh)              /* a single face (model_files.h) */
        FIELD(0x90, REF(struct object) of)
        FIELD(0x94, int32_t floor)                      /* the height of the ground below */
    };
};
/* 80042f40 */ void shadow_make(struct character *character);          /* and sets its texture to darken what is behind it */
/* 80043078 */ void shadow_place(struct object *object, int32_t floor, int32_t keep_height);     /* below the object */

#endif
