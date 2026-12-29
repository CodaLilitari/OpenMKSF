/* What the bosses do alike: how Tasia, Kano, Jarek and Tremor look for the player, strike and block, what they throw, and the
 * orbs that Tasia and Jarek have.
 *
 * None of these is a function of the game. There each boss has copies of them, one in each of his behaviors. No Face has his
 * own ones in no_face.c.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKSF_BOSSES_H
#define MKSF_BOSSES_H

#include "game.h"
#include "inventory.h"
#include "level_drawing.h"
#include "library.h"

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

void boss_punches(struct character *boss);
void boss_blocks(struct character *boss);
static inline void boss_stops_blocking(struct character *boss) { boss->flags &= ~(FLAG_BLOCKS | FLAG_CAN_BLOCK); }

/* ---- what they throw ---------------------------------------------------------------------------------------------------- */

struct item_object *thrown_begin(struct character *boss, int32_t item);         /* in his left hand. NULL if there is no room. */
/* As a blast of that sort of ammunition */
void thrown_hurts_player(const struct item_object *thrown, const struct character *by, int32_t ammunition);
void thrown_lets_go(struct item_object *thrown);        /* of its companion */
int is_in_hall(const struct point *place, const struct vector corners[2]);

/* ---- orbs --------------------------------------------------------------------------------------------------------------- */

enum { SOUND_ORB_FLIES = 229, SOUND_ORB_HOLDS = 230, SOUND_ORB_FAILS = 231 };

struct flying_orb {
    struct item_object *item;
    struct moving_light *light;                         /* NULL if it has none */
    const struct character *target;
    struct short_vector toward;                         /* the direction of the target, 4096 long */
    struct short_vector follows;                        /* and what that was when the orb last turned to it */
    struct short_vector step;                           /* how far it goes in a frame, flat over the floor */
};
enum { ORB_REACHES = 64 * 64, ORB_NOTICES = 512 * 512 };                        /* squares of distances */

void orb_begin(struct item_object *item);
int32_t orb_looks(struct flying_orb *orb);              /* sets `toward`. Gives the square of the distance. */
void orb_steps(struct flying_orb *orb, int32_t speed);  /* sets `step` for that */
void orb_turns(struct flying_orb *orb, int32_t speed);  /* sets `follows` as well */
/* It turns after a target that stands, but only while that is nearly in front of it. */
void orb_follows(struct flying_orb *orb, int32_t speed);
int orb_turns_at_border(struct flying_orb *orb, const struct vector hall[2], int32_t speed);            /* 1 if it was there */
void orb_shines(const struct flying_orb *orb);

/* It holds the player, and glows red meanwhile. */
void player_caught(void);
void orb_glows(struct flying_orb *orb, int32_t frames);
void player_let_go(void);

#endif
