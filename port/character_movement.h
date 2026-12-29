/* How a character gets about: on its feet, through the air, on ledges and ladders, and behind a crate.
 *
 * character_move does it for one frame, for Jax and for all others. It works on the character's own copies of place, speed and
 * angles (fixed_place and so on) and gives them to its object when nothing is in the way.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKSF_CHARACTER_MOVEMENT_H
#define MKSF_CHARACTER_MOVEMENT_H

#include "game.h"

/* How fast one kind of character goes: what character.gait leads to */
struct gait {
    union {
        SIZE(0x2C)
        FIELD(0x0F, uint8_t walks)                      /* so far in a frame of the game */
        FIELD(0x10, uint8_t runs)
        FIELD(0x24, int16_t slides_near)                /* it turns along a wall if it meets it at less than this angle */
        FIELD(0x26, int16_t slides_far)                 /* the same as it runs */
        FIELD(0x28, int16_t turn_shift)                 /* and turns by 1 / 2^this of what is missing in a frame */
    };
};
DATA(800a81c0, struct gait g_gaits[5])                  /* Jax, nobody, most, No Face and Tremor, Jarek and Kano */

/* How fast an animation moves somebody, by how far it is: the first row counts whose `until`, in sixteenths of a frame, is not
 * passed yet. The last one has 65535. stride_speed (player_process.h) looks for it. */
struct stride { int32_t until, speed; };
DATA(800a8364, struct stride g_sidestep_strides[6])
DATA(800a8394, struct stride g_unused_strides[5])
DATA(800a83bc, struct stride g_unused_strides_2[5])
DATA(800a83e4, struct stride g_ledge_strides[3])        /* hand over hand along a ledge */
DATA(800a83fc, struct stride g_stance_sidestep_strides[11])

/* A limb and how far the body reaches around it. The list ends with 0. */
struct limb_size { int32_t limb, radius; };
struct limb_reach { int32_t limb, above, below; };

DATA(80011908, struct limb_size g_limb_sizes[13])
DATA(80011970, struct limb_reach g_limb_reaches[13])
DATA(800b5250, uint8_t g_ladder_step_heard)             /* the sound of this step has been made */
DATA(800b5252, int16_t g_crate_moved)                   /* how far it is from where he took hold. It stops only at every 128. */
DATA(800b5278, int16_t g_crate_way)                     /* 1 he pushes it, -1 he pulls, 0 he only holds it */

/* 80044f5c */ void character_move(struct character *character);

/* Ledges. Jax catches one as he falls with the button down, or jumps up to it from below. ledge_face_wall turns him to the wall
 * in front and pulls him to a distance of radius + gap; 0 if there is none or he looks past it. ledge_holds_hands says whether
 * there is an edge under both hands once they have moved sideways by so much; with `pull` it puts his height right as well.
 * The other three look for the floor of a ledge up to 750 above a place, which is given as he sees it. */
/* 80044dbc */ int32_t ledge_face_wall(struct character *character, int32_t radius, int32_t gap);
/* 800474e0 */ int32_t ledge_holds_hands(struct character *character, int32_t left, int32_t right, int32_t pull);
/* 8004a558 */ int32_t ledge_ahead_rise(struct character *character);        /* how far above him. Nothing calls it. */
/* 8004a5b4 */ int32_t ledge_ahead(struct character *character, struct vector *place, int32_t *height);
/* 8004a640 */ int32_t ledge_above(const struct vector *place, int32_t *height);         /* a place in the world */

/* Crates and ladders: what to do when he has met one, and each frame that he holds on to it */
/* 80047bc8 */ void crate_take_hold(struct character *character);
/* 80047db8 */ void crate_push(struct character *character);
/* 8004883c */ void ladder_take_hold(struct character *character);
/* 80048aa0 */ void ladder_climb(struct character *character);

/* How far the body reaches from its object's place as it stands now. What is above is below 0. */
/* 80047804 */ int32_t body_top(struct character *character);
/* 8004792c */ int32_t body_bottom(struct character *character);             /* nothing calls this one and the next */
/* 80047a58 */ void body_extent(struct character *character, int32_t *top, int32_t *bottom);

/* From the object to the character's own copies, on by a frame, and back */
/* 8004da1c */ void character_take_place(struct character *character);       /* place and speed */
/* 8004da6c */ void character_take_angles(struct character *character);
/* 8004d574 */ void character_advance(struct character *character);          /* by speed, shove and turning */
/* 8004d630 */ void character_put_place(struct character *character);        /* unless something else moves the object */
/* 8004da98 */ void character_smooth_place(struct character *character);     /* object.drawn_place, where Jax is drawn */

/* What is left of functions. They do nothing, though the original still called them: where a character begins, at the end of each of
 * Jax's frames, and on the ground. */
/* 8004d55c */ void nothing_as_character_begins(void);
/* 8004d564 */ void nothing_as_frame_ends(void);
/* 8004d56c */ void nothing_on_ground(void);

#endif
