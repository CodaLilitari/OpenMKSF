/* What some kinds of enemies do otherwise than the rest.
 *
 * Every frame an enemy does one of the functions of the set for its kind (g_behaviors_of in behaviors.h). Six sets are for those who
 * are no bosses. They have most functions in common, the calm_... and alert_... ones. These are the differences:
 *
 *   the rest   (dock workers, most guards)              only the common ones
 *   brawlers   (new thugs, bad workers, no-necks ...)   brawler_approaches, brawler_fights: with their fists
 *   gunmen     (thugs, prisoners, soldiers ...)         gunman_approaches, gunman_shoots
 *   careless   (the women in bikinis, Xian)             fight as brawlers, but see him and go on with what they do
 *   stayers    (small and big looters, Goro ...)        stayer_...: when they do not see him any more they do not look for him
 *   sentries   (soldiers with rockets or grenades)      sentry_...: shoot from where they stand
 *
 * Bosses have sets of their own: no_face.h, tasia.h, kano.h, jarek.h, tremor.h.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKSF_BEHAVIORS_BY_KIND_H
#define MKSF_BEHAVIORS_BY_KIND_H

#include "behaviors.h"
#include "game.h"
#include "library.h"

/* ---- brawlers --------------------------------------------------------------------------------------------------------- */

DATA(800b4840, int32_t g_brawl_distance)                /* 1024: from farther away they stop striking and follow him */
DATA(800b4b0c, int32_t g_brawl_choice)                  /* 4: the row of g_fight_choices that they mostly use. Tremor, too. */
DATA(800b4b10, int32_t g_brawl_choice_against_block)    /* 29, a kick: for a player who is near and has blocked for long */
DATA(800abe50, uint32_t g_old_fight_choices[26])        /* perhaps an earlier g_fight_choices. Nobody reads it. */

/* 8007755c */ void brawler_approaches(struct character *character);            /* up to 192; there it waits for its patience to end, and fights */
/* 800776f0 */ void brawler_fights(struct character *character);

/* What brawler_fights and tremor_fight have in common. First it chooses by the distance alone, then by what the player does if he is
 * near, and then it strikes. */
int32_t brawl_choose(const struct character *character, int32_t distance);                      /* a row of g_fight_choices */
int32_t brawl_answer(struct character *character, int32_t distance, int32_t *choice);           /* BRAWL_... */
void brawl_strike(struct character *character, int32_t choice);
enum {
    BRAWL_GOES_ON,
    BRAWL_STEPS_AHEAD,                                  /* it does not strike, but comes nearer: the player has blocked for long */
    BRAWL_ENDS                                          /* he lies */
};
enum { FLAGS_OF_BRAWL = FLAG_STYLE | FLAG_BLOCKS | FLAG_LOW_PUNCH | FLAG_LOW_KICK | FLAG_LOW_KICK_SEEN };

/* ---- gunmen ----------------------------------------------------------------------------------------------------------- */

/* As long as they see him they call the others. They run to him until he is in range and not above or below them, and then they shoot. */
/* 80077d58 */ void gunman_approaches(struct character *character);
/* Nearly alert_shoots, but at the other one of the two paces that a weapon has, and if he gets out of sight they go after him. Stayers
 * and sentries have this one as well. */
/* 80078058 */ void gunman_shoots(struct character *character);

/* Those who are calm and nearer than that become alert, as if they had been shot, and go to the player. But it goes through the list
 * of characters only up to `by`: who was made before him does not hear it. */
/* 80078460 */ void enemy_calls_others(const struct character *by, int32_t distance);

/* ---- stayers and sentries ----------------------------------------------------------------------------------------------- */

/* 80078778 */ void stayer_returns(struct character *character);                /* walks to its post, if nothing is in the way */
/* 80078868 */ void stayer_searches(struct character *character);               /* only turns to where he is, as if it knew */
/* 800788ec */ void stayer_approaches(struct character *character);

/* 80078b58 */ void sentry_approaches(struct character *character);             /* stays where it is, and shoots when its patience is over, unless he lies */
/* 80078b18 */ void sentry_returns(struct character *character);                /* these two only go on with sentry_approaches */
/* 80078b38 */ void sentry_searches(struct character *character);

/* ---- when a blow or a shot meets them ----------------------------------------------------------------------------------- */

/* Functions for character.on_hit. Both sides of a hit have theirs called, with the same arguments: when the victim is the player, it is
 * the other who takes note that it has hit. All kinds that are not here have enemy_takes_hit (enemy_lives.h). `hurt_by` is kept in the
 * field of that name. */

/* 80077aa4 */ void prisoner_takes_hit(struct character *victim, struct character *by, int32_t hurt_by, int32_t damage);  /* WHO_PRISONER to WHO_PRISONER_BL: calls the others when it has been shot and lives */
/* 800785f0 */ void careless_takes_hit(struct character *victim, struct character *by, int32_t hurt_by, int32_t damage);  /* WHO_BIKINI, WHO_BIKINI_YELLOW and WHO_XIAN: calls them always, unless it dies */
/* 80078cb0 */ void silver_takes_hit(struct character *victim, struct character *by, int32_t hurt_by, int32_t damage);  /* WHO_BIKINI_SILVER: only turns to who did it */
/* As enemy_calls_others, but they only search for him, and one in silver ends the list as well. */
/* 8007851c */ void careless_calls_others(const struct character *by, int32_t distance);

/* ---- nobody has these ------------------------------------------------------------------------------------------------------ */

/* 80077c70 */ void gunman_searches(struct character *character);               /* stands and turns to him. After g_return_tries frames it gives up. */
/* 80078af8 */ void sentry_follows(struct character *character);                /* as sentry_returns */
/* 800776e8 */ void brawler_does_nothing(void);         /* both are empty */
/* 80078770 */ void careless_does_nothing(void);

#endif
