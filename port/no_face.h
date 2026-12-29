/* How No Face fights, the boss of the Warehouse. Also how enemies answer to blows, and behaviors that no enemy has any more.
 *
 * What an enemy does in a frame is one function out of the set for his kind (g_behaviors in behaviors.h), by character.behavior and
 * by whether he is alert. No Face has most of these for himself: the tenth set. He runs to one of four places in the hall, away from
 * the player, throws dynamite from there, sprays flames twice, rushes to where the player was, and begins anew. If the player comes
 * near him on the way he strikes or burns him.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKSF_NO_FACE_H
#define MKSF_NO_FACE_H

#include "behaviors.h"
#include "game.h"
#include "library.h"

/* ---- No Face ----------------------------------------------------------------------------------------------------------- */

enum {                                                  /* character.behavior, for him */
    NO_FACE_BEGINS, NO_FACE_RUNS_OFF, NO_FACE_THROWS, NO_FACE_SPRAYS, NO_FACE_RUSHES,
    NO_FACE_FIGHTS = 5, NO_FACE_FIGHTS_TOO = 7          /* after a blow has met him; in 6 he does what others do */
};
enum { SPECIAL_AIMED_FLAMES = 9, SPECIAL_DYNAMITE = 10, SPECIAL_FLAMES_TOO = 13, SPECIAL_FLAMES = 14 }; /* his own special moves: special_start */

/* No Face, Kano, Jarek and Tremor all run to one of four places again and again, and share some words. Tasia has the third one, too. */
DATA(800b4aec, int32_t g_boss_place)                    /* the one that he runs to */
DATA(800b4af4, int32_t g_boss_delay)                    /* 0: he could wait so many frames before he does anything */
DATA(800b4afc, int32_t g_boss_throw_wait)               /* frames until he can throw something again */
DATA(800b4af8, int32_t g_boss_throws)                   /* since he got there. No Face goes on after five. */
DATA(800b4b08, int32_t g_boss_has_goal)                 /* 1 as soon as he knows where to rush to: */
DATA(80119810, struct point g_rush_goal)                /* where the player was as he began to */
DATA(800b4af0, int32_t g_boss_unread)

DATA(800abdc0, struct vector g_no_face_places[4])
DATA(800b4ae8, int32_t g_no_face_place_count)
DATA(800b4ade, uint16_t g_no_face_strikes_from)         /* 164: nearer than that he strikes with his hands, */
DATA(800b4ae4, uint16_t g_no_face_burns_from)           /* nearer than 625 with flames, */
DATA(800b4ae2, uint16_t g_no_face_burns_from_rushing)   /* and than 400 as he rushes to him */
DATA(800b4b00, int32_t g_no_face_sprays)                /* how often he is still to spray flames */
DATA(800b4b04, int32_t g_no_face_spray_wait)

/* 80075618 */ void no_face_choose_place(const struct character *character);    /* the one in the direction that is least like that of the player */
/* 800756f4 */ void no_face_begin(struct character *character);
/* 80075744 */ void no_face_run_off(struct character *character);
/* 80075898 */ void no_face_throw(struct character *character);
/* 80075a8c */ void no_face_spray(struct character *character);
/* 80075e70 */ void no_face_rush(struct character *character);
/* 80075c10 */ void no_face_fight(struct character *character);                 /* until the player has been burnt: then he runs off */
/* 80075d40 */ void no_face_fight_too(struct character *character);             /* the same */
/* 80075b4c */ void no_face_stop(struct character *character);                  /* what he was doing: he runs off next */

/* ---- answers to blows -------------------------------------------------------------------------------------------------- */

/* For all enemies while they fight. After four blows in a row that only made him stagger he blocks the next one, and after a low kick
 * a second one, too. The second time that he is grabbed he strikes back at once. A blow of his own that lands makes him forget. */
/* 800760fc */ void enemy_answer_blow(struct character *character);             /* by character.reaction */
/* 800761f0 */ void enemy_forget_blows(const struct character *victim, struct character *attacker);

/* ---- earlier behaviors ------------------------------------------------------------------------------------------------- */

/* Nobody has these. The first five are for BEHAVIOR_GOES and BEHAVIOR_APPROACHES to BEHAVIOR_SHOOTS of an alert enemy; two of them
 * only call today's function. */
DATA(800abda8, int16_t g_old_fight_specials[12])        /* special moves to choose from */
/* 80075210 */ void old_alert_follows(struct character *character);
/* 80075230 */ void old_alert_approaches(struct character *character);
/* 80075250 */ void old_alert_fights(struct character *character);
/* 80075454 */ void old_alert_keeps_off(struct character *character);           /* special moves 0 and 1, which go to either side */
/* 80075510 */ void old_alert_shoots(struct character *character);
/* 80076088 */ void old_boss_strike(struct character *character);               /* No Face with flames, most with a punch, the other bosses not at all */

#endif
