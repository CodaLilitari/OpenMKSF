/* Attacks: whom a character strikes at, with which punch or kick, whom that hits, what it costs, and how one dies of it. What
 * the scripts of the animations do about blows is in blows.h.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKSF_ATTACKS_AND_DEATHS_H
#define MKSF_ATTACKS_AND_DEATHS_H

#include "fight_moves.h"
#include "game.h"

/* Which animation is which punch or kick (BLOW_...) */
struct blow_animations { int16_t blow, sides[2]; };     /* blow -1 at the end */
struct animation_blow { int16_t animation, blow; };     /* the other way around */
struct blow_choice { int16_t blow, options; };

enum {                                                  /* blow_choice.options */
    CHOICE_ALWAYS = 0x1,                                /* he strikes even if nobody is in reach */
    CHOICE_BACK = 0x2,                                  /* a back punch or back kick if the target is behind him */
    CHOICE_TURNS = 0x4,                                 /* he turns to the target */
    CHOICE_OTHER_SIDE = 0x8                             /* left and right take turns */
};

DATA(800aa638, struct blow_animations g_blow_animations[25])
DATA(800aa6d0, struct animation_blow g_animation_blows[17])                     /* -1 at the end */
DATA(800aa714, int16_t g_repeated_punches[12])          /* how many, then what a third punch in a row can be */
DATA(800aa72c, struct blow_choice g_punches[8][4])      /* by FLAG_STYLE and character_kind.punches */
DATA(800aa7ac, struct blow_choice g_kicks[8][3])        /* and by character_kind.kicks */
DATA(800b47e8, int32_t g_blows_harmless)                /* nobody sets it */
DATA(800b4b70, int32_t g_boss_holds_frames)             /* so long a boss still holds Jax with its power: character.held */

/* Whom a character strikes. For the computer that is always Jax. For Jax it is one within reach, else one farther off, but always
 * one that he could see; among those one who lies there, else the one he looks at. `in_reach` is 0 if nobody is within reach. */
/* 8004b3d4 */ void target_find(struct character *character, REF(struct character) *target, int32_t *in_reach);

/* The questions of g_move_rules for punches and kicks: they find the target, turn to it, and choose which punch or kick it is */
/* 8004b7a0 */ int32_t move_low_punch(struct character *character, struct move *move);
/* 8004bb4c */ int32_t move_high_punch(struct character *character, struct move *move);
/* 8004c04c */ int32_t move_low_kick(struct character *character, struct move *move);
/* 8004bef8 */ int32_t move_named_blow(struct character *character, struct move *move);      /* the row names it: high kicks, kombos, special moves */
/* 8004b70c */ int32_t blow_animation(int32_t blow, int32_t side);                           /* the number of the animation for a blow */
/* 8004b768 */ int32_t blow_pick(const int16_t *choices);                                  /* one at random. The first number says how many. */

/* Whom a limb meets: the first character on g_objects who is near enough, with nothing in between, and whom this blow has not struck
 * yet. A limb below 0 (-29 to -1) is one whose place is known already. NULL if there is no target, whoever else is there. */
struct object *limb_meets(struct object *object, int32_t limb, struct object *target, int target_first);
/* 8004c474 */ struct object *limb_strikes(struct object *object, int32_t limb, struct object *target);      /* the same, and does not try the target first */  // limb: -29 to 29
/* 8004c7d4 */ void blow_hurts(struct character *attacker, struct character *victim, int32_t how_hard, int32_t damage);          /* how_hard: -5 to 5. It is the column of the attacker's character_kind.damage; if it is below 0, `damage` counts and not that. Callers give a fifth argument, a blow_report, that is not read. */
/* 8004c338 */ int32_t move_spin(struct character *character, struct move *move);            /* a kick has turned it by a quarter */
/* 80047474 */ void player_blow_over_process(void);                                          /* 14 frames after he struck: g_known_of_player.blow_over. Nothing starts it. */
/* 8004ca38 */ int32_t blow_deadly_hit(struct character *victim, const struct blow_report *report);          /* REACTION_... for one that kills. Nothing calls it. */
/* 8004c7cc */ void nothing_for_blows(void);                                                 /* does nothing, and nothing calls it */

/* Deaths. When its health is gone and its last animation over, a character's own processes end. A new one shows the body for a
 * while, gives the points and takes everything away. */
/* 8004cb14 */ void player_dies(struct character *character, int32_t reaction);              /* character.on_death for Jax. Those of the others: enemy_lives.h */
/* 8004d1e0 */ void character_death(struct object *object, int16_t argument, int32_t track);
/* 8004d30c */ void dead_body_process(struct object *object);
/* 8004cb90 */ void player_death_process(void);                                              /* takes a life. He goes back to the checkpoint, or it is over */
/* 8004cc50 */ void cue_die_if_killed(struct object *object, int16_t argument, int32_t track);             /* 0: only makes it fall, 1: it cries out and dies, 2: it dies */
/* 8004ccf4 */ void cue_die_if_killed_quietly(struct object *object, int16_t argument, int32_t track);

/* One of the others is out of view: character.enemy notes how it was, and it goes. character_put_away_itself is for its own
 * process: another one does it then. */
/* 8004cd40 */ void character_put_away(struct object *object, int16_t argument, int32_t track);
/* 8004ce3c */ void character_put_away_itself(struct object *object, int16_t argument, int32_t track);
/* 8004cf50 */ void character_store(struct object *object);
/* 8004d094 */ void character_store_process(struct object *object);

#endif
