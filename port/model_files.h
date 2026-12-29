/* Files with models: things (*.lvl) and the skins of characters (*.skn).
 *
 * Both are read as a whole and used where they lie. What was a number in the file becomes an address, and the textures and
 * palettes, which each file counts from 0, get the numbers under which they are in video memory.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKSF_MODEL_FILES_H
#define MKSF_MODEL_FILES_H

#include "game.h"

/* What is kept of a model that is in memory (numbered_models.h) */
struct model {
    int32_t mesh_count;
    REF(struct mesh) meshes;                            /* these two only for a thing */
    int32_t kind;                                       /* MODEL_... */
    REF(struct skin) file;                              /* the whole file: in the level's archive, or in a block of its own. That of a */
                                                        /* body begins with its skin. */
};
enum {                                                  /* model.kind and model_file.kind */
    MODEL_THING,                                        /* only a shadow is one */
    MODEL_BODY, MODEL_BODY_2,                           /* most of the characters. The joints of the right arm have another order. */
    MODEL_ITEM,                                         /* all that can lie somewhere or be in a hand */
    MODEL_TASIA, MODEL_BODY_WITH_FLAPS,                 /* a body with more that moves, but not by a motion */
    MODEL_SHORT_BODY,                                   /* one without fists and feet. No file is that. */
    MODEL_SKY,
    MODEL_TREMOR,
    MODEL_SHORT_BODY_2,
    MODEL_GORO,
    MODEL_OBJECT_KINDS
};

/* ---- things ------------------------------------------------------------------------------------------------------------ */

/* A thing does not change its shape. It is made of one mesh or several. Behind this head come the meshes, then the steps of their
 * motions, the faces, and the colors, all one after the other. */
struct model_file_head {
    union {
        SIZE(0x28)
        FIELD(0x00, uint32_t magic)                     /* MODEL_MAGIC, or MODEL_SHORT_MAGIC with steps of 18 bytes, not 32 */
        FIELD(0x04, char textures[16])                  /* the name under which its textures were loaded */
        FIELD(0x14, int32_t mesh_count)
        FIELD(0x18, int32_t face_count)                 /* of all meshes */
    };
};
#define MODEL_MAGIC 0xAABBCCDDu
#define MODEL_SHORT_MAGIC 0xAABBCCDEu

struct mesh {
    union {
        SIZE(0x50)
        FIELD(0x00, int32_t face_count)
        FIELD(0x04, REF(struct model_face) faces)       /* in the file: -1, or the number of the mesh whose faces it has too */
        FIELD(0x08, REF(struct color) colors)           /* four for each face, one for each corner. mesh_draw only takes the first. */
        FIELD(0x0C, int16_t angles[3])
        FIELD(0x14, struct point place)
        FIELD(0x20, struct matrix placed)               /* both together: where it is in a thing of several */
        FIELD(0x42, int16_t step_count)
        FIELD(0x44, ref steps)                          /* of its motion */
        FIELD(0x48, int32_t colors_from)                /* 1 more than the number of the mesh whose colors it has; 0: its own */
    };
};

/* Four corners. What lies between their coordinates says how the texture is put on. */
struct model_face {
    union {
        SIZE(0x24)
        FIELD(0x00, struct short_vector corners[4])     /* one after the other, around the face */
        FIELD(0x06, int16_t texture)
        FIELD(0x0E, int16_t palette)
        FIELD(0x16, uint16_t uv_0)                      /* the place in the texture for each corner: x, and 256 times y */
        FIELD(0x1E, uint16_t uv_1)
        FIELD(0x20, uint16_t uv_2)
        FIELD(0x22, uint16_t uv_3)
    };
};

/* 80026840 */ void model_load(const char *name, int32_t *mesh_count, REF(struct mesh) *meshes, REF(struct model_file_head) *file);
/* 8002712c */ void model_prepare(REF(struct model_file_head) file, int32_t *mesh_count, REF(struct mesh) *meshes);

/* ---- skins ------------------------------------------------------------------------------------------------------------- */

/* A body has a skin that bends at its joints. It is made of points that belong to several faces, and each point goes with one of
 * the joints. In the file the points come first, then the faces, then the joints. */
struct skin_file {
    union {
        SIZE(0x40)
        FIELD(0x04, char textures[16])                  /* the name under which its textures were loaded */
        FIELD(0x14, int32_t joint_count)                // 0 to 30
        FIELD(0x28, int32_t joint_count_again)          /* filled in once the file is there, like the three addresses */
        FIELD(0x2C, REF(struct joint) joints)
        FIELD(0x30, int32_t point_count)
        FIELD(0x34, REF(struct short_vector) points)
        FIELD(0x38, int32_t face_count)
        FIELD(0x3C, REF(struct skin_face) faces)
    };
};

/* The same again as the first words of the file, over what was there before: this is what is used from then on. */
struct skin {
    int32_t joint_count;                                // 0 to 30
    REF(struct joint) joints;
    int32_t point_count;
    REF(struct short_vector) points;                    /* from their joint */
    int32_t face_count;
    REF(struct skin_face) faces;
};

struct joint {
    int16_t place[3];                                   /* in the model, not from the joint before */
    int16_t point_count, first_point, pad;              /* the points that go with it */
    char name[24];                                      /* what the artist called it */
};

struct skin_face {
    union {
        SIZE(0x14)
        FIELD(0x00, int16_t points[4])                  /* their numbers in the skin. It is a triangle if the last two are the same. */
        FIELD(0x08, int16_t texture)                    // 0 to 1023
        FIELD(0x0A, int16_t palette)                    // 0 to 511
        FIELD(0x0C, uint16_t uv[4])                     /* the place in the texture for each point */
    };
};

DATA(800b5010, REF(struct short_vector) g_last_skin_points)                     /* of the skin that was loaded last; nobody asks */
DATA(800b501c, REF(struct joint) g_last_skin_joints)

/* 800268f4 */ void skin_load(const char *name, int32_t *unused, ref *unused_too, REF(struct skin_file) *file);
/* 800268e4 */ void models_nothing(void);               /* empty; nothing calls it, nor the next one */
/* 800268ec */ void models_nothing_again(void);

/* ---- the disc ---------------------------------------------------------------------------------------------------------- */

DATA(800b4630, char g_disc_root[2])                     /* a backslash */
DATA(800b4634, char g_disc_version[3])                  /* ;1 */

/* 800267b4 */ void disc_path(const char *name, char path[128]);        /* sf.cdf becomes \SF.CDF;1, as the disc has it */

#endif
