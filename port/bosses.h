/* What the bosses do alike: how they look for the player, strike and block, what they throw, and the orbs that Tasia and Jarek
 * have.
 *
 * None of these is a function of the game. There each boss has copies of them, one in each of his behaviors.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKSF_BOSSES_H
#define MKSF_BOSSES_H

#include "game.h"
#include "inventory.h"
#include "level_drawing.h"
#include "library.h"
#include "shooting.h"

/* ---- behaviors ---------------------------------------------------------------------------------------------------------- */

struct player_seen { int32_t distance, heading; };
struct player_seen boss_looks(const struct character *boss);                    /* how far off the player is, and which way */
int32_t boss_turned_away(const struct character *boss, int32_t heading);        /* how far he would have to turn, either way */

/* He lies there, or fire or a wave has thrown him down: then the bosses leave him alone. */
static inline int player_is_out(void) { return the_player()->spared || the_player()->down; }

enum { BOSS_IS_THERE = 192 };                           /* nearer than that to the place that he runs to */

void boss_does(struct character *boss, int32_t behavior, int32_t alert);        /* from the next frame on */
void boss_waits(void);                                  /* for g_boss_delay frames */
void boss_marks_goal(void);                             /* where the player is now: g_rush_goal */

/* The place whose direction differs most from that of the player, and not the last one again. Angles are taken for mere numbers:
 * one right beside him can seem to be the farthest off, if 0 lies in between. */
int32_t boss_place_away(const struct character *boss, const struct vector places[4]);

/* ---- blows -------------------------------------------------------------------------------------------------------------- */

enum { STYLE_OF_ANSWER = 5 << 24 };                     /* FLAG_STYLE of the punch for somebody who has just grabbed him */

void boss_blocks(struct character *boss);
void boss_stops_blocking(struct character *boss);
void boss_punches(struct character *boss);
void boss_strikes(struct character *boss);              /* stops blocking and punches */

/* ---- what they throw ---------------------------------------------------------------------------------------------------- */

struct item_object *item_in_hand(struct character *boss, int32_t item);         /* the left one. NULL if there is no room. */
void item_lets_go(struct item_object *item);            /* of its companion */
struct shot item_blast(const struct item_object *item, const struct character *by, int32_t ammunition); /* What hurts others is always a shot. */
void item_hurts_player(const struct item_object *item, const struct character *by, int32_t ammunition);  /* as such a blast */

struct glow { int16_t red, green, blue, reach, flicker, frames; };              /* as in struct moving_light */
void light_set(struct moving_light *light, const struct glow *glow, const struct point *place);  /* nothing without a light */

/* A blade or an orb: it flies to somebody, flat over the floor. */
struct thrown {
    struct item_object *item;
    struct moving_light *light;                         /* NULL if it has none */
    const struct character *target;                     /* boss_target */
    struct short_vector toward;                         /* the direction of the target, 4096 long */
    struct short_vector follows;                        /* and what that was when it last turned to the target */
    struct short_vector step;                           /* how far it goes in a frame */
};
enum { THROWN_REACHES = 64 * 64 };                      /* the square of a distance, as thrown_looks gives it */

/* character.target. A boss who is shot at before he has begun has none yet. Then the original takes what it finds at address 0:
 * something that stands in the middle of the level. Here that is NULL. */
const struct character *boss_target(const struct character *boss);
struct point target_place(const struct character *target);
static inline int target_is_down(const struct character *target) { return target && target->down; }

int32_t thrown_looks(struct thrown *thrown);            /* sets `toward`. Gives the square of the distance. */
void thrown_steps(struct thrown *thrown, int32_t speed);                        /* sets `step` for that */
void thrown_turns(struct thrown *thrown, int32_t speed);                        /* sets `follows` as well */
/* It turns after a target that stands, but only while that is nearly in front of it. */
void thrown_follows(struct thrown *thrown, int32_t speed);
void thrown_moves(struct thrown *thrown);               /* by a step */
int thrown_turns_at_border(struct thrown *thrown, const struct vector hall[2], int32_t speed);          /* 1 if it was there */
int is_in_hall(const struct point *place, const struct vector corners[2]);

/* ---- orbs --------------------------------------------------------------------------------------------------------------- */

enum { SOUND_ORB_FLIES = 229, SOUND_ORB_HOLDS = 230, SOUND_ORB_FAILS = 231 };

void orb_begin(struct item_object *orb);                /* it spins, and one sees through it */
void orb_shines(const struct thrown *orb);

/* An orb that has got to the player holds him, and glows red meanwhile. */
void player_caught(void);
void orb_glows(struct thrown *orb, int32_t frames);
void player_let_go(void);

#endif
