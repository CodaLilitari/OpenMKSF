/* Walls and floors: what nobody can go through, and what one can stand on.
 *
 * They are not what is drawn, but simpler surfaces of four corners. Those that belong together make a solid, which can move: a
 * door, or something that is pushed. Whoever moves one has to call solid_moved for it, and wall_tests_forget.
 *
 * All tests here ask whether a line crosses a surface; a body is a line that goes a little farther, by its radius. Only the
 * surfaces of the leaves where the line begins and ends are looked at, and for a long line those of a few places in between.
 * Coordinates are whole numbers without a fraction, as in a level's geometry.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKSF_WALLS_AND_FLOORS_H
#define MKSF_WALLS_AND_FLOORS_H

#include "game.h"
#include "level_geometry.h"

/* ---- surfaces and solids ----------------------------------------------------------------------------------------------- */

/* Its plane is where it is now, and points away from whom it stops: into the wall, or down. The corners are in coordinates of the
 * solid. If the solid cannot move, the surface is SURFACE_FIXED, and those are the level's. */
struct surface {
    union {
        SIZE(0x30)
        FIELD(0x00, struct short_vector corners[4])     /* one after the other, around it */
        FIELD(0x06, int16_t low_1)                      /* a SURFACE_RECTANGLE goes from here to high_1 on the first of its axes, */
        FIELD(0x16, int16_t high_1)
        FIELD(0x0E, int16_t low_2)                      /* and from here to high_2 on the second */
        FIELD(0x1E, int16_t high_2)
        FIELD(0x006, int16_t axis)                      /* the same place in any other one: AXIS_..., along which its plane points the most */
        FIELD(0x20, struct plane plane)
        FIELD(0x28, uint32_t flags)
        FIELD(0x2C, uint16_t camera_area)               /* FLOOR_FOR_CAMERA: the number of the area that keeps the camera in */
        FIELD(0x2E, uint16_t camera_ease)               /* and how slowly it goes there, in the lowest two bits, 0 for 3. But it is always 3. */
    };
};
enum {
    /* of walls */
    WALL_LADDER = 0x2,                                  /* one can climb up here */
    WALL_CAN_BE_PUSHED = 0x80,                          /* a crate */
    WALL_CAN_BREAK = 0x100,
    WALL_SPECIAL = 0xFFFFFF,                            /* any of these */
    /* of floors */
    FLOOR_KIND = 0xF,                                   /* 0 to 2: how steps on it sound; 3 on the dumpsters */
    FLOOR_CARRIES = 0x8,                                /* takes along whoever stands on it. No level has this. */
    FLOOR_BELT = 0x80,                                  /* nor this: it moves him along by itself */
    FLOOR_CEILING = 0x100,                              /* it can only be met from below: floor_at with g_ceilings_too */
    FLOOR_CAMERA_AREA = 0x8000,                         /* no floor, but a border for the camera. CAMERA_AREA_NUMBER is its number. */
    FLOOR_FOR_CAMERA = 0x80000,                         /* no floor either: above it the camera keeps to the area that it names */
    FLOOR_NOT_REAL = FLOOR_CAMERA_AREA | FLOOR_FOR_CAMERA,
    /* of both: the plane points along an axis, and the surface goes from low to high along the two others */
    SURFACE_ACROSS_Z = 0x10000000,
    SURFACE_ACROSS_Y = 0x20000000,
    SURFACE_ACROSS_X = 0x40000000,
    SURFACE_RECTANGLE = SURFACE_ACROSS_X | SURFACE_ACROSS_Y | SURFACE_ACROSS_Z
};
#define SURFACE_FIXED 0x80000000u
enum { AXIS_X = 1, AXIS_Y = 2, AXIS_Z = 4 };            /* surface.axis */

struct solid {
    union {
        SIZE(0x54)
        FIELD(0x00, struct matrix placed)               /* how it is turned, and where it is */
        FIELD(0x14, struct point place)                 /* the second half of that. At y = 32000 it is out of the way. */
        FIELD(0x28, int32_t surface_count)
        FIELD(0x2C, REF(struct surface) surfaces)
        FIELD(0x30, int32_t fixture)                    /* the number of the fixture it belongs to, or -1 */
        FIELD(0x44, struct point carries)               /* FLOOR_CARRIES: how far it goes in this frame */
        FIELD(0x50, int32_t number)                     /* perhaps that in the drawing the level was made in */
    };
};

/* 8002bf5c */ void solid_moved(struct solid *solid);   /* works out the planes of its surfaces from where it is now */
/* 8002bdfc */ void plane_from_edges(const struct point *edge, const struct point *next_edge, struct plane *plane);        /* but for its distance */

/* Where a line crosses the plane of a surface, and whether a point of that plane is on the surface. These two take minus the
 * coordinates, and give minus the point. */
/* 8002b428 */ int32_t surface_crossed(int32_t x0, int32_t y0, int32_t z0, int32_t x1, int32_t y1, int32_t z1, const struct surface *surface, int32_t *x, int32_t *y, int32_t *z);
/* 8002b720 */ int32_t surface_holds(int32_t x, int32_t y, int32_t z, const struct surface *surface, const struct solid *solid);
DATA(80113f30, struct vector g_surface_corners[4])      /* those of the last one that was not fixed, in the level */

/* ---- walls ------------------------------------------------------------------------------------------------------------- */

/* What the tests for walls find out beside their result. The direction goes from whoever is stopped into the wall. */
DATA(800b5188, int32_t g_wall_direction_x)              /* 4096 for 1 */
DATA(800b5190, int32_t g_wall_direction_z)
DATA(800b518c, int32_t g_wall_met_x)                    /* the point where the line met it, NO_WALL_MET if it did not */
DATA(800b5194, int32_t g_wall_met_z)
DATA(800b5198, int16_t g_wall_met)                      /* the number of the last solid that was WALL_SPECIAL */
enum { NO_WALL_MET = -32000 };

/* Would a body at `place` that comes from `from` touch a wall? 0 if not, 1 if so, or the flags of the nearest one if it is
 * WALL_SPECIAL. Bodies are met 45 above `from`, whatever the height of `place`. */
/* 80031cc8 */ int32_t wall_meets(const struct point *place, const struct point *from, int32_t radius);
/* 8002e2a4 */ int32_t wall_meets_character(const struct character *character, const struct point *place, const struct point *from, int32_t radius);  /* unless walls do not stop him */
/* 8002e2e0 */ int32_t wall_find(const struct point *place, const struct point *from, int32_t radius);   /* wall_meets without its memory */
/* 8002e75c */ int32_t wall_find_special(const struct point *place, const struct point *from, int32_t radius);   /* the flags of any WALL_SPECIAL there; 80000000h for a wall that is none */
/* 8002ead4 */ int32_t walls_count(const struct point *place, const struct point *from, int32_t radius);   /* those with no floor before them; 1000 for one seen from its front */
DATA(800b4688, int16_t g_no_walls)                      /* 0; else one can go through all of them. Nothing sets it. */

/* Keeps something as far as `radius` from all walls near it: `result` is where it goes instead of `place`, and may be the same
 * variable. Gives 1 if there was a wall. */
/* 8002dbe8 */ int32_t walls_keep_off(const struct vector *place, const struct point *from, struct vector *result, int32_t radius);
struct flat_point { int32_t x, z; };                    /* a place or a direction in the plane */
DATA(800b517c, int32_t g_walls_met_count)               /* how many it met, 4 at most. Not set to 0 if there were none. */
DATA(80114818, struct flat_point g_wall_directions[4])  /* and into each of them */

/* What wall_find found is kept for a while, since many ask the same again: a character that stands still, for one. */
struct wall_test {
    union {
        SIZE(0x48)
        FIELD(0x00, REF(struct wall_test) next)
        FIELD(0x04, REF(struct wall_test) previous)
        FIELD(0x08, struct point place)                 /* the question */
        FIELD(0x18, struct point from)
        FIELD(0x28, int32_t radius)
        FIELD(0x2C, int32_t result)                     /* and the answer */
        FIELD(0x30, int32_t direction_x)
        FIELD(0x34, int32_t direction_z)
        FIELD(0x38, int32_t met_x)
        FIELD(0x3C, int32_t met_z)
        FIELD(0x40, int16_t wall)
        FIELD(0x44, int32_t worth)                      /* up when it is asked for, down when another one is; at 0 it can go */
    };
};
enum { MOST_WALL_TESTS = 30 };

DATA(80113f98, struct wall_test g_wall_tests[30])
DATA(800b4690, REF(struct wall_test) g_kept_wall_tests)
DATA(800b4694, REF(struct wall_test) g_free_wall_tests)
DATA(800b4698, int32_t g_kept_wall_test_count)
DATA(800b469c, int32_t g_wall_test_worth)               /* 30: how much it goes up */
DATA(800b46a0, int32_t g_keep_no_wall_tests)            /* 0; else wall_meets is just wall_find */

/* 800319d0 */ void wall_tests_forget(void);            /* also puts 0 at the addresses 0 and 4: a pointer it uses is NULL */
/* 80031a8c */ struct wall_test *wall_test_new(void);
/* 80031b30 */ void wall_test_keep(struct wall_test *test);
/* 80031ac0 */ void wall_test_free(struct wall_test *test);
/* 80031b7c */ struct wall_test *wall_test_find(const struct wall_test *question);
/* 80031c64 */ void wall_tests_free_worthless(void);

/* ---- floors ------------------------------------------------------------------------------------------------------------ */

/* The highest floor at a place, from `below` under it to `above` over it (`above` is negative). Gives 0 if there is none, else its
 * flags together with those of others that were found first, or 1 if they have none. */
/* 8002ee10 */ int32_t floor_at(const struct point *place, const struct point *from, int32_t below, int32_t above, int32_t *height);
DATA(800b468a, int16_t g_ceilings_too)                  /* set around a call of floor_at that is about somebody's head */
DATA(800b5184, int16_t g_floor_kind)                    /* what floor_at found, FLOOR_KIND of it */
DATA(80114808, struct point g_floor_carries)            /* and its solid's `carries`, if it is FLOOR_CARRIES */
DATA(800b468c, int32_t g_highest_floor)                 /* the smallest height that floor_at has ever found for one that leans; nobody asks */

/* 80031370 */ int32_t floor_under(const struct point *place, int32_t *height, int32_t above);     /* any one, up to 1000 below */
/* 8002c41c */ int32_t fall_meets(const struct vector *place, const struct point *from, struct vector *result);  /* `result` is `place`, but not below a floor; 10h if there was one */
DATA(800b5180, int32_t g_belt_height)                   /* that of the last FLOOR_BELT that fall_meets saw */

/* The FLOOR_FOR_CAMERA at a place, NULL if there is none */
/* 80030dfc */ struct surface *camera_floor_at(const struct point *place, struct point *from, int32_t below, int32_t above, REF(struct solid) *solid);

/* ---- both -------------------------------------------------------------------------------------------------------------- */

/* For what flies: `result` is where it goes instead of `place`. Gives 0 if nothing is in its way, 10h for a floor, 1 for a wall and
 * the flags of a WALL_SPECIAL, or 80h if that is not near `from`. The last word of `result` can get any value. */
/* 8002cf0c */ int32_t flight_meets(struct vector *place, const struct point *from, struct vector *result, int32_t radius);
enum { FLIGHT_MEETS_WALL = 1, FLIGHT_MEETS_FLOOR = 0x10 };

/* Lines through the level: 1 if one meets something, else 0. `met` is the place, and is written only then. */
/* 8002ff50 */ int32_t line_blocked(const struct point *from, const struct point *to);
/* 800313f0 */ int32_t line_meets_floor(const struct point *from, const struct point *to, struct point *met);
/* 800314e4 */ int32_t shot_meets(const struct point *from, const struct point *to, struct point *met);
/* 8002fd38 */ int32_t look_meets(const struct point *from, int32_t distance, const struct matrix *direction, struct point *met);

/* The same for one list, as walls_near and floors_near give it: the nearest wall, or any floor. `met` may be NULL. */
/* 800303f0 */ int32_t walls_on_line(const struct point *from, const struct point *to, const uint16_t *walls, struct point *met);
/* 8003062c */ int32_t floors_on_line(const struct point *from, const struct point *to, const uint16_t *floors, struct point *met);

/* And for the lists of the places in between: these look in the middle of a piece of the line, and call themselves for its
 * halves, as long as the lists there are others than at the ends of the piece. They were to go no deeper than MOST_HALVINGS. But
 * they do not add 1 to the number at `depth`. They go on to the word behind it, and in the original that is anything on the stack,
 * so it may stop too early by chance. Here `depth` leads to a table that counts. */
enum { MOST_HALVINGS = 8 };
/* 800300c8 */ int32_t walls_on_line_halved(const int32_t *depth, const struct point *from, const struct point *to, const struct point *start, const uint16_t *at_start, const struct point *end, const uint16_t *at_end, struct point *met);
/* 8003025c */ int32_t floors_on_line_halved(const int32_t *depth, const struct point *from, const struct point *to, const struct point *start, const uint16_t *at_start, const struct point *end, const uint16_t *at_end, struct point *met);

/* 8002bdac */ int32_t objects_distance(const struct object *a, const struct object *b);     /* in the plane */

/* ---- nothing calls these any more -------------------------------------------------------------------------------------- */

/* 8002c380 */ int32_t limits_hold(const struct point *place, const int32_t limits[6]);     /* low and high for x, y and z, and 96 more */
/* 8002ca50 */ int32_t walls_keep_camera_off(const struct vector *place, const struct point *from, struct vector *result);  /* gives how many there were */
/* 8002f644 */ int32_t wall_on_way(const struct point *place, const struct point *from);    /* 1, or 2 if only met from behind */
/* 8002fa5c */ int32_t wall_within(const struct point *place, const struct point *from, int32_t radius);    /* the same */
/* 80030844 */ int32_t plain_wall_on_line(const struct point *from, const struct point *to, struct point *met);     /* the nearest that is not WALL_SPECIAL */
DATA(800b5178, REF(struct plane) g_plain_wall_plane)    /* that of the wall it found */

/* Conveyor belts: how high the one is on which somebody stands, and how far it takes him in a frame */
/* 800316c0 */ int32_t belt_at(const struct point *place, int32_t *height, struct point *way);
enum { BELT_MOVES = 0x8000, BELT_SPEED = 0xE00, BELT_WAY = 0x7000 };            /* flags of a FLOOR_BELT */
struct belt_way { int16_t x, pad, z, pad_2; };
DATA(8009e2bc, struct belt_way g_belt_ways[8])          /* all around, 4096 for 1 */

#endif
