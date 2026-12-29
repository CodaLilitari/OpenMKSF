/* What the bosses fight with besides their hands and feet: flames, dynamite, a blade that flies, gravel and an earthquake.
 * And a cigarette, which falls as the dynamite does. The cues are called by the scripts of the animations (script_cues.h).
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKSF_BOSS_WEAPONS_H
#define MKSF_BOSS_WEAPONS_H

#include "game.h"
#include "inventory.h"                                  /* struct item_object */

enum { BOSS_EFFECT_PROCESS = 86, THROWN_THING_PROCESS = 114, FLAMES_SOUND = 183 };

/* `script` is always the one that started the process: when the object plays another one, the process ends. */

/* ---- No Face: the flame thrower in his right hand, and dynamite ------------------------------------------------------- */

DATA(800a7560, int16_t g_flame_spots[2][3])             /* where it ends and where it begins, seen from the hand */

/* 80040c50 */ void cue_flames_aimed(struct object *object);             /* he turns with the player */
/* 80040808 */ void flames_aimed_process(struct object *object, ref script);
/* 80040c90 */ void cue_flames(struct object *object);
/* 80040a40 */ void flames_process(struct object *object, ref script);
/* 800414f4 */ void cue_flames_end(void);                                /* only their sound */

/* 800414b8 */ void cue_throw_dynamite(struct object *object);           /* at character.target, as the blade */
/* 80041194 */ void dynamite_process(struct character *thrower);

/* ---- Kano: a blade that flies after the player. If the game is hard, walls throw it back. ----------------------------- */

/* 80041158 */ void cue_throw_three_blade(struct object *object);
/* 80040cd0 */ void three_blade_process(struct character *thrower);

/* ---- Tremor: dust, gravel and an earthquake --------------------------------------------------------------------------- */

/* 80041b24 */ void cue_dust_at_hand(struct object *object, int16_t hand);   /* 2 the left, else the right */
/* 8004203c */ void cue_dust_at_hips(struct object *object);
/* 8004207c */ void cue_throw_gravel(struct object *object);
/* 800421cc */ void cue_quake(struct object *object);

/* ---- Tasia: light around her swords. No script calls these. ----------------------------------------------------------- */

DATA(800a76f0, int16_t g_sword_spots[2][3])             /* seen from the hand with the sword */

/* 80041a24 */ void cue_right_sword_spot(struct object *object);
/* 80041514 */ void right_sword_spot_process(struct object *object, ref script);     /* only works out where it is */
/* 80041a64 */ void cue_left_sword_trail(struct object *object);
/* 800415fc */ void left_sword_trail_process(struct object *object, ref script);
/* 80041aa4 */ void cue_right_sword_sparks(struct object *object);                   /* they fly to the player */
/* 80041718 */ void right_sword_sparks_process(struct object *object, ref script);
/* 80041ae4 */ void cue_right_sword_direction(struct object *object);
/* 80041874 */ void right_sword_direction_process(struct object *object, ref script);    /* does nothing with what it works out */

/* ---- standing about: one of the idle moves is a smoke ----------------------------------------------------------------- */

DATA(800a7c2c, struct short_vector g_cigarette_drop)    /* where it falls, seen from the right foot */
DATA(800a7c34, struct short_vector g_mouth_spot)        /* seen from the head */
DATA(800b47c4, int16_t g_cigarette_frames)              /* 10: how long it takes to get there */

/* 80041fc8 */ void cue_smoke(struct object *object);
/* 80041f8c */ void cue_drop_cigarette(struct object *object);
/* 80041b94 */ void cigarette_process(struct character *smoker);

#endif
