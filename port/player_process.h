/* The player's own process: what he wants, read from the controller, and what becomes of it in each frame.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKSF_PLAYER_PROCESS_H
#define MKSF_PLAYER_PROCESS_H

#include "character_movement.h"
#include "game.h"

enum { PLAYER_PROCESS = 49, FALLS_OUT_PROCESS = 96 };

/* ---- the controller --------------------------------------------------------------------------------------------------- */

DATA(800b525c, int32_t g_stick_waits)                   /* so many frames the player's stick stays as it was; below 0: let go */
DATA(800b492a, int16_t g_weapon_reloads)                /* he has just shot: g_button_fire does not count yet */

/* Where he goes with the stick on a ladder, for each 16th of a turn, from the right on: character.wants_way and wants_side */
struct climb_way { int16_t way, side; };
DATA(800a8320, struct climb_way g_climb_ways[17])

/* 80044000 */ void player_reads_controller(struct character *character);

/* ---- the ground below him --------------------------------------------------------------------------------------------- */

DATA(800b5258, int32_t g_player_floor)                  /* the height of the ground below the player */
DATA(800b5260, int32_t g_player_floor_new)              /* it was looked for in this frame */
DATA(800b5254, int16_t g_player_falls_out)              /* he has fallen out of the level: his height is 3000 or more */

/* 80043fc0 */ void player_falls_process(void);

/* ---- the process ------------------------------------------------------------------------------------------------------ */

/* What Jax struck last, for the minds of the others to defend themselves */
struct player_strike {
    uint32_t began;                                     /* the number of the frame */
    int32_t over;                                       /* always 0: player_strike_over_process, which would set it, is never started */
    int32_t blow;                                       /* as character.blow */
    REF(struct character) target;
    REF(struct object) target_object;
    int32_t landed;                                     /* it has hit somebody */
    struct point place;                                 /* always 0 as well: it would be where he stood */
};
DATA(80114cb0, struct player_strike g_player_strike)

/* 80043c04 */ void player_process(struct character *character);
/* 80043f18 */ void character_take_stance(struct character *character, int32_t time);        /* ready to fight, for 5 frames each */
/* 80043f48 */ void others_hold_still(int32_t frames);  /* while he makes a special move */

/* 80043190 */ int32_t stride_speed(int32_t frame, const struct stride *strides);           // frame: -32768 to 65535

/* What is left of functions; nobody calls them. */
/* 80043bc0 */ void player_nothing(void);
/* 80043bc8 */ void player_nothing_more(void);
/* 80043bd0 */ void player_timing(void);                                                    /* only asks for the time */

#endif
