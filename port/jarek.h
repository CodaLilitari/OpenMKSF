/* How Jarek fights, the boss of the Office.
 *
 * As Kano, he runs to one of four places away from the player. He throws two blades from there, four times, each time faster. Then he
 * taunts him, and unless the game is easy he throws an orb. It follows the player for a while, and if it reaches him it holds him, and
 * Jarek comes and strikes.
 *
 * His behaviors are the same whether he is alert or not, but for JAREK_FIGHTS. They do nothing while a special move of his goes on.
 * He uses g_boss_place, g_boss_delay, g_boss_has_goal and g_rush_goal (no_face.h) as well.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKSF_JAREK_H
#define MKSF_JAREK_H

#include "game.h"
#include "library.h"
#include "no_face.h"

enum {                                                  /* character.behavior, for him */
    JAREK_BEGINS, JAREK_RUNS_OFF, JAREK_THROWS, JAREK_TAUNTS,
    JAREK_RUSHES,                                      /* nothing sets this one, nor JAREK_THROWS_TOO */
    JAREK_FIGHTS, JAREK_THROWS_TOO,
    JAREK_FIGHTS_TOO                                    /* after a shot from afar has met him (enemy_takes_hit) */
};
enum { SPECIAL_JAREK_THROWS = 32, SPECIAL_JAREK_ORB = 33, SPECIAL_JAREK_TAUNTS = 35 }; /* his special moves */

DATA(800abfc8, struct vector g_jarek_places[4])
DATA(800ac008, struct vector g_jarek_hall[2])           /* its corners: blades end there, and orbs turn round */
/* How far off the player is: */
DATA(800b4b58, uint16_t g_jarek_makes_way_from)         /* nearer than 20 he runs through him */
DATA(800b4b5a, uint16_t g_jarek_strikes_from)           /* nearer than 200 */
DATA(800b4b64, uint16_t g_jarek_throws_from)            /* 400 and more */
DATA(800b4b62, uint16_t g_jarek_throws_up_to)           /* 580; counts only in JAREK_RUSHES and JAREK_FIGHTS_TOO */
DATA(800b4b5c, uint16_t g_jarek_unread[3])              /* 256, 400 and 625 */

DATA(800b54e0, int8_t g_jarek_throw_wait)               /* 2 frames between two throws */
DATA(800b54e1, int8_t g_jarek_throws)                   /* since he got there: 4 at most */
DATA(800b54dc, int32_t g_jarek_taunts)                  /* how often he is still to taunt: 2 */
DATA(800b54d8, int32_t g_jarek_taunt_wait)              /* 4 frames before each */

/* 8007b2a8 */ void jarek_choose_place(const struct character *jarek);          /* the one whose direction differs most from that of the player, as numbers: that 0 comes after 4095 is forgotten */
/* 8007b37c */ void jarek_begin(struct character *jarek);                       /* sleeps here for g_boss_delay frames: none */
/* 8007b40c */ void jarek_run_off(struct character *jarek);
/* 8007b508 */ void jarek_throw(struct character *jarek);                       /* for JAREK_THROWS_TOO as well */
/* 8007b754 */ void jarek_taunt(struct character *jarek);
/* 8007bde4 */ void jarek_rush(struct character *jarek);                        /* runs to where the player was, strikes on the way, throws blades, and the orb at the end */
/* 8007bb84 */ void jarek_fight(struct character *jarek);                       /* when calm, runs to him and strikes. That is what he does while an orb holds him. */
/* 8007ba78 */ void jarek_fight_alert(struct character *jarek);                 /* when alert, strikes, or runs off if he is not near */
/* 8007bc6c */ void jarek_fight_too(struct character *jarek);                   /* one blow or throw, and off he runs */
/* 8007b94c */ void jarek_stop(struct character *jarek);                        /* nobody has it: strikes and turns away */

/* ---- what he throws ----------------------------------------------------------------------------------------------------- */

/* The cues are called by the scripts of his special moves. They start the processes, all of them THROWN_THING_PROCESS. */

DATA(800b54d4, int32_t g_jarek_blade_speed)             /* 36; each throw adds 1, on normal 2, on hard 3, up to 76 */
DATA(800b4b68, int32_t g_jarek_blade_shines)            /* 1 since one has got a light, until one misses him: the others have none meanwhile */
/* 8007cca0 */ void cue_jarek_throw_blade(const struct object *object);
/* 8007c854 */ void jarek_blade_process(struct character *jarek);               /* straight on, to where character.target is as he throws */

DATA(800b4b6c, int32_t g_jarek_orb_flies)               /* 1: only one at a time */
DATA(800b54c8, int32_t g_jarek_orb_speed)               /* 20; each one adds 1, up to 26 */
DATA(800b54cc, int32_t g_jarek_orb_turns)               /* 1 to 3: how often an orb turns round at the borders of the hall before it goes out */
DATA(800b54d0, int32_t g_jarek_orb_is_second)           /* 1 after every other orb: with the next one g_jarek_orb_turns goes up */
/* 8007c818 */ void cue_jarek_throw_orb(const struct object *object);
/* 8007c08c */ void jarek_orb_process(struct character *jarek);                 /* holds the player for 50 frames when it gets to him, or goes up in smoke if he is in the middle of a kombo */

#endif
