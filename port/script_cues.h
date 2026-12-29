/* Cues: what the scripts of the characters' animations call at the right moment, but for blows (blows.h) and what only the bosses
 * do (boss_weapons.h). Also the special moves, which are picked by number.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKSF_SCRIPT_CUES_H
#define MKSF_SCRIPT_CUES_H

#include "fight_moves.h"
#include "game.h"

/* What a script is, and its commands: animation_scripts.h. Commands 8 and 9 call a cue with the object, the argument, the track
 * and the cue's own address. Nobody looks at what it gives back: what the original leaves there means nothing.
 *
 * Most cues do nothing if the object has no character, and nothing in another track than 0, that of the whole body. */

/* The animations of a kind of characters: for each track a table of scripts, by the numbers in character.animations */
struct script_set { REF(ref) tables[3]; };              /* 186 for the whole body, 5 for the upper body, 4 for the right arm */
enum { ANIMATION_COUNT = 186 };

DATA(800a2168, REF(int16_t) g_scripts_men[186])
DATA(800a2450, REF(int16_t) g_upper_scripts_men[5])
DATA(800a2464, REF(int16_t) g_upper_scripts_women[5])
DATA(800a2478, REF(int16_t) g_arm_scripts[4])
DATA(800a2488, struct script_set g_script_set_men)
DATA(800a2494, REF(int16_t) g_scripts_women[186])
DATA(800a277c, struct script_set g_script_set_women)

/* Scripts that the cues below put in the place of the one that called them */
DATA(800a1654, int16_t g_script_sidestep_right_mirrored[40])
DATA(800a16a4, int16_t g_script_sidestep_right[42])
DATA(800a1714, int16_t g_script_sidestep_left_mirrored[42])
DATA(800a1768, int16_t g_script_sidestep_left[40])
DATA(800a2108, int16_t g_script_join_body[14])          /* the arm or the upper body goes back to what the rest does, */
DATA(800a2124, int16_t g_script_join_body_fast[10])     /* in 4 frames or 2 */
DATA(800a2138, int16_t g_script_over[24])               /* stands and waits for the next move to be chosen */

/* 8003c4b4 */ int32_t scripts_men_count(void);
/* 8003c4bc */ int32_t scripts_women_count(void);

/* ---- what the character may do ---------------------------------------------------------------------------------------- */

/* 800430e8 */ void cue_busy(struct object *object, int32_t unused, int32_t track);        /* until cue_ready no other move can begin */
/* 80043118 */ void cue_ready(struct object *object, int32_t unused, int32_t track);
/* 80043148 */ void cue_target_ready(struct object *object, int32_t unused, int32_t track);    /* in no script */
/* 8003c4c4 */ void cue_ready_unless_pushed(struct object *object, int16_t unused, int32_t track);     /* by PUSH_APART_PROCESS */
/* 80043560 */ void cue_done(struct object *object, int32_t unused, int32_t track);        /* ready again, and on the ground it stands */
/* 8003c494 */ void cue_stand(struct object *object, int32_t unused, int32_t track);
/* 80043940 */ void cue_stand_still(struct object *object, int32_t unused, int32_t track);
/* 8003c580 */ void cue_forget_animation(struct object *object, int32_t unused, int32_t track);     /* so that the same one can begin anew */
/* 8003c484 */ void cue_nothing(void);
/* 8003c48c */ void cue_nothing_more(void);
/* 800431d4 */ void cue_mode(struct object *object, int16_t mode, int32_t track);     /* MODE_..., */
/* 8003c5a4 */ void cue_state(struct object *object, int16_t state, int32_t track);   /* STATE_... */
/* 800431fc */ void cue_state_too(struct object *object, int16_t state, int32_t track);       /* the same */

/* character.flags and flags2; the argument has the lower or the upper 16 bits. The lower ones take the sign along. */
/* 8004397c */ void cue_flags_set(struct object *object, int16_t flags, int32_t track);    /* in no script */
/* 800439ac */ void cue_high_flags_set(struct object *object, int32_t flags, int32_t track);
/* 800439dc */ void cue_flags_clear(struct object *object, int16_t flags, int32_t track);
/* 80043a10 */ void cue_high_flags_clear(struct object *object, int32_t flags, int32_t track);
/* 80043a40 */ void cue_flags2_set(struct object *object, int16_t flags, int32_t track);   /* in no script */
/* 80043a70 */ void cue_arm_flags_set(struct object *object, int16_t flags);                 /* flags2 too, from any track */
/* 80043a98 */ void cue_arm_flags_clear(struct object *object, int16_t flags);
/* 80043ac4 */ void cue_high_flags2_set(struct object *object, int32_t flags, int32_t track);
/* 80043af4 */ void cue_flags2_clear(struct object *object, int16_t flags, int32_t track);     /* in no script */
/* 80043b28 */ void cue_high_flags2_clear(struct object *object, int32_t flags, int32_t track);

/* ---- where it goes and where it turns --------------------------------------------------------------------------------- */

/* 8003c2ec */ void cue_sidestep_to(struct object *object, int16_t left, int32_t track);   /* goes on with the steps to that side */
/* 80043914 */ void cue_stop(struct object *object, int32_t unused, int32_t track);
/* 8003c5cc */ void cue_creep(struct object *object, int16_t speed, int32_t track);        /* in no script; `speed` has 12 bits behind the point */
/* 8003c614 */ void cue_dash(struct object *object, int16_t speed, int32_t track);         /* meant to go ahead, but see player_in_passage */
/* 8003c670 */ void cue_fly_back(struct object *object, int32_t unused, int32_t track);
/* 8003c6b4 */ void cue_slide_back(struct object *object, int32_t unused, int32_t track);  /* meant to go back, but see player_in_passage */
/* 800438dc */ void cue_turn_speed(struct object *object, int32_t speed, int32_t track);
/* 8004381c */ void cue_turn_in(struct object *object, int16_t frames, int32_t track);     /* frames: 1 to 100 */
/* 8003c750 */ void cue_turn_to_target(struct object *object, int32_t unused, int32_t track);
/* 8003c7a8 */ void turn_to_target_process(struct object *object, int32_t animation);        /* by character.blow_turn_frames and blow_heading */
/* 800401c0 */ void cue_face_player(struct object *object, int16_t unused, int32_t track); /* the player turns to what he aims at */

/* These three take their time. `how` has the frames in its lowest 4 bits and the way for each in the next 4. */
/* 80043224 */ void cue_rise(struct object *object, int16_t how, int32_t track);
/* 8004326c */ void rise_process(struct object *object, int32_t how);
/* 800432e8 */ void cue_sink(struct object *object, int16_t how, int32_t track);
/* 80043330 */ void sink_process(struct object *object, int32_t how);
/* 800433b0 */ void cue_step_ahead(struct object *object, int16_t how, int32_t track);
/* 800433f8 */ void step_ahead_process(struct object *object, int32_t how);

/* 800434cc */ void cue_up_there(struct object *object, int16_t ahead, int32_t track);     /* pulled up where there is no floor so far ahead: that is where it is now, and the animation is over */
/* 800437e0 */ void cue_keep_hips(struct object *object, int32_t unused, int32_t track);     /* object.hips_place is where they are now */

/* Whether the player is in the passage before the storage hall of the Warehouse. Nobody calls it: cue_dash, cue_slide_back and
 * characters_push_apart_process ask if there is such a function, not what it says. There always is, so the first two only stop
 * the character, and the last one ends at once. */
/* 8003df50 */ int32_t player_in_passage(void);

/* ---- weapons, health and sounds --------------------------------------------------------------------------------------- */

/* 8003c378 */ void cue_change_weapon(struct object *object);        /* now character.weapon_wanted is in the hand */
/* 8003c3ac */ void cue_weapon_is_out(struct object *object);        /* the hand is off the holster */
/* 8003c3f4 */ void cue_join_body(struct object *object, int32_t unused, int32_t track);
/* 800402b8 */ void cue_shoot_in_special(struct object *object);        /* cue_shoot (shooting.h) of the special moves: sets FLAG_HAS_SHOT as well */
/* 8003c51c */ void cue_cry(struct object *object, int16_t sound, int32_t track);          /* a dead one only has sound 3; below 0 none */
/* 80043b58 */ void cue_ledge_sound(struct object *object, int32_t unused, int32_t track); /* only in one place, whatever the level */
/* 8003fed0 */ void cue_rumble(void);                                /* the player's controller */
/* 8003c980 */ void cue_lose_health(struct object *object, int16_t amount);                  /* 24 for each */
/* 8003c8e0 */ void health_drain_process(struct object *object, int32_t frames);             /* 24 a frame; nobody starts it */

/* ---- standing about: one of the idle moves is a smoke ----------------------------------------------------------------- */

DATA(800a7c2c, struct short_vector g_cigarette_drop)    /* where it falls, seen from the left foot */
DATA(800a7c34, struct short_vector g_mouth_spot)        /* seen from the head */
DATA(800b47c4, int16_t g_cigarette_frames)              /* 10: how long it takes to get there */

/* 80041fc8 */ void cue_smoke(struct object *object);
/* 80041f8c */ void cue_drop_cigarette(struct object *object);
/* 80041b94 */ void cigarette_process(struct character *smoker);

/* ---- special moves ---------------------------------------------------------------------------------------------------- */

DATA(800a6f5c, uint16_t g_special_animations[36])       /* the animation for each special move. 6 is a low kick instead. */

/* 800400b4 */ void special_start(struct character *character, int32_t special);             /* only on the ground */
/* 80040154 */ int32_t move_special(struct character *character, struct move *move);              /* a question of the rows of g_move_rules */
/* 8003fef8 */ int32_t special_has_room(const struct character *character, int32_t special); /* special: 0 to 35 */
/* 800407f0 */ void cue_special_over(struct object *object);

#endif
