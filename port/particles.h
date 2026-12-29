/* What flies about for a moment: smoke, fire, flashes, explosions, drops of blood. There is room for 128 of them, and a new
 * one takes the place of the oldest.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKSF_PARTICLES_H
#define MKSF_PARTICLES_H

#include "game.h"
#include "library.h"

/* The kinds. A gap in the numbers is one that nothing in the program makes. */
enum {
    PARTICLE_DROP = 0,                                  /* of blood, as it falls */
    PARTICLE_DROP_ON_WALL = 1,                          /* it runs down */
    PARTICLE_DROP_ON_FLOOR = 2,
    PARTICLE_PIECE = 3,                                 /* an object that flies, falls and lies there: a piece of a body */
    PARTICLE_SMOKE = 4,
    PARTICLE_HIT = 6,                                   /* the sparks where a shot hits */
    PARTICLE_FLASH = 7,                                 /* of a shot */
    PARTICLE_EXPLOSION = 8,                             /* makes others around it, of the next kind */
    PARTICLE_EXPLOSION_AROUND = 9,
    PARTICLE_CASING = 10,                               /* of a cartridge */
    PARTICLE_FIRE = 11,
    PARTICLE_THROWN_FLAME = 12,                         /* sets the player on fire */
    PARTICLE_FLAME = 13,
    PARTICLE_FLAME_LEFT_BEHIND = 14,
    PARTICLE_BULLET_HOLE = 17,
    PARTICLE_BLOOD = 18,                                /* its age counts down */
    PARTICLE_BLOOD_CLOUD = 19,
    PARTICLE_LARGE_SMOKE = 21,
    PARTICLE_GROWING_SMOKE = 22,
    PARTICLE_OTHER_SMOKE = 23,                          /* is taken care of like the large one, but nothing makes it */
    PARTICLE_PURPLE_EXPLOSION = 24,                     /* the same as the other in purple */
    PARTICLE_PURPLE_EXPLOSION_AROUND = 25,
    PARTICLE_PURPLE_FLAME = 26,
    PARTICLE_CIRCLING_FLAME = 27,                       /* around a character; no new one takes its place */
    PARTICLE_SHOCK_WAVE = 30,                           /* a ring that grows and hits all but the player */
    PARTICLE_FIREBALL = 31                              /* sets the player on fire */
};

struct particle_kind {
    uint16_t life;                                      /* the age at which it is over. That goes up in two frames of every four. */
    int16_t texture, palette;                           /* counted from the first ones of "fxmaps" */
    int16_t size;
    int16_t moving;                                     /* 1: a texture for each age, one behind the other */
    int16_t blending;                                   /* BLENDS_... (screen_drawing.h) */
};
struct flame_circle { int32_t radius, radius_now, turn, angle; };               /* the way of a flame around a character; `turn` is added to the angle each time */

struct particle {
    union {
        SIZE(60)
        FIELD(0x00, struct point place)
        FIELD(0x0C, int32_t size)                       /* for the flames */
        FIELD(0x10, struct point speed)                 /* 8192 is a unit in each turn */
        FIELD(0x1C, int32_t sinks)                      /* a thrown flame: its speed down in sixteenths, less and less */
        FIELD(0x20, struct point scale)                 /* a shock wave: 4096 is a ring of 256 units around the middle */
        FIELD(0x30, int16_t kind)                       /* PARTICLE_... */
        FIELD(0x32, uint16_t age)                       /* 0: free. For smoke it is the lower byte, and the upper one is the size. */
        FIELD(0x34, int16_t floor)                      /* where a piece comes to lie */
        FIELD(0x38, REF(struct object) object)          /* what a piece and a shock wave are drawn as, freed with it */
        FIELD(0x010, struct flame_circle circle)        /* a circling flame */
        FIELD(0x038, REF(struct character) around)
    };
};

enum { MOST_PARTICLES = 128 };

DATA(800aaf48, struct particle_kind g_particle_kinds[32])
DATA(801160f8, struct particle g_particles[128])
DATA(800b533c, int16_t g_next_particle)                 /* the place that a new one gets */
DATA(800b533e, int16_t g_particle_first_palette)        /* the first of the set "fxmaps", which texts take the signs of the buttons from as well */
DATA(800b5340, int16_t g_particle_first_texture)
DATA(800b534a, int16_t g_drops_stop)                    /* the height down to which blood runs on a wall: where the player stood */
DATA(800b4b18, int32_t g_circling_flames_stay)          /* only ever 0, so they go out at once */

/* 800609fc */ void particles_start(void);              /* with a level */
/* 800609c8 */ void particles_find_textures(void);
/* 8005fc28 */ void particles_process(void);            /* moves them all */
/* 80060a9c */ void particles_draw(void);
/* 8005d9cc */ struct particle *particle_new(void);     /* of age 1, with what is left of the last one that was there */
/* 8005d968 */ void particle_free(struct particle *particle);
/* 8005e5d4 */ void particle_put(const struct point *place, int32_t kind);      /* it stays there */
/* 8005d8d8 */ void point_to_fixed(struct point *point);                        /* puts 12 bits behind the point: half units in each turn become a speed */
/* 8005d8a0 */ int32_t flat_distance_squared_between(const struct point *a, const struct point *b);  /* as seen from above */

/* ---- smoke ---------------------------------------------------------------------------------------------------------------- */

/* `size` is in units of 8. */
/* 8005f314 */ void smoke_puff(const struct point *place, int32_t size);        /* rises */
/* 8005f4e0 */ void smoke_puff_moving(const struct point *place, const struct point *speed, int32_t size);
/* 8005f3ac */ void smoke_puff_growing(const struct point *place, int32_t size);  /* at the head: of one who smokes (perhaps) */
/* 8005f448 */ void smoke_puff_large(const struct point *place, int32_t less);  /* of 250 units, less 3 times `less` */
/* 8005d900 */ void cue_smoke_from_hips(struct object *object, int16_t size, int32_t track);  /* when one falls to the ground (script_cues.h) */

/* ---- fire and explosions ---------------------------------------------------------------------------------------------------- */

/* 8005e57c */ void fire_put(const struct point *place);
/* 8005f828 */ void flame_throw(const struct point *place, const struct short_vector *way);
/* 8005fadc */ void flame_throw_purple(const struct point *place, const struct short_vector *way);
/* The caller gives the next two three whole words as the speed, and they take the first three halves of that. */
/* 8005f91c */ void flame_on_body(const struct point *place, const struct short_vector *speed);  /* of one who lies there */
/* 8005f9fc */ void flame_left_behind(const struct point *place, const struct short_vector *speed);  /* by one who runs */
/* 8005fba0 */ void flame_around(REF(struct character) character, int32_t radius, int32_t turn, int32_t angle);  /* nobody calls it */
/* 8005e6d8 */ void fireballs_throw(const struct point *place, const struct point *way);  /* four, which fly for different times (a fifth gets no age) */
/* PARTICLE_EXPLOSION or the purple one, with sound and light, or any other kind, without. The controller shakes if the player is
 * nearer than 2048 units, for the purple one 1400. */
/* 8005f0e4 */ void explosion_start(const struct point *place, int16_t kind);

/* ---- shots ------------------------------------------------------------------------------------------------------------------------ */

/* 8005f574 */ void flash_put(const struct point *place, int32_t kind);         /* PARTICLE_FLASH or PARTICLE_HIT, and smoke over it */
/* 8005f608 */ void flash_put_drifting(struct point *place, int32_t kind);      /* smoke only now and then, to all sides; `place` is 20 higher afterwards */
/* 8005e634 */ void casing_throw_out(const struct point *place);                /* to the side, as the player stands. Nobody calls it. */

/* ---- smashes on the ground (cue_smash_ground) ----------------------------------------------------------------------------------------- */

enum { GROUND_SMASH_ENERGY = 15, SHOCK_WAVE_ENERGY = 40, GROUND_SMASH_DAMAGE = 400 };

/* 8005e2b4 */ void ground_smash(const struct point *place);                    /* of the player: hurts and throws over all within 443 units */
/* 8005e3f4 */ void ground_smash_dust(const struct point *place);               /* of another one: its smoke alone */
/* 8005e1ac */ void shock_wave_start(const struct point *place);                /* rings that follow each other: three, since the fourth gets no age and stays as it is */

#endif
