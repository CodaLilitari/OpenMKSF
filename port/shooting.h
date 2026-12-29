/* Shooting: where somebody aims, what the shot hits, the rockets and grenades that fly, and the ammunition.
 *
 * What a bullet or the shells of a shotgun hit is known as soon as somebody has aimed: `aim` of the character is the place, and
 * `shot_meets` says what is there. A rocket or a grenade is a `struct shot`, which shots_process moves on for every frame until it
 * meets something or its time is over. Then it hurts everybody near.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKSF_SHOOTING_H
#define MKSF_SHOOTING_H

#include "behaviors.h"                                  /* g_last_shooter */
#include "blood_and_debris.h"                           /* g_shotgun_push */
#include "game.h"
#include "inventory.h"                                  /* g_ammunition */
#include "level_drawing.h"                              /* struct moving_light */
#include "library.h"

/* ---- weapons and what they need ---------------------------------------------------------------------------------------------- */

/* The weapons themselves are in g_weapon_kinds (game.h). */
struct ammunition_kind {
    uint16_t rounds;                                    /* so much the player finds at a time; a quarter with a weapon he has already */
    uint16_t frames;                                    /* a rocket or a grenade goes off after so long */
    uint16_t damage;                                    /* halved as often as the armor of whoever is hit says */
    uint16_t pad;
    int32_t reach_squared;                              /* how far it hurts when it goes off, less and less; -1: only whom it hits */
};
DATA(800ab0dc, struct ammunition_kind g_ammunition_kinds[6])                    /* by AMMUNITION_... */
enum { NO_END_OF_AMMUNITION = -1 };                     /* in g_ammunition */

DATA(800b4948, struct short_vector g_weapon_in_hand_place)                      /* how the model lies in the hand */
DATA(800b4950, struct short_vector g_weapon_in_hand_angles)

/* 80064164 */ void weapon_show_in_hand(struct character *character);           /* the one it wants there, or none if that is 0 */
/* 800663d8 */ void ammunition_reset(void);             /* as a new game begins: none of any */
/* 80063b74 */ void detonator_use(int32_t place, int32_t item);                 /* chosen in the menu: lays one down. Not while there is one. */
/* One drops it with 250 health or less left, or if it loses 500 at once. Not the player nor a boss: the process sees to that. */
/* 8006ae38 */ void character_may_lose_weapon(struct character *character, int32_t damage);

/* ---- aiming -------------------------------------------------------------------------------------------------------------------- */

DATA(800b4920, REF(struct character) g_shot_target)     /* the one nearest in front of the player, or in his sight; 0 for nobody */
DATA(800b4928, int16_t g_shot_from_sight)               /* set during a shot that the player aims himself, through his own eyes */
DATA(80118388, struct point g_lock_on_place)            /* nobody reads it */

/* All of them set `aim`, and `aim_from_hand` with it. On the way they have the place of the weapon worked out: LIMB_RIGHT_THING. */
/* 80064078 */ void character_aim(struct character *character);                 /* chooses between the next three. Does nothing without FLAG_CAN_ACT. */
/* 80063e0c */ void player_aim_at_target(void);
/* 80063ed0 */ void character_aim_ahead(struct character *character);           /* 4000 far to where it looks; with a machine gun up to 150 beside that */
/* 80063d0c */ void enemy_aim(struct character *character);                     /* at the player. Rockets go up to 128 beside him. */
/* 800658cc */ void enemy_aim_machine_gun(struct character *character);         /* always hits up to 800, then 3 times out of 4, and from 1500 on 3 times out of 10 */
/* 800656f0 */ struct object *player_find_target(void); /* the nearest one in front of him, up to 3162 far and 128 higher or lower, with nothing in between */
/* 80065a70 */ void player_lock_on(void);               /* the same, while he stands and aims */

/* ---- a shot -------------------------------------------------------------------------------------------------------------------------- */

DATA(800b492a, int16_t g_weapon_reloads)                /* the player has just shot and has to wait: g_button_fire does not count yet */
DATA(800b4967, uint8_t g_bullets_that_hit)              /* only every fourth or eighth is heard */
DATA(801183aa, uint16_t g_burst_at_target)              /* set as the player shoots at a target with the machine gun. Nobody reads it. */

/* 8006403c */ void cue_shoot(struct object *object);   /* in the scripts of the two animations for aiming, and in cue_shoot_in_special */
/* 80064c00 */ void character_shoot(struct character *character);
/* 80064ad0 */ void player_shoot_at(struct character *target);                  /* whom he has in his sight */
/* 80064968 */ void player_shoot_ahead(const struct point *from, const struct short_vector *direction);  /* when nobody is there */
/* 80065898 */ void character_stop_aiming(struct character *character);         /* after a shot, or if it gives up */
/* 80064b14 */ void weapon_reload_process(void);
/* 80064870 */ void shot_light_up(struct character *character);                 /* a light at the weapon for three frames, */
/* 800647bc */ void shot_smoke(const struct character *character);              /* and smoke in front of it */
/* 800646d0 */ void shot_draw_blood(const struct character *character);         /* where it aimed */
/* 80067d1c */ void sound_later_process(int32_t sound, int32_t frames, const struct point *place);  // sound: 0 to 255, frames: 0 to 60

/* ---- rockets and grenades ------------------------------------------------------------------------------------------------------------ */

struct shot {
    union {
        SIZE(0x24)
        FIELD(0x00, struct vector place)
        FIELD(0x10, struct short_vector speed)          /* how far it goes in a frame */
        FIELD(0x18, REF(struct object) object)          /* the item that is shown there */
        FIELD(0x1C, REF(struct character) by)
        FIELD(0x20, int16_t ammunition)
        FIELD(0x22, uint16_t frames)                    /* since it was shot; 0: there is none */
    };
};
enum { MOST_SHOTS = 32 };

DATA(80117ef8, struct shot g_shots[32])
DATA(800b538c, int16_t g_next_shot)                     /* its place there. Bullets take one as well, but only for a moment. */
DATA(800b5364, REF(struct moving_light) g_rocket_light) /* that of the first one that flies; the others have none */

/* 80065ecc */ void shots_process(void);
/* 80064b64 */ int32_t shot_blocked(struct shot *shot); /* would it meet something within 8 frames? Then it is over with it before it begins. */
/* 80065da0 */ int32_t shot_meets_somebody(const struct shot *shot);            /* 4 if so; not whoever shot it */

/* What goes off hurts whoever is near. Others than shots_process make a `struct shot` only for this. Rockets, grenades and
 * detonators throw people to the ground, and tear them to pieces if that is their end. */
/* 80065ccc */ void blast_hurts_all(const struct shot *shot);
/* 80065d40 */ void blast_hurts_player(const struct shot *shot);                /* the same, but only him: what bosses throw */
/* 80065b14 */ void blast_hurts(struct character *character, uint32_t distance_squared, int16_t ammunition, const struct shot *shot);  // ammunition: 0 to 5
/* 80066370 */ void enemies_blow_up(void);              /* tears all to pieces that the computer plays. Nothing calls it. */
/* 80066300 */ void shots_draw_nothing(void);

/* ---- with a level ----------------------------------------------------------------------------------------------------------------------- */

/* 8006aee4 */ void effects_begin_anew(void);           /* smoke and fire, shots, and the message with which a level begins */
/* 8006ada0 */ void effects_end(void);
/* 8006add0 */ void effects_begin(void);
/* 80066308 */ void shots_begin(void);
/* 8006b114 */ void nothing_as_effects_begin(void);     /* a THROWN_THING_PROCESS that is over at once */

#endif
