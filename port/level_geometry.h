/* The geometry of a level: what it is built of, and what is where.
 *
 * It comes in a file of its own (*.bsp), is read as a whole, and stays where it was read. What was a number in the file is
 * then an address. Everything has a count of 32 bits in front, but for the three tables of the leaves, which share one:
 *
 *     name of 16 bytes, nodes, faces,
 *     surfaces of walls, walls, surfaces of floors, floors,
 *     lights, fixtures,
 *     leaves: where the walls, the floors, the lights of each begin in the next three,
 *     lists of walls, lists of floors, lists of lights,
 *     (the bytes of a set of leaves; no count,) sets of leaves, spots, zones
 *
 * All coordinates count from the same point. x and z lie in the plane, and y grows downwards.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKSF_LEVEL_GEOMETRY_H
#define MKSF_LEVEL_GEOMETRY_H

#include "game.h"

/* ---- the tree of nodes ------------------------------------------------------------------------------------------------- */

/* How far a place is from a plane: its x times that of the plane, and y and z likewise, with 12 bits behind the point, and then
 * `distance` added. That is negative on the one side and positive on the other. */
struct plane { int16_t x, y, z, distance; };

/* A node is a part of the level, the first one all of it. Its plane divides it in two, until there are only leaves left: a room
 * each, or a part of one. */
struct level_node {
    union {
        SIZE(0x24)
        FIELD(0x00, int16_t face_count)                 /* what is to be drawn of a leaf */
        FIELD(0x02, int16_t first_face)
        FIELD(0x08, int16_t negative)                   /* the node on that side of the plane, -1 if there is none */
        FIELD(0x0A, int16_t positive)
        FIELD(0x0C, int16_t leaf)                       /* the leaf's number, negative if this is none */
        FIELD(0x0E, uint16_t seen)                      /* where in g_seen_sets the leaves are that one sees from it, in words */
        FIELD(0x10, int16_t light_note)                 /* 100 if level_nodes_note_light has been here */
        FIELD(0x12, int16_t light)                      /* and for which light */
        FIELD(0x14, int16_t center[3])                  /* the ball around all that is in it */
        FIELD(0x1A, int16_t radius)
        FIELD(0x1C, struct plane plane)
    };
};

struct geometry_file {
    union {
        SIZE(0x14)
        FIELD(0x00, char name[16])                      /* also that under which its textures were loaded */
        FIELD(0x10, int32_t node_count)                 /* the nodes follow */
    };
};

DATA(800b506c, REF(struct level_node) g_level_nodes)
DATA(800b5124, int32_t g_level_node_count)
DATA(800b5064, REF(struct geometry_file) g_geometry_file)
DATA(800b50a4, REF(struct geometry_file) g_geometry_file_memory)                /* the same, for the next file that takes its place */
DATA(800b5138, ref g_geometry_file_unused)              /* its address is given to those who load the file, for nothing */

/* 80026b28 */ void level_geometry_load(const char *name, REF(struct level_node) *nodes, ref *unused, int32_t bytes);  // bytes: 0 to 400000
/* 80026bcc */ void level_geometry_exchange(const char *name, REF(struct level_node) *nodes, ref *unused);    /* Warehouse has four files */
/* 80026c60 */ void level_geometry_prepare(REF(struct geometry_file) file, REF(struct level_node) *nodes);

/* Sets have a bit for each member, the lowest one of a byte first. */
DATA(800b5034, REF(uint8_t) g_seen_sets)                /* what can be seen from each leaf */
DATA(800b514c, int32_t g_seen_sets_bytes)
DATA(800b4fd0, int32_t g_leaf_set_bytes)                /* a set of leaves takes that much when it is not packed */
DATA(800b50cc, int32_t g_fixture_set_bytes)             /* and a set of fixtures */
DATA(800b511c, uint32_t g_unpacked_from)                /* where the bytes of the last set began that was unpacked */

/* 8002790c */ const uint8_t *level_seen_from(const struct point *place, int32_t node);  /* the place must have been given to gte_measure_from */  // node: 0 to 0
/* 80029994 */ void leaf_set_unpack(const uint8_t *packed, uint8_t *leaves);
/* 8002860c */ void gte_measure_from(const struct point *place);    /* puts it into the GTE's light matrix: then gte_measure says how far it is */
static inline int32_t gte_measure(const struct plane *plane) {                  /* from a plane, below 0 on the negative side */
    gte_set(GTE_IR1, plane->x);
    gte_set(GTE_IR2, plane->y);
    gte_set(GTE_IR3, plane->z);
    gte_do(GTE_MVMVA(1, 1, 3, 3, 1));
    return (int32_t)gte_get(GTE_MAC1) + plane->distance;
}
/* 80028680 */ void gte_measure_test(void);             /* nothing calls it */
DATA(80113b00, int32_t g_measure_test[3])

/* ---- what is where ----------------------------------------------------------------------------------------------------- */

/* The walls, floors and lights of a leaf are a list: how many there are, and then their numbers. */
DATA(800b5128, REF(uint16_t) g_leaf_walls)              /* for each leaf: where in g_wall_lists its list begins */
DATA(800b5068, REF(uint16_t) g_wall_lists)
DATA(800b4fa0, REF(uint16_t) g_leaf_floors)
DATA(800b50ec, REF(uint16_t) g_floor_lists)
DATA(800b4f98, REF(uint16_t) g_leaf_lights)
DATA(800b50e0, REF(uint16_t) g_light_lists)

/* 80028d44 */ const uint16_t *walls_near(const struct point *place);       /* these are NULL outside of all leaves */
/* 80028e74 */ const uint16_t *floors_near(const struct point *place);
/* 80028fa4 */ const uint16_t *lights_near(const struct point *place);      /* for a point 128 higher */

DATA(800b4fd4, REF(struct solid) g_walls)               /* what one cannot go through: walls_and_floors.h */
DATA(800b5074, int32_t g_wall_count)
DATA(800b5080, REF(struct solid) g_floors)              /* what one can stand on */
DATA(800b50f4, int32_t g_floor_count)
DATA(800b4ff8, REF(struct surface) g_floor_surfaces)    /* those of all floors, one after the other */
DATA(800b50a0, int32_t g_floor_surface_count)

/* A lamp that hangs in the level. The faces have its light in their colors; this is for what moves among them. */
struct level_light {
    union {
        SIZE(0x18)
        FIELD(0x00, struct point place)
        FIELD(0x0C, struct color color)
        FIELD(0x10, int32_t strength)                   /* 4096 is as bright as the color */
        FIELD(0x14, int32_t reach)                      /* with 12 bits behind the point */
    };
};
DATA(800b4fe8, REF(struct level_light) g_level_lights)
DATA(800b508c, int32_t g_level_light_count)

/* Things built into the level that can move, break or change: doors, dumpsters, crates, switches, windows. */
struct fixture {
    union {
        SIZE(0x9C)
        FIELD(0x00, int32_t face_count)
        FIELD(0x04, REF(struct level_face) faces)       /* around its own middle */
        FIELD(0x0C, int16_t angles[3])                  /* as it was built in */
        FIELD(0x14, struct point pushed_from)           /* where it was when somebody began to push it */
        FIELD(0x20, struct matrix placed)               /* how it is turned, and where it is */
        FIELD(0x34, struct point place)                 /* the second half of that */
        FIELD(0x44, uint32_t flags)
        FIELD(0x4C, int32_t cleared)                    /* set to 0 when the level is loaded */
        FIELD(0x54, int32_t solid)                      /* the number of its solid, -1 for none: in g_walls, or in g_floors if it is there to stand on */
        FIELD(0x58, int32_t other_solid)                /* and of a second one, in the other list: the top of a crate, or the wall that keeps him from */
                                                        /* falling until a bridge has turned */
        FIELD(0x058, int32_t rare_chunk)                /* if it can break, the fixture that one in four or fewer of its chunks look like, */
        FIELD(0x5C, int32_t chunk)                      /* and the one for all others. If both are -1 none are drawn. */
        FIELD(0x60, int32_t broken)                     /* the one that it looks like when it is broken, -1 if nothing is left */
        FIELD(0x64, uint32_t toughness)                 /* FIXTURE_NEEDS_BLAST */
        FIELD(0x68, int32_t strength)                   /* goes down with each blow. Below -1024 it breaks. */
        FIELD(0x70, int32_t drawn)                      /* it was near enough for the last picture */
        FIELD(0x74, struct short_vector low)            /* how far it can be pushed: it stays between these places */
        FIELD(0x7C, struct short_vector high)
        FIELD(0x84, char name[24])                      /* from the drawing it was made in */
    };
};
enum { FIXTURE_HIDDEN = 1 };                            /* fixture.flags */
enum { FIXTURE_NEEDS_BLAST = 0x100 };                   /* fixture.toughness: a force below 2048 does nothing to it */

DATA(800b5070, REF(struct fixture) g_fixtures)
DATA(800b50e8, int32_t g_fixture_count)

/* Boxes in which something happens, or Jax can do something. The level's own data refer to them by number. */
struct zone { int16_t x, y, z, pad; uint16_t width, height, depth, pad_2; };    /* x and z are its middle, y its bottom */
DATA(800b4fd8, REF(struct zone) g_level_zones)
DATA(800b5088, int32_t g_level_zone_count)
DATA(800b509c, REF(struct short_vector) g_level_spots)  /* places that the level's functions need */
DATA(800b5100, int32_t g_level_spot_count)

/* The place where Jax starts, or starts again */
DATA(801196b0, struct vector g_start_place)
DATA(801196a0, struct vector g_start_angles)
/* 80029f6c */ void player_to_start(void);

/* ---- faces: what is drawn ---------------------------------------------------------------------------------------------- */

/* Four corners, and the rest as the GPU takes it. The file has the numbers of the palette and the texture instead, counted from the
 * level's first ones, and there they come before uv_0 and uv_1. */
struct level_face {
    union {
        SIZE(0x38)
        FIELD(0x00, struct short_vector corners[4])     /* one after the other, around the face */
        FIELD(0x06, uint16_t uv_2)                      /* the place in the texture for each corner: x, and 256 times y */
        FIELD(0x0E, uint16_t uv_3)
        FIELD(0x20, uint16_t uv_0)
        FIELD(0x22, uint16_t palette)
        FIELD(0x24, uint16_t uv_1)
        FIELD(0x26, uint16_t texture_page)
        FIELD(0x28, struct color colors[4])             /* with the light that falls there */
    };
};
DATA(800b5104, REF(struct level_face) g_level_faces)
DATA(800b5000, int32_t g_level_face_count)
DATA(800b4ffe, int16_t g_level_first_texture)
DATA(800b4ffc, int16_t g_level_first_palette)

/* 80027040 */ void level_faces_find_textures(void);    /* from numbers to what the GPU takes (texture_files.h) */

/* ---- odds and ends that nothing calls ---------------------------------------------------------------------------------- */

struct standing_box { int32_t x, y, z; int16_t width, height, depth, pad; };    /* like a zone */
DATA(800b50ac, struct point g_light_noted)              /* what level_nodes_note_light was last called with */

/* 80027734 */ int32_t plane_behind(const struct plane *plane, const struct point *place);      /* 1 on the negative side */
/* 80027794 */ int32_t plane_near(const struct plane *plane, const struct point *place, int32_t within);    /* level_nodes_note_light calls it */
/* 80027800 */ int32_t box_holds(const struct point *place, const struct standing_box *box);
/* 800278a4 */ void bits_join(uint32_t *bits, const uint32_t *with, int32_t words);     // words: 0 to 256
/* 800278d8 */ void level_nodes_forget_lights(void);
/* 8002848c */ void level_nodes_note_light(int32_t x, int32_t y, int32_t z, int32_t light, int32_t node);   /* those that are nearer than 2 to the power of `light` */  // light: 0 to 31
/* 8002b30c */ void matrix_turn(const struct matrix *m, const struct short_vector *v, struct short_vector *result);
/* 8002b3dc */ int32_t short_vectors_product(const struct short_vector *a, const struct short_vector *b);

#endif
