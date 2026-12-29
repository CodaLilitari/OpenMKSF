/* Textures, tiles, lines and texts that lie flat on the screen.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "flat_drawing.h"

#include "objects.h"
#include "packets.h"
#include "process.h"
#include "screen_drawing.h"
#include "title_and_options.h"

/* ---- textures -------------------------------------------------------------------------------------------------------- */

static const struct texture *texture_of_set(int32_t number) { return &g_textures[number + g_first_texture]; }
static uint16_t palette_of_set(int32_t number) { return g_palettes[number + g_first_palette].id; }

int32_t flat_texture_width(int32_t texture) { return texture_of_set(texture)->width; }
int32_t flat_texture_height(int32_t texture) { return texture_of_set(texture)->height; }

/* As large as the texture is. x and y move on to its far corner. */
static void texture_draw(struct poly_ft4 *packet, int kind, int32_t number, int32_t palette, int32_t *x, int32_t *y,
                         struct color color, uint32_t *entry) {
    const struct texture *texture = texture_of_set(number);
    int32_t u = texture->u, v = texture->v, width = texture->width, height = texture->height;
    PACKET_BEGIN(packet, kind);
    PACKET_RECTANGLE(packet, *x, *y, *x + width, *y + height);
    poly_ft4_set_texture(packet, u, v, width, height);
    packet->texture_page = texture->texture_page;
    packet->palette = palette_of_set(palette);
    packet->r = color.r, packet->g = color.g, packet->b = color.b;
    packet_hang(packet, entry);
    *x += width;
    *y += height;
}

void flat_texture_draw(REF(struct poly_ft4) packet, int32_t texture, int32_t palette, int32_t *x, int32_t *y, uint8_t red,
                       uint8_t green, uint8_t blue, uint32_t *entry) {
    texture_draw(AT(struct poly_ft4, packet), POLY_FT4, texture, palette, x, y, (struct color){red, green, blue, 0}, entry);
}

void flat_texture_draw_translucent(REF(struct poly_ft4) packet, int32_t texture, int32_t palette, int32_t *x, int32_t *y,
                                   uint8_t red, uint8_t green, uint8_t blue, uint32_t *entry) {
    texture_draw(AT(struct poly_ft4, packet), POLY_FT4 | TRANSLUCENT, texture, palette, x, y,
                 (struct color){red, green, blue, 0}, entry);
}

/* A color for each corner. But only the blue of each counts: red and green are those of the first in all four. */
void flat_texture_draw_shaded(REF(struct poly_gt4) at, int32_t number, int32_t palette, int32_t *x, int32_t *y,
                              const struct color *top_left, const struct color *top_right, const struct color *bottom_left,
                              const struct color *bottom_right, uint32_t *entry) {
    const struct texture *texture = texture_of_set(number);
    int32_t u = texture->u, v = texture->v, width = texture->width, height = texture->height;
    struct poly_gt4 *packet = AT(struct poly_gt4, at);
    PACKET_BEGIN(packet, POLY_GT4);
    PACKET_RECTANGLE(packet, *x, *y, *x + width, *y + height);
    poly_gt4_set_texture(packet, u, v, width, height);
    packet->texture_page = texture->texture_page;
    packet->palette = palette_of_set(palette);
    packet->r0 = packet->r1 = packet->r2 = packet->r3 = top_left->r;
    packet->g0 = packet->g1 = packet->g2 = packet->g3 = top_left->g;
    packet->b0 = top_left->b;
    packet->b1 = top_right->b;
    packet->b2 = bottom_left->b;
    packet->b3 = bottom_right->b;
    packet_hang(packet, entry);
    *x += width;
    *y += height;
}

void placed_texture_draw(const struct placed_texture *placed, int32_t depth) {
    const struct texture *texture = texture_of_set(placed->texture);
    screen_texture_draw(g_first_texture + placed->texture, g_first_palette + placed->palette, placed->x, placed->y, texture->width,
                        texture->height, BLENDS_NOT, depth);
}

/* ---- where in its page a texture is ---------------------------------------------------------------------------------- */

struct corners { uint8_t left, top, right, bottom; };

/* The GPU leaves out the last column and row of what it draws. If that is mirrored, they are the first ones of the texture, so
 * all of it goes one point back; or what is at the edge of its page becomes one point smaller. */
static void one_back(int32_t *from, int32_t *size) {
    if (*from > 0) {
        --*from;
    } else {
        *from = 0;
        --*size;
    }
}

static struct corners corners_in_page(int mirrored, int upside_down, int32_t u, int32_t v, int32_t width, int32_t height) {
    enum { LAST = 255 };                                /* of the points in a page */
    if (mirrored) one_back(&u, &width);
    if (upside_down) one_back(&v, &height);
    if (u + width > LAST) width--;
    if (v + height > LAST) height--;
    return (struct corners){u, v, u + width, v + height};
}

#define SET_TEXTURE(packet, u, v, width, height)                                                                        \
    do {                                                                                                                \
        struct corners in = corners_in_page(packet->x3 < packet->x0, packet->y3 < packet->y0, u, v, width, height);     \
        packet->u0 = packet->u2 = in.left;                                                                              \
        packet->u1 = packet->u3 = in.right;                                                                             \
        packet->v0 = packet->v1 = in.top;                                                                               \
        packet->v2 = packet->v3 = in.bottom;                                                                            \
    } while (0)

void poly_ft4_set_texture(struct poly_ft4 *packet, int32_t u, int32_t v, int32_t width, int32_t height) {
    SET_TEXTURE(packet, u, v, width, height);
}

void poly_gt4_set_texture(struct poly_gt4 *packet, int32_t u, int32_t v, int32_t width, int32_t height) {
    SET_TEXTURE(packet, u, v, width, height);
}

/* ---- tiles and lines ------------------------------------------------------------------------------------------------- */

static void tile_draw(int kind, int32_t x, int32_t y, int32_t width, int32_t height, struct color color, int32_t depth) {
    struct poly_f4 *packet = packet_new();
    PACKET_BEGIN(packet, kind);
    PACKET_RECTANGLE(packet, x, y, x + width, y + height);
    packet->r = color.r, packet->g = color.g, packet->b = color.b;
    packet_hang(packet, order_entry(depth));
}

void flat_tile_draw(const int32_t *x, const int32_t *y, int32_t width, int32_t height, uint8_t red, uint8_t green, uint8_t blue,
                    int16_t depth) {
    tile_draw(POLY_F4, *x, *y, width, height, (struct color){red, green, blue, 0}, depth);
}

void flat_tile_draw_translucent(const int32_t *x, const int32_t *y, int32_t width, int32_t height, uint8_t red, uint8_t green,
                                uint8_t blue, int16_t depth) {
    tile_draw(POLY_F4 | TRANSLUCENT, *x, *y, width, height, (struct color){red, green, blue, 0}, depth);
}

/* From x, y to a point so far to the right and below */
void flat_line_draw(const int32_t *x, const int32_t *y, int32_t right, int32_t down, uint8_t red, uint8_t green, uint8_t blue,
                    int16_t depth) {
    struct line_f2 *packet = packet_new();
    PACKET_BEGIN(packet, LINE_F2);
    packet->x0 = *x;
    packet->y0 = *y;
    packet->x1 = *x + right;
    packet->y1 = *y + down;
    packet->r = red, packet->g = green, packet->b = blue;
    packet_hang(packet, order_entry(depth));
}

/* The upper and lower edge are drawn without their ends, which belong to the sides. */
void flat_outline_draw(const int32_t *x, const int32_t *y, int32_t width, int32_t height, uint8_t red, uint8_t green,
                       uint8_t blue, int16_t depth) {
    int32_t left = *x, inside = left + 1, right = left + width, top = *y, bottom = top + height;
    flat_line_draw(&inside, &top, width - 2, 0, red, green, blue, depth);
    flat_line_draw(&inside, &bottom, width - 2, 0, red, green, blue, depth);
    flat_line_draw(&left, &top, 0, height, red, green, blue, depth);
    flat_line_draw(&right, &top, 0, height, red, green, blue, depth);
}

/* ---- drawing into a part of the screen ------------------------------------------------------------------------------- */

/* g_draw_env is that of the picture before. */
static const struct draw_env *env_of_picture(void) {
    return g_draw_env == ADDRESS(&g_draw_envs[0]) ? &g_draw_envs[1] : &g_draw_envs[0];
}

static void draw_into(const struct rect *area, const int16_t middle[2], uint32_t *entry) {
    struct draw_mode *set_area = packet_new(), *set_offset = packet_new();
    SetDrawArea(set_area, area);
    SetDrawOffset(set_offset, middle);
    packet_hang(set_area, entry);
    packet_hang(set_offset, entry);
}

/* What hangs on `entry` already is drawn there. */
void drawing_area_set(int32_t x, int32_t y, int32_t width, int32_t height, uint32_t *entry) {
    enum { SHAPE_OF_THE_SCREEN = 6553 };                /* 1.6, with 12 bits behind the point */
    int32_t top = env_of_picture()->clip.y + y;
    const struct rect area = {x, top, width, height};
    const int16_t middle[2] = {x + (width >> 1), top + (height >> 1)};
    draw_into(&area, middle, entry);
    g_drawing_area_stretch.x = g_drawing_area_stretch.z = (((width << 12) / height) << 12) / SHAPE_OF_THE_SCREEN;
}

void drawing_area_reset(uint32_t *entry) {
    const struct draw_env *env = env_of_picture();
    draw_into(&env->clip, env->offset, entry);
}

/* ---- the backdrop ---------------------------------------------------------------------------------------------------- */

/* The rows lie over each other by one point. */
void backdrop_draw(struct backdrop *backdrop) {
    enum { SCREEN_WIDTH = 319, SCREEN_HEIGHT = 239, MOST = 80, IN_FRONT = 5 };
    const struct texture *texture = &g_textures[backdrop->texture];
    int32_t width = texture->width, height = texture->height, drawn = 0;
    if (backdrop->x < -width) backdrop->x += width - 1;
    if (backdrop->y < -height) backdrop->y += height - 1;
    for (int32_t y = backdrop->y; y < SCREEN_HEIGHT && drawn < MOST; y += height - 1)
        for (int32_t x = backdrop->x; x < SCREEN_WIDTH && drawn <= MOST; x += width, drawn++) {
            struct poly_ft4 *packet = packet_new();
            PACKET_BEGIN(packet, POLY_FT4);
            PACKET_RECTANGLE(packet, x, y, x + width, y + height);
            poly_ft4_set_texture(packet, texture->u, texture->v, width, height);
            packet->texture_page = texture->texture_page;
            packet->palette = g_palettes[backdrop->palette].id;
            packet->r = backdrop->color[0], packet->g = backdrop->color[1], packet->b = backdrop->color[2];
            packet_hang(packet, order_entry(backdrop->depth + IN_FRONT));
        }
    backdrop->x -= 2;
    backdrop->y -= 1;
}

/* ---- texts ----------------------------------------------------------------------------------------------------------- */

struct object *text_object_new(const char *text, int32_t x, int32_t y, int32_t how, int32_t cell, int32_t texture, int32_t palette,
                               int32_t letter_width, int32_t line_height, int32_t space_width) {
    int32_t bytes = (int32_t)strlen(text) + 1;
    struct object *object = object_new((int32_t)offsetof(struct text_object, text) + ((bytes + 3) & ~3));
    if (!object) {
        fault(26);
        return NULL;
    }
    struct text_object *line = (struct text_object *)object;
    object->draw = object->draws_as = FUNCTION(text_object_draw);
    line->x = x;
    line->y = y;
    line->how = how;
    line->cell = cell;
    line->texture = texture;
    line->palette = palette;
    line->letter_width = letter_width;
    line->line_height = line_height;
    line->space_width = space_width;
    text_object_color(object, 128, 128, 128);
    memcpy(line->text, text, bytes);
    return object;
}

void text_object_color(struct object *object, uint8_t red, uint8_t green, uint8_t blue) {
    struct text_object *text = (struct text_object *)object;
    text->color[0] = red;
    text->color[1] = green;
    text->color[2] = blue;
}
