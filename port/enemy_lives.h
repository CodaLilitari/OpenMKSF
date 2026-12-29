/* The lives of the enemies: how one becomes a character, his process, and what happens when he is hit or dies.
 *
 * A level has up to 30 of them. Few are there at a time (enemy_posts.h, enemy_presence.h): only those are characters with an
 * object and a process. One who is put away leaves in his note where he stands and how he is.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKSF_ENEMY_LIVES_H
#define MKSF_ENEMY_LIVES_H

#include "enemy_posts.h"
#include "game.h"

/* 800521ac */ struct character *enemy_make(uint32_t storey, int32_t who, int32_t x, int32_t y, int32_t z);  // storey: 0 to 2, who: 0 to 45
/* 800523ac */ struct character *enemy_make_from_note(struct enemy *enemy);     /* NULL if there is no room for him */
/* 800525c8 */ void enemy_set_up(struct character *character);                  /* after character_set_up: what only those of the computer have */
/* 800526a0 */ void enemy_process(struct character *character);

/* character.on_hit of all but a few, who have one of their own (behaviors_by_kind.h). It is called for the one who hits and then
 * for the one who is hit, with the same first two arguments. */
/* 80055f68 */ void enemy_takes_hit(struct character *victim, struct character *by, int32_t hurt_by, int32_t damage);

/* character.on_death. That of the player is player_dies (attacks_and_deaths.h). */
/* 800560d0 */ void enemy_dies(struct character *character, int32_t reaction);  /* and leaves what he has: character.drops */
/* 80056160 */ void boss_dies(struct character *character, int32_t reaction);
/* 80056214 */ void enemy_dies_with_nothing(struct character *character, int32_t reaction);  /* nobody uses it */
/* 80056234 */ void enemy_dies_and_another_comes(struct character *character, int32_t reaction);  /* to the same post */

/* The Warehouse's boss: 0 before he is there. The word is in the space of level1.ovr; level1b.ovr, his level, waits for the last
 * one. Kano and Tremor set the first one as well, and nobody looks. */
DATA(8012765c, uint16_t g_warehouse_boss)
enum { BOSS_FIGHTS = 1, BOSS_IS_DEAD = 2 };

/* Nothing calls these two. */
/* 80055f30 */ void character_switch_off(struct character *character);          /* hidden, and neither its body nor its process goes on */
/* 80055f4c */ void character_switch_on(struct character *character);

#endif
