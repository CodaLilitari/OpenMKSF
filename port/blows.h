/* Blows: whom they meet, what they do there, holds and throws. Most of it is called by the scripts of the animations
 * (script_cues.h). How a blow is chosen, and what it costs: attacks_and_deaths.h.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKSF_BLOWS_H
#define MKSF_BLOWS_H

#include "game.h"

/* What a blow does to whom it meets. The first row counts that fits the blow and the side it is met from. */
struct blow_effect {
    union {
        SIZE(0x18)
        FIELD(0x00, int16_t blow)                       /* BLOW_...; -1 any: the last row */
        FIELD(0x02, int8_t from_behind)                 /* 1 or 0; -1 either */
        FIELD(0x03, uint8_t reaction)                   /* REACTION_..., unless a higher one is still to come */
        FIELD(0x04, int16_t sound)                      /* 0 none */
        FIELD(0x06, int16_t blood)
        FIELD(0x08, int16_t rumble)                     /* above 0 for the one who strikes, too */
        FIELD(0x0A, int16_t damage)                     /* a column of character_kind.damage; below 0: what the caller says */
        FIELD(0x0C, int16_t blocked_reaction)           /* 0: cannot be blocked */
        FIELD(0x0E, int16_t sort)                       /* 0 to 2 punches, 3 and 4 kicks, 7 throws, 8 shots, 9 a quake; */
                                                        /* 5 sweeps, which hurt as much when they are blocked */
        FIELD(0x10, uint8_t turns)                      /* for character.hit_turns; all are 0 */
        FIELD(0x12, int16_t turns_by)
        FIELD(0x14, int16_t behind_from)                /* it comes from so much further round, to tell if it is from behind */
    };
};
DATA(800a27c4, struct blow_effect g_blow_effects[81])

/* The last blow that met somebody. It is passed on with the damage, but nobody reads it. */
struct blow_report {
    int32_t mode;                                       /* of the one who was hit */
    int32_t animation;                                  /* the same, if it was holding on to something */
    int32_t from_behind;
    int32_t sort;                                       /* blow_effect.sort */
    int32_t reaction;                                   /* REACTION_... */
};
DATA(80114a50, struct blow_report g_blow_report)

/* Where the thing in a hand meets others: character.left_weapon_spot and right_weapon_spot */
struct weapon_spot { int16_t unused_0, place[3], unused_8, unused_A; };         /* nobody reads but the place */
DATA(800a2788, struct weapon_spot g_weapon_spots[5])
enum { SPOT_OF_NOTHING, SPOT_OF_TASIAS_SWORD, SPOT_OF_SWORD, SPOT_OF_LEFT_HAND, SPOT_OF_WRENCH };      /* its rows */

/* ---- a blow, from the script on --------------------------------------------------------------------------------------- */

/* 8003c70c */ void cue_new_blow(struct object *object, int32_t unused, int32_t track);    /* nobody has been met yet */
/* 80042284 */ void cue_blow_kind(struct object *object, int32_t blow);      /* BLOW_..., for character.blow */

/* While the animation is between two of its frames, the limbs meet who is in their way. `when` has the first of these frames in
 * its upper 8 bits and the last one in the lower 8. */
/* 8003d6b8 */ void cue_blow_right_fist(struct object *object, int16_t when, int32_t track);
/* 8003d718 */ void cue_blow_left_fist(struct object *object, int16_t when, int32_t track);
/* 8003d7d8 */ void cue_blow_right_foot(struct object *object, int16_t when, int32_t track);
/* 8003d778 */ void cue_blow_left_foot(struct object *object, int16_t when, int32_t track);
/* 8003d8a8 */ void blow_process(struct object *object, int32_t when, int32_t animation, int32_t limbs);           // limbs: 1 to 29
/* 8003d5f8 */ void cue_blow_armed_hand(struct object *object, int16_t when, int32_t track);   /* the right one */
/* 8003d598 */ void cue_blow_right_sword(struct object *object, int16_t when, int32_t track);
/* 8003d658 */ void cue_blow_left_sword(struct object *object, int16_t when, int32_t track);
/* 8003c9e8 */ void armed_blow_process(struct object *object, int32_t when, int32_t animation, int32_t limb);      // limb: 1 to 29
/* `limbs`: LIMB_..., one or a second one 8 bits further up. The process ends with the animation. */
/* The last kicks and punches of three kombos leave nothing whole: character.kombo_step as they land */
enum { KOMBO_CRUSHES_LEGS = 115, KOMBO_CRUSHES_BODY = 116, KOMBO_CRUSHES_ALL = 117 };

/* Where a limb has been found. The original does not ask if it is still there, and has some random place then. */
const struct point *limb_spot(const struct object *object, int32_t limb);

/* 8003eb78 */ int32_t blow_meets_from(struct object *attacker, struct object *victim, int32_t limb, const struct point *limb_was);
/* 8003e210 */ int32_t blow_meets(struct object *attacker, struct object *victim, int32_t limb, const struct point *limb_was, const struct short_vector *direction);  /* limb_was is not used */
/* 8003e278 */ int32_t blow_lands(struct object *attacker, struct object *victim, int32_t limb, const struct short_vector *direction, int32_t blow, int32_t damage);
/* All three give 0 if it was blocked or the victim cannot be touched. `damage` only counts for blows whose row in g_blow_effects
 * says so; 0 is as good as 100. */
/* 8003ebec */ void blow_waits(struct object *attacker, struct object *victim, int32_t limb, const struct point *limb_was);   /* for its target; after 4 frames `victim` has to do */

/* From the third blow in a row on, two that fight were meant to be pushed apart: see player_in_passage. */
/* 8003df0c */ void characters_push_apart(struct object *object, struct object *other, int32_t blows_in_a_row);
/* 8003dfd4 */ void characters_push_apart_process(struct object *object, struct object *other);

/* 8003d838 */ void cue_reaction_begins(struct object *object, int32_t unused, int32_t track);     /* puts character.reaction away in tracks[0].from_frame */
/* 8003d870 */ void cue_reaction_over(struct object *object, int32_t unused, int32_t track);       /* the same one again in the meantime does not count */

/* The next four put another script in the place of the one that calls them, if there is a gun or a sword in the hand. */
/* 8003ec24 */ void cue_left_punch_armed(struct object *object);
/* 8003ec78 */ void cue_right_punch_armed(struct object *object);
/* 8003eccc */ void cue_right_hook_armed(struct object *object);
/* 8003ecf8 */ void cue_left_hook_armed(struct object *object);
DATA(800a301c, int16_t g_script_left_punch_gun[72])
DATA(800a30ac, int16_t g_script_right_punch_gun[72])
DATA(800a780c, int16_t g_script_right_punch_swords[76])
DATA(800a78a4, int16_t g_script_left_punch_swords[90])  /* the right hook as well */
DATA(800a7958, int16_t g_script_left_hook_swords[98])

/* 8003ed24 */ void cue_smash_ground(struct object *object, int16_t big);        /* the player's: hurts those near, or sends out a wave */

/* Things that no script calls: streaks behind a fist, made as in fight_streaks.h, and Tasia's parry */
/* 8003d4a0 */ void old_streak_start(struct object *object, int32_t fist, int32_t forearm, int32_t color, int32_t frames, int32_t unused);    /* color: 1 brown, 2 blue, else gray */
/* 8003d220 */ void old_streak_process(struct object *object, int32_t limbs, int32_t color, int32_t frames);
/* 8003d4f8 */ void cue_old_streak_right(struct object *object, int16_t frames, int32_t track);
/* 8003d548 */ void cue_old_streak_left(struct object *object, int16_t frames, int32_t track);
/* 8003f270 */ void cue_parry(struct object *object, int32_t unused, int32_t track);
DATA(800a76fc, int16_t g_script_after_parry[54])        /* a guess */
DATA(800a7768, int16_t g_script_parry[40])

/* ---- catching, holding and throwing ----------------------------------------------------------------------------------- */

/* Cues of the one who does it. character.target is whom it is done to. */
/* 8003ef7c */ void cue_catch_with_hand(struct object *object, int16_t first, int32_t track);  /* first: 0 to 2; 0 the right hand, 2 the left */
/* 8003edec */ void cue_catch_with_legs(struct object *object, int32_t unused, int32_t track);
/* 8003f2c4 */ void cue_target_reacts(struct object *object, int32_t reaction, int32_t track);  /* REACTION_... */
/* 8003f314 */ void cue_target_death(struct object *object, int32_t death, int32_t track);      /* DEATH_...; in no script */
/* 800402f0 */ void cue_over_if_missed(struct object *object, int32_t unused, int32_t track);
/* 80040358 */ void cue_over_unless_target_does(struct object *object, int16_t animation, int32_t track);
/* 80040550 */ void cue_face_to_face(struct object *object, int16_t other_animation);
/* 80040458 */ void face_to_face_process(struct object *object, int32_t other_animation);    /* until one of the two animations is over */
/* 8003f534 */ void cue_throw_1(struct object *object, int32_t distance, int32_t track);
/* 8003f5a4 */ void cue_throw_2(struct object *object, int32_t distance, int32_t track);
/* 8003f614 */ void cue_throw_3(struct object *object, int32_t distance, int32_t track);
/* 8003f684 */ void hold_with_legs(struct object *object, int32_t distance, int32_t track);
/* 8003f6f4 */ void hold_with_left_hand(struct object *object, int32_t distance, int32_t track);
/* 8003f760 */ void hold_with_right_hand(struct object *object, int32_t distance, int32_t track);
DATA(800a3774, int16_t g_script_legs_have_caught[42])
DATA(800a46b0, int16_t g_script_hand_has_caught[50])
enum {                                                  /* the animation of the one who does it, and that of the other */
    ANIMATION_THROWS_1 = 69, ANIMATION_THROWN_1 = 90, ANIMATION_THROWS_2 = 70, ANIMATION_THROWN_2 = 93,
    ANIMATION_THROWS_3 = 71, ANIMATION_THROWN_3 = 94, ANIMATION_LEGS_HOLD = 79, ANIMATION_HELD_BY_LEGS = 95,
    ANIMATION_LEFT_HAND_HOLDS = 43, ANIMATION_HELD_BY_LEFT_HAND = 96,
    ANIMATION_RIGHT_HAND_HOLDS = 44, ANIMATION_HELD_BY_RIGHT_HAND = 97
};
DATA(800b47b0, int16_t g_legs_that_catch[4])            /* 14, 15, 10, 11 */
DATA(800b47b8, int16_t g_hands_that_catch[4])           /* 9, 7; 8, 6 */

/* The one who holds and the other are brought to a distance and turned to each other; it is over when one of their animations is.
 * `how` has the frames that takes in its lower 16 bits, the distance in the next 8 and, in the upper 8, how far both are turned
 * from the line between them, in 512ths of a turn. With distance 0, or all the upper 16 bits set, they stay where they are.
 * `distance` of the cues above is what comes into these 16 bits. `animations` has the other's in its lower half and the own one in
 * the upper. */
/* 8003f7f0 */ void hold_face_to_face_process(struct object *object, struct object *other, int32_t how, int32_t animations);
/* 8003f7d0 */ void hold_from_behind_process(struct object *object, struct object *other, int32_t how, int32_t animations);     /* nobody starts it */
/* 8003f814 */ void hold_at_angle_process(struct object *object, struct object *other, int32_t how, int32_t animations);        /* by g_hold_angle; nor this */
/* 8003f838 */ void hold_while_both_move(struct object *object, struct object *other, int32_t how, int32_t animations, int32_t other_angle);
/* 8003f9e0 */ void hold_in_place(struct character *holder, struct character *held, int32_t distance, int32_t turn, int32_t pull, int32_t angle, int32_t other_angle);  /* turn: 0 to 256; pull: 0 to 256 */
/* It goes only that part of the way, of 256, each time. */
GONE(8003fc44, "nothing calls it; hold_in_place, but the one who is held staggers for a frame before he is moved")
DATA(800b47c0, int32_t g_hold_angle)                    /* 0 */

/* Cues of the one to whom it is done. character.hit_by is who does it. */
/* 8003f36c */ void cue_hit_by_holder(struct object *object, int16_t blow);
/* 8003f450 */ void cue_thrown_by_holder(struct object *object, int16_t blow);
/* 80040594 */ void cue_kicked_by_holder(struct object *object);
/* 800406d0 */ void cue_shot_by_holder(struct object *object);
/* 80040674 */ void cue_thrown_up(struct object *object, int32_t unused, int32_t track);
/* 8003f12c */ void cue_blood_from_holder(struct object *object, uint16_t limbs);                /* of the holder: from one to another */
/* 800403e0 */ void cue_over_unless_held_with(struct object *object, int16_t animation, int32_t track);
/* 8003feb4 */ void cue_free_again(struct object *object, int32_t unused, int32_t track);
/* 8003ef60 */ void cue_out_of_health(struct object *object, int32_t unused, int32_t track);   /* 0 in track 0, else 1 or 2 are left */

/* ---- the end of a kombo ----------------------------------------------------------------------------------------------- */

/* The player's; character.kombo_victim is whom he has beaten. */
/* 80043730 */ void cue_victim_reacts(struct object *object, int16_t how);                       /* 0, 1 it is over with him; 2 he dies */
/* 800435a4 */ void cue_finish_victim(struct object *object, int16_t how);
/* 800437d0 */ void kombo_goes_on(void);                                                         /* does nothing */

#endif
