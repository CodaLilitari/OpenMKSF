/* Drawing bodies: characters and their shadows.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "draw_bodies.h"

#include "draw_meshes.h"
#include "gte_matrices.h"
#include "level_drawing.h"
#include "model_objects.h"
#include "packets.h"
#include "process.h"
#include "screen_drawing.h"
#include "texture_files.h"
#include "vector_math.h"

/* ---- a body as a whole ----------------------------------------------------------------------------------------------- */

enum { NEAR = 1200, ENTRIES = 128, DARKEST = 30, BRIGHTEST = 255 };

void body_draw(struct object *body) {
    if (body->distance <= NEAR) body_draw_near(body);
    else body_draw_far(body);
}

static int is_hidden(const struct object *body) { return body->flags & OBJECT_HIDDEN || character_of(body)->unseen; }

/* What leads from the body to the camera. The result is the entry of the picture's ordering table for its middle. */
static int32_t body_see(const struct object *body, int32_t middle_y, struct matrix *seen) {
    const struct short_vector middle = {0, middle_y, 0, 0};
    uint32_t place;
    int32_t depth_cue, flags;
    g_body_nearest = 32000;
    g_body_farthest = -32000;
    CALL_AS(object_matrix, body->find_matrix, body, &g_view, seen);
    gte_load_matrix(seen);
    return 4 * RotTransPers(&middle, &place, &depth_cue, &flags);
}

static int is_in_view(struct object *body, const struct matrix *seen) {
    body->distance = seen->t[2];
    return !sphere_out_of_view((const struct point *)seen->t, body->sight_radius);
}

/* There are ordering tables for six bodies in each picture. */
static int take_order(void) {
    struct picture *picture = AT(struct picture, g_picture);
    g_body_order = picture->character_order;
    if (picture->character_order >= ADDRESS(picture->packets)) {
        fault(134);
        return 0;
    }
    picture->character_order += ENTRIES * sizeof(uint32_t);
    return 1;
}

static void light_body(struct object *body) { light_at(&body->place, &body->color[0], &body->color[1], &body->color[2]); }

/* The farther away, the darker */
static void set_body_color(const struct object *body, int32_t depth) {
    int32_t light = 4096 - depth;
    g_body_red = body->color[0] * light >> 12;
    g_body_green = body->color[1] * light >> 12;
    g_body_blue = body->color[2] * light >> 12;
}

/* Hangs the chain of the body's own table into the picture's: from its last entry, the farthest, to the first. */
static void hang_body(int32_t depth) {
    enum { LINK = 0x00FFFFFF };
    uint32_t *order = AT(uint32_t, g_body_order), *entry = order_entry(depth);
    order[0] = (order[0] & ~LINK) | (*entry & LINK);
    *entry = (*entry & ~LINK) | (ADDRESS(&order[ENTRIES - 1]) & LINK);
}

/* Shows the points of all limbs, and draws the faces between them. */
static void draw_skin(const struct object *body, const struct matrix *seen, int32_t depth, int is_near) {
    const struct skin *skin = AT(struct skin, body->skin);
    const struct short_vector *points = AT(struct short_vector, skin->points);
    const struct skin_face *faces = AT(struct skin_face, skin->faces);
    set_body_color(body, depth);
    for (ref at = body->parts; at; at = AT(struct part, at)->next) {
        if (is_near) limb_show_near(AT(struct part, at), seen, points, g_shown_points);
        else limb_show_far(AT(struct part, at), seen, points, g_shown_points);
    }
    g_body_thickness = g_body_farthest - g_body_nearest;
    if (is_near) skin_draw_near(faces, g_shown_points, points, skin->face_count);
    else skin_draw_far(faces, g_shown_points, points, skin->face_count);
    hang_body(depth);
}

void body_draw_near(struct object *body) {
    enum { BEHIND_THE_LIVING = 48 };
    struct matrix seen;
    if (is_hidden(body)) return;
    int32_t depth = body_see(body, -120, &seen);
    if (depth < 1 || depth > 4096) return;
    if (character_of(body)->health <= 0) depth += BEHIND_THE_LIVING;
    if (!is_in_view(body, &seen) || !take_order()) return;
    light_body(body);
    draw_skin(body, &seen, depth, 1);
}

void body_draw_far(struct object *body) {
    enum { FRAMES_IN_THE_SAME_LIGHT = 6 };
    struct matrix seen;
    if (is_hidden(body)) return;
    int32_t depth = body_see(body, -110, &seen);
    if (depth < 16 || depth > 4095 || !is_in_view(body, &seen)) return;
    if (body->color_age == 0) {
        light_body(body);
        body->color_age = FRAMES_IN_THE_SAME_LIGHT;
    } else {
        body->color_age--;
    }
    if (take_order()) draw_skin(body, &seen, depth, 0);
}

/* ---- the points of its limbs ----------------------------------------------------------------------------------------- */

typedef void show_function(const struct matrix *limb, const struct short_vector *points, struct shown_point *shown,
                           int32_t count);

static void limb_show(const struct part *limb, const struct matrix *on, const struct short_vector *points,
                      struct shown_point *shown, show_function *skin_show) {
    struct matrix seen;
    CALL_AS(part_matrix_by_quaternion, limb->find_matrix, limb, on, &seen);
    if (limb->point_count < 0) {
        gte_load_matrix(&seen);
        if (limb->mesh) mesh_draw_on_body(AT(const struct mesh, limb->mesh));
        return;
    }
    if (limb->point_count > 0) skin_show(&seen, points + limb->first_point, shown + limb->first_point, limb->point_count);
    for (ref at = limb->parts; at; at = AT(struct part, at)->next)
        limb_show(AT(struct part, at), &seen, points, shown, skin_show);
}

void limb_show_near(const struct part *limb, const struct matrix *on, const struct short_vector *points,
                     struct shown_point *shown) {
    limb_show(limb, on, points, shown, skin_show_near);
}

void limb_show_far(const struct part *limb, const struct matrix *on, const struct short_vector *points,
                    struct shown_point *shown) {
    limb_show(limb, on, points, shown, skin_show_far);
}

static void load_three(const struct short_vector *points) {
    for (int i = 0; i < 3; i++) gte_load_vector(i, &points[i]);
}

static void set_shown(struct shown_point *shown, int place, int depth) {
    uint32_t x_and_y = gte_get(place);
    memcpy(&shown->x, &x_and_y, sizeof x_and_y);
    shown->depth = gte_get(depth);
}

static int32_t farther(int32_t a, int32_t b) { return a > b ? a : b; }

/* Three points at a time, as the GTE likes it. The original is careless with the farthest one: of three it only looks at the
 * last, and with two left over that is one behind them, of another limb. If there are less than three in all, it forgets to load
 * them; but no limb has so few. */
void skin_show_far(const struct matrix *limb, const struct short_vector *points, struct shown_point *shown, int32_t count) {
    int32_t farthest = 4 * g_body_farthest;
    gte_load_matrix(limb);
    if (count >= 3) load_three(points);
    for (; count >= 3; count -= 3, shown += 3) {
        gte_do(GTE_RTPT);
        for (int i = 0; i < 3; i++) set_shown(&shown[i], GTE_SXY0 + i, GTE_SZ1 + i);
        farthest = farther(farthest, gte_get(GTE_SZ3));
        points += 3;
        load_three(points);
    }
    if (count == 2) {
        gte_do(GTE_RTPT);
        for (int i = 0; i < 2; i++) set_shown(&shown[i], GTE_SXY0 + i, GTE_SZ1 + i);
    } else if (count == 1) {
        gte_do(GTE_RTPS);
        set_shown(shown, GTE_SXY2, GTE_SZ3);
    }
    if (count > 0) farthest = farther(farthest, gte_get(GTE_SZ3));
    g_body_farthest = farthest >> 2;
}

static uint8_t shade(int32_t color) { return color < DARKEST ? DARKEST : color > BRIGHTEST ? BRIGHTEST : color; }

/* Besides, what is nearer than the joint of the limb becomes lighter, and what is farther away darker. */
void skin_show_near(const struct matrix *limb, const struct short_vector *points, struct shown_point *shown, int32_t count) {
    skin_show_far(limb, points, shown, count);
    for (int32_t i = 0; i < count; i++) {
        int32_t behind = (int16_t)shown[i].depth - limb->t[2] + 30, darker = 2 * behind + (behind >> 2) + (behind >> 3);
        shown[i].color.r = shade(g_body_red - darker);
        shown[i].color.g = shade(g_body_green - darker);
        shown[i].color.b = shade(g_body_blue - darker);
    }
}

/* ---- the faces between them ------------------------------------------------------------------------------------------ */

/* The points of a face. The last two are the same if it is a triangle. */
struct corners { const struct shown_point *a, *b, *c, *d; };

static struct corners corners_of(const struct skin_face *face, const struct shown_point *shown) {
    return (struct corners){&shown[face->points[0]], &shown[face->points[1]], &shown[face->points[2]], &shown[face->points[3]]};
}

static int is_triangle(const struct skin_face *face) { return face->points[2] == face->points[3]; }

static void load_place(int gte_register, const struct shown_point *point) {
    uint32_t place;
    memcpy(&place, &point->x, sizeof place);
    gte_set(gte_register, place);
}

/* Where a face goes in the body's ordering table: its farthest corner counts. NULL if it is seen from behind. */
static uint32_t *entry_for(const struct corners *of) {
    load_place(GTE_SXY0, of->a);
    load_place(GTE_SXY1, of->b);
    load_place(GTE_SXY2, of->c);
    gte_do(GTE_NCLIP);
    if ((int32_t)gte_get(GTE_MAC0) < 0) return NULL;
    int32_t depth = (int16_t)of->a->depth;
    depth = farther(depth, (int16_t)of->b->depth);
    depth = farther(depth, (int16_t)of->c->depth);
    depth = farther(depth, (int16_t)of->d->depth);
    return depth < 0 ? NULL : body_order_entry(depth >> 2);
}

static void set_uv(uint8_t *u, uint16_t uv) { memcpy(u, &uv, sizeof uv); }
static void set_place(int16_t *x, const struct shown_point *point) { memcpy(x, &point->x, 4); }

/* In packets with a color for each corner, its place comes right behind that. */
static void set_color_and_place(uint8_t *red, int16_t *x, const struct shown_point *point) {
    memcpy(red, &point->color, 4);
    set_place(x, point);
}

#define SET_TEXTURE(packet, face)                                               \
    ((packet)->texture_page = g_textures[(face)->texture].texture_page,         \
     (packet)->palette = g_palettes[(face)->palette].id,                        \
     set_uv(&(packet)->u0, (face)->uv[0]), set_uv(&(packet)->u1, (face)->uv[1]))

void skin_draw_near(const struct skin_face *faces, const struct shown_point *shown, const struct short_vector *points,
                    int32_t count) {
    (void)points;
    for (int32_t i = 0; i < count; i++) {
        const struct skin_face *face = &faces[i];
        const struct corners of = corners_of(face, shown);
        uint32_t *entry = entry_for(&of);
        if (!entry) continue;
        void *room = packet_new();
        if (is_triangle(face)) {
            struct poly_gt3 *packet = room;
            SET_TEXTURE(packet, face);
            set_uv(&packet->u2, face->uv[2]);
            set_color_and_place(&packet->r0, &packet->x0, of.a);
            set_color_and_place(&packet->r1, &packet->x1, of.b);
            set_color_and_place(&packet->r2, &packet->x2, of.c);
            PACKET_BEGIN(packet, POLY_GT3);
        } else {
            struct poly_gt4 *packet = room;
            SET_TEXTURE(packet, face);
            set_uv(&packet->u2, face->uv[3]);
            set_uv(&packet->u3, face->uv[2]);
            set_color_and_place(&packet->r0, &packet->x0, of.a);
            set_color_and_place(&packet->r1, &packet->x1, of.b);
            set_color_and_place(&packet->r2, &packet->x2, of.d);
            set_color_and_place(&packet->r3, &packet->x3, of.c);
            PACKET_BEGIN(packet, POLY_GT4);
        }
        packet_hang(room, entry);
    }
}

void skin_draw_far(const struct skin_face *faces, const struct shown_point *shown, const struct short_vector *points,
                    int32_t count) {
    enum { DARKER = 27 };
    (void)points;
    g_body_red = farther(g_body_red - DARKER, DARKEST);
    g_body_green = farther(g_body_green - DARKER, DARKEST);
    g_body_blue = farther(g_body_blue - DARKER, DARKEST);
    const uint32_t color = g_body_red + (g_body_green << 8) + (g_body_blue << 16);
    for (int32_t i = 0; i < count; i++) {
        const struct skin_face *face = &faces[i];
        const struct corners of = corners_of(face, shown);
        uint32_t *entry = entry_for(&of);
        if (!entry) continue;
        void *room = packet_new();
        if (is_triangle(face)) {
            struct poly_ft3 *packet = room;
            memcpy(&packet->r, &color, sizeof color);
            SET_TEXTURE(packet, face);
            set_uv(&packet->u2, face->uv[2]);
            set_place(&packet->x0, of.a);
            set_place(&packet->x1, of.b);
            set_place(&packet->x2, of.c);
            PACKET_BEGIN(packet, POLY_FT3);
        } else {
            struct poly_ft4 *packet = room;
            memcpy(&packet->r, &color, sizeof color);
            SET_TEXTURE(packet, face);
            set_uv(&packet->u2, face->uv[3]);
            set_uv(&packet->u3, face->uv[2]);
            set_place(&packet->x0, of.a);
            set_place(&packet->x1, of.b);
            set_place(&packet->x2, of.d);
            set_place(&packet->x3, of.c);
            PACKET_BEGIN(packet, POLY_FT4);
        }
        packet_hang(room, entry);
    }
}

/* ---- shadows --------------------------------------------------------------------------------------------------------- */

static void draw_shadow(const struct object *object, int32_t size) {
    enum { NEAREST = 16 };
    const struct shadow *shadow = (const struct shadow *)object;
    const struct short_vector middle = {0, -90, 0, 0};
    struct matrix seen;
    uint32_t place;
    int32_t depth_cue, flags;
    if (!object_see(object, &seen)) return;
    int32_t depth = 4 * RotTransPers(&middle, &place, &depth_cue, &flags) + 1;
    if (depth < NEAREST || !shadow->mesh) return;
    shadow_draw_square(AT(const struct mesh, shadow->mesh), AT(const struct object, shadow->of), size, depth);
}

void shadow_draw(const struct object *shadow) {
    const struct object *of = AT(const struct object, ((const struct shadow *)shadow)->of);
    if (!(of->flags & OBJECT_HIDDEN)) draw_shadow(shadow, 125);
}

void shadow_draw_smaller(const struct object *shadow) { draw_shadow(shadow, 108); }

/* It takes away light, as much as the body has. The square is made anew in the model itself each time. */
void shadow_draw_square(const struct mesh *mesh, const struct object *of, int32_t size, int32_t depth) {
    enum { BLENDING = 0x60 };                           /* of the bits of a texture page */
    struct model_face *face = AT(struct model_face, mesh->faces);
    const struct color color = {of->color[0], of->color[0], of->color[0], 0};
    int32_t half = size * 160 >> 8, other_half = -(size * 160) >> 8, unused;
    for (int i = 0; i < 4; i++) face->corners[i].y = 0;
    face->corners[0].x = face->corners[1].x = other_half;
    face->corners[2].x = face->corners[3].x = half;
    face->corners[0].z = face->corners[3].z = other_half;
    face->corners[1].z = face->corners[2].z = half;
    struct poly_gt4 *packet = face_packet(face, &color, &unused);
    if (!packet) return;
    SetSemiTrans((struct poly_f3 *)packet, 1);
    packet->texture_page = (packet->texture_page & ~BLENDING) | BLENDS_TAKES_AWAY;
    packet_hang(packet, order_entry(depth));
}
