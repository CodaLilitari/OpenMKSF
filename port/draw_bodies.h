/* Drawing bodies: characters and their shadows.
 *
 * A character has one skin over all its limbs. Each limb moves its own points of the skin to where they are in the view; then
 * the faces between the points are drawn. They go into a small ordering table of the body's own first, and that as a whole
 * into the picture's. Near the camera every point has a color of its own, farther away the whole body has one.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKSF_DRAW_BODIES_H
#define MKSF_DRAW_BODIES_H

#include "character_making.h"                           /* struct shadow */
#include "draw_meshes.h"
#include "game.h"
#include "library.h"
#include "model_files.h"                                /* struct skin */

/* A point of the skin once it is known where it is on the screen */
struct shown_point {
    int16_t x, y;
    int32_t depth;                                      /* only the lower half is read */
    struct color color;
};
DATA(80114dc0, struct shown_point g_shown_points[400])  /* of the body that is being drawn. There is room for 408. */

/* The body that is being drawn */
DATA(800b52e0, int32_t g_body_nearest)                  /* 32000: nothing lowers it */
DATA(800b52e4, int32_t g_body_farthest)                 /* the depth of its farthest point, >> 2 as in ordering tables */
DATA(800b52e8, int32_t g_body_thickness)                /* the difference; nothing reads it */
DATA(800b52ec, REF(uint32_t) g_body_order)              /* its ordering table, a part of picture.character_order_table: 128 entries, */
                                                        /* the last one for the farthest point */
/* Its entry for a depth in the view. What is much nearer than the farthest point goes before the table, into that of the last body. */
static inline uint32_t *body_order_entry(int32_t depth) {
    enum { LAST = 127 };
    int32_t entry = depth - g_body_farthest + LAST + 1;
    return AT(uint32_t, g_body_order) + (entry < LAST ? entry : LAST);
}

DATA(800b52f0, int32_t g_body_blue)                     /* the light it stands in, less so much for its distance */
DATA(800b52f4, int32_t g_body_green)
DATA(800b52f8, int32_t g_body_red)

/* 80058c6c */ void body_draw(struct object *body);     /* object.draw of all characters */
/* 80058cb0 */ void body_draw_near(struct object *body);
/* 800595fc */ void body_draw_far(struct object *body);

/* Moves the points of a limb, and of all that hangs on it, into the view. `on` is the matrix of what it hangs on. A limb with a mesh
 * of its own is drawn at once. */
/* 80058f48 */ void limb_show_near(const struct part *limb, const struct matrix *on, const struct short_vector *points, struct shown_point *shown);
/* 80059890 */ void limb_show_far(const struct part *limb, const struct matrix *on, const struct short_vector *points, struct shown_point *shown);
/* 8005905c */ void skin_show_near(const struct matrix *limb, const struct short_vector *points, struct shown_point *shown, int32_t count);
/* 800599a4 */ void skin_show_far(const struct matrix *limb, const struct short_vector *points, struct shown_point *shown, int32_t count);

/* 800592ec */ void skin_draw_near(const struct skin_face *faces, const struct shown_point *shown, const struct short_vector *points, int32_t count);  // count: 0 to 400
/* 80059b64 */ void skin_draw_far(const struct skin_face *faces, const struct shown_point *shown, const struct short_vector *points, int32_t count);  // count: 0 to 400

/* ---- shadows ------------------------------------------------------------------------------------------------------------------------- */

/* A shadow is a flat square on the floor: a struct shadow (character_making.h). */
/* 80058244 */ void shadow_draw(const struct object *shadow);
/* 8005833c */ void shadow_draw_smaller(const struct object *shadow);           /* nothing uses it */
/* 80058960 */ void shadow_draw_square(const struct mesh *mesh, const struct object *of, int32_t size, int32_t depth);

#endif
