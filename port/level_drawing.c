/* Drawing the level, and the lights that move in it.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "level_drawing.h"

#include "distances_and_directions.h"
#include "gte_matrices.h"
#include "heap.h"
#include "level_geometry.h"
#include "picture_buffers.h"
#include "process.h"
#include "walls_and_floors.h"

static struct level_node *node_at(int32_t node) { return AT(struct level_node, g_level_nodes) + node; }
static struct object *player_object(void) { return object_of(the_player()); }

static struct point place_of(const struct moving_light *light) {
    return (struct point){light->place.x, light->place.y, light->place.z};
}

static int32_t distance_to_light(const struct moving_light *light, const struct point *place) {
    const struct point from = place_of(light);
    return SquareRoot0(distance_squared(place, &from));
}

static int is_member(REF(const uint8_t) set, int32_t number) { return AT(uint8_t, set)[number >> 3] >> (number & 7) & 1; }
static void add_member(REF(uint8_t) set, int32_t number) { AT(uint8_t, set)[number >> 3] |= 1 << (number & 7); }

/* ---- moving lights ----------------------------------------------------------------------------------------------------- */

/* The new one is at 0, 0, 0 and black, and whoever makes it has to say how far it shines. */
struct moving_light *moving_light_new(void) {
    struct moving_light *light = heap_allocate(g_leaf_set_bytes + g_fixture_set_bytes + (int32_t)sizeof *light);
    if (!light) return NULL;
    light->spread_from.x = light->spread_from.y = light->spread_from.z = NOT_SPREAD_YET;
    light->leaves = ADDRESS(light + 1);
    light->fixtures = light->leaves + g_leaf_set_bytes;
    light->next = g_moving_lights;
    g_moving_lights = ADDRESS(light);
    return light;
}

/* How far from it something may be that it is still thought to reach */
static int32_t spread_reach(const struct moving_light *light) { return (light->reach >> 1) + 512; }

/* Goes through the tree as far as the light may reach, beginning on its own side of each plane. */
static void spread_to_leaves(const struct moving_light *light, int32_t node) {
    const struct level_node *at = node_at(node);
    const int is_behind = gte_measure(&at->plane) >= 0;
    const int32_t here = is_behind ? at->positive : at->negative, other = is_behind ? at->negative : at->positive;
    const struct point center = {at->center[0], at->center[1], at->center[2]};
    if (distance_to_light(light, &center) > at->radius + spread_reach(light)) return;
    if (here >= 0) spread_to_leaves(light, here);
    if (at->leaf >= 0) add_member(light->leaves, at->leaf);
    if (other >= 0) spread_to_leaves(light, other);
}

void moving_light_spread(struct moving_light *light) {
    const struct point from = place_of(light);
    gte_load_matrix(&g_view);
    gte_measure_from(&from);
    for (int32_t i = 0; i < g_fixture_count; i++) {
        const struct fixture *fixture = AT(struct fixture, g_fixtures) + i;
        if (!fixture->face_count || distance_to_light(light, &fixture->place) >= spread_reach(light)) continue;
        add_member(light->fixtures, i);
    }
    spread_to_leaves(light, 0);
}

/* Takes a light off the list and gives the one behind it. */
static REF(struct moving_light) moving_light_free(struct moving_light *light) {
    REF(struct moving_light) *at = &g_moving_lights;
    while (*at && *at != ADDRESS(light)) at = &AT(struct moving_light, *at)->next;
    if (!*at) return 0;
    *at = light->next;
    heap_free(light);
    return *at;
}

void moving_lights_update(void) {
    enum { MOVED = 512 };                               /* only after that is it worth to look again what it reaches */
    for (ref at = g_moving_lights; at;) {
        struct moving_light *light = AT(struct moving_light, at);
        const int32_t x = light->place.x - light->spread_from.x, y = light->place.y - light->spread_from.y,
                      z = light->place.z - light->spread_from.z;
        if ((x < 0 ? -x : x) + (y < 0 ? -y : y) + (z < 0 ? -z : z) > MOVED) {
            memset(AT(uint8_t, light->leaves), 0, g_leaf_set_bytes);
            memset(AT(uint8_t, light->fixtures), 0, g_fixture_set_bytes);
            moving_light_spread(light);
            light->spread_from = light->place;
        }
        int has_burnt_down = 0;
        if (!g_pause) {
            const int32_t more = random_up_to(light->flicker);
            light->reach_now = light->reach + more;
            has_burnt_down = light->frames && --light->frames == 0;
        }
        at = has_burnt_down ? moving_light_free(light) : light->next;
    }
}

/* Of the moving lights that may fall on something the first two count. */
void leaf_find_lights(const struct level_node *leaf, struct lit_by *result) {
    *result = (struct lit_by){.count = 0};
    for (ref at = g_moving_lights; at && result->count < 2; at = AT(struct moving_light, at)->next)
        if (is_member(AT(struct moving_light, at)->leaves, leaf->leaf)) result->lights[result->count++] = at;
}

int32_t fixture_find_lights(int32_t fixture, REF(struct moving_light) lights[2]) {
    int32_t count = 0;
    lights[0] = lights[1] = 0;
    for (ref at = g_moving_lights; at && count < 2; at = AT(struct moving_light, at)->next)
        if (is_member(AT(struct moving_light, at)->fixtures, fixture)) lights[count++] = at;
    return count;
}

void light_above_jax_process(void) {
    enum { ABOVE = 200 };
    struct moving_light *light = moving_light_new();
    if (!light) return;
    light->red = 4096;
    light->green = 2048;
    light->blue = 512;
    light->reach = 480;
    light->frames = 0;
    light->flicker = 96;
    for (;;) {
        struct point from_him = {0, 0, 0};              /* With numbers here it would turn with him. */
        vector_turn_with_object(player_object(), &from_him);
        const struct point *jax = &player_object()->place;
        light->place.x = jax->x + from_him.x;
        light->place.y = jax->y + from_him.y - ABOVE;
        light->place.z = jax->z + from_him.z;
        process_sleep(2);
    }
}

/* ---- the light at a place ---------------------------------------------------------------------------------------------- */

struct brightness { int32_t red, green, blue; };

/* What a lamp of the level gives there. The closer, the more, but not evenly: 2 + 35 s + 30 s s percent, if s is the share of its
 * reach that is left. */
static void add_lamp(const struct point *place, struct brightness *light) {
    enum { CLOSEST = 64, ALL = 4096 };
    const struct level_light *lamp = AT(struct level_light, g_level_lights) + g_light_number;
    gte_set(GTE_IR1, place->x - lamp->place.x);
    gte_set(GTE_IR2, place->y - lamp->place.y);
    gte_set(GTE_IR3, place->z - lamp->place.z);
    gte_do(GTE_SQR_UNSHIFTED);
    for (int i = 0; i < 3; i++) g_light_squares[i] = gte_get(GTE_MAC1 + i);
    g_light_distance = SquareRoot0(g_light_squares[0] + g_light_squares[1] + g_light_squares[2]) + CLOSEST;

    const int32_t reach = lamp->reach >> 12;
    int32_t left = reach - g_light_distance;
    if (left < 0) left = 0;
    g_light_share = (left << 12) / reach;
    if (g_light_share > 0) {
        g_light_share = (1433 * g_light_share >> 12) + ((g_light_share * g_light_share >> 12) * 1228 >> 12) + 81;
        if (g_light_share > ALL) g_light_share = ALL;
    }
    g_light_strength = g_light_share * lamp->strength >> 12;
    if (g_light_strength < 0) g_light_strength = 0;
    light->red += g_light_strength * lamp->color.r >> 12;
    light->green += g_light_strength * lamp->color.g >> 12;
    light->blue += g_light_strength * lamp->color.b >> 12;
}

static uint8_t at_most(int32_t light) { return (uint16_t)light > MOST_LIGHT ? MOST_LIGHT : light; }

/* Outside of the level it is black. */
void light_at(const struct point *place, uint8_t *red, uint8_t *green, uint8_t *blue) {
    struct brightness light = {0, 0, 0};
    *blue = *green = *red = 0;
    const uint16_t *lamps = lights_near(place);
    if (!lamps) return;
    for (g_light_place = 0; g_light_place < lamps[0]; g_light_place++) {
        g_light_number = lamps[1 + g_light_place];
        add_lamp(place, &light);
    }
    for (ref at = g_moving_lights; at; at = AT(struct moving_light, at)->next) {
        const struct moving_light *moving = AT(struct moving_light, at);
        g_light_distance = distance_to_light(moving, place);
        if (g_light_distance >= moving->reach_now) continue;
        g_light_share = ((moving->reach_now - g_light_distance) << 12) / moving->reach_now;
        light.red += moving->red * g_light_share >> 16;
        light.green += moving->green * g_light_share >> 16;
        light.blue += moving->blue * g_light_share >> 16;
    }
    *red = at_most(light.red + g_level_light_red);
    *green = at_most(light.green + g_level_light_green);
    *blue = at_most(light.blue + g_level_light_blue);
}

/* ---- which leaves are drawn -------------------------------------------------------------------------------------------- */

/* On the way through the tree. The depth is that of the node at hand; the second of two halves counts as deep as the whole. */
struct search {
    int32_t depth, faces;
    int32_t view;                                       /* what came out last: NOT_IN_VIEW and so on */
    int32_t depth_unseen;                               /* the depth of the last one that was not in view */
};

/* Below a node that is all in view nothing has to be tested any more. That was the idea, but the depth is only kept for nodes
 * that are not in view at all. So a few leaves too many are drawn. */
static int node_in_view(const struct level_node *node, struct search *search) {
    enum { MARGIN = 32 };
    if (search->view == IN_VIEW && search->depth > search->depth_unseen) return 1;
    search->view = sphere_in_view_from_world((const struct short_vector *)node->center, node->radius + MARGIN);
    if (search->view == NOT_IN_VIEW) search->depth_unseen = search->depth;
    return search->view != NOT_IN_VIEW;
}

/* 0 if there are more faces than can be drawn */
static int leaf_drawn(const struct level_node *leaf, struct search *search) {
    if (g_drawn_leaf_count >= MOST_DRAWN_LEAVES) return 1;
    leaf_find_lights(leaf, &g_drawn_leaf_lights[g_drawn_leaf_count]);
    struct drawn_leaf *drawn = &g_drawn_leaves[g_drawn_leaf_count++];
    drawn->faces = g_level_faces + leaf->first_face * (int32_t)sizeof(struct level_face);
    drawn->face_count = leaf->face_count;
    search->faces += leaf->face_count;
    return search->faces <= MOST_DRAWN_FACES;
}

/* Goes through a part of the level, what is near Jax first. Gives 0 if it has to end. */
static int find_drawn(int32_t node, struct search *search) {
    const struct level_node *at = node_at(node);
    g_nodes_visited++;
    const int is_behind = gte_measure(&at->plane) >= 0;
    const int32_t here = is_behind ? at->positive : at->negative, other = is_behind ? at->negative : at->positive;
    if (!node_in_view(at, search)) return 1;
    if (here >= 0) {
        search->depth++;
        if (!find_drawn(here, search)) return 0;
        search->depth--;
    }
    if (at->leaf >= 0 && is_member(ADDRESS(g_seen_leaves), at->leaf) && !leaf_drawn(at, search)) return 0;
    return other < 0 || find_drawn(other, search);
}

void leaves_find_drawn(int16_t node) {
    VSync(1);
    const struct point from = player_object()->place;
    gte_load_matrix(&g_view);
    gte_measure_from(&from);
    g_level_zero_4 = 0;
    if (node < 0) return;
    g_level_zero_5 = 0;
    find_drawn(node, &(struct search){.view = NOT_IN_VIEW, .depth_unseen = 1024});
}

/* ---- faces ------------------------------------------------------------------------------------------------------------- */

/* A struct poly_gt4 as words. The GPU wants the corners in this order. */
struct face_packet { uint32_t tag; struct { uint32_t color, point, uv; } corner_0, corner_1, corner_3, corner_2; };

enum {
    NEAREST = 128, FARTHEST = 4063,                     /* how far the farthest corner of a face can be from the camera */
    NEAR = 512                                          /* A face that is nearer than this is cut into four. */
};

static uint32_t color_word(const struct color *color) {
    uint32_t word;
    memcpy(&word, color, sizeof word);
    return word;
}

static void face_colors_begin(void) {
    gte_set(GTE_RGB1, 0);
    gte_set(GTE_RGB2, 0);
}

/* Turns the corners 0, 1 and 3. Does one see the front of the face? */
static int face_shows(const struct level_face *face) {
    gte_load_vector(0, &face->corners[0]);
    gte_load_vector(1, &face->corners[1]);
    gte_load_vector(2, &face->corners[3]);
    gte_do(GTE_RTPT);
    gte_do(GTE_NCLIP);
    /* The original also asks for a register that is never below 0. It meant the GTE's flags, which are if a point is too near to
     * be turned. So such faces are drawn, too. */
    return (int32_t)gte_get(GTE_MAC0) > 0;
}

/* Are these three all above the picture, or all on one side of it? */
static int face_beside_picture(void) {
    int above = 0, left = 0, right = 0;
    for (int i = 0; i < 3; i++) {
        const uint32_t point = gte_get(GTE_SXY0 + i);
        const int16_t x = point, y = point >> 16;
        above += y < -65;
        left += x < -97;
        right += x >= 608;
    }
    return above == 3 || left == 3 || right == 3;
}

static void packet_begin(struct face_packet *packet) {
    packet->corner_0.point = gte_get(GTE_SXY0);
    packet->corner_1.point = gte_get(GTE_SXY1);
    packet->corner_3.point = gte_get(GTE_SXY2);
}

/* Turns the last corner, too, and puts in all but the colors. `depths` are those of the corners; gives the largest one. */
static int32_t packet_go_on(struct face_packet *packet, const struct level_face *face, int32_t depths[4]) {
    depths[0] = gte_get(GTE_SZ1);
    depths[1] = gte_get(GTE_SZ2);
    depths[3] = gte_get(GTE_SZ3);
    gte_load_vector(0, &face->corners[2]);
    gte_do(GTE_RTPS);
    depths[2] = gte_get(GTE_SZ3);
    packet->corner_2.point = gte_get(GTE_SXY2);
    packet->corner_0.uv = face->uv_0 | (uint32_t)face->palette << 16;
    packet->corner_1.uv = face->uv_1 | (uint32_t)face->texture_page << 16;
    packet->corner_2.uv = face->uv_2;
    packet->corner_3.uv = face->uv_3;
    int32_t largest = depths[0];
    for (int i = 1; i < 4; i++) if (depths[i] > largest) largest = depths[i];
    return largest;
}

/* Puts it into the ordering table. Gives the place for the next one. */
static struct face_packet *packet_end(struct face_packet *packet, REF(uint32_t) order, int32_t depth) {
    enum { WORDS = 12, ADDRESS_BITS = 0xFFFFFF };
    uint32_t *entry = AT(uint32_t, order) + depth;
    packet->tag = WORDS << 24;
    if (depth < NEAR) return (struct face_packet *)((uint32_t *)packet + quad_split((struct poly_gt4 *)packet, entry, 1));
    packet->tag |= *entry & ADDRESS_BITS;
    *entry = (*entry & ~(uint32_t)ADDRESS_BITS) | (ADDRESS(packet) & ADDRESS_BITS);
    return packet + 1;
}

/* The color of a corner: the farther away, the nearer to that of the haze */
static uint32_t color_in_haze(const struct color *color, int32_t depth) {
    gte_set(GTE_IR0, depth);
    gte_set(GTE_RGBC, color_word(color));
    gte_do(GTE_DPCS);
    return gte_get(GTE_RGB2);
}

ref faces_draw(const struct level_face *faces, int32_t count, REF(struct poly_gt4) packets, REF(uint32_t) order) {
    struct face_packet *packet = AT(struct face_packet, packets);
    face_colors_begin();
    for (const struct level_face *face = faces; count > 0; face++, count--) {
        int32_t depths[4];
        if (!face_shows(face)) continue;
        const int32_t first_depth = gte_get(GTE_SZ1);
        if (first_depth >= NEAR && face_beside_picture()) continue;
        packet_begin(packet);
        if (first_depth > FARTHEST) continue;
        const int32_t depth = packet_go_on(packet, face, depths);
        if (depth < NEAREST || depth > FARTHEST) continue;
        packet->corner_0.color = color_in_haze(&face->colors[0], depths[0]);
        packet->corner_1.color = color_in_haze(&face->colors[1], depths[1]);
        packet->corner_2.color = color_in_haze(&face->colors[2], depths[2]);
        packet->corner_3.color = color_in_haze(&face->colors[3], depths[3]);
        g_faces_drawn += depth < NEAR ? 5 : 1;
        packet = packet_end(packet, order, depth);
    }
    return ADDRESS(packet);
}

/* ---- faces with moving lights on them ---------------------------------------------------------------------------------- */

struct lamp { const struct moving_light *light; struct point place; };

/* The original has no room for all it needs, so it keeps much in registers of the GTE that are for something else: the places of
 * the lights and the corners of the face. They stay there, and those of the second light change how much haze others get who ask
 * the GTE for that, until the next picture. */
static void leave_place(const struct point *place, int first, int second, int third) {
    gte_set_control(first, place->x);
    gte_set_control(second, place->y);
    gte_set_control(third, place->z);
}

static void leave_corners(const struct level_face *face) {
    static const uint8_t registers[3][2] = {{GTE_L11_12, GTE_L13_21}, {GTE_L22_23, GTE_L31_32}, {GTE_LG2_3, GTE_LB1_2}};
    for (int i = 0; i < 3; i++) {
        gte_set_control(registers[i][0], gte_get(GTE_VXY0 + 2 * i));
        gte_set_control(registers[i][1], gte_get(GTE_VZ0 + 2 * i));
    }
    uint32_t last[2];
    memcpy(last, &face->corners[2], sizeof last);
    gte_set_control(GTE_LR1_2, last[0]);
    gte_set_control(GTE_LR3_G1, last[1]);
}

/* How strong a light is at a corner. It gets weaker with the square of the distance. */
static int32_t light_on_corner(const struct lamp *lamp, const struct short_vector *corner) {
    gte_set(GTE_IR1, lamp->place.x - corner->x);
    gte_set(GTE_IR2, lamp->place.y - corner->y);
    gte_set(GTE_IR3, lamp->place.z - corner->z);
    gte_do(GTE_SQR_UNSHIFTED);
    const uint32_t squared = gte_get(GTE_MAC1) + gte_get(GTE_MAC2) + gte_get(GTE_MAC3);
    const int32_t strength = lamp->light->reach_now - (int32_t)(squared >> 9);
    return strength > 0 ? strength : 0;
}

/* Adds it to the color that the GTE has worked out last. */
static uint32_t color_with_light(const struct lamp *lamp, int32_t strength) {
    gte_set(GTE_IR0, strength);
    gte_set(GTE_IR1, lamp->light->red);
    gte_set(GTE_IR2, lamp->light->green);
    gte_set(GTE_IR3, lamp->light->blue);
    gte_do(GTE_GPL);
    return gte_get(GTE_RGB2);
}

/* The color of a corner with one light or, if there is an `other`, with two */
static uint32_t color_lit(const struct level_face *face, int corner, int32_t depth, const struct lamp *light,
                          const struct lamp *other) {
    int32_t strength = light_on_corner(light, &face->corners[corner]);
    color_in_haze(&face->colors[corner], depth);
    uint32_t color = color_with_light(light, strength);
    if (!other) return color;
    /* The next square goes where the color is. The registers for points are free. */
    for (int i = 0; i < 3; i++) gte_set(GTE_SXY0 + i, gte_get(GTE_MAC1 + i));
    strength = light_on_corner(other, &face->corners[corner]);
    for (int i = 0; i < 3; i++) gte_set(GTE_MAC1 + i, gte_get(GTE_SXY0 + i));
    return color_with_light(other, strength);
}

static ref draw_lit(const struct level_face *faces, int32_t count, REF(struct poly_gt4) packets, REF(uint32_t) order,
                    const struct lamp *light, const struct lamp *other) {
    struct face_packet *packet = AT(struct face_packet, packets);
    leave_place(&light->place, GTE_RBK, GTE_GBK, GTE_BBK);
    if (other) leave_place(&other->place, GTE_DQA, GTE_DQB, GTE_ZSF4);
    face_colors_begin();
    for (const struct level_face *face = faces; count > 0; face++, count--) {
        int32_t depths[4];
        if (!face_shows(face)) continue;
        packet_begin(packet);
        leave_corners(face);
        const int32_t depth = packet_go_on(packet, face, depths);
        if (depth < NEAREST || depth > FARTHEST) continue;
        packet->corner_0.color = color_lit(face, 0, depths[0], light, other);
        packet->corner_1.color = color_lit(face, 1, depths[1], light, other);
        packet->corner_2.color = color_lit(face, 2, depths[2], light, other);
        packet->corner_3.color = color_lit(face, 3, depths[3], light, other);
        packet = packet_end(packet, order, depth);
    }
    return ADDRESS(packet);
}

ref faces_draw_lit(const struct level_face *faces, int32_t count, REF(struct poly_gt4) packets, REF(uint32_t) order,
                   const struct moving_light *light) {
    return draw_lit(faces, count, packets, order, &(struct lamp){light, place_of(light)}, NULL);
}

ref faces_draw_lit_twice(const struct level_face *faces, int32_t count, REF(struct poly_gt4) packets, REF(uint32_t) order,
                         const struct moving_light *light, const struct moving_light *other) {
    return draw_lit(faces, count, packets, order, &(struct lamp){light, place_of(light)}, &(struct lamp){other, place_of(other)});
}

/* ---- leaves and fixtures ----------------------------------------------------------------------------------------------- */

static void draw_with_lights(REF(struct level_face) faces, int32_t count, const REF(struct moving_light) lights[2],
                             int32_t light_count) {
    struct picture *picture = AT(struct picture, g_picture);
    const struct level_face *first = AT(struct level_face, faces);
    const struct moving_light *light = AT(struct moving_light, lights[0]), *other = AT(struct moving_light, lights[1]);
    ref next = picture->next_packet;
    if (!light_count) next = faces_draw(first, count, next, picture->order);
    else if (light_count == 1) next = faces_draw_lit(first, count, next, picture->order, light);
    else next = faces_draw_lit_twice(first, count, next, picture->order, light, other);
    picture->next_packet = next;
}

void leaves_draw(void) {
    for (int32_t i = 0; i < g_drawn_leaf_count; i++) {
        const struct lit_by *by = &g_drawn_leaf_lights[i];
        draw_with_lights(g_drawn_leaves[i].faces, g_drawn_leaves[i].face_count, by->lights, by->count);
    }
}

/* 1 if nothing of a ball shows. The GTE has the view. */
int32_t fixture_unseen(const struct short_vector *place, int16_t radius) {
    enum { NEAREST_DEPTH = 201 };
    const struct point at = gte_transform(place);
    g_fixture_in_view.x = at.x;
    g_fixture_in_view.y = at.y;
    g_fixture_in_view.z = at.z;
    const int32_t depth = at.z + radius;
    if (depth < NEAREST_DEPTH) return 1;
    const int32_t x = g_fixture_in_view.x >>= 1, y = g_fixture_in_view.y >>= 1;
    const int32_t width = depth * 5242 >> 12, height = depth * 2457 >> 12;
    return y - radius > height || y + radius < -height || x - radius > width || x + radius < -width;
}

/* What leads from a fixture to the camera */
static void find_fixture_view(const struct fixture *fixture) {
    g_fixture_place.x = fixture->place.x;
    g_fixture_place.y = fixture->place.y;
    g_fixture_place.z = fixture->place.z;
    gte_load_rotation(GTE_RT11_12, &g_view);
    for (int column = 0; column < 3; column++) {
        for (int row = 0; row < 3; row++) gte_set(GTE_IR1 + row, fixture->placed.m[row][column]);
        gte_do(GTE_MVMVA(1, 0, 3, 3, 0));
        for (int row = 0; row < 3; row++) g_fixture_view.m[row][column] = gte_get(GTE_IR1 + row);
    }
    ApplyMatrixLV(&g_view, &g_fixture_place, (struct vector *)g_fixture_view.t);
    for (int i = 0; i < 3; i++) g_fixture_view.t[i] += g_view.t[i];
    gte_load_matrix(&g_fixture_view);
}

/* Faces of a fixture count from its own middle, so the lights have to do that as well while it is drawn. */
static void move_light(struct moving_light *light, const struct point *middle, int32_t times) {
    light->place.x += times * middle->x;
    light->place.y += times * middle->y;
    light->place.z += times * middle->z;
}

static void fixture_draw(struct fixture *fixture, int32_t number) {
    enum { RADIUS = 3200, HIGHEST = 4096, BEHIND = 1100, FARTHEST_MIDDLE = 3500 };
    gte_load_matrix(&g_view);
    g_fixture_middle.x = fixture->place.x;
    g_fixture_middle.y = fixture->place.y;
    g_fixture_middle.z = fixture->place.z;
    const int32_t unseen = fixture_unseen(&g_fixture_middle, RADIUS), up = g_fixture_middle.y - g_camera.place.y;
    fixture->drawn = !unseen && (up < 0 ? -up : up) <= HIGHEST;
    if (!fixture->drawn) return;

    find_fixture_view(fixture);
    if (g_fixture_view.t[2] < -BEHIND || g_fixture_view.t[2] > FARTHEST_MIDDLE) {
        fixture->drawn = 0;
        return;
    }
    REF(struct moving_light) lights[2];
    const int32_t light_count = fixture_find_lights(number, lights);
    for (int32_t i = 0; i < light_count; i++) move_light(AT(struct moving_light, lights[i]), &fixture->place, -1);
    draw_with_lights(fixture->faces, fixture->face_count, lights, light_count);
    for (int32_t i = 0; i < light_count; i++) move_light(AT(struct moving_light, lights[i]), &fixture->place, 1);
}

void fixtures_draw(void) {
    for (int32_t i = 0; i < g_fixture_count; i++) {
        struct fixture *fixture = AT(struct fixture, g_fixtures) + i;
        if (!(fixture->flags & FIXTURE_HIDDEN)) fixture_draw(fixture, i);
    }
    gte_load_matrix(&g_view);
    gte_measure_from(&g_view_place);
}

void draw_after_level_nothing(void) {}

/* ---- the level ------------------------------------------------------------------------------------------------------------ */

/* All faces need only the color, which stays in the GTE. */
static void haze_prepare(void) {
    gte_set(GTE_RGBC, g_haze_gray);
    gte_set(GTE_IR0, g_haze_amount);
    for (int i = 0; i < 3; i++) gte_set_control(GTE_RFC + i, g_haze_color[i]);
    gte_do(GTE_DPCS);
    for (int i = 0; i < 3; i++) {
        g_haze_packed[i] = gte_get(GTE_RGB0 + i);
        g_haze_short[i] = gte_get(GTE_IR1 + i);
    }
    gte_set(GTE_IR0, g_haze_second_amount);
    gte_set(GTE_MAC1, g_haze_base_red);
    gte_set(GTE_MAC2, g_haze_base_green);
    gte_set(GTE_MAC3, g_haze_base_blue);
    for (int i = 0; i < 3; i++) gte_set(GTE_IR1 + i, g_haze_second_color[i]);
    gte_do(GTE_GPL);
    for (int i = 0; i < 3; i++) g_haze_result[i] = gte_get(GTE_MAC1 + i);
    SetFogNearFar(g_fog_near, g_fog_far, g_fog_distance);
}

/* The point 0, 0, 0, for nobody */
static void zero_point_turn(void) {
    gte_load_matrix(&g_zero_point_view);
    gte_load_vector(0, &g_zero_point);
    gte_do(GTE_RTPS);
    g_zero_point_depth = gte_get(GTE_SZ3);
    g_zero_point_in_picture = gte_get(GTE_SXY2);
    g_zero_point_flags = gte_get_control(GTE_FLAG);
}

/* For how long the part of the work has gone on that is measured. The next one begins with time_begin. */
static int32_t time_taken(void) { return (VSync(1) - g_level_time) & 0x7FFF; }
static void time_begin(void) { g_level_time = VSync(1); }

void level_draw(struct object *object) {
    (void)object;
    g_level_draws = 1;
    moving_lights_update();
    haze_prepare();
    g_level_zero_2 = g_level_zero_3 = g_nodes_visited = 0;
    g_level_zero_6 = g_level_zero_8 = g_level_zero_7 = 0;
    g_level_zero_1 = 0;
    g_drawn_leaf_count = 0;
    g_level_packets_from = AT(struct picture, g_picture)->next_packet;

    time_begin();
    if (!g_level_was_drawn) g_level_was_drawn = 1;
    const struct point from = player_object()->place;
    gte_measure_from(&from);
    const uint8_t *seen = level_seen_from(&from, 0);
    if (g_leaf_set_bytes) leaf_set_unpack(seen, g_seen_leaves);
    g_level_zero_9 = 0;
    leaves_find_drawn(0);
    g_lines_for_finding = time_taken();

    time_begin();
    CALL(g_draw_fixtures);
    g_lines_for_fixtures = time_taken();
    time_begin();
    g_lines_for_nothing = time_taken();
    time_begin();
    g_faces_drawn = 0;
    CALL(g_draw_leaves);
    g_lines_for_leaves = time_taken();

    zero_point_turn();
    if (g_show_surfaces) g_surfaces_shown = ADDRESS(floors_near(&player_object()->place));
    if (g_show_surfaces & 1) {
        g_surfaces_shown = ADDRESS(walls_near(&player_object()->place));
        walls_show(AT(uint16_t, g_surfaces_shown), 240);
    }
    if (g_show_surfaces & 2) floors_show(AT(uint16_t, g_surfaces_shown), 240);  /* with the walls' list if both are shown */
    g_lines_for_level = g_lines_for_finding + g_lines_for_fixtures + g_lines_for_nothing + g_lines_for_leaves;
}

/* ---- nothing calls this any more --------------------------------------------------------------------------------------- */

void fade_table_fill(uint8_t *table, int32_t steps, int32_t share) {
    g_fade_share = share;
    const int32_t bright = (share * 256 / 8192) * steps >> 8, fading = steps - bright;
    for (int32_t step = 0; step < steps; step++) {
        const int32_t light = step > bright ? fading - (step - bright) : fading;
        for (int32_t i = 0; i < 256; i++) *table++ = i * light / fading;
    }
}
