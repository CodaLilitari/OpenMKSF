/* Animations: what characters do with their limbs, and the scripts that say so.
 *
 * A motion is recorded: a turn for every limb and a place for the hips, at some of its frames. A script plays motions one
 * after the other, blends from one into the next, and says on the way when to make a sound or to call one of the game's
 * functions. It is a list of commands, each a number and an argument of 16 bits, and for some commands more behind them.
 * Up to three scripts go on at once, on the three tracks of an object (struct animation_track in game.h), and each limb
 * follows one of them.
 *
 * Frames are those of a motion here, and counted in sixteenths. A frame of the game is called a tick.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKSF_ANIMATION_SCRIPTS_H
#define MKSF_ANIMATION_SCRIPTS_H

#include "game.h"

/* ---- motions ----------------------------------------------------------------------------------------------------------------- */

/* A recorded motion. In the file the keys are offsets into it, and motion_bank_load makes addresses of them. */
struct motion {
    union {
        FIELD(0x00, int16_t limbs)                      /* 16; Goro has 22 */
        FIELD(0x02, int16_t frames)
        FIELD(0x04, REF(struct motion_key) keys[31])    /* for LIMB_ROOT the place of the hips, seen from where the object stands; */
                                                        /* for each other limb its turn: limbs + 1 in all. motion_poses.h reads them. */
    };
};

/* A file of motions: at `table` are their number and, for each, how far into the file it begins */
struct motion_bank { uint32_t table; };
struct motion_bank_file { ref name; int32_t bytes, first; };                    /* `first`: the number of its first motion. Nobody reads `bytes`. */

enum { MOST_MOTIONS = 200, MOST_MOTION_BANKS = 10, BASE_MOTIONS = 0 };

DATA(80106ce0, REF(struct motion) g_motions[200])       /* 0 for those that are not loaded */
DATA(80107000, REF(struct motion_bank) g_motion_banks[10])                      /* those that are loaded */
DATA(8009b514, struct motion_bank_file g_motion_bank_files[9])
DATA(80127674, uint32_t g_base_motions_new)             /* not 0: mot_base.ovr was read again, over the movie player */
DATA(80127678, struct motion_bank g_base_motions)

/* 8001f274 */ void motions_reset(void);
/* 8001f2bc */ void motion_bank_load(int32_t number);  // number: 0 to 8
/* 8001f4a0 */ void motion_banks_free(void);
/* 8001f4d8 */ void motion_bank_free(int32_t number);  // number: 0 to 9

/* ---- tracks -------------------------------------------------------------------------------------------------------------------- */

enum { MOTION_FRAME = 16 };                             /* frames are counted in sixteenths */

enum {                                                  /* how a blend takes the new motion */
    MIRROR_NOT, MIRROR,
    MIRROR_BY_TURNS,                                    /* every other time. The track remembers which time it was. */
    MIRROR_AS_BEFORE,
    MIRROR_BY_TURNS_2, MIRROR_BY_TURNS_3, MIRROR_BY_TURNS_4, MIRROR_BY_TURNS_5      /* the same, each with a memory of its own */
};

DATA(8009b580, ref g_animation_commands[41])            /* the functions below, by their numbers in scripts */
DATA(8009b624, ref g_animation_states[6])               /* and those for each state of a track */
DATA(80114a30, struct matrix g_object_matrix)           /* a place to work out an object's matrix in, for a moment */

/* Where the script at hand is read next. The orders of enemies are scripts as well and use this, too. */
DATA(800b4d98, ref g_script)
static inline int16_t script_half(void) {
    int16_t half = *AT(const int16_t, g_script);
    g_script += 2;
    return half;
}
static inline int32_t script_word(void) {
    int32_t word = *AT(const int32_t, g_script);
    g_script += 4;
    return word;
}

/* 8001caec */ void animation_start(struct object *object, REF(int16_t) script, int32_t track);  // track: 0 to 2
/* 8001cb74 */ void animation_resume(struct object *object);
/* 8001cba8 */ void animation_tick(struct object *object);

/* What a track does in a tick, by its state. If there is a result, the state it is in by then has its turn at once. */
/* 8001cc54 */ int32_t animation_reads(struct object *object, int32_t track);  // track: 0 to 2
/* 8001ccd4 */ int32_t animation_goes_forward(struct object *object, int32_t track);  // track: 0 to 2
/* 8001cd84 */ int32_t animation_goes_backward(struct object *object, int32_t track);  // track: 0 to 2
/* 8001ce34 */ int32_t animation_blends(struct object *object, int32_t track);  // track: 0 to 2
/* 8001cf28 */ int32_t animation_waits(struct object *object, int32_t track);  // track: 0 to 2
/* 8001cf6c */ int32_t animation_climbs(struct object *object, int32_t track);  // track: 0 to 2

/* Which limbs belong to which track: object.limb_tracks. The one below a track is the one that its limbs go to when it ends. */
/* 8001efac */ int32_t animation_track_below(const struct object *object, int32_t track);  // track: 0 to 2
/* 8001efd4 */ void animation_limbs_give(struct object *object, int32_t from, int32_t to);  // from: 0 to 2, to: 0 to 2
/* 8001f004 */ void animation_limbs_take(struct object *object, const int16_t *limbs, int32_t track);  // track: 0 to 2

/* ---- commands of the scripts ------------------------------------------------------------------------------------------------------ */

/* They return 1 if the script goes on at once and 0 if it does not before the next tick. What a command needs besides its
 * argument lies behind it in the script and is named in the comment. */

/* playing: until a frame is reached, which is what most of the time goes by with */
/* 8001d064 */ int32_t animate_further(struct object *object, int16_t frames, int32_t track);  /* in no script */  // track: 0 to 2
/* 8001d0b0 */ int32_t animate_to(struct object *object, int16_t frame, int32_t track);  // track: 0 to 2
/* 8001d0f4 */ int32_t animate_to_twin(struct object *object, int16_t frame, int32_t track);  /* nobody calls it */  // track: 0 to 2
/* 8001d138 */ int32_t animate_to_end(struct object *object, int16_t unused, int32_t track);  // track: 0 to 2
/* 8001d1b4 */ int32_t animate_past_end(struct object *object, int16_t unused, int32_t track);  /* 15 sixteenths further */  // track: 0 to 2
/* 8001ed78 */ int32_t animate_wait(struct object *object, int16_t ticks, int32_t track);  // track: 0 to 2
/* 8001d230 */ int32_t animate_speed(struct object *object, int16_t speed, int32_t track);  // track: 0 to 2
/* 8001d268 */ int32_t animate_speed_by_who(struct object *object, int16_t speed, int32_t track);  /* two halfwords: nothing, and the speed for all but Jax */  // track: 0 to 2
/* 8001edac */ int32_t animate_last(struct object *object, int16_t frame, int32_t track);  /* says where it will get to. In no script. */  // track: 0 to 2
/* 8001edd8 */ int32_t animate_last_is_end(struct object *object, int16_t unused, int32_t track);  // track: 0 to 2

/* going on at another frame, or in another script. Most leave it where it is if the frame is below 0. */
/* 8001d038 */ int32_t animate_repeat(struct object *object, int16_t frame, int32_t track);  /* the script from its beginning */  // track: 0 to 2
/* 8001d2f0 */ int32_t animate_frame(struct object *object, int16_t frame, int32_t track);  // track: 0 to 2
/* 8001d4b4 */ int32_t animate_frame_end(struct object *object, int16_t unused, int32_t track);  /* in no script */  // track: 0 to 2
/* 8001d5cc */ int32_t animate_frame_before_end(struct object *object, int16_t before, int32_t track);  /* in no script */  // track: 0 to 2
/* 8001d328 */ int32_t animate_jump(struct object *object, int16_t frame, int32_t track);  /* a word: the script */  // track: 0 to 2
/* 8001d4fc */ int32_t animate_jump_end(struct object *object, int16_t unused, int32_t track);  // track: 0 to 2
/* 8001d618 */ int32_t animate_jump_before_end(struct object *object, int16_t before, int32_t track);  /* in no script */  // track: 0 to 2
/* 8001ece8 */ int32_t animate_finish(struct object *object, int16_t unused, int32_t track);  /* the track has nothing more to do */  // track: 0 to 2
/* 8001ed50 */ int32_t animate_default(struct object *object, int16_t unused, int32_t track);  /* the first script of its table */  // track: 1 to 2

/* another motion, at a frame or at its end. A word: its number. */
/* 8001d398 */ int32_t animate_motion(struct object *object, int16_t frame, int32_t track);  // track: 0 to 2
/* 8001d558 */ int32_t animate_motion_end(struct object *object, int16_t unused, int32_t track);  // track: 0 to 2
/* 8001d674 */ int32_t animate_motion_before_end(struct object *object, int16_t before, int32_t track);  // track: 0 to 2
/* 8001d424 */ int32_t animate_motion_height(struct object *object, int16_t frame, int32_t track);  /* TRACK_HEIGHT_ONLY */  // track: 0 to 2
/* 8001ee14 */ int32_t animate_climb(struct object *object, int16_t frame, int32_t track);  /* goes on as he climbs */  // track: 0 to 2
/* 8001d6ec */ int32_t animate_travel(struct object *object, int16_t frame, int32_t track);  /* TRACK_TRAVELS */  // track: 0 to 2
/* 8001d920 */ int32_t animate_travel_end(struct object *object, int16_t unused, int32_t track);  /* in no script */  // track: 0 to 2
/* 8001db28 */ int32_t animate_travel_flat(struct object *object, int16_t frame, int32_t track);  /* TRACK_TRAVELS_FLAT too */  // track: 0 to 2
/* 8001dd10 */ int32_t animate_travel_flat_end(struct object *object, int16_t unused, int32_t track);  /* in no script */  // track: 0 to 2

/* blending into another motion. A word and two halfwords: its number, the ticks that takes, MIRROR_... */
/* 8001df74 */ int32_t animate_blend(struct object *object, int16_t frame, int32_t track);  // track: 0 to 2
/* 8001e0bc */ int32_t animate_blend_end(struct object *object, int16_t unused, int32_t track);  // track: 0 to 2
/* 8001e208 */ int32_t animate_blend_before_end(struct object *object, int16_t before, int32_t track);  /* in no script */  // track: 0 to 2
/* 8001e354 */ int32_t animate_blend_height(struct object *object, int16_t frame, int32_t track);  /* TRACK_BLENDS_HEIGHT */  // track: 0 to 2
/* 8001eb18 */ int32_t animate_blend_below(struct object *object, int16_t unused, int32_t track);  /* into what the track below will show; a word: the ticks */  // track: 0 to 2
/* 8001e4a0 */ void animation_mirror(struct object *object, int16_t how, int32_t track);  // how: 0 to 7, track: 0 to 2

/* sounds, at the place of the object. `perhaps` ones have a word: how often, in percent. */
/* 8001e6a8 */ int32_t animate_sound(struct object *object, int16_t sound, int32_t track);  // sound: 0 to 255, track: 0 to 2
/* 8001e838 */ int32_t animate_sound_perhaps(struct object *object, int16_t sound, int32_t track);  // sound: 0 to 255, track: 0 to 2
/* 8001e744 */ int32_t animate_voice(struct object *object, int16_t voice, int32_t track);  // voice: 0 to 17, track: 0 to 2
/* 8001e914 */ int32_t animate_voice_perhaps(struct object *object, int16_t voice, int32_t track);  // voice: 0 to 17, track: 0 to 2
/* 8001e7a8 */ int32_t animate_step(struct object *object, int16_t step, int32_t track);  // step: 0 to 4, track: 0 to 2

/* the rest. Functions that a script calls get the same three arguments. A word: the function. */
/* 8001ded4 */ int32_t animate_call_and_rest(struct object *object, int16_t argument, int32_t track);  // track: 0 to 2
/* 8001df24 */ int32_t animate_call(struct object *object, int16_t argument, int32_t track);  // track: 0 to 2
/* 8001e80c */ int32_t animate_priority(struct object *object, int16_t priority, int32_t track);  // track: 0 to 2
/* 8001e9f8 */ int32_t animate_vary(struct object *object, int16_t most, int32_t track);  /* the limbs above the hips go a little further than recorded, or less far */  // track: 0 to 2

/* Cues: functions that scripts call with animate_call (script_cues.h has most of them) */
/* 8001eea8 */ void cue_catch_up_again(struct object *object, int16_t unused, int32_t track);  /* nobody calls it */  // track: 0 to 2
/* 8001eed4 */ void cue_catch_up(struct object *object, int16_t with, int32_t track);  /* after a blend into the track below: starts the script over, once, if that track is somewhere else by now */  // with: 0 to 2, track: 0 to 2
/* 8001f048 */ void cue_turn_to_hips(struct object *object, int16_t by, int32_t track);  /* before a blend: the object is to face as the hips do, not they as the object */  // track: 0 to 2
/* 8001f14c */ void cue_turn_to_back(struct object *object, int16_t by, int32_t track);  /* the same, but as the back of one who lies there points */  // track: 0 to 2

#endif
