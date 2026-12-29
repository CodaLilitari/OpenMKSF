/* How Kano fights, the last boss.
 *
 * He runs to one of four places in the hall, away from the player, and throws blades from there, twice two of them. Then he leaps at
 * him, runs to another place, taunts him, and it begins anew. If the player comes near he strikes; after he has been knocked down he
 * blocks for 60 frames first.
 *
 * His behaviors are the same whether he is alert or not. They do nothing while a special move of his goes on. The words that the
 * bosses share, g_boss_place and so on, are in no_face.h.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKSF_KANO_H
#define MKSF_KANO_H

#include "game.h"
#include "library.h"
#include "no_face.h"

enum {                                                  /* character.behavior, for him */
    KANO_BEGINS, KANO_RUNS_OFF, KANO_THROWS, KANO_TAUNTS,
    KANO_RUSHES,                                        /* This one and KANO_THROWS_TOO are what alert_fights, which is made for */
    KANO_FIGHTS, KANO_THROWS_TOO,                       /* all others, goes over to from KANO_FIGHTS_TOO. */
    KANO_FIGHTS_TOO                                     /* after a shot from afar has met him (enemy_takes_hit) */
};
enum { SPECIAL_KANO_LEAPS = 29, SPECIAL_KANO_THROWS = 30, SPECIAL_KANO_TAUNTS = 31 }; /* his special moves */

DATA(800abf88, struct vector g_kano_places[4])
/* How far off the player is: */
DATA(800b4b48, uint16_t g_kano_strikes_from)            /* nearer than 128 */
DATA(800b4b50, uint16_t g_kano_leaps_from)              /* 288 */
DATA(800b4b52, uint16_t g_kano_leaps_up_to)             /* to 580 */
DATA(800b4b54, uint16_t g_kano_throws_from)             /* 400 and more */
DATA(800b4b4a, uint16_t g_kano_unread[3])               /* 256, 400 and 625 */
DATA(800b4b56, int16_t g_kano_blocks)                   /* for how many frames he has blocked: after 60 he strikes */
DATA(800b54c0, int8_t g_kano_throw_wait)                /* 8 frames between two throws */
DATA(800b54c1, int8_t g_kano_throws)                    /* since he got there: 2 at most */
DATA(800b54c2, int8_t g_kano_leaps)                     /* 1 at most */

/* 8007a5e8 */ void kano_choose_place(const struct character *character);       /* the one in the direction that is least like that of the player. Jarek calls it once, by mistake it seems. */
/* 8007a74c */ void kano_begin(struct character *kano); /* sleeps here for g_boss_delay frames: none */
/* 8007a7bc */ void kano_run_off(struct character *kano);
/* 8007a8bc */ void kano_throw(struct character *kano); /* for KANO_THROWS_TOO as well */
/* 8007ac14 */ void kano_taunt(struct character *kano);
/* 8007b09c */ void kano_rush(struct character *kano);  /* runs to where the player was, strikes on the way, and leaps */
/* 8007adb0 */ void kano_fight(struct character *kano);
/* 8007af44 */ void kano_fight_too(struct character *kano);                     /* what others do, and leaps */
/* 8007acb8 */ void kano_stop(struct character *kano);  /* nobody has it: strikes and turns away */

#endif
