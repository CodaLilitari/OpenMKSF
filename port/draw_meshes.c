/* Drawing meshes: what is made of flat faces with a texture on each.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "draw_meshes.h"

#include "draw_bodies.h"
#include "game_sounds.h"
#include "gte_matrices.h"
#include "inventory.h"
#include "level_drawing.h"
#include "level_start.h"
#include "model_objects.h"
#include "numbered_models.h"
#include "objects.h"
#include "packets.h"
#include "pause_menus.h"
#include "texture_files.h"
#include "vector_math.h"
#include "walls_and_floors.h"

/* ---- faces ----------------------------------------------------------------------------------------------------------- */

static void set_place(int16_t *x_and_y, int gte_register) {
    uint32_t place = gte_get(gte_register);
    memcpy(x_and_y, &place, sizeof place);
}

/* Shows the first three corners, as those of `packet` if the face is seen from its front. Its depth is that of these three. */
static int show_three_corners(const struct model_face *face) {
    for (int i = 0; i < 3; i++) gte_load_vector(i, &face->corners[i]);
    gte_do(GTE_RTPT);
    gte_do(GTE_NCLIP);
    return (int32_t)gte_get(GTE_MAC0) > 0;
}

/* The corners of a face go around it, those of a packet are in rows: so the last two change places. */
static void set_places(struct poly_gt4 *packet, const struct model_face *face) {
    set_place(&packet->x0, GTE_SXY0);
    set_place(&packet->x1, GTE_SXY1);
    set_place(&packet->x3, GTE_SXY2);
    gte_load_vector(0, &face->corners[3]);
    gte_do(GTE_RTPS);
    set_place(&packet->x2, GTE_SXY2);
}

/* The place in the texture page, and in the upper half what else the packet has there. Both are one sum with a sign: in a texture
 * that is more than 128 high it would spoil the upper half. */
static void set_texture_word(uint8_t *u, uint16_t uv, const struct texture *texture, uint16_t upper_half) {
    uint32_t word = (uint32_t)((int16_t)uv + texture->uv) | (uint32_t)upper_half << 16;
    memcpy(u, &word, sizeof word);
}

static void set_texture(struct poly_gt4 *packet, const struct model_face *face) {
    const struct texture *texture = &g_textures[face->texture];
    uint16_t uv_2 = face->uv_2 + texture->uv, uv_3 = face->uv_3 + texture->uv;
    set_texture_word(&packet->u0, face->uv_0, texture, g_palettes[face->palette].id);
    set_texture_word(&packet->u1, face->uv_1, texture, texture->texture_page);
    packet->u3 = uv_2, packet->v3 = uv_2 >> 8;
    packet->u2 = uv_3, packet->v2 = uv_3 >> 8;
}

struct poly_gt4 *face_packet(const struct model_face *face, const struct color *color, int32_t *depth) {
    enum { NEAREST = 16, FARTHEST = 4095 };
    if (!show_three_corners(face)) return NULL;
    gte_do(GTE_AVSZ3);
    *depth = gte_get(GTE_OTZ);
    if (*depth < NEAREST) return NULL;
    if (*depth > FARTHEST) *depth = FARTHEST;
    struct poly_gt4 *packet = packet_new();
    PACKET_BEGIN(packet, POLY_GT4 | (color->code & TRANSLUCENT));
    set_places(packet, face);
    set_texture(packet, face);
    packet->r0 = packet->r1 = packet->r2 = packet->r3 = color->r;
    packet->g0 = packet->g1 = packet->g2 = packet->g3 = color->g;
    packet->b0 = packet->b1 = packet->b2 = packet->b3 = color->b;
    return packet;
}

/* 255 at a depth of 61, and 30 from 200 on */
static uint8_t brightness_at(int32_t depth) {
    enum { DARKEST = 30, BRIGHTEST = 255 };
    int32_t brightness = 355 - 2 * depth + (depth >> 2) + (depth >> 3);
    return brightness < DARKEST ? DARKEST : brightness > BRIGHTEST ? BRIGHTEST : brightness;
}

struct poly_gt4 *face_packet_by_depth(const struct model_face *face, const struct color *colors, int32_t *depth) {
    enum { FARTHEST = 4095 };
    (void)colors;
    if (!show_three_corners(face)) return NULL;
    int32_t depth_0 = gte_get(GTE_SZ1), depth_1 = gte_get(GTE_SZ2), depth_3 = gte_get(GTE_SZ3);
    gte_do(GTE_AVSZ3);
    *depth = gte_get(GTE_OTZ);
    if (*depth > FARTHEST) *depth = FARTHEST;
    struct poly_gt4 *packet = packet_new();
    PACKET_BEGIN(packet, POLY_GT4);
    set_places(packet, face);
    set_texture(packet, face);
    packet->r0 = packet->g0 = packet->b0 = brightness_at(depth_0);
    packet->r1 = packet->g1 = packet->b1 = brightness_at(depth_1);
    packet->r2 = packet->g2 = packet->b2 = brightness_at(gte_get(GTE_SZ3));
    packet->r3 = packet->g3 = packet->b3 = brightness_at(depth_3);
    return packet;
}

/* ---- meshes ---------------------------------------------------------------------------------------------------------- */

/* All faces in one color. One step of depth is four entries of the ordering table. */
static void mesh_faces_draw(const struct mesh *mesh, const struct color *color, int is_translucent) {
    /* A mistake: at 1024 a face goes behind the end of the table, which is into that of the first body. */
    const int32_t farthest = is_translucent ? 1023 : 1024;
    const struct model_face *face = AT(struct model_face, mesh->faces);
    for (int32_t i = 0; i < mesh->face_count; i++, face++) {
        int32_t depth;
        struct poly_gt4 *packet = face_packet(face, color, &depth);
        if (!packet || depth > farthest) continue;
        if (is_translucent) SetSemiTrans((struct poly_f3 *)packet, 1);
        packet_hang(packet, order_entry(4 * depth));
    }
}

void mesh_draw(const struct mesh *mesh) { mesh_faces_draw(mesh, AT(const struct color, mesh->colors), 0); }
void mesh_draw_in_color(const struct mesh *mesh, const struct color *color) { mesh_faces_draw(mesh, color, 0); }
void mesh_draw_translucent(const struct mesh *mesh) { mesh_faces_draw(mesh, AT(const struct color, mesh->colors), 1); }
void mesh_draw_translucent_in_color(const struct mesh *mesh, const struct color *color) { mesh_faces_draw(mesh, color, 1); }

void mesh_draw_on_body(const struct mesh *mesh) {
    const struct model_face *face = AT(struct model_face, mesh->faces);
    for (int32_t i = 0; i < mesh->face_count; i++, face++) {
        int32_t depth;
        struct poly_gt4 *packet = face_packet(face, AT(const struct color, mesh->colors), &depth);
        if (packet) packet_hang(packet, body_order_entry(depth));
    }
}

static void model_faces_draw(int32_t number, uint32_t *order, int32_t last, int by_depth) {
    struct matrix view, seen;
    ReadRotMatrix(&view);
    const struct model *model = numbered_model(number);
    for (int32_t i = 0; i < model->mesh_count; i++) {
        const struct mesh *mesh = AT(struct mesh, model->meshes) + i;
        const struct vector place = {mesh->placed.t[0], mesh->placed.t[1], mesh->placed.t[2], 0};
        const struct model_face *face = AT(struct model_face, mesh->faces);
        const struct color *colors = AT(struct color, mesh->colors);
        gte_see_placed(&view, &mesh->placed, &place, &seen);
        for (int32_t j = 0; j < mesh->face_count; j++, face++) {
            int32_t depth;
            struct poly_gt4 *packet = by_depth ? face_packet_by_depth(face, colors, &depth) : face_packet(face, colors, &depth);
            if (packet) packet_hang(packet, order + (depth < last ? depth : last));
        }
    }
}

void model_draw(int32_t number, uint32_t *order, int32_t last) { model_faces_draw(number, order, last, 0); }
void model_draw_by_depth(int32_t number, uint32_t *order, int32_t last) { model_faces_draw(number, order, last, 1); }

/* ---- things ---------------------------------------------------------------------------------------------------------- */

int object_see(const struct object *object, struct matrix *seen) {
    CALL_AS(object_matrix, object->find_matrix, object, &g_view, seen);
    if (sphere_out_of_view((const struct point *)seen->t, object->sight_radius)) return 0;
    gte_load_matrix(seen);
    return 1;
}

void thing_draw(const struct object *thing) {
    struct matrix seen;
    if (object_see(thing, &seen) && thing->mesh) mesh_draw(AT(const struct mesh, thing->mesh));
}

void thing_draw_translucent(const struct object *thing) {
    struct matrix seen;
    if (object_see(thing, &seen) && thing->mesh) mesh_draw_translucent(AT(const struct mesh, thing->mesh));
}

static void turn(struct item_object *item) {
    for (int i = 0; i < 3; i++) item->angles[i] += item->turning[i];
}

/* So far above or below the camera, or farther, nothing of it is drawn. */
static int is_level_with_camera(const struct item_object *item) {
    enum { FAR = 4096 };
    int32_t up = item->place.y - g_camera.place.y;
    return up >= -FAR && up <= FAR;
}

/* Whether the player can take it: he has to stand next to it, and its place has to be between his feet and his hips. */
static int is_at_player(const struct item_object *item) {
    const struct object *player = object_of(the_player());
    if (objects_distance(player, (const struct object *)item) >= item->near) return 0;
    return (uint16_t)(player->place.y - item->place.y - 26) < 254;
}

void item_draw(struct item_object *item) {
    enum { SOUND_TAKEN = 82, ANOTHER_STOREY = 1000 };
    struct object *object = (struct object *)item;
    int32_t up = item->place.y - object_of(the_player())->place.y;
    if (up > ANOTHER_STOREY || up < -ANOTHER_STOREY) return;
    if (!(item->flags & LYING_STILL) && g_pause == PAUSE_NOT) turn(item);
    int is_dark = item->frames & 4;
    item->frames++;
    if (is_dark && item->flags & LYING_BLINKS) return;
    if (item->frames_left-- == 0 && item->flags & LYING_VANISHES) {
        item->id = 0;
        object_free(object);
        return;
    }
    if (item->flags & LYING_CAN_BE_TAKEN && is_at_player(item) && inventory_take(item->item, item->marks)) {
        level_item_taken(object);
        play_sound(SOUND_TAKEN, &item->place);
        object_free(object);
        return;
    }
    struct matrix seen;
    if (!is_level_with_camera(item) || !object_see(object, &seen) || !item->meshes) return;
    if (item->flags & LYING_TRANSLUCENT) mesh_draw_translucent(AT(const struct mesh, item->meshes));
    else mesh_draw(AT(const struct mesh, item->meshes));
}

void debris_draw(struct item_object *piece) {
    if (!(piece->flags & LYING_STILL) && g_pause == PAUSE_NOT) turn(piece);
    struct matrix seen;
    if (!is_level_with_camera(piece) || !object_see((const struct object *)piece, &seen)) return;
    const struct short_vector middle = {0, 0, 0, 0};
    uint32_t place;
    int32_t depth_cue, flags;
    int32_t light = 4096 - 4 * RotTransPers(&middle, &place, &depth_cue, &flags);
    const struct color color = {
        piece->color[0] * light >> 12, piece->color[1] * light >> 12, piece->color[2] * light >> 12, 0
    };
    if (!piece->meshes) return;
    if (piece->translucent) mesh_draw_translucent(AT(const struct mesh, piece->meshes));
    else mesh_draw_in_color(AT(const struct mesh, piece->meshes), &color);
}

/* ---- the sky --------------------------------------------------------------------------------------------------------- */

void sky_draw(struct item_object *sky) {
    struct matrix seen;
    turn(sky);
    CALL_AS(object_matrix, sky->find_matrix, (const struct object *)sky, &g_view, &seen);
    for (int i = 0; i < 3; i++) seen.t[i] = 0;          /* The camera is always in its middle. */
    gte_load_matrix(&seen);
    if (sky->meshes) sky_draw_mesh(sky);
}

void sky_draw_mesh(const struct item_object *sky) {
    enum { FARTHEST = 4095 };
    const struct mesh *mesh = AT(struct mesh, sky->meshes);
    const struct model_face *face = AT(struct model_face, mesh->faces);
    for (int32_t i = 0; i < mesh->face_count; i++, face++) {
        int32_t depth;
        struct poly_gt4 *packet = face_packet(face, &sky->sky_color, &depth);
        if (packet) packet_hang(packet, order_entry(FARTHEST));
    }
}
