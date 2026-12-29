/* Textures, tiles, lines and texts that lie flat on the screen. The menus and what is shown over the game are made of them.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKSF_FLAT_DRAWING_H
#define MKSF_FLAT_DRAWING_H

#include "game.h"
#include "picture_buffers.h"
#include "texture_files.h"

/* ---- where the textures are ------------------------------------------------------------------------------------------- */

/* Textures and palettes are counted from the first one of a set here, which is a file or a name in one (texture_find). */
DATA(800b53c4, uint16_t g_first_texture)                /* the set that all functions here take their textures from. As a rule */
DATA(800b53c0, uint16_t g_first_palette)                /* it is "invparts"; others put their own here for a while. */

/* A texture with its place on the screen, and a screen full of them, as a tool of Midway's wrote them */
struct placed_texture { uint8_t red, green, blue, pad; int16_t x, y, zero[3], palette, texture; };
struct texture_layout { REF(struct placed_texture) textures; int32_t count; };

/* ---- drawing them ------------------------------------------------------------------------------------------------------ */

/* `depth` is the entry of g_picture's ordering table, 0 on top. `entry` is its address, for those functions that take a packet
 * from the caller. x and y are given by their address: the textures move them on, to where the next one goes on the right and
 * below. */

/* 8003590c */ void flat_texture_draw(REF(struct poly_ft4) packet, int32_t texture, int32_t palette, int32_t *x, int32_t *y, uint8_t red, uint8_t green, uint8_t blue, uint32_t *entry);
/* 80035ac4 */ void flat_texture_draw_translucent(REF(struct poly_ft4) packet, int32_t texture, int32_t palette, int32_t *x, int32_t *y, uint8_t red, uint8_t green, uint8_t blue, uint32_t *entry);  /* nothing calls it */
/* 80035cd4 */ void flat_texture_draw_shaded(REF(struct poly_gt4) packet, int32_t texture, int32_t palette, int32_t *x, int32_t *y, const struct color *top_left, const struct color *top_right, const struct color *bottom_left, const struct color *bottom_right, uint32_t *entry);  /* nothing calls it */
/* 80035c7c */ int32_t flat_texture_width(int32_t texture);     // texture: 0 to 255
/* 80035ca8 */ int32_t flat_texture_height(int32_t texture);    // texture: 0 to 255
/* 80034010 */ void placed_texture_draw(const struct placed_texture *texture, int32_t depth);  // depth: 0 to 4095
/* 800354d0 */ void flat_tile_draw(const int32_t *x, const int32_t *y, int32_t width, int32_t height, uint8_t red, uint8_t green, uint8_t blue, int16_t depth);  // depth: 0 to 4095
/* 800355bc */ void flat_tile_draw_translucent(const int32_t *x, const int32_t *y, int32_t width, int32_t height, uint8_t red, uint8_t green, uint8_t blue, int16_t depth);  // depth: 0 to 4095
/* 800356a8 */ void flat_line_draw(const int32_t *x, const int32_t *y, int32_t right, int32_t down, uint8_t red, uint8_t green, uint8_t blue, int16_t depth);  // depth: 0 to 4095
/* 8003577c */ void flat_outline_draw(const int32_t *x, const int32_t *y, int32_t width, int32_t height, uint8_t red, uint8_t green, uint8_t blue, int16_t depth);  // depth: 0 to 4095

/* A frame of any size: four corners, and edges that are repeated as often as they fit. The tools know no function with more
 * than 12 arguments. Without that it would be
 *
 *     void flat_frame_draw(int32_t left, int32_t top, int32_t width, int32_t height, int16_t red, int16_t green, int16_t blue,
 *                          uint32_t *entry, eight textures, their eight palettes);
 *
 * with the textures in the order top left, top right, bottom left, bottom right, top, bottom, left, right, all int32_t. */
GONE(80034a28, "draws a frame of eight textures, with 24 arguments: nothing calls it")

/* The corners of the texture in a packet that has its place already. It leaves out the last column and row where they would
 * be past the end of a texture page, and in a texture that is mirrored. */
/* 80035f10 */ void poly_ft4_set_texture(struct poly_ft4 *packet, int32_t u, int32_t v, int32_t width, int32_t height);
/* 80035fb4 */ void poly_gt4_set_texture(struct poly_gt4 *packet, int32_t u, int32_t v, int32_t width, int32_t height);

/* Something can be drawn into a part of the screen, with the middle of that as its own. Nothing calls these. */
DATA(800a0bbc, struct vector g_drawing_area_stretch)    /* what that part's shape does to it; nothing reads it */
/* 80036058 */ void drawing_area_set(int32_t x, int32_t y, int32_t width, int32_t height, uint32_t *entry);     // height: 1 to 240
/* 800361fc */ void drawing_area_reset(uint32_t *entry);

/* ---- texts ------------------------------------------------------------------------------------------------------------- */

/* Where and how the next letter is written, for all functions that write (80068A3C to 8006A8B4) */
DATA(800b53b6, int16_t g_text_x)
DATA(800b53bc, int16_t g_text_y)
DATA(800b53c2, int16_t g_text_left)                     /* where lines begin */
DATA(800b53a0, uint8_t g_text_red)                      /* 128 for the letters as they are */
DATA(800b539d, uint8_t g_text_green)
DATA(800b539c, uint8_t g_text_blue)
DATA(800b53a8, uint8_t g_text_space_width)
DATA(800b53be, uint8_t g_text_letter_width)             /* from one letter to the next */
DATA(800b53bf, uint8_t g_text_line_height)
DATA(800b53ce, uint16_t g_text_first_texture)           /* the letters that can be stretched, */
DATA(800b53cc, uint16_t g_text_first_palette)
DATA(800b4968, int16_t g_text_size_x)                   /* and how big those are */
DATA(800b496a, int16_t g_text_size_y)
DATA(800b496c, uint16_t g_text_flags)                   /* 1 for translucent */
DATA(801183b0, char g_text_line[512])                   /* where a text is put together. How long it is is not known. */

enum { LETTER_CROSS = 1, LETTER_SQUARE, LETTER_CIRCLE, LETTER_TRIANGLE, LETTER_L1, LETTER_L2, LETTER_R1, LETTER_R2,
       LETTER_SELECT };                                 /* pictures of buttons */

/* ---- objects that are flat ---------------------------------------------------------------------------------------------- */

/* A texture that is repeated all over the screen and moves slowly up and to the left. Nothing draws one, but the objects of
 * the inventory and of the status display are still made like it. */
struct backdrop {
    union {
        SIZE(0x7C)
        FIELD(0x64, uint16_t texture)                   /* these two count from the first of all */
        FIELD(0x66, uint16_t palette)
        FIELD(0x68, uint16_t depth)
        FIELD(0x6A, int16_t x)
        FIELD(0x6C, int16_t y)
        FIELD(0x72, uint8_t color[3])
        FIELD(0x76, int16_t health)                     /* only in the status display, which does not use them */
        FIELD(0x78, int16_t shown_health)
    };
};
/* 80034764 */ void backdrop_draw(struct backdrop *backdrop);

/* A text (80059E84 draws it) */
struct text_object {
    union {
        FIELD(0x64, int16_t x)
        FIELD(0x66, int16_t y)
        FIELD(0x6A, uint16_t how)                       /* TEXT_CENTERED, TEXT_IN_SMALL_LETTERS */
        FIELD(0x6C, uint16_t size)                      /* for the letters that can be stretched */
        FIELD(0x6E, uint16_t texture)                   /* of the first letter, and its palette */
        FIELD(0x70, uint16_t palette)
        FIELD(0x72, uint16_t letter_width)              /* counts only for how long a centered text is */
        FIELD(0x74, uint16_t line_height)
        FIELD(0x76, uint16_t space_width)
        FIELD(0x78, uint8_t color[3])
        FIELD(0x7C, char text[4])                       /* and on, up to its 0 */
    };
};
enum { TEXT_CENTERED = 1, TEXT_IN_SMALL_LETTERS = 0x80 };

/* 80039a28 */ struct object *text_object_new(const char *text, int32_t x, int32_t y, int32_t how, int32_t size, int32_t texture, int32_t palette, int32_t letter_width, int32_t line_height, int32_t space_width);
/* 80039b80 */ void text_object_color(struct object *object, uint8_t red, uint8_t green, uint8_t blue);

#endif
