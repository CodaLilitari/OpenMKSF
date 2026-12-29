/* Pictures: how one is made while the GPU draws the one before it and the screen shows a third, the fades, and the camera.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKSF_PICTURE_BUFFERS_H
#define MKSF_PICTURE_BUFFERS_H

#include "game.h"
#include "walls_and_floors.h"

/* What the GPU gets for a picture. The ordering table has a chain of packets for each distance. The GPU begins with the
 * highest number, so what lies there is the farthest away. */
struct picture {
    union {
        SIZE(0x2403C)
        FIELD(0x00, ref next_packet)                    /* where the next one goes. Each gets PACKET_BYTES, whatever it is. */
        FIELD(0x04, REF(uint32_t) order)                /* the entry for distance 0, of 4096. There are 32 before it, for what covers all else. */
        FIELD(0x08, REF(uint32_t) character_order)      /* the next free part of the second table, 128 entries for each character near by */
        FIELD(0x0C, uint32_t order_table[4128])
        FIELD(0x408C, uint32_t character_order_table[768])
        FIELD(0x4C8C, uint32_t packets[31980])
    };
};
enum { ORDER_ENTRIES = 4128, CHARACTER_ORDER_ENTRIES = 768, PACKET_BYTES = 52 };

DATA(800b5510, struct picture g_pictures[2])
DATA(800b4bbc, REF(struct picture) g_picture)           /* the one that is made now: packets go here */
DATA(800b4b78, int32_t g_picture_made)                  /* its number, 0 or 1 */
DATA(800b4bcc, int32_t g_picture_drawn)                 /* the one that the GPU draws */
DATA(800b4bd4, int32_t g_picture_to_show)               /* and the one that is done, for the screen */
DATA(800b4b84, int32_t g_gpu_draws)
DATA(800b4bd0, int32_t g_picture_waits)                 /* one is done and waits for the next vblank */
DATA(800fd588, struct draw_env g_draw_envs[2])          /* one below the other in video memory */
DATA(800fd640, struct disp_env g_disp_envs[2])
DATA(800b4bc0, REF(struct draw_env) g_draw_env)         /* that of the picture the GPU draws, not of the one that is made */
DATA(800b4bc4, REF(struct disp_env) g_disp_env)         /* that of the picture on the screen */
DATA(800b4b94, int32_t g_pictures_drawn)                /* how many so far */
DATA(800b4bc8, int32_t g_picture_left_out)              /* the last frame had none, since the game was late */
DATA(800b4bdc, uint32_t g_left_out_lately)              /* the same for the last 32 frames, a bit each */
DATA(800b43dc, uint16_t g_picture_cleared)              /* each picture is filled with the background first */
DATA(800b4b8c, uint8_t g_background_red)
DATA(800b4bb8, uint8_t g_background_green)
DATA(800b4ba4, uint8_t g_background_blue)
DATA(800b43f8, uint8_t g_picture_callbacks_off)         /* only ever 0 */
DATA(800b43e0, struct rect g_loading_place)             /* where the picture "loading..." goes */
DATA(800b43f0, struct rect g_video_memory)              /* all of it */

/* 80014af4 */ void graphics_start(void);
/* 80014204 */ void pictures_reset(void);
/* 80014ce0 */ void video_memory_clear(void);
/* 80014288 */ void loading_picture_show(void);
/* 80014bb0 */ void pictures_of_512(void);              /* pictures of 512 by 240 points */
/* 80014c48 */ void pictures_of_320(void);              /* and of 320 by 240, for movies */
void picture_make(void);                                /* the part of game_tick that makes a picture and has it drawn */
/* 80014d3c */ void picture_on_vblank(void);            /* called by the interrupt: the clock, and what is on the screen */
/* 80014e20 */ void picture_on_drawn(void);             /* called by the interrupt when the GPU is done */

/* Subdivides a quad into 4 or 16 where it lies, for textures that would look bent. The new ones follow it in memory. Gives the
 * number of words that they all take, 13 each. */
/* 80010000 */ int32_t quad_split(struct poly_gt4 *quad, uint32_t *order, int32_t times);       // times: 1 to 2

/* Takes the empty entries out of the chain that goes through an ordering table, and some that are not. Nothing calls it. */
/* 80016778 */ void order_table_skip_empty(uint32_t *table, int32_t entries);          // entries: 1 to 4128

/* ---- fades ------------------------------------------------------------------------------------------------------------------------ */

DATA(800b4bf0, uint8_t g_darkness)                      /* what is taken away from every color: 0 to 255, which is black */

/* 80015f58 */ void fade_draw(struct object *object);
/* 800160c4 */ void fade_in_process(int32_t wait);      /* begins after so many frames and takes 32 more */
/* 8001615c */ void fade_out_process(int32_t wait);     /* The picture stays black, until the level goes with all its objects. */

/* ---- the camera -------------------------------------------------------------------------------------------------------------------- */

DATA(80106918, struct object g_camera)                  /* only its first 0x88 bytes; `place` and `angles` are what counts */
DATA(800b54f0, struct matrix g_view)                    /* from the world to the picture: x across, y down, z away from it. Its first row is 3.2 */
                                                        /* times as long as that of a rotation, the second 2 times. */
DATA(800b4ef4, int32_t g_camera_shake)                  /* added to its height for this picture */
DATA(8009b188, struct point g_view_place)               /* where it is in this picture, shaken */
DATA(800b43d4, int16_t g_view_angles[3])                /* and where it looks to. Nobody reads this. */
DATA(800b43de, uint8_t g_view_kept)                     /* the view stays as it is. Only ever 0. */

/* 8001a8cc */ void view_set(void);                     /* makes g_view from the camera; then the enemies are looked at again, if that was asked for */

/* ---- what the level stands on, to look at ------------------------------------------------------------------------------------------- */

/* What the library's DivideF4 works with. It is longer than this. */
struct quad_divider {
    union {
        FIELD(0x00, int32_t times)                      /* how often it cuts a surface in halves */
        FIELD(0x04, int32_t width)                      /* 512 and 240: the picture */
        FIELD(0x08, int32_t height)
    };
};
DATA(801136c8, struct quad_divider g_quad_divider)
DATA(80106878, struct vector g_wall_place)              /* walls_show keeps these from one call to the next, for nobody */
DATA(80106898, struct matrix g_wall_view)
DATA(801068d8, struct vector g_floor_place)
DATA(801068f8, struct matrix g_floor_view)

/* They fill the walls in red and the floors in blue. level_draw calls them if g_show_surfaces is set, which only the makers of the
 * game did. A list has the number of its entries first. */
/* 8001b614 */ void walls_show(const uint16_t *list, int32_t brightness);              // brightness: 0 to 255
/* 8001bb14 */ void floors_show(const uint16_t *list, int32_t brightness);             // brightness: 0 to 255

#endif
