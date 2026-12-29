/* Functions of parts 07 to 12 that footing, moves, attacks and the sight call, as the headers of those parts have them. This file is
 * only here until those headers are: then it can go, and what includes it needs the headers named below.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKSF_AWAITED_H
#define MKSF_AWAITED_H

#include "game.h"

/* bearings.h */
/* 80055538 */ int32_t characters_apart_exactly(const struct character *a, const struct character *b);
/* 800555e0 */ int32_t characters_apart(const struct character *a, const struct character *b);           /* roughly */
/* 80055660 */ int32_t character_direction(const struct character *from, const struct character *to);

/* behaviors.h */
/* 800565ec */ void shooter_is_gone(const struct character *character);

/* blood_and_debris.h */
/* 80062810 */ void character_hit_by_blast(struct character *character, const struct point *from, int32_t stays_whole, int32_t burnt);  // stays_whole: 0 to 1, burnt: 0 to 1

/* distances_and_directions.h */
/* 80066724 */ void player_turn_with_stick(void);                               /* to where it points, by up to 256 in a frame. He stands and aims. */

/* experience.h */
/* 8006e784 */ void beaten_points_process(int16_t who);         // who: 0 to 45

/* floor_plans.h */
/* 80075110 */ int32_t place_has_room(const struct point *place);       /* nothing is blocked for two cells to each side: enough for a throw */

/* lengths_and_blends.h */
/* 8005a0b4 */ void object_place_from_fixed(struct object *object);
/* 8005a0dc */ int32_t blend_numbers(int32_t from, int32_t to, int32_t part);
/* 8005a100 */ int32_t blend_numbers_to_the_end(int32_t from, int32_t to, int32_t part);  // the same, but where that would not move any more, it gives `to`
/* 8005a1dc */ void vector_set_length(const struct point *vector, int32_t length, struct point *result);        // one without a length stays as it is

/* limb_places.h */
/* 800566f8 */ int32_t limbs_locate(struct object *object, int32_t in_world, int32_t limb, int32_t other);  // limb: 0 to 29, other: -1 to 29
/* 800567ac */ void limbs_unmark(struct object *object);
/* 80056870 */ void limbs_find(struct object *object);

/* screen_messages.h */
/* 8006a8b4 */ void kombo_message_show(int32_t hits, int32_t whole, int16_t kombo);      /* `whole`: he did all of it, and gets the energy for that; `kombo` is its number */  // hits: 0 to 100, kombo: 0 to 10
/* 8006a970 */ void kombo_presses_clear(void);
/* 8006a9d0 */ void kombo_press_add(uint32_t wanted);   /* one of the four flags for a punch or a kick in character.flags: 4h, 40h, 100h, 2000h */
/* 8006ac88 */ void loading_message_show(void);

/* shooting.h */
/* 8006ae38 */ void character_may_lose_weapon(struct character *character, int32_t harm);   /* drops it with 250 health or less left, or if it loses 500 at once. Not the player nor a boss: the process sees to that. */
/* 80065a70 */ void player_lock_on(void);                                   /* the same, while he stands and aims */
/* 80064ad0 */ void player_shoot_at(struct character *target);              /* whom he has in his sight */
/* 80064968 */ void player_shoot_ahead(const struct point *from, const struct short_vector *direction);     /* when nobody is there */

/* text_fonts.h */
/* 80068a3c */ void text_draw_fixed(const char *text);  /* the letters of one width */

#endif
