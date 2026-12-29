/* What moves the camera: it follows the player from one side, or watches a boss fight.
 *
 * It looks along x at a fixed slope and stays inside the area that belongs to the floor he stands on: areas are surfaces of
 * the level's floors too, with a number of their own. g_camera itself, and the view that is made from it, are in
 * picture_buffers.h.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKSF_FOLLOW_CAMERA_H
#define MKSF_FOLLOW_CAMERA_H

#include "game.h"
#include "picture_buffers.h"
#include "walls_and_floors.h"

/* What moves the camera. All other numbers up to 9 become CAMERA_FOLLOWS. */
enum {
    CAMERA_FOLLOWS = 1, CAMERA_WATCHES_FIGHT = 2,
    CAMERA_LOOKS = 4,                                   /* through his eyes */
    CAMERA_LEFT_ALONE = 7                               /* nobody asks for it */
};

DATA(800b4eb0, uint32_t g_camera_mode)
DATA(800b4ee4, uint8_t g_camera_begins)                 /* the first frame after a level was loaded: it does not move yet */
DATA(800b44a0, int32_t g_camera_slope)                  /* -512: down at 45 degrees */
DATA(800b4ea8, int32_t g_camera_distance)               /* 768; 640 while a script wants it nearer; more in a boss fight */
DATA(800b4eac, uint8_t g_camera_looks_at_him)           /* in this frame: at him and not at what is ahead of him */
DATA(800b4498, int32_t g_camera_unread_1)               /* set, but nobody reads them */
DATA(800b4ef0, uint8_t g_camera_unread_2)

/* ---- areas ------------------------------------------------------------------------------------------------------------------- */

/* An area is a surface with FLOOR_CAMERA_AREA and its number in `flags`. Another one, with FLOOR_FOR_CAMERA, names the area that
 * is for who stands there: surface.camera_area. */
enum { CAMERA_AREA_NUMBER = 0x3FF, MOST_CAMERA_AREAS = 257 };

DATA(801071a0, REF(struct surface) g_camera_areas[257]) /* by their numbers */

/* ---- moving it ----------------------------------------------------------------------------------------------------------------- */

/* Each of the three functions that move the camera has its own notes of the area that it is in: */
struct camera_area {
    REF(struct surface) surface;
    int32_t is_new;                                     /* 9 as another area begins, then down to 0 */
    int32_t floor;                                      /* how high the area lies */
    int32_t ease;                                       /* for ease_toward */
};
/* and of how far it goes */
struct camera_room {
    struct { int32_t low_x, high_x, low_z, high_z; } bounds;
    struct { int16_t low_x, high_x, low_z, high_z; } limits;                    /* the same, taken over as the area began */
};

DATA(800b44c4, struct camera_area g_follow_area)
DATA(800b4dd8, struct camera_room g_follow_room)
DATA(800b44d8, int16_t g_follow_ahead_x)                /* how far ahead of him it looks */
DATA(800b44dc, int16_t g_follow_ahead_z)
DATA(801070b0, struct vector g_follow_goal)             /* where it is to go */
DATA(80107090, struct vector g_follow_was)              /* where it was a frame ago; nobody reads it */
DATA(800b4da0, struct short_vector g_follow_angles)

DATA(800b44f4, struct camera_area g_jump_area)
DATA(800b4e30, struct camera_room g_jump_room)
DATA(801070e0, struct vector g_jump_goal)
DATA(801070c0, struct vector g_jump_was)
DATA(800b4df8, struct short_vector g_jump_angles)

DATA(800b4518, struct camera_area g_fight_area)
DATA(800b4e88, struct camera_room g_fight_room)
DATA(80107110, struct vector g_fight_middle)            /* of all who fight */
DATA(80107120, struct vector g_fight_goal)
DATA(801070f0, struct vector g_fight_was)
DATA(800b4e50, struct short_vector g_fight_angles)

/* 8001f5a4 */ void camera_start(void);
/* 8001f5f8 */ void camera_process(void);  /* moves the camera in every frame */
/* 8001f6b0 */ void camera_areas_find(void);
/* 8001fa0c */ void camera_follow(void);
/* 8002000c */ void camera_jump(void);  /* to where it would follow him to, at once: he was put somewhere else */
/* 800204c8 */ void camera_watch_fight(void);

/* ---- shaking ------------------------------------------------------------------------------------------------------------------ */

/* Lists of how far it is moved up and down, for two frames each */
enum { END_OF_SHAKE = 100 };
enum { SHAKE_SHORT, SHAKE_RUMBLE, SHAKE_BLAST, SHAKE_HARD };
DATA(8009b63c, int8_t g_shake_short[8])
DATA(8009b644, int8_t g_shake_rumble[72])
DATA(8009b68c, int8_t g_shake_blast[40])
DATA(8009b6b4, int8_t g_shake_hard[40])
DATA(8009b6dc, REF(int8_t) g_shakes[4])
DATA(800b4ed0, int32_t g_shake_rank)

/* 8001f7b8 */ void camera_shake(int32_t shake, int32_t rank);  /* unless one with a higher rank goes on */  // shake: 0 to 3
/* 8001f830 */ void camera_shake_process(int32_t shake);  // shake: 0 to 3

/* ---- from one number toward another ------------------------------------------------------------------------------------------------ */

/* Only two of these are used, by the cameras and by the pages of the SELECT menu. */
/* 8001f968 */ int32_t ease_toward(int32_t now, int32_t goal, int32_t shift);  /* 1/2^shift of the way; stays where it is if it is that near */  // shift: 0 to 8
/* 8001f908 */ int32_t slide_toward(int32_t goal, int32_t now, int32_t shift, int32_t most);  /* the same up to `most`, and it gets there */  // shift: 0 to 8
/* 8001f8a8 */ int32_t step_toward(int32_t now, int32_t goal, int32_t most);
/* 8001f9d8 */ int32_t step_toward_twin(int32_t now, int32_t goal, int32_t most);
/* 8001f8d8 */ int32_t half_way_toward(int32_t now, int32_t goal);
/* 8001f9a0 */ int32_t eighth_way_toward(int32_t now, int32_t goal);
/* 8001f9d0 */ int32_t all_the_way_toward(int32_t now, int32_t goal);

#endif
