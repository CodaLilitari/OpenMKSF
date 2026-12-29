/* Objects that are made of models: the parts of a body and what it hangs together by, and where all of it stands.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKSF_MODEL_OBJECTS_H
#define MKSF_MODEL_OBJECTS_H

#include "game.h"
#include "model_files.h"

/* ---- skeletons --------------------------------------------------------------------------------------------------------- */

/* What the joints of a body are, for each kind. The files do not say it. */
struct bone {
    int8_t on;                                          /* the joint it hangs on, -1 for the body as a whole */
    int8_t limb;                                        /* LIMB_..., -1 for none */
};
DATA(800a0c24, struct bone g_skeleton_body[20])         /* all have a few empty ones at the end */
DATA(800a0c4c, struct bone g_skeleton_body_2[20])
DATA(800a0c74, struct bone g_skeleton_tasia[22])
DATA(800a0ca0, struct bone g_skeleton_with_flaps[24])
DATA(800a0cd0, struct bone g_skeleton_tremor[24])
DATA(800a0d00, struct bone g_skeleton_short_body[16])
DATA(800a0d20, struct bone g_skeleton_short_body_2[16])
DATA(800a0d40, struct bone g_skeleton_goro[28])

/* ---- objects of them --------------------------------------------------------------------------------------------------- */

/* The new object is nowhere yet, and on no list. */
/* 80038d1c */ struct object *model_object_new_as_process(const struct model *model);
/* 80038d54 */ struct object *model_object_new(const struct model *model);
/* 80038f68 */ struct object *thing_object_new(const struct model *model);
/* 80038ffc */ struct object *sky_object_new(const struct model *model);
/* 800390b4 */ struct object *item_object_new(const struct model *model);

/* The model of a body is a struct model that has no meshes, but a skin. */
struct body_model { int32_t no_meshes[2], kind; REF(struct skin) skin; };

/* 8003916c */ struct object *body_object_new(const struct body_model *model, const struct bone *skeleton);
/* 800396e4 */ void body_build(const struct body_model *model, const struct bone *skeleton, struct object *body, const ref *parts);  /* the same with an object and parts that are there. Nothing calls it. */

/* Gives a body the build of another one, so that a throw that was made for that fits. It is asked for that of model 0, which
 * was perhaps Jax once. That is a shadow now, so nothing happens. */
/* 80038eb4 */ void body_take_build(const struct model *of, struct object *body);
/* 800395d4 */ void body_set_places(const struct body_model *of, const struct bone *skeleton, struct object *body);

/* Finds the parts for `limbs` again. Nothing calls these two. */
/* 80039b90 */ void body_find_limbs_as_process(struct object *body);
/* 80039bc4 */ void body_find_limbs(struct object *body);
/* 80039c08 */ void part_is_limb(struct part *part, struct object *body);       /* for object_visit_parts */

/* ---- tracks of a body -------------------------------------------------------------------------------------------------- */

/* 80039c30 */ void body_limbs_to_track(struct object *body, const int16_t *limbs, int32_t track);       /* limbs up to a 0. As animation_limbs_take, but also from a higher track. Nothing calls it. */
/* 80039c60 */ void body_copy_track(struct object *body, int32_t from, int32_t to);     // from: 0 to 2, to: 0 to 2
/* 80039cb8 */ void animation_track_copy(const struct animation_track *from, struct animation_track *to);

/* How the limbs of a track turn: by angles that somebody sets, by the quaternions of a motion, by matrices that are ready */
/* 80039e68 */ void part_set_matrix(struct part *part, ref find_matrix, int32_t track);         /* for object_visit_parts */
/* 80039de4 */ void body_turns_by_quaternions_as_process(struct object *body, int32_t track);   // track: 0 to 2
/* 80039e38 */ void body_turns_by_quaternions(struct object *body, int32_t track);              // track: 0 to 2; nothing calls it, nor these
/* 80039d3c */ void body_turns_by_angles_as_process(struct object *body, int32_t track);        // track: 0 to 2
/* 80039d9c */ void body_turns_by_angles(struct object *body, int32_t track);                   // track: 0 to 2
/* 80039e9c */ void body_turns_by_matrices_as_process(struct object *body, int32_t track);      // track: 0 to 2

/* ---- where they stand -------------------------------------------------------------------------------------------------- */

/* An object has one of these in `find_matrix`, and each part too. It gives the matrix that leads from there to the camera with
 * g_view as `view`, or to the world with g_no_turn. For a part, `on` is the matrix of what it hangs on. They are only called
 * through those addresses, and leave `view` or `on` in the GTE. */

/* 80039ef0 */ void object_matrix(const struct object *object, const struct matrix *view, struct matrix *result);
/* 8003a260 */ void object_matrix_smooth(const struct object *object, const struct matrix *view, struct matrix *result);       /* at drawn_place, which follows its place a little later: for the player */
/* 8003a088 */ void object_matrix_stretched(const struct object *object, const struct matrix *view, struct matrix *result);    /* for a ring that grows. It is a struct item_object. */

/* 8003a8bc */ void part_matrix_by_quaternion(const struct part *part, const struct matrix *on, struct matrix *result);
/* 8003a404 */ void part_matrix_zyx(const struct part *part, const struct matrix *on, struct matrix *result);  /* these by angles, in one order or another */
/* 8003a59c */ void part_matrix_xyz(const struct part *part, const struct matrix *on, struct matrix *result);
/* 8003abd4 */ void part_matrix_yxz(const struct part *part, const struct matrix *on, struct matrix *result);  /* for a weapon in a hand */
/* 8003a734 */ void part_matrix_ready(const struct part *part, const struct matrix *on, struct matrix *result);        /* it has its matrix in place of all from `place` on, seen from the world; `on` does not count */
/* 8003aa3c */ void part_matrix_steady(const struct part *part, const struct matrix *on, struct matrix *result);       /* it goes with what it hangs on, but does not turn with it. Nothing calls it. */
/* 8003ad6c */ void part_matrix_steady_tipped(const struct part *part, const struct matrix *on, struct matrix *result);        /* the same, and tipped over */

/* 8003aff8 */ void quaternion_to_matrix(const struct quaternion *quaternion, struct matrix *result);      /* only the turn */

#endif
