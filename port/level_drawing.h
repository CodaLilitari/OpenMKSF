/* Drawing the level, and the lights that move in it.
 *
 * The level is an object of its own that has no parts. For each picture it asks the leaf where Jax is which others can be seen
 * from there, goes through the tree for those of them that are in front of the camera, and draws their faces; and all fixtures
 * that are near. Up to two moving lights fall on each leaf and each fixture.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKSF_LEVEL_DRAWING_H
#define MKSF_LEVEL_DRAWING_H

#include "game.h"
#include "level_geometry.h"
#include "picture_buffers.h"

/* ---- moving lights ----------------------------------------------------------------------------------------------------- */

struct moving_light {
    union {
        SIZE(0x40)                                      /* the two sets follow */
        FIELD(0x00, REF(struct moving_light) next)
        FIELD(0x04, struct vector place)
        FIELD(0x14, struct vector spread_from)          /* where it was when `leaves` and `fixtures` were worked out */
        FIELD(0x24, int16_t red)                        /* 4096 is all there can be */
        FIELD(0x26, int16_t green)
        FIELD(0x28, int16_t blue)
        FIELD(0x2E, int16_t reach_now)                  /* how far it shines in this picture, */
        FIELD(0x30, int16_t reach)                      /* how far at least, */
        FIELD(0x32, int16_t flicker)                    /* and how much may be added to that, by chance */
        FIELD(0x34, int16_t frames)                     /* 0: it stays, else how long it still burns */
        FIELD(0x38, REF(uint8_t) leaves)                /* the set of leaves that it may reach */
        FIELD(0x3C, REF(uint8_t) fixtures)              /* and that of fixtures */
    };
};
enum { NOT_SPREAD_YET = -32000 };                       /* in `spread_from` */

struct lit_by { REF(struct moving_light) lights[2]; int32_t count; };

DATA(800b515c, REF(struct moving_light) g_moving_lights)

/* 80029b54 */ struct moving_light *moving_light_new(void);
/* 80029cf4 */ void moving_lights_update(void);         /* those that have burnt down are freed */
/* 800290e0 */ void moving_light_spread(struct moving_light *light);
/* 80029bb8 */ void leaf_find_lights(const struct level_node *leaf, struct lit_by *result);
/* 80029c58 */ int32_t fixture_find_lights(int32_t fixture, REF(struct moving_light) lights[2]);   /* gives how many */  // fixture: 0 to 27
/* 80029e98 */ void light_above_jax_process(void);      /* an orange light goes with him; nothing starts it */

/* The light on what is no part of the level: that of the level's own lights, the moving ones, and what is there everywhere */
DATA(800b50c4, uint8_t g_level_light_red)               /* 32, what is there everywhere */
DATA(800b5155, uint8_t g_level_light_green)
DATA(800b5114, uint8_t g_level_light_blue)
enum { MOST_LIGHT = 144 };
/* 80029548 */ void light_at(const struct point *place, uint8_t *red, uint8_t *green, uint8_t *blue);
DATA(80113f10, int32_t g_light_squares[3])              /* what it uses on the way: how far the lamp is, squared, for x, y and z */
DATA(800b4fa4, int32_t g_light_distance)
DATA(800b5058, int32_t g_light_share)
DATA(800b505c, int32_t g_light_place)
DATA(800b5060, int32_t g_light_number)
DATA(800b5130, int32_t g_light_strength)

/* ---- drawing ----------------------------------------------------------------------------------------------------------- */

struct drawn_leaf { REF(struct level_face) faces; int32_t face_count; };

enum { MOST_DRAWN_LEAVES = 128, MOST_DRAWN_FACES = 2800 };
DATA(801132c8, uint8_t g_seen_leaves[1024])             /* the set of those that can be seen from where Jax is */
DATA(80113b10, struct drawn_leaf g_drawn_leaves[128])   /* and those of them in front of the camera, the nearest first */
DATA(80112cc8, struct lit_by g_drawn_leaf_lights[128])
DATA(800b5040, int32_t g_drawn_leaf_count)

DATA(800b45f8, ref g_draw_fixtures)                     /* fixtures_draw and leaves_draw */
DATA(800b45fc, ref g_draw_leaves)
DATA(800b4600, ref g_draw_after_level)                  /* draw_after_level_nothing; nobody calls it */

/* 80027ab0 */ void level_draw(struct object *object);
/* 800288d8 */ void leaves_find_drawn(int16_t node);    // node: 0 to 0
/* 80027ea0 */ void fixtures_draw(void);
/* 800286f0 */ void leaves_draw(void);
/* 800287f4 */ int32_t fixture_unseen(const struct short_vector *place, int16_t radius);
/* 80026b20 */ void draw_after_level_nothing(void);

/* These add packets for faces at `packets`, and give where the next one goes. `order` is that of g_picture. The GTE has the
 * matrix. Faces that are near are cut into four. With lights the GTE's other matrices are used to keep numbers in. */
/* 8002a000 */ ref faces_draw(const struct level_face *faces, int32_t count, REF(struct poly_gt4) packets, REF(uint32_t) order);     // count: 0 to 300
/* 8002a458 */ ref faces_draw_lit(const struct level_face *faces, int32_t count, REF(struct poly_gt4) packets, REF(uint32_t) order, const struct moving_light *light);     // count: 0 to 300
/* 8002a9f8 */ ref faces_draw_lit_twice(const struct level_face *faces, int32_t count, REF(struct poly_gt4) packets, REF(uint32_t) order, const struct moving_light *light, const struct moving_light *other);     // count: 0 to 300
DATA(800b5174, int32_t g_faces_drawn)                   /* counts them: five for one that is cut up, and none with a light on it */

DATA(800b464c, int32_t g_fog_near)
DATA(800b4650, int32_t g_fog_far)
DATA(800b4654, int32_t g_fog_distance)                  /* 200: that from the eye to the picture */

/* What fixtures_draw uses on the way */
DATA(800b4f90, struct short_vector g_fixture_middle)
DATA(80112c68, struct vector g_fixture_place)
DATA(80112c88, struct matrix g_fixture_view)
DATA(80112ca8, struct vector g_fixture_in_view)

/* ---- for those who made the game --------------------------------------------------------------------------------------- */

/* Shows what one can run into (1, in red) or stand on (2, in blue) around Jax. Nothing sets it. */
DATA(800b4648, int32_t g_show_surfaces)
DATA(800b50dc, REF(uint16_t) g_surfaces_shown)          /* the list of them, for walls_show and floors_show */

/* How long drawing the level took, in lines of the picture. Nobody asks. */
DATA(800b500c, uint32_t g_level_time)                   /* when the part began that is measured now */
DATA(800b516c, int32_t g_lines_for_finding)
DATA(800b50d0, int32_t g_lines_for_fixtures)
DATA(800b5090, int32_t g_lines_for_nothing)
DATA(800b50d4, int32_t g_lines_for_leaves)
DATA(800b513c, int32_t g_lines_for_level)

/* Numbers that are set for each picture and that nobody reads */
DATA(800b5094, ref g_level_packets_from)                /* where the first packet of the level went */
DATA(800b4614, int32_t g_nodes_visited)                 /* by leaves_find_drawn */
DATA(800b4fb0, int32_t g_level_draws)                   /* 1 */
DATA(800b5154, uint8_t g_level_was_drawn)               /* 0 until the first picture */
DATA(800b4608, int16_t g_level_zero_1)
DATA(800b460c, int32_t g_level_zero_2)
DATA(800b4610, int32_t g_level_zero_3)
DATA(800b4624, int32_t g_level_zero_4)
DATA(800b462c, int32_t g_level_zero_5)
DATA(800b4fa8, int32_t g_level_zero_6)
DATA(800b5144, int32_t g_level_zero_7)
DATA(800b5148, int32_t g_level_zero_8)
DATA(800b5170, int32_t g_level_zero_9)

/* The haze: the farther away a face is, the more its color turns to g_haze_color, which stays in the GTE. For a start a gray goes
 * all the way there, and is added to a second color that is black. Nobody uses what comes out of that. */
DATA(800b4660, int32_t g_haze_color[3])                 /* 32, 32, 32: nearly black, 4080 is white */
DATA(8009e2ac, uint32_t g_haze_gray)                    /* 808080h */
DATA(800b465c, int32_t g_haze_amount)                   /* 4096: all of it */
DATA(800b5028, uint32_t g_haze_packed[3])
DATA(80112cb8, int32_t g_haze_short[3])
DATA(800b4fc4, int32_t g_haze_result[3])
DATA(800b4fb4, int32_t g_haze_second_amount)            /* 0, as are these */
DATA(800b4fdc, int32_t g_haze_second_color[3])
DATA(800b5014, int32_t g_haze_base_red)
DATA(800b5018, int32_t g_haze_base_green)
DATA(800b5020, int32_t g_haze_base_blue)

/* The point 0, 0, 0 goes through the GTE without being moved. Nobody uses that either. */
DATA(8009e28c, struct matrix g_zero_point_view)         /* turns nothing, moves nothing */
DATA(800b4640, struct short_vector g_zero_point)
DATA(800b4fb8, int32_t g_zero_point_depth)
DATA(800b503c, uint32_t g_zero_point_in_picture)
DATA(800b5108, uint32_t g_zero_point_flags)

/* 256 shades for each of a number of steps on the way to black. The first share/8192 of the steps are not darker. No caller. */
/* 80029aa4 */ void fade_table_fill(uint8_t *table, int32_t steps, int32_t share);
DATA(800b4fac, int16_t g_fade_share)

#endif
