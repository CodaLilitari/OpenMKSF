/* Drawing meshes: what is made of flat faces with a texture on each (model_files.h). Things, items, the sky, the pieces of
 * somebody who is blown up, and the rigid parts of a body.
 *
 * Whoever draws first sets the GTE to the matrix of the thing in the view. Then each face becomes a packet for the GPU, and goes
 * into the picture's ordering table by its depth.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKSF_DRAW_MESHES_H
#define MKSF_DRAW_MESHES_H

#include "game.h"
#include "inventory.h"                                  /* struct item_object */
#include "library.h"
#include "model_files.h"
#include "picture_buffers.h"

/* ---- faces and meshes ------------------------------------------------------------------------------------------------------------- */

/* Both make the packet for a face and answer it, or NULL if it faces away or is too near. Whoever calls links it in. The second one
 * makes each corner the brighter the nearer it is, and does not look at `colors`. */
/* 80058a84 */ struct poly_gt4 *face_packet(const struct model_face *face, const struct color *color, int32_t *depth);
/* 80057ea0 */ struct poly_gt4 *face_packet_by_depth(const struct model_face *face, const struct color *colors, int32_t *depth);

/* 80058558 */ void mesh_draw(const struct mesh *mesh);
/* 80058650 */ void mesh_draw_in_color(const struct mesh *mesh, const struct color *color);
/* 80058854 */ void mesh_draw_translucent(const struct mesh *mesh);
/* 80058748 */ void mesh_draw_translucent_in_color(const struct mesh *mesh, const struct color *color);  /* nothing calls it */
/* 8005841c */ void mesh_draw_on_body(const struct mesh *mesh);                 /* a rigid part of the character that is being drawn */

/* All meshes of a model, with the matrix that the GTE has now, into any ordering table but no deeper than its last entry */
/* 800578bc */ void model_draw(int32_t number, uint32_t *order, int32_t last);  // number: 0 to 94
/* 80057bac */ void model_draw_by_depth(int32_t number, uint32_t *order, int32_t last);  /* with face_packet_by_depth */  // number: 0 to 94

/* ---- objects: each of these is `draw` of some ---------------------------------------------------------------------------------------- */

/* Where an object is as the camera sees it. The GTE gets that too; but if nothing of it is in view, the result is false. */
int object_see(const struct object *object, struct matrix *seen);

/* 80056e6c */ void thing_draw(const struct object *thing);
/* 800581a0 */ void thing_draw_translucent(const struct object *thing);         /* nothing uses it */
/* 80056f10 */ void item_draw(struct item_object *item);                        /* also turns it, and gives it to the player if he is there */
/* 800574e4 */ void debris_draw(struct item_object *piece);                     /* the darker the farther away; the ring of a shock wave as well */
/* 800577e8 */ void sky_draw(struct item_object *sky);  /* behind everything, always around the camera */
/* 800576b4 */ void sky_draw_mesh(const struct item_object *sky);

/* Nothing uses these. They are for objects of an earlier kind, with a mesh at 0x248, where none has anything now. */
GONE(8005719c, "draws a thing in the light of the place where it is")
GONE(80057408, "draws a thing whose parts have meshes of their own")
GONE(80057334, "draws one of those parts, or what hangs on it")
GONE(80056d5c, "goes through the parts of a thing and draws nothing")
GONE(80056dd0, "goes through what hangs on one of them")

#endif
