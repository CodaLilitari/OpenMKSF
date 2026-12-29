/* What a character does next: the table of all moves, and how one is chosen.
 *
 * Each frame character_choose_move goes through g_move_rules from the top and takes the first row that fits the character: its
 * mode and state, the buttons it wants, what has hit it, how far a kombo is. The row names an animation. Where that is not enough,
 * a function of the row decides (the move_... below); it answers 0 if the row does not fit after all.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKSF_FIGHT_MOVES_H
#define MKSF_FIGHT_MOVES_H

#include "game.h"

struct move {
    int8_t mode, state, way, side;                      /* what the character has to be at; -1: anything */
    uint32_t wants;                                     /* one of these FLAG_... has to be set; 0: none */
    uint32_t flags2;                                    /* and one of these FLAG2_... */
    int16_t reaction;                                   /* what has to have hit it; -1: no matter */
    int16_t animation;                                  /* ANIMATION_..., 0 stops it. What is below 0 comes from `fits`. */
    int16_t arms;                                       /* one for the arms alone; 0: they go with the body */
    int16_t priority;                                   /* it has to wait for the end of an animation with a higher one */
    uint32_t options;                                   /* OPTION_... */
};
struct move_rule {
    struct move move;
    ref fits;                                           /* a question: int32_t (struct character *, struct move *). It gets a copy of the move */
                                                        /* and can change that. 0: there is none. */
    int32_t kombo_step;                                 /* only as the next blow of a kombo that is this far; -1: not in a kombo */
    int32_t next_step;                                  /* how far it is then; 0: this is the last one */
    int32_t enemy_near;                                 /* this one, in_kombo and held have to be the same as the character's; -1: no matter */
    int32_t frames;                                     /* that he has for the button after it */
    int32_t in_kombo;
    int32_t held;
    int32_t ends_kombo;                                 /* it breaks one off */
    int16_t kombo;                                      /* which of g_kombos it belongs to, -1 for none. He has to know that one. */
    int16_t pad;
};

enum { FIRST_MOVE_OF_OTHERS = 80 };                     /* the rows before are kombos: only Jax looks at them */

enum {                                                  /* move.options: what the weapon and the camera do meanwhile */
    OPTION_DRAWS = 0x1,                                 /* its arm can draw it or put it away */
    OPTION_HOLDS_UP = 0x2,                              /* its arm can hold it up */
    OPTION_ARM_BUSY = 0x4,
    OPTION_AIMS = 0x8,                                  /* it goes on aiming */
    OPTION_CAMERA_LOOKS_AT_HIM = 0x10,                  /* and not ahead of him */
    OPTION_ARMS_HOLD = 0x20,                            /* the arms of all but Jax have an animation of their own, to hold a long gun */
    OPTION_SHAKES = 0xF000                              /* the pad shakes, the more the faster he goes */
};

/* The animations that the code itself chooses, by number: character.animations[0] for the whole body. All kinds of characters use
 * the same numbers; what they lead to is in a struct script_set. The arms and the weapon's arm have numbers of their own. */
enum {
    ANIMATION_STANDS = 1, ANIMATION_WALKS = 2, ANIMATION_RUNS = 3, ANIMATION_WALKS_BACK = 4,
    ANIMATION_TURNS_RIGHT = 5, ANIMATION_TURNS_LEFT = 6, ANIMATION_STEPS_RIGHT = 7, ANIMATION_STEPS_LEFT = 8,
    ANIMATION_STANCE = 15, ANIMATION_STANCE_WALKS = 23, ANIMATION_STANCE_WALKS_BACK = 24,          /* the same, ready to fight */
    ANIMATION_STANCE_TURNS_RIGHT = 37, ANIMATION_STANCE_TURNS_LEFT = 38,
    ANIMATION_STANCE_STEPS_RIGHT = 14, ANIMATION_STANCE_STEPS_LEFT = 34,
    ANIMATION_PUSHES = 11, ANIMATION_PULLS = 12, ANIMATION_HOLDS_CRATE = 13,
    ANIMATION_BLOCKS = 28, ANIMATION_BLOCKS_HIT = 29, ANIMATION_BLOCKS_HIT_2 = 30, ANIMATION_BLOCKS_AGAIN = 31,
    ANIMATION_AIMS_SHORT_GUN = 35, ANIMATION_AIMS_LONG_GUN = 39,
    ANIMATION_FALLS_BACK = 9, ANIMATION_FALLS_FORWARD = 84,
    ANIMATION_FACE_GETS_UP_LATE = 85, ANIMATION_FACE_GETS_UP = 86,                                 /* from its face or its back */
    ANIMATION_BACK_GETS_UP_LATE = 87, ANIMATION_BACK_GETS_UP = 88,
    ANIMATION_LOW_PUNCH = 66,                                                                      /* the right one */
    ANIMATION_SPUN = 91, ANIMATION_SPUN_2 = 92,                                                    /* by a sweep */
    ANIMATION_FALLS = 99,                                                                          /* through the air */
    ANIMATION_BURNS = 150, ANIMATION_THROWS_WITHOUT_ROOM = 164, ANIMATION_DIES_OTHERWISE = 175,
    ANIMATION_STANDS_ABOUT = 137, ANIMATION_POSES = 138,                                           /* the first of eleven */
    ANIMATION_NO_FACE_STANDS = 120,
    ANIMATION_ON_GUARD = 25, ANIMATION_ON_GUARD_2 = 26,     /* those of the computer have their fists up: most, women and some others, */
    ANIMATION_GORO_ON_GUARD = 134, ANIMATION_BONES_ON_GUARD = 131, ANIMATION_TASIA_ON_GUARD = 124, ANIMATION_TASIA_BLOCKS_AGAIN = 123
};
enum { ARMS_HOLD_GUN = 4 };                             /* character.animations[1], for a move with OPTION_ARMS_HOLD */
enum { ARM_IDLE, ARM_HOLDS_UP, ARM_REACHES, ARM_RETURNS };                      /* character.animations[2], for the arm with the weapon */

DATA(800a8454, struct move_rule g_move_rules[144])
DATA(800aa614, int16_t g_animations_down[18])           /* those of somebody who is struck down or lies there; -1 at the end */
DATA(800a0e64, REF(int16_t) g_track_limbs[3])           /* the limbs that move with each track: LIMB_..., 0 at the end */
DATA(80011a0c, int32_t g_reaction_41_animations[4])
DATA(800b47d4, int32_t g_next_press)                    /* which of the player's `presses` the kombo comes to next */
DATA(800b47d8, int32_t g_enemy_distance)                /* the last one that was measured */
DATA(800b47e4, int32_t g_moves_off)                     /* no moves are chosen. Nobody sets it, nor the next one. */
DATA(800b5274, int32_t g_animations_off)
DATA(800b5264, int32_t g_blow_landed)                   /* Jax's last blow has hit somebody: the kombo can go on */

/* 80049a58 */ void character_choose_move(struct character *character);

/* The questions of the rows. They look at the character and put the animation into the copy of the row. */
/* 80048f7c */ int32_t move_get_up(struct character *character, struct move *move);          /* it lies there until frames_down is 0 */
/* 8004906c */ int32_t move_block(struct character *character, struct move *move);
/* 800490e4 */ int32_t move_go_on(struct character *character, struct move *move);           /* with the animation it has: it is thrown */
/* 800490f8 */ int32_t move_fall_back(struct character *character, struct move *move);       /* struck down, its face to the attacker */
/* 8004919c */ int32_t move_fall_forward(struct character *character, struct move *move);    /* struck down from behind */
/* 80049248 */ int32_t move_reaction_41(struct character *character, struct move *move);     /* meant for one of four at random; takes the first */
/* 8004934c */ int32_t move_stand(struct character *character, struct move *move);           /* at ease, ready to fight, aiming, or in a pose */
/* 800494fc */ int32_t move_walk(struct character *character, struct move *move);            /* and sidestep: another gait in a fight */
/* 80049658 */ int32_t move_turn(struct character *character, struct move *move);
/* 800496cc */ int32_t move_fall(struct character *character, struct move *move);
/* 800496dc */ int32_t move_push(struct character *character, struct move *move);
/* 80049740 */ int32_t move_catch_fire(struct character *character, struct move *move);
/* 800498f0 */ int32_t move_die(struct character *character, struct move *move);
/* 800497fc */ void move_throw(struct character *character, struct move *move);              /* is there room behind him for his victim? In no row. */

/* Kombos. When one is over, those it held can move again, or die. */
/* 8004994c */ void kombo_end(void);
/* 80049930 */ void victim_let_go(struct character *character);                              /* nothing calls it */

/* 800499f8 */ void character_note_gun(struct character *character);                         /* FLAG2_SHORT_GUN or FLAG2_LONG_GUN: is the weapon in its hand a long one? */
/* 8004ae60 */ void character_animate(struct character *character, int32_t track, int32_t animation);       /* track: 1 to 2, animation: 0 to 4. Track 1 is for the arms, with 5 animations, 2 for the weapon's arm, with 4 */
/* 8004a434 */ void character_down_ends(struct character *character);                        /* unless its new animation is one of g_animations_down */
/* 8004af44 */ void camera_look_at_him(struct character *character);                         /* if it is Jax: g_camera_looks_at_him */
/* 800492c4 */ void character_keep_busy(struct character *character);                        /* nothing calls this one and the next */
/* 800492dc */ void character_stop(struct character *character);

/* Cues (script_cues.h). They count for the body only. */
/* 8004a49c */ void cue_on_feet(struct object *object, int16_t argument, int32_t track);
/* 8004a4cc */ void cue_on_face(struct object *object, int16_t argument, int32_t track);
/* 8004a518 */ void cue_on_back(struct object *object, int16_t argument, int32_t track);

#endif
