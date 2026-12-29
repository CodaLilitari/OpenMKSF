/* Objects: what is drawn, and the parts it is made of.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKSF_OBJECTS_H
#define MKSF_OBJECTS_H

#include "game.h"

DATA(801069a0, REF(struct object) g_objects)            /* those that are drawn, the first on the list first */
DATA(801069a4, ref g_before_objects)                    /* 0, as for the others */
DATA(80106a08, REF(struct object) g_other_objects)      /* those that something else draws */
DATA(80106a0c, ref g_before_other_objects)
DATA(80106a70, REF(struct part) g_free_parts)
DATA(80106a74, ref g_before_free_parts)
DATA(80107028, struct object g_animated)                /* the head of the list by next_animated */
DATA(800b4464, REF(struct object) g_free_characters)    /* objects that were given back, of 580 bytes */
DATA(800b4468, REF(struct object) g_free_things)        /* and of 152 */
DATA(800b4d38, uint32_t g_drawn_ids)                    /* only objects whose id has one of these bits are drawn, */
DATA(800b4d90, uint32_t g_animated_ids)                 /* and only those with one of these are animated */
DATA(800b4d3c, int32_t g_free_part_count)
DATA(800b4d40, int32_t g_most_objects)
DATA(800b4d44, int32_t g_object_count)
DATA(800b4d48, int32_t g_most_parts)
DATA(800b4d4c, int32_t g_part_count)

enum { MOST_OBJECTS = 64, MOST_PARTS = 8000, THING_BYTES = 152, CHARACTER_BYTES = 580 };

/* 8001a684 */ void free_parts_free(void);
/* 8001a784 */ void object_stop_animating(struct object *object);
/* 8001a7b0 */ void object_animate(struct object *object, struct object *after);
/* 8001a7cc */ void object_animate_last(struct object *object, struct object *list);
/* 8001a814 */ void objects_draw(void);
/* 8001ab74 */ void object_add_elsewhere(struct object *object);
/* 8001ab98 */ void objects_free_as_process(uint32_t id);
/* 8001abd0 */ int32_t objects_free(uint32_t id);
/* 8001ac34 */ void object_pools_free(void);
/* 8001aca8 */ void object_to_pool(REF(struct object) *pool, struct object *object);
/* 8001ad00 */ void object_free_as_process(struct object *object);
/* 8001ad34 */ void object_free(struct object *object);
/* 8001adc4 */ struct object *object_from_pool(REF(struct object) *pool, int32_t bytes);  // bytes: 0 to 200000
/* 8001ae24 */ struct object *object_memory(int32_t bytes);     // bytes: 100 to 200000
/* 8001aea4 */ struct object *object_new(int32_t bytes);        // bytes: 100 to 200000
/* 8001af24 */ struct object *object_find(uint32_t id);
/* 8001af68 */ void object_add(struct object *object);
/* 8001af8c */ void object_add_last(struct object *object);
/* 8001afb0 */ struct part *part_new(void);
/* 8001b0c0 */ void part_add(struct part *part, struct object *object);
/* 8001b120 */ void part_add_last(struct part *part, struct object *object);
/* 8001b190 */ void part_hang_as_process(struct part *part, struct part *on);
/* 8001b1d4 */ void part_hang(struct part *part, struct part *on);
/* 8001b234 */ void part_hang_last(struct part *part, struct part *on);
/* 8001b2a8 */ void part_take_off_as_process(struct part *part);
/* 8001b2dc */ void part_take_off(struct part *part);
/* 8001b40c */ void part_free(struct part *part);
/* 8001b468 */ void object_free_parts(struct object *object);
/* 8001b4b4 */ void part_free_parts(struct part *part);
/* 8001b500 */ void part_visit(struct part *part, ref visit, uint32_t a, uint32_t b);
/* 8001b58c */ void object_visit_parts(struct object *object, ref visit, uint32_t a, uint32_t b);
/* 8001b5fc */ void part_belongs_to(struct part *part, ref object);
/* 8001b604 */ void part_belongs_to_nobody(struct part *part);
/* 8001b60c */ void draw_nothing(struct object *object);

#endif
