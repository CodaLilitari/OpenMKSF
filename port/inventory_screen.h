/* How the inventory looks, and the display over the game: health, energy and lives.
 *
 * The menu is three signs in a column, with pipes that lead from each to a page: up to the items, left to the kombos, down
 * to the messages. All of it is one big drawing that moves behind the screen.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKSF_INVENTORY_SCREEN_H
#define MKSF_INVENTORY_SCREEN_H

#include "flat_drawing.h"
#include "game.h"
#include "inventory.h"

/* ---- textures ---------------------------------------------------------------------------------------------------------- */

DATA(800b53a2, uint16_t g_inventory_first_texture)      // 0 to 900: the set "newinv". While it is drawn, g_first_texture is this.
DATA(800b539e, uint16_t g_inventory_first_palette)      // 0 to 500
enum {                                                  /* its textures. Each sign has a left and a right end of its own. */
    INVENTORY_BACKDROP_LEFT, INVENTORY_BACKDROP_RIGHT, INVENTORY_MESSAGES_LEFT, INVENTORY_KOMBOS_RIGHT,
    INVENTORY_SIGN_MIDDLE, INVENTORY_ITEMS_LEFT, INVENTORY_KOMBOS_LEFT, INVENTORY_PIPE_UPRIGHT, INVENTORY_PIPE_ACROSS,
    INVENTORY_ITEMS_RIGHT, INVENTORY_MESSAGES_RIGHT, INVENTORY_ARROW_DOWN = 49, INVENTORY_ARROW_UP
};
enum { STATUS_BAR = 43, STATUS_LIVES = 47 };            /* and two of "invparts" */

DATA(800a0b38, struct texture_layout g_items_page)
DATA(800a0b40, struct texture_layout g_kombos_page)
DATA(800a0b48, struct texture_layout g_messages_page)
DATA(8009f500, struct placed_texture g_items_page_textures[105])
DATA(8009fc64, struct placed_texture g_kombos_page_textures[108])
DATA(800a03fc, struct placed_texture g_messages_page_textures[102])

/* ---- the inventory ----------------------------------------------------------------------------------------------------- */

DATA(800b470c, int32_t g_inventory_eye)                 /* four times how far the eye is from the screen */
DATA(800a0bcc, struct matrix g_inventory_matrix)        /* for what turns */
DATA(800b4710, struct short_vector g_shown_item_angles)
DATA(800b477c, int16_t g_shown_item_roll)               /* only for a matrix that is made and not used */
DATA(800b4780, int16_t g_backdrop_y)                    /* -127 to 0: the pattern moves down. save_backdrop_draw draws the same one. */
DATA(800b478e, int16_t g_items_sign_x)
DATA(800b4790, int16_t g_items_sign_y)
DATA(800b4782, int16_t g_kombos_sign_x)
DATA(800b4784, int16_t g_kombos_sign_y)
DATA(800b478a, int16_t g_messages_sign_x)
DATA(800b478c, int16_t g_messages_sign_y)

/* 80032080 */ void inventory_find_textures(void);
/* 80033480 */ void inventory_object_add(void);
/* 800334b8 */ struct object *inventory_object_new(void);
/* 800346a0 */ void inventory_draw(struct object *object);
/* 80036330 */ void inventory_draw_backdrop(void);
void inventory_draw_pattern(uint8_t brightness);        /* of that and of save_backdrop_draw */
/* 80036f10 */ void inventory_draw_glow(void);          /* a light in the middle of it */
/* 80036bf4 */ void inventory_draw_items_sign(void);
/* 800364d0 */ void inventory_draw_kombos_sign(void);
/* 800368e0 */ void inventory_draw_messages_sign(void);
/* 8003731c */ void inventory_draw_items_page(void);
/* 800371e4 */ void inventory_draw_kombos_page(void);
/* 80037494 */ void inventory_draw_messages_page(void);
/* 800376dc */ void inventory_write_items(void);        /* what stands on the page, and which buttons do what */
/* 80037998 */ void inventory_write_kombos(void);
/* 80037a40 */ void inventory_write_messages(void);
/* 8003256c */ void inventory_write_kombos_at(int32_t x, int32_t y);
/* 800375fc */ void inventory_draw_arrow(int32_t down, int32_t x, int32_t y);   // down: 0 to 1
/* 8003418c */ void inventory_draw_weapon(void);        /* the one in the hand, and how much ammunition there is */
/* 8003446c */ void inventory_draw_chosen_item(void);

/* What is left of an earlier inventory. Nothing calls these. */
DATA(8009ef78, struct texture_layout g_old_inventory_layouts[17])
DATA(8009ee18, struct placed_texture g_old_inventory_textures[10])
/* 80034088 */ void old_inventory_draw(void);
/* 80033f84 */ void old_inventory_draw_boxes(void);
/* 80034620 */ void old_inventory_draw_lines(void);

/* ---- health, energy and lives ------------------------------------------------------------------------------------------ */

DATA(800b471c, int32_t g_shown_energy)                  /* the bars follow g_energy and the player's health slowly */
DATA(800b4758, int16_t g_shown_health)
DATA(800b475c, int16_t g_energy_glow)                   /* the color of its bar goes up and down: -64 to 64 */
DATA(800b475e, int16_t g_energy_glow_direction)
DATA(800b4720, int32_t g_energy_free_frames)            /* 100 as the program begins. While there are any, energy stays full. */
DATA(800b4724, int32_t g_flash_step)
DATA(800a0bec, int32_t g_flash_color[3])                /* a red that flashes meanwhile; nothing is drawn in it */
DATA(800b46f0, int32_t g_status_zero)                   /* nothing reads it */

/* 800320d0 */ void status_begin(void);                 /* with a level */
/* 8003351c */ void status_object_add(void);
/* 800335a8 */ void status_draw(struct object *object); /* also in the inventory, on the page of items */

#endif
