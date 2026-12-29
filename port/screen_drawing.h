/* Lines, boxes and textures that lie flat on the screen, and textures in the world that always face the camera. The menus have
 * other functions for the first ones: flat_drawing.h.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKSF_SCREEN_DRAWING_H
#define MKSF_SCREEN_DRAWING_H

#include "flat_drawing.h"                               /* struct texture_layout */
#include "game.h"
#include "library.h"

/* The screen has 512 by 240 points. `depth` says which entry of the ordering table a packet goes to: 0 covers all else, 4095 is
 * the farthest away, and with 4097 or more nothing is drawn. */

/* `blending`: how a texture is mixed with what is behind it: bits of a texture page. The library calls them 0 to 3. */
enum {
    BLENDS_NOT = -1,
    BLENDS_HALF = 0x00,                                 /* half of each */
    BLENDS_ADDS = 0x20,                                 /* its light comes on top */
    BLENDS_TAKES_AWAY = 0x40,                           /* and is taken away here, as for blood */
    BLENDS_ADDS_QUARTER = 0x60
};

/* 800668a4 */ void packet_blend(struct poly_ft4 *packet, int32_t blending);    /* in one of these ways, and with the colors of its texture */

/* 80066f04 */ void screen_box_draw(int32_t x, int32_t y, int32_t width, int32_t height, int32_t red, int32_t green, int32_t blue, int32_t translucent);  /* always at depth 0. The callers give BLENDS_ADDS as the last one, but it is only asked if that is 0. */
/* 80066d48 */ void screen_texture_draw(int32_t texture, int32_t palette, int32_t x, int32_t y, int32_t width, int32_t height, int16_t blending, int32_t depth);  /* as large as one likes */  // texture: 0 to 1023, palette: 0 to 511, depth: 0 to 4095

/* 800678a4 */ void texture_layout_draw(const struct texture_layout *layout, int32_t first_texture, int32_t first_palette, int32_t x, int32_t y);  // first_texture: 0 to 700, first_palette: 0 to 400

/* Nothing calls these three. */
/* 800668e4 */ void screen_line_draw(int32_t from_x, int32_t to_x, int32_t from_y, int32_t to_y, int32_t red, int32_t green, int32_t blue, int32_t depth);  // depth: 0 to 4095
/* 80066a04 */ void screen_corner_draw(int32_t x, int32_t y, int32_t length, int32_t green, int16_t corner, int32_t depth);  /* of a frame: 0 top left, 1 top right, 2 bottom left, 3 bottom right */  // corner: 0 to 3, depth: 0 to 4095
/* 80066ba8 */ void screen_outline_draw(int32_t x, int32_t y, int32_t width, int32_t height, int32_t red, int32_t green, int32_t blue, int32_t depth);  // depth: 0 to 4095

/* ---- in the world ---------------------------------------------------------------------------------------------------------------- */

enum {                                                  /* `nearer` */
    NEARER_NOT = 0,
    NEARER_THAN_ALL = -1,                               /* it is drawn over everything */
    NEARER_TWICE = -2                                   /* it is twice as near, and so twice as large */
};

/* A texture with its middle at a place. With a `size` of 170 it is 100 units of the world across (160 while the player looks through
 * his own eyes), and it comes out a quarter lower than it is. `color`: red, green and blue; 128 leaves it as it is. */
/* 80067498 */ void world_texture_draw(int32_t texture, int32_t palette, int16_t size, int16_t nearer, const struct short_vector *place, int16_t blending, const uint8_t color[3]);  // texture: 0 to 1023, palette: 0 to 511
/* 800670ac */ void world_texture_draw_dark(int32_t texture, int32_t palette, int16_t size, int16_t nearer, const struct short_vector *place, int16_t blending);  /* in half its brightness, unless it is blended */  // texture: 0 to 1023, palette: 0 to 511

/* The first two rows of a matrix, times across / across_of and up / up_of. The points of the screen are not square, so what is
 * drawn in the menu needs that: 6554 / 4096 across. */
/* 80067ae8 */ void matrix_stretch(int32_t across, int32_t across_of, int32_t up, int32_t up_of, struct matrix *matrix);  // across: 1 to 10000, across_of: 1 to 32000, up: 1 to 10000, up_of: 1 to 32000

#endif
