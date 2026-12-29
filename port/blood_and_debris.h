/* What comes apart: people and walls.
 *
 * What blows, shots and explosions do to a body, blood and pieces of it; then the parts of the level that a blast breaks, the
 * chunks they fly away in, and sparks. Chunks and sparks have a pool each, which is given out by a process that moves them. An
 * object of that process draws them, if the ball they all are in is in the picture.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKSF_BLOOD_AND_DEBRIS_H
#define MKSF_BLOOD_AND_DEBRIS_H

#include "fight_streaks.h"                              /* struct blood_burst */
#include "game.h"
#include "level_geometry.h"                             /* struct fixture */
#include "library.h"

/* ---- blood ------------------------------------------------------------------------------------------------------------- */

/* 8005e974 */ void blood_spray(const struct point *place, const struct short_vector *way);
/* 8005ec44 */ void blood_cloud(const struct point *place);
/* 8005ee94 */ void blood_cloud_small(const struct point *place);
/* 8005f720 */ void blood_drop_from_above(const struct point *place);           /* nobody calls it */
/* 80062714 */ void blood_burst_draw(const struct blood_burst *burst);          /* what blood_burst_process makes where a blow lands */

/* 8005e7a4 */ void wounds_drip_process(void);          /* blood from the player's fists and feet, by g_wounds. Nobody starts it. */
DATA(800b5348, uint16_t g_wounds)                       /* 1 the left fist, 2 the right one, 4 the left foot, 8 the right one. It is always 0. */

/* ---- shots ---------------------------------------------------------------------------------------------------------------- */

/* Processes, for the one who was hit */
/* 80062964 */ void head_shot_bleeds_process(struct character *character);
/* 80062ab0 */ void shotgun_throws_back_process(struct character *character, int32_t damage);  /* from close by: it flies for up to 10 frames, as long as no wall and no step stops it, and bleeds from the belly for 60 */

DATA(800b5370, struct short_vector g_shotgun_push)      /* how far it flies in a frame. character_shoot sets it. */

/* ---- explosions --------------------------------------------------------------------------------------------------------------- */

/* 80062810 */ void character_hit_by_blast(struct character *character, const struct point *from, int32_t stays_whole, int32_t burnt);  // stays_whole: 0 to 1, burnt: 0 to 1
/* With `burnt` the pieces are black, and there is no blood. */
/* 8005dab8 */ void character_bursts(struct character *character, int32_t burnt);  // burnt: 0 to 1
/* 8005de38 */ void character_bursts_toward_player(struct character *character, int32_t burnt);  /* nobody calls it */  // burnt: 0 to 1
/* 8005e488 */ struct object *flying_object_new(int32_t model, const struct point *place);  /* a piece of somebody, or the ring of a shock wave: a struct item_object */  // model: 66 to 90

enum { SHOCK_WAVE_MODEL = 90 };                         /* its row in g_model_files */

DATA(800ab0c8, uint16_t g_body_pieces[9])               /* models: legs, ribs, a head, arms, meat. Only the second to the eighth are taken. */

/* ---- breaking a part of the level ---------------------------------------------------------------------------------------- */

/* 80062578 */ int32_t blast_breaks(const struct point *place, int32_t radius, int32_t force);  /* 1: something breaks, -1: it is only weaker now, 0: nothing is there */
/* 80061d4c */ void fixture_breaks_process(int32_t fixture, const struct vector *speed);  // fixture: 0 to 255
/* Each of its faces gives 16 chunks. But it goes from one face to the next by 40 bytes, not 56: only the first is right. */
/* 80061db0 */ void fixture_shatter(int32_t fixture, int32_t rare_chunk, int32_t chunk, const struct vector *speed, const struct color *color);  // fixture: 0 to 255
/* 800626fc */ int32_t difference_or_0(int32_t a, int32_t b);                   /* a - b, but never less than 0. Nobody calls it. */

DATA(801160e8, struct vector g_breaking_speed)
DATA(800b5328, struct color g_breaking_color)           /* is set, but nothing reads it */

/* ---- chunks ------------------------------------------------------------------------------------------------------------------- */

struct chunk {
    union {
        SIZE(52)
        FIELD(0x00, REF(struct chunk) next)
        FIELD(0x04, int16_t turns)                      /* until it is gone; a turn is two frames */
        FIELD(0x08, struct vector place)                /* 12 bits behind the point. The lower halves are its angles as well. */
        FIELD(0x18, struct vector speed)
        FIELD(0x28, ref model)                          /* a struct fixture or a struct mesh: both begin with their faces. 0: it is not drawn. */
        FIELD(0x2C, struct color color)
        FIELD(0x30, uint16_t flags)                     /* CHUNK_... */
    };
};
enum {                                                  /* chunk.flags */
    CHUNK_OF_LEVEL = 1,                                 /* its model is a fixture, with faces of 56 bytes */
    CHUNK_OF_THING = 2,                                 /* or a mesh, with faces of 36. Only chunks_fall_process has these, which nothing starts. */
    CHUNK_SMOKES = 4                                    /* perhaps, where it lands */
};
enum { MOST_CHUNKS = 64 };

/* 80061af8 */ void chunks_process(void);               /* the levels start it in which something can break */
/* 80061568 */ void chunks_draw(void);
/* 80061d1c */ struct chunk *chunk_new(void);           /* on the list already; NULL if there is none left */

DATA(800b5338, REF(struct chunk) g_chunks)
DATA(800b5358, REF(struct chunk) g_free_chunks)
DATA(800b5350, struct short_vector g_chunks_middle)
DATA(800b491c, int16_t g_chunks_radius)
DATA(800b491a, int16_t g_chunks_floor)

/* ---- sparks --------------------------------------------------------------------------------------------------------------------- */

/* Short lines that fly, fall and bounce. Nothing in the game makes them any more. */
struct spark {
    union {
        SIZE(44)
        FIELD(0x00, REF(struct spark) next)
        FIELD(0x04, int16_t turns)
        FIELD(0x08, struct vector place)                /* 12 bits behind the point */
        FIELD(0x18, struct vector speed)
        FIELD(0x28, struct color color)
    };
};
enum { MOST_SPARKS = 32 };

/* 80061358 */ void sparks_process(void);
/* 80061124 */ void sparks_draw(void);
/* 800614dc */ void spark_new(const struct point *place, const struct vector *speed, const struct color *color, int32_t turns);  /* the place without a fraction */

DATA(800b534c, REF(struct spark) g_sparks)
DATA(800b5344, REF(struct spark) g_free_sparks)
DATA(800b5330, struct short_vector g_sparks_middle)     /* 0, 0, 0 */
DATA(800b4918, int16_t g_sparks_radius)
DATA(800b4916, int16_t g_sparks_floor)

#endif
