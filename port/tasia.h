/* How Tasia fights, the boss of the Sewers.
 *
 * She comes with smoke and an explosion at one of three places, in turn, and stays for 450 frames. Four orbs circle around her. When
 * the player is far off she throws dynamite, from 300 on she sends an orb after him or runs to him, and from 160 on she strikes. After
 * a third of her time she sends orbs from anywhere, and in the last third she only runs after him. An orb that reaches him holds him
 * for a moment. Then she vanishes with another explosion, unless he is in the middle of a kombo, and is out of the level for 60 frames.
 *
 * Her behaviors (behaviors.h) are only two, each for calm and for alert, which do not mean that here:
 *
 *   TASIA_AWAY   calm: tasia_begin, once     alert: tasia_stay_away
 *   TASIA_THERE  calm: tasia_come_back       alert: tasia_fight
 *
 * A shot that meets her sets 5 or 7, as for all others. 7 is tasia_fight as well, and tasia_fight_again puts the other one right.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKSF_TASIA_H
#define MKSF_TASIA_H

#include "game.h"
#include "library.h"
#include "no_face.h"                                    /* g_boss_throw_wait */

enum { TASIA_AWAY = 0, TASIA_THERE = 1 };               /* character.behavior, for her */
enum { SPECIAL_TASIA_THROWS = 18 };                     /* a special move: three sticks of dynamite */

/* ---- where she is, and for how long -------------------------------------------------------------------------------------- */

DATA(800abf28, struct vector g_tasia_places[3])         /* where she comes back */
DATA(800b4b24, int32_t g_tasia_place_count)
DATA(800b4b28, int32_t g_tasia_place)
DATA(800b4b2c, int32_t g_tasia_place_is_chosen)         /* the next one, while she comes back */
DATA(800abf78, struct vector g_tasia_hideout)           /* where she is meanwhile: outside of the hall */
DATA(800abf58, struct vector g_tasia_hall[2])           /* its corners: orbs turn round there */

/* All in frames */
DATA(800b4b1c, int32_t g_tasia_begins_in)               /* 50 */
DATA(800b4b30, int32_t g_tasia_comes_in)                // 0 to 100: 100, of which the last five are the explosion
DATA(800b4b38, int32_t g_tasia_stays)                   /* 350 the first time, then 450 */
DATA(800b4b34, int32_t g_tasia_stays_away)              /* 10 the first time, then 60 */
DATA(800b4b20, int32_t g_tasia_smokes)                  /* 1 when she stays only g_tasia_smokes_for more */
DATA(800b54b8, int32_t g_tasia_smokes_for)              /* 90 */
DATA(800b4b40, int32_t g_tasia_aims)                    /* up to 15, then an orb flies. Not while he lies. */
/* g_boss_throw_wait (no_face.h) counts down for her as well: 40 between two throws of dynamite. */

/* 80078dfc */ void tasia_begin(struct character *tasia);                       /* after a while starts the processes below */
/* 80078f34 */ void tasia_stay_away(struct character *tasia);
/* 80079014 */ void tasia_come_back(struct character *tasia);
/* 800792b0 */ void tasia_fight(struct character *tasia);
/* 800796b8 */ void tasia_fight_again(struct character *tasia);
/* 80078cec */ void tasia_explode(const struct point *place);                   /* where she comes and goes: it hurts the player */

/* 8007a450 */ void tasia_clock_start(REF(struct object) tasia, int16_t unused);
/* 8007a3d4 */ void tasia_clock_process(const struct object *tasia);            /* counts g_tasia_stays down, for as long as the level goes on */
/* 8007a5a4 */ void tasia_smoke_start(REF(struct object) tasia, int16_t unused);
/* 8007a494 */ void tasia_smoke_process(const struct object *tasia);            /* around her while g_tasia_smokes is set */

/* These two and the orbs are FIGHT_EFFECT_PROCESS, what she throws is THROWN_THING_PROCESS. */

/* ---- the orbs --------------------------------------------------------------------------------------------------------------- */

struct tasia_orb {
    int32_t state;                                      // 0 to 2: ORB_...
    int32_t distance;                                   /* from her: 10, and in 25 frames 256 */
    int32_t speed;                                      /* 64: a round in 64 frames */
    int32_t angle;
    int32_t shines;                                     /* 0: none of them has a light, but each could */
    int32_t unused;
    int32_t frames;                                     /* when it has flown and is away: until another one may fly */
};
enum { ORB_AWAY, ORB_CIRCLES, ORB_FLIES };              /* An orb that is away is still an item, high above her. */

DATA(800abeb8, struct tasia_orb g_tasia_orbs[4])
DATA(800b54b0, int32_t g_tasia_orb_count)               // 0 to 4
DATA(800b54b4, int32_t g_tasia_orb_flies)               /* 1: only one at a time */

/* 8007a390 */ void tasia_orb_start(REF(struct object) tasia, int16_t number);  // number: 0 to 3
/* 80079ad0 */ void tasia_orb_process(const struct object *tasia, int32_t number);  /* until she is dead. Flies off by itself when the player comes near, and holds him for 20 frames when it gets to him. */  // number: 0 to 3

/* ---- dynamite ---------------------------------------------------------------------------------------------------------------- */

DATA(800b4b44, int32_t g_tasia_dynamite_shines)         /* item_object.shines of the next one that begins */

/* 80079a88 */ void cue_tasia_throw_dynamite(const struct object *object, int16_t shines);  /* in the script of the special move (script_cues.h) */
/* 80079728 */ void tasia_dynamite_process(struct character *tasia);            /* at character.target: where that is as she throws. It goes off near the player, or where it meets something. */

/* ---- what is of no use -------------------------------------------------------------------------------------------------------- */

DATA(800b4b14, int32_t g_tasia_unread)                  /* nobody reads it. All that these do is set it, to the number behind each. */
/* 8007965c */ void tasia_calm_2(void);                 /* 0 */
/* 80079668 */ void tasia_alert_2(void);                /* 4 */
/* 80079678 */ void tasia_calm_3(void);                 /* 3 */
/* 80079688 */ void tasia_alert_3(void);                /* 0 */
/* 80079694 */ void tasia_calm_4(void);                 /* 0 */
/* 800796a0 */ void tasia_alert_4(void);                /* 0 */
/* 800796ac */ void tasia_calm_5(void);                 /* 0 */
/* 800796d8 */ void tasia_calm_6(void);                 /* 9 */
/* 800796e8 */ void tasia_alert_6(void);                /* 3 */
/* 80079008 */ void tasia_sets_0(void);                 /* these two are in no set of behaviors */
/* 800796f8 */ void tasia_sets_4(void);
DATA(800b4b3c, int32_t g_tasia_unread_2)                /* 2 more with every tasia_fight_again */
/* 80079708 */ void tasia_fight_again_twin(struct character *tasia);            /* nobody has it */

#endif
