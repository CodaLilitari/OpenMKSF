/* Body effects: what a move does to a character besides turning its limbs, and what fire and broken bones do to it.
 *
 * The cues here are called by the scripts of animations at certain frames (script_cues.h). What takes longer than that moment goes
 * on as a process.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKSF_BODY_EFFECTS_H
#define MKSF_BODY_EFFECTS_H

#include "game.h"

/* ---- lunges ---------------------------------------------------------------------------------------------------------------- */

/* The processes move the character by its `shove`, which they set anew in every frame. */
/* 80050b98 */ void push_process(struct object *body, uint32_t unused, int32_t back, int32_t frames);  /* `back` below 0 is forward */  // frames: 0 to 200
/* 80050c44 */ void charge_process(struct object *body, uint32_t unused, int32_t back, int32_t half_frames);  /* at half that speed */  // half_frames: 0 to 100
/* 8005121c */ void rush_player_process(struct object *body, uint32_t unused, uint32_t unused_2, int32_t frames);  // frames: 0 to 200

/* 800514bc */ void cue_push_back(struct object *body, int16_t frames);
/* 80051504 */ void cue_push_forward(struct object *body, int16_t frames);      /* in no script */
/* 8005154c */ void cue_lunge(struct object *body, int16_t frames);             /* forward three times as fast */
/* 80051594 */ void cue_charge(struct object *body, int16_t half_frames);       /* the player's, with the turbo button: whom he runs into falls */
/* 80051474 */ void cue_rush_player(struct object *body, int16_t frames);       /* a boss's: until it has hit him or cannot go on */

/* ---- smoke and others ---------------------------------------------------------------------------------------------------------- */

DATA(800b52a4, int32_t g_kombo_smoke)                   /* 0 to 3: one less than the puffs in a frame */
DATA(800b52c8, int32_t g_kombo_smoke_on)

/* 80050fd8 */ void kombo_smoke_process(void);          /* large puffs around whom the player has in a kombo */
/* 800515dc */ void cue_kombo_smoke(struct object *body, int16_t on);
/* 80051638 */ void cue_kombo_smoke_more(void);
/* 8005112c */ void smoke_up_process(struct object *body, int32_t frames);      /* a large puff in each frame, up from its head */  // frames: 0 to 200
/* 8005165c */ void cue_smoke_up(struct object *body, int16_t frames);
/* 800516a0 */ void cue_drop_weapon(struct object *body);

/* 800516c4 */ void camera_nears_process(int32_t frames);                       /* g_camera_distance is 640 for so long, not 768 */  // frames: 0 to 200
/* 80051724 */ void cue_camera_nears(struct object *body, int16_t frames);

/* ---- fire -------------------------------------------------------------------------------------------------------------------------- */

/* character.fire: FIRE_... */
DATA(800aa9dc, int16_t g_limbs_that_catch_fire[10])     /* where flames come from. -1 ends each list */
DATA(800aa9f0, int16_t g_limbs_that_burn[6])
DATA(800aa9fc, int16_t g_limbs_that_are_consumed[14])

/* 80051764 */ void character_catches_fire(struct character *character);
/* 8005180c */ void character_burns(struct character *character);               /* every frame, for the player only */

/* ---- broken bones ------------------------------------------------------------------------------------------------------------------- */

/* Some power moves crush a part of the body: what lies between its limb and the one before gets shorter, for good. */
enum {
    CRUSH_HEAD, CRUSH_CHEST, CRUSH_WAIST, CRUSH_THIGHS, CRUSH_SHINS, CRUSH_FEET,            /* to half the length */
    CRUSH_LEFT_ARM, CRUSH_RIGHT_ARM, CRUSH_NECK                                             /* to nothing or nearly; unused */
};
/* 80051bc8 */ void body_crush(struct object *body, uint32_t unused, uint32_t what);  // what: 0 to 8
/* body_take_build (model_objects.h) with the first model: nothing is left of that but that the body stands at the usual height
 * again. */
/* 80052158 */ void body_take_usual_build(struct object *body);

#endif
