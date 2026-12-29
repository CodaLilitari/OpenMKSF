/* A light that turns around Jax's arms before the last blow of a kombo.
 *
 * It is made of four models, two rings on each arm (cyl_r.lvl and cyl_l.lvl). Their texture shows eight pictures of light in turn,
 * which are copied over it in the video memory. The light on all that is near gets brighter meanwhile.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKSF_ARMS_GLOW_H
#define MKSF_ARMS_GLOW_H

#include "game.h"
#include "library.h"

enum { RING_MODEL_RIGHT = 82, RING_MODEL_LEFT = 83 };   /* rows of g_model_files */
enum { ARMS_GLOW_PICTURES = 8, FIRST_ARMS_GLOW_PICTURE = 80 };                  /* textures, counted from g_glow_first_texture */

DATA(800b537a, int16_t g_ring_texture)                  /* the texture of "cyl_r", and its palette */
DATA(800b5378, int16_t g_ring_palette)                  /* nobody reads it, nor the next palette */
DATA(800b5362, int16_t g_glow_first_texture)            /* that of "fxmaps", as g_particle_first_texture */
DATA(800b5360, int16_t g_glow_first_palette)
DATA(800b538e, int16_t g_glow_picture)                  /* 0 to 7 */
DATA(800b4940, struct short_vector g_ring_place)        /* how the rings lie on the arms: these are all 0 */
DATA(800b4938, struct short_vector g_ring_angles)

/* 8006422c */ void arms_glow_find_textures(void);      /* with a level */
/* 80064654 */ void cue_arms_glow(struct object *object, int16_t frames);       /* in the script of animation 172 (script_cues.h); only for the player */
/* 80064324 */ void arms_glow_process(struct object *object, int32_t unused_1, int32_t unused_2, int32_t frames);  // frames: 0 to 400
/* 8006427c */ void arms_glow_draw(struct object *object);                      /* the object is there only for this: to copy the picture */

#endif
