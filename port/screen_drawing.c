/* Lines, boxes and textures that lie flat on the screen, and textures in the world that always face the camera.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "screen_drawing.h"

#include "follow_camera.h"
#include "gte_matrices.h"
#include "gun_sight.h"
#include "packets.h"

enum { FARTHEST = 4096 };                               /* What is deeper is left out. (The last entry of the table is 4095.) */

/* Here a packet is filled first, and only gets its room when it is done and hung in. */
static void *packet_next(void) { return port_at(AT(struct picture, g_picture)->next_packet); }

static void packet_done(void *packet, int32_t depth) {
    packet_hang(packet, order_entry(depth));
    AT(struct picture, g_picture)->next_packet += PACKET_BYTES;
}

/* ---- textures -------------------------------------------------------------------------------------------------------- */

/* It takes away the bit for 256 colors as well, so it is only good for textures of 16. */
void packet_blend(struct poly_ft4 *packet, int32_t blending) {
    enum { BLENDING_BITS = 0xE0 };
    packet->texture_page = (packet->texture_page & ~BLENDING_BITS) | blending;
    packet->r = packet->g = packet->b = 128;
    SetSemiTrans((struct poly_f3 *)packet, 1);
}

/* Which points of its page a packet shows, and in which colors */
static void texture_set(struct poly_ft4 *packet, const struct texture *texture, int32_t palette, int32_t left, int32_t top,
                        int32_t right, int32_t bottom) {
    packet->u0 = packet->u2 = left;
    packet->u1 = packet->u3 = right;
    packet->v0 = packet->v1 = top;
    packet->v2 = packet->v3 = bottom;
    packet->texture_page = texture->texture_page;
    packet->palette = g_palettes[palette].id;
}

void screen_texture_draw(int32_t texture, int32_t palette, int32_t x, int32_t y, int32_t width, int32_t height, int16_t blending,
                         int32_t depth) {
    if (depth > FARTHEST) return;
    const struct texture *shown = &g_textures[texture];
    struct poly_ft4 *packet = packet_next();
    SetPolyFT4(packet);
    packet->r = packet->g = packet->b = 128;
    PACKET_RECTANGLE(packet, x, y, x + width, y + height);
    texture_set(packet, shown, palette, shown->u, shown->v, shown->u + shown->width - 1, shown->v + shown->height);
    if (blending != BLENDS_NOT) packet_blend(packet, blending);
    packet_done(packet, depth);
}

void texture_layout_draw(const struct texture_layout *layout, int32_t first_texture, int32_t first_palette, int32_t x,
                         int32_t y) {
    const struct placed_texture *placed = AT(struct placed_texture, layout->textures);
    for (int32_t i = 0; i < layout->count; i++, placed++) {
        const struct texture *shown = &g_textures[first_texture + placed->texture];
        int32_t left = x + placed->x, top = y + placed->y;
        struct poly_ft4 *packet = packet_next();
        SetPolyFT4(packet);
        packet->r = placed->red, packet->g = placed->green, packet->b = placed->blue;
        PACKET_RECTANGLE(packet, left, top, left + shown->width, top + shown->height);
        texture_set(packet, shown, first_palette + placed->palette, shown->u, shown->v, shown->u + shown->width,
                    shown->v + shown->height);
        packet_done(packet, 0);
    }
}

/* ---- boxes and lines ------------------------------------------------------------------------------------------------- */

void screen_box_draw(int32_t x, int32_t y, int32_t width, int32_t height, int32_t red, int32_t green, int32_t blue,
                     int32_t translucent) {
    enum { ADD = 1 };
    struct poly_f4 *box = packet_next();
    SetPolyF4(box);
    PACKET_RECTANGLE(box, x, y, x + width, y + height);
    box->r = red, box->g = green, box->b = blue;
    SetSemiTrans((struct poly_f3 *)box, translucent);
    packet_done(box, 0);
    if (!translucent) return;
    struct draw_mode *mode = packet_new();              /* This is drawn before it: what is hung in last comes first. */
    SetDrawTPage(mode, 1, 1, GetTPage(0, ADD, 0, 0));
    packet_hang(mode, order_entry(0));
}

void screen_line_draw(int32_t from_x, int32_t to_x, int32_t from_y, int32_t to_y, int32_t red, int32_t green, int32_t blue,
                      int32_t depth) {
    if (depth > FARTHEST) return;
    struct line_f2 *line = packet_next();
    SetLineF2(line);
    line->r = red, line->g = green, line->b = blue;
    line->x0 = from_x, line->y0 = from_y;
    line->x1 = to_x, line->y1 = to_y;
    packet_done(line, depth);
}

/* From one point over another to a third */
static void bend_set(struct line_f3 *bend, int32_t x0, int32_t y0, int32_t x1, int32_t y1, int32_t x2, int32_t y2) {
    bend->x0 = x0, bend->y0 = y0;
    bend->x1 = x1, bend->y1 = y1;
    bend->x2 = x2, bend->y2 = y2;
}

void screen_corner_draw(int32_t x, int32_t y, int32_t length, int32_t green, int16_t corner, int32_t depth) {
    enum { TOP_LEFT, TOP_RIGHT, BOTTOM_LEFT, BOTTOM_RIGHT };
    if (depth > FARTHEST) return;
    struct line_f3 *bend = packet_next();
    SetLineF3(bend);
    switch (corner) {
        case TOP_LEFT: bend_set(bend, x, y + length, x, y, x + length, y); break;
        case TOP_RIGHT: bend_set(bend, x - length, y, x, y, x, y + length); break;
        case BOTTOM_LEFT: bend_set(bend, x + length, y, x, y, x, y - length); break;
        case BOTTOM_RIGHT: bend_set(bend, x, y - length, x, y, x - length, y); break;
    }
    bend->r = 0, bend->g = green, bend->b = 0;
    packet_done(bend, depth);
}

void screen_outline_draw(int32_t x, int32_t y, int32_t width, int32_t height, int32_t red, int32_t green, int32_t blue,
                         int32_t depth) {
    if (depth > FARTHEST) return;
    int32_t right = x + width, bottom = y + height;
    struct line_f3 *left_and_top = packet_new(), *right_and_bottom = packet_new();
    SetLineF3(left_and_top);
    SetLineF3(right_and_bottom);
    bend_set(left_and_top, x, bottom, x, y, right, y);
    bend_set(right_and_bottom, right, y, right, bottom, x, bottom);
    left_and_top->r = right_and_bottom->r = red;
    left_and_top->g = right_and_bottom->g = green;
    left_and_top->b = right_and_bottom->b = blue;
    packet_hang(left_and_top, order_entry(depth));
    packet_hang(right_and_bottom, order_entry(depth));
}

/* ---- in the world ---------------------------------------------------------------------------------------------------- */

/* Gives the depth it is drawn at, or -1 if it is too near or too far away. */
static int32_t world_texture_set(struct poly_ft4 *packet, int32_t texture, int32_t palette, int32_t size, int32_t nearer,
                                 const struct short_vector *place) {
    enum { NEAREST = 32, PLAIN_ZOOM = 200 };
    const struct texture *shown = &g_textures[texture];
    int32_t unused_1, unused_2;
    gte_load_matrix(&g_view);
    SetPolyFT4(packet);
    int32_t depth = RotTransPers(place, (uint32_t *)&packet->x1, &unused_1, &unused_2) * (nearer == NEARER_TWICE ? 2 : 4);
    if (depth < NEAREST || depth > FARTHEST) return -1;
    int32_t width = size * (g_camera_mode == CAMERA_LOOKS ? g_look_zoom : PLAIN_ZOOM) / depth;
    int32_t height = width * (shown->height * 15) / (shown->width * 32);        /* With 20 for 15 it would keep its shape. */
    int32_t right = packet->x1 + (width >> 1), bottom = packet->y1 + (height >> 1);
    PACKET_RECTANGLE(packet, right - width, bottom, right, bottom - height);    /* its lower edge comes first */
    texture_set(packet, shown, palette, shown->u, shown->v + shown->height - 1, shown->u + shown->width - 1, shown->v);
    return nearer == NEARER_THAN_ALL ? 0 : depth;
}

void world_texture_draw(int32_t texture, int32_t palette, int16_t size, int16_t nearer, const struct short_vector *place,
                        int16_t blending, const uint8_t color[3]) {
    struct poly_ft4 *packet = packet_next();
    int32_t depth = world_texture_set(packet, texture, palette, size, nearer, place);
    if (depth < 0) return;
    if (blending != BLENDS_NOT) packet_blend(packet, blending);
    packet->r = color[0], packet->g = color[1], packet->b = color[2];
    packet_done(packet, depth);
}

void world_texture_draw_dark(int32_t texture, int32_t palette, int16_t size, int16_t nearer, const struct short_vector *place,
                             int16_t blending) {
    struct poly_ft4 *packet = packet_next();
    int32_t depth = world_texture_set(packet, texture, palette, size, nearer, place);
    if (depth < 0) return;
    packet->r = packet->g = packet->b = 64;
    if (blending != BLENDS_NOT) packet_blend(packet, blending);
    packet_done(packet, depth);
}

/* ---- matrices -------------------------------------------------------------------------------------------------------- */

void matrix_stretch(int32_t across, int32_t across_of, int32_t up, int32_t up_of, struct matrix *matrix) {
    for (int i = 0; i < 3; i++) {
        matrix->m[0][i] = matrix->m[0][i] * across / across_of;
        matrix->m[1][i] = matrix->m[1][i] * up / up_of;
    }
}
