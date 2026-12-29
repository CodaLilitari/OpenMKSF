/* The geometry of a level: how its file is read, and how to find what is at a place.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "level_geometry.h"

#include "disc_files.h"
#include "follow_camera.h"
#include "gte_matrices.h"
#include "heap.h"
#include "level_drawing.h"
#include "texture_files.h"
#include "walls_and_floors.h"

/* ---- its file ---------------------------------------------------------------------------------------------------------- */

static void divider_reset(void) {
    g_quad_divider.times = 2;
    g_quad_divider.width = 512;
    g_quad_divider.height = 240;
}

/* `bytes` is the size of the largest file that will ever be in this place. */
void level_geometry_load(const char *name, REF(struct level_node) *nodes, ref *unused, int32_t bytes) {
    enum { SECTOR = 2048 };
    (void)unused;
    archive_open("sf.cdf");
    void *file = heap_allocate_kept((bytes + SECTOR - 1) & -SECTOR);
    g_geometry_file_memory = ADDRESS(file);
    archive_read(name, file);
    level_geometry_prepare(ADDRESS(file), nodes);
    divider_reset();
}

void level_geometry_exchange(const char *name, REF(struct level_node) *nodes, ref *unused) {
    (void)unused;
    archive_open("sf.cdf");
    archive_file_bytes(name);                           /* The original does not look at the answer. */
    ref file = g_geometry_file_memory;
    archive_read(name, AT(void, file));
    level_geometry_prepare(file, nodes);
    divider_reset();
}

/* The next part of the file: how many there are of something, and then those. Gives where they begin. */
static ref next_part(ref *at, int32_t *count, uint32_t bytes) {
    const ref first = *at + 4;
    *count = *AT(int32_t, *at);
    *at = first + (uint32_t)*count * bytes;
    return first;
}

/* The surfaces of all solids come one after the other. */
static void solids_find_surfaces(REF(struct solid) solids, int32_t count, REF(struct surface) surfaces) {
    for (int32_t i = 0; i < count; i++) {
        struct solid *solid = AT(struct solid, solids) + i;
        solid->surfaces = surfaces;
        surfaces += (uint32_t)solid->surface_count * sizeof(struct surface);
    }
}

/* And so do their faces. In the file each has the number of its first one, but only that of the first fixture is used. */
static void fixtures_find_faces(struct fixture *fixtures) {
    ref faces = g_level_faces + fixtures[0].faces * sizeof(struct level_face);
    for (int32_t i = 0; i < g_fixture_count; i++) {
        fixtures[i].faces = faces;
        fixtures[i].cleared = 0;
        faces += (uint32_t)fixtures[i].face_count * sizeof(struct level_face);
    }
}

/* What takes the place of something that breaks does not show before that. */
static void fixtures_hide_broken(struct fixture *fixtures) {
    for (int32_t i = 0; i < g_wall_count; i++) {
        const struct solid *wall = AT(struct solid, g_walls) + i;
        for (int32_t k = 0; k < wall->surface_count; k++)
            if (AT(struct surface, wall->surfaces)[k].flags & WALL_CAN_BREAK)
                fixtures[fixtures[wall->fixture].broken].flags = FIXTURE_HIDDEN;
    }
}

void level_geometry_prepare(REF(struct geometry_file) file, REF(struct level_node) *nodes) {
    struct geometry_file *head = AT(struct geometry_file, file);
    g_geometry_file = file;
    g_moving_lights = 0;
    g_level_was_drawn = 0;

    int16_t texture, palette;
    texture_find(head->name, &texture, &palette);
    g_level_first_texture = texture;
    g_level_first_palette = palette;

    ref at = ADDRESS(&head->node_count);
    int32_t count;
    *nodes = next_part(&at, &g_level_node_count, sizeof(struct level_node));
    g_level_faces = next_part(&at, &g_level_face_count, sizeof(struct level_face));

    const ref wall_surfaces = next_part(&at, &count, sizeof(struct surface));
    g_walls = next_part(&at, &g_wall_count, sizeof(struct solid));
    solids_find_surfaces(g_walls, g_wall_count, wall_surfaces);
    g_floor_surfaces = next_part(&at, &g_floor_surface_count, sizeof(struct surface));
    g_floors = next_part(&at, &g_floor_count, sizeof(struct solid));
    solids_find_surfaces(g_floors, g_floor_count, g_floor_surfaces);

    g_level_lights = next_part(&at, &g_level_light_count, sizeof(struct level_light));
    g_fixtures = next_part(&at, &g_fixture_count, sizeof(struct fixture));
    if (g_fixture_count) {
        fixtures_find_faces(AT(struct fixture, g_fixtures));
        fixtures_hide_broken(AT(struct fixture, g_fixtures));
    }

    /* The three tables of the leaves share one number. */
    g_leaf_walls = next_part(&at, &count, sizeof(uint16_t));
    g_leaf_floors = at;
    g_leaf_lights = g_leaf_floors + (uint32_t)count * sizeof(uint16_t);
    at = g_leaf_lights + (uint32_t)count * sizeof(uint16_t);
    g_wall_lists = next_part(&at, &count, sizeof(uint16_t));
    g_floor_lists = next_part(&at, &count, sizeof(uint16_t));
    g_light_lists = next_part(&at, &count, sizeof(uint16_t));

    g_leaf_set_bytes = *AT(int32_t, at);
    at += 4;
    g_seen_sets = next_part(&at, &g_seen_sets_bytes, 1);
    g_level_spots = next_part(&at, &g_level_spot_count, sizeof(struct short_vector));
    g_level_zones = next_part(&at, &g_level_zone_count, sizeof(struct zone));
    g_fixture_set_bytes = (g_fixture_count >> 3) + 1;
    camera_areas_find();
}

/* The GPU wants the place in the texture in one word with the palette, or with the texture page. */
static void put_uv(uint16_t *uv, uint32_t place, uint32_t other) {
    const uint32_t word = place | other << 16;
    memcpy(uv, &word, sizeof word);
}

/* The file has numbers instead of the palette and the texture page, and in each of these two words the halves are the other way
 * round. */
void level_faces_find_textures(void) {
    for (int32_t i = 0; i < g_level_face_count; i++) {
        struct level_face *face = AT(struct level_face, g_level_faces) + i;
        const struct palette palette = g_palettes[g_level_first_palette + face->uv_0];
        const struct texture texture = g_textures[g_level_first_texture + face->uv_1];
        put_uv(&face->uv_0, face->palette + texture.uv, palette.id);
        put_uv(&face->uv_1, face->texture_page + texture.uv, texture.texture_page);
        face->uv_2 += texture.uv;
        face->uv_3 += texture.uv;
    }
}

/* ---- what is where ----------------------------------------------------------------------------------------------------- */

static struct level_node *node_at(int32_t node) { return AT(struct level_node, g_level_nodes) + node; }

/* How far a place is from a plane, below 0 on the negative side */
static int32_t distance_from(const struct plane *plane, int32_t x, int32_t y, int32_t z) {
    return ((plane->x * x + plane->y * y + plane->z * z) >> 12) + plane->distance;
}

/* The list of a leaf: `starts` says for each where that begins in `lists`. */
static const uint16_t *list_at(int32_t x, int32_t y, int32_t z, REF(uint16_t) starts, REF(uint16_t) lists) {
    for (int32_t node = 0; node >= 0;) {
        const struct level_node *at = node_at(node);
        const int is_behind = distance_from(&at->plane, x, y, z) >= 0;
        const int32_t here = is_behind ? at->positive : at->negative, other = is_behind ? at->negative : at->positive;
        if (here < 0 && at->leaf >= 0) return AT(uint16_t, lists + 2 * *AT(uint16_t, starts + 2 * at->leaf));
        node = here >= 0 ? here : other;
    }
    return NULL;
}

const uint16_t *walls_near(const struct point *place) {
    return list_at(place->x, place->y, place->z, g_leaf_walls, g_wall_lists);
}

const uint16_t *floors_near(const struct point *place) {
    return list_at(place->x, place->y, place->z, g_leaf_floors, g_floor_lists);
}

const uint16_t *lights_near(const struct point *place) {
    enum { HIGHER = 128 };                              /* perhaps the middle of a body */
    return list_at(place->x, place->y - HIGHER, place->z, g_leaf_lights, g_light_lists);
}

void gte_measure_from(const struct point *place) {
    /* Only the first row is ever used. */
    const struct matrix m = {.m = {{place->x, place->y, place->z}, {0, place->y, 0}, {0, 0, place->z}}};
    gte_load_rotation(GTE_L11_12, &m);
}

/* The leaf where the GTE measures from: the side of a plane on which that is comes first, and the other one only if there is no
 * leaf there. In a level there always is one. If not it would be the last node that it has looked at. */
static const struct level_node *leaf_measured_from(int32_t node) {
    const struct level_node *at = node_at(node);
    const int is_behind = gte_measure(&at->plane) >= 0;
    const int32_t here = is_behind ? at->positive : at->negative, other = is_behind ? at->negative : at->positive;
    if (here >= 0) {
        const struct level_node *leaf = leaf_measured_from(here);
        if (leaf->leaf >= 0) return leaf;
    }
    return at->leaf >= 0 || other < 0 ? at : leaf_measured_from(other);
}

const uint8_t *level_seen_from(const struct point *place, int32_t node) {
    (void)place;                                        /* The GTE has it already. */
    if (node < 0) return NULL;
    const struct level_node *leaf = leaf_measured_from(node);
    return AT(uint8_t, leaf->leaf >= 0 ? g_seen_sets + 4 * leaf->seen : (ref)leaf->leaf);
}

/* A packed set begins with a number of 4 bytes: where its bytes are. The bits in between say how to go on, the highest one of
 * each byte first. 1 takes the next byte as it is. With 0 that byte says where among the last 32 the next ones are, and how many
 * less 2: five bits and three. The place 0 is the end. */
void leaf_set_unpack(const uint8_t *packed, uint8_t *leaves) {
    enum { WINDOW = 32 };
    uint8_t *const window = AT(uint8_t, 0x1F800000);    /* in the scratchpad. No file asks for a byte that is not there yet. */
    uint32_t last = 1;
    memcpy(&g_unpacked_from, packed, sizeof g_unpacked_from);
    ref bytes = ADDRESS(packed) + g_unpacked_from;
    for (const uint8_t *next_bits = packed + 4;;) {
        const uint8_t bits = *next_bits++;
        for (uint32_t bit = 0x80; bit; bit >>= 1) {
            const uint8_t byte = *AT(uint8_t, bytes++);
            if (bits & bit) {
                *leaves++ = window[last++ % WINDOW] = byte;
                continue;
            }
            uint32_t from = byte >> 3;
            if (!from) return;
            for (int count = (byte & 7) + 2; count; count--) *leaves++ = window[last++ % WINDOW] = window[from++ % WINDOW];
        }
    }
}

void player_to_start(void) {
    enum { CAMERA_ABOVE = 200 };
    struct object *object = AT(struct object, AT(struct character, g_player)->object);
    object->place = (struct point){g_start_place.x, g_start_place.y, g_start_place.z};
    object->angles[0] = g_start_angles.x;
    object->angles[1] = g_start_angles.y;
    object->angles[2] = g_start_angles.z;
    g_camera.place = (struct point){g_start_place.x, g_start_place.y - CAMERA_ABOVE, g_start_place.z};
}

/* ---- odds and ends that nothing calls ---------------------------------------------------------------------------------- */

/* The same as distance_from, but the part behind the point is cut off three times. */
static int32_t rough_distance_from(const struct plane *plane, const struct point *place) {
    return (plane->x * place->x >> 12) + (plane->y * place->y >> 12) + (plane->z * place->z >> 12) + plane->distance;
}

int32_t plane_behind(const struct plane *plane, const struct point *place) { return rough_distance_from(plane, place) < 0; }

int32_t plane_near(const struct plane *plane, const struct point *place, int32_t within) {
    int32_t distance = rough_distance_from(plane, place);
    return (distance < 0 ? -distance : distance) < within;
}

int32_t box_holds(const struct point *place, const struct standing_box *box) {
    const int32_t half_width = box->width >> 1, half_depth = box->depth >> 1;
    return place->x >= box->x - half_width && place->x <= box->x + half_width && place->y >= box->y - box->height &&
           place->y <= box->y && place->z >= box->z - half_depth && place->z <= box->z + half_depth;
}

void bits_join(uint32_t *bits, const uint32_t *with, int32_t words) {
    for (int32_t i = 0; i < words; i++) bits[i] |= with[i];
}

void level_nodes_forget_lights(void) {
    for (int32_t i = 0; i < g_level_node_count; i++) node_at(i)->light_note = node_at(i)->light = 0;
}

void level_nodes_note_light(int32_t x, int32_t y, int32_t z, int32_t light, int32_t node) {
    enum { NOTED = 100 };
    const struct point place = {x, y, z};
    g_light_noted = place;
    while (node >= 0) {
        struct level_node *at = node_at(node);
        const int is_near = plane_near(&at->plane, &place, 1 << light);
        int32_t next = distance_from(&at->plane, x, y, z) >= 0 ? at->positive : at->negative;
        if (is_near || next < 0) {
            at->light_note = NOTED;
            at->light = light;
        }
        if (is_near) {                                  /* The light falls on both sides. */
            level_nodes_note_light(x, y, z, light, at->positive);
            next = at->negative;
        }
        node = next;
    }
}

void gte_measure_test(void) {
    for (int i = GTE_IR1; i <= GTE_IR3; i++) gte_set(i, 4096);
    gte_do(GTE_MVMVA(1, 1, 3, 3, 1));
    for (int i = 0; i < 3; i++) g_measure_test[i] = gte_get(GTE_MAC1 + i);
}

void matrix_turn(const struct matrix *m, const struct short_vector *v, struct short_vector *result) {
    const struct short_vector from = *v;                /* `result` may be the same variable. */
    result->x = (from.x * m->m[0][0] + from.y * m->m[0][1] + from.z * m->m[0][2]) >> 12;
    result->y = (from.x * m->m[1][0] + from.y * m->m[1][1] + from.z * m->m[1][2]) >> 12;
    result->z = (from.x * m->m[2][0] + from.y * m->m[2][1] + from.z * m->m[2][2]) >> 12;
}

int32_t short_vectors_product(const struct short_vector *a, const struct short_vector *b) {
    return (a->x * b->x + a->y * b->y + a->z * b->z) >> 12;
}
