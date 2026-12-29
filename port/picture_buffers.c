/* Pictures: how they are set up and shown, the fades, the camera, and quads that are cut into pieces.
 *
 * There is room for two in video memory, and for the packets of two. While the GPU draws one of them, the game makes the packets
 * of the next one, and the screen shows the one before. Two interrupts pass them on: that of the screen, 60 times a second, and
 * that of the GPU when it is done.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "picture_buffers.h"

#include "controllers.h"
#include "disc_files.h"
#include "enemy_presence.h"
#include "frame_timing.h"
#include "game_loop.h"
#include "gte_matrices.h"
#include "gun_sight.h"
#include "heap.h"
#include "lengths_and_blends.h"
#include "objects.h"
#include "packets.h"
#include "pause_menus.h"
#include "process.h"
#include "vector_math.h"

/* ---- setting up -------------------------------------------------------------------------------------------------- */

void pictures_reset(void) {
    g_picture = ADDRESS(&g_pictures[0]);
    g_draw_env = ADDRESS(&g_draw_envs[0]);
    g_disp_env = ADDRESS(&g_disp_envs[0]);
    g_picture_made = g_picture_drawn = g_picture_to_show = 0;
    g_picture_waits = 0;
    g_gpu_draws = 0;
}

static void picture_clear(struct picture *picture) {
    picture->next_packet = ADDRESS(picture->packets);
    picture->order = ADDRESS(picture->order_table);
    picture->character_order = ADDRESS(picture->character_order_table);
    ClearOTagR(picture->order, ORDER_ENTRIES);
    ClearOTagR(picture->character_order, CHARACTER_ORDER_ENTRIES);
}

void graphics_start(void) {
    ResetGraph(0);
    SetGraphDebug(0);
    InitGeom();
    picture_clear(AT(struct picture, g_picture));
    bios_srand(1);
    SetGeomOffset(256, 120);
    SetGeomScreen(106);
    g_look_zoom_shown = 200;
    EnterCriticalSection();
    VSyncCallback(FUNCTION(picture_on_vblank));
    DrawSyncCallback(FUNCTION(picture_on_drawn));
    ExitCriticalSection();
}

static void pictures_of(int32_t width) {
    for (int i = 0; i < 2; i++) SetDefDrawEnv(&g_draw_envs[i], 0, i * 256, width, 240);
    for (int i = 0; i < 2; i++) SetDefDispEnv(&g_disp_envs[i], 0, i * 256, width, 240);
}

void pictures_of_512(void) { pictures_of(512); }
void pictures_of_320(void) { pictures_of(320); }

void video_memory_clear(void) {
    ClearImage(&g_video_memory, 0, 0, 0);
    DrawSync(0);
}

void loading_picture_show(void) {
    struct rect where = g_loading_place;
    archive_open("sf.cdf");
    int32_t bytes = archive_file_bytes("loadscrn.rgb");
    uint16_t *points = heap_allocate((bytes + SECTOR_BYTES - 1) & -SECTOR_BYTES);
    archive_read("loadscrn.rgb", points);
    for (int32_t i = 0; i < bytes / 2; i++) points[i] = points[i] >> 8 | points[i] << 8;        /* the upper byte comes first */
    LoadImage(&where, ADDRESS(points));
    where.y += 256;
    LoadImage(&where, ADDRESS(points));
    DrawSync(0);
    VSync(0);
    pictures_of_512();
    PutDrawEnv(AT(struct draw_env, g_draw_env));
    PutDispEnv(AT(struct disp_env, g_disp_env));
    VSync(0);
    SetDispMask(1);
    heap_free(points);
}

/* ---- the interrupts ---------------------------------------------------------------------------------------------- */

static void show_what_waits(void) {
    if (!g_picture_waits) return;
    g_picture_waits = 0;
    g_disp_env = ADDRESS(g_disp_envs) + g_picture_to_show * sizeof g_disp_envs[0];
    PutDispEnv(AT(struct disp_env, g_disp_env));
}

void picture_on_vblank(void) {
    enum { MOST_BEHIND = 7 };
    vibration_on_vblank();
    if (g_picture_callbacks_off) return;
    show_what_waits();
    g_vblanks_this_tick++;
    if (g_vblanks_this_tick > g_most_vblanks) g_most_vblanks = g_vblanks_this_tick;
    if (g_vblanks - g_ticks < MOST_BEHIND) g_vblanks++;         /* else the clock waits for the game */
    else g_vblanks_lost++;
}

void picture_on_drawn(void) {
    if (g_picture_callbacks_off || !g_gpu_draws) return;
    g_gpu_draws = 0;
    g_picture_waits = 1;
    g_picture_to_show = g_picture_drawn;
    timing_gpu_end();
}

/* ---- making one -------------------------------------------------------------------------------------------------- */

/* All of the picture, even if only a part of it is drawn */
static void background_clear(const struct draw_env *env) {
    struct rect where = env->clip;
    if (where.y < 100) where.y = 0;
    if (where.y > 256) where.y = 256;
    if (where.h < 240) where.h = 240;
    ClearImage(&where, g_background_red, g_background_green, g_background_blue);
}

/* The packets of a new one, and as soon as the GPU is done with the last one, off to it. */
void picture_make(void) {
    enum { FOR_ALL_IN_FRONT = 32 };
    g_picture_made = 1 - g_picture_drawn;
    g_picture = ADDRESS(g_pictures) + g_picture_made * sizeof g_pictures[0];
    struct picture *picture = AT(struct picture, g_picture);
    picture_clear(picture);
    picture->order = ADDRESS(&picture->order_table[FOR_ALL_IN_FRONT]);
    timing_drawing_begin();
    if (!g_view_kept) view_set();
    objects_draw();
    timing_drawing_end();

    while (g_gpu_draws) {
        random_stir_while_waiting();
        port_wait();
    }
    g_picture_drawn = g_picture_made;
    g_draw_env = ADDRESS(&g_draw_envs[g_picture_made]);
    PutDrawEnv(AT(struct draw_env, g_draw_env));
    show_what_waits();
    if (g_picture_cleared) background_clear(AT(struct draw_env, g_draw_env));
    g_gpu_draws = 1;
    timing_gpu_begin();
    DrawOTag(ADDRESS(&picture->order_table[ORDER_ENTRIES - 1]));
    g_picture_left_out = 0;
    g_pictures_drawn++;
    timing_show();
    FntFlush(-1);
}

/* ---- the fades --------------------------------------------------------------------------------------------------- */

/* A tile as large as the picture that takes g_darkness away from all colors. In a pause it takes nothing, unless the player
 * leaves the level from there. */
void fade_draw(struct object *object) {
    enum { SUBTRACT = 2 };
    (void)object;
    struct draw_mode *mode = packet_new();
    struct poly_f4 *tile = packet_new();
    SetDrawMode(mode, 1, 1, GetTPage(0, SUBTRACT, 0, 0));
    PACKET_BEGIN(tile, POLY_F4 | TRANSLUCENT);
    tile->r = tile->g = tile->b = g_pause && !g_leaving_level ? 0 : g_darkness;
    PACKET_RECTANGLE(tile, 0, 0, 512, 240);
    packet_hang(tile, order_entry(-1));
    packet_hang(mode, order_entry(-1));
}

static struct object *fade_object_add(void) {
    struct object *object = object_new(128);
    if (!object) return NULL;
    object->id = FADE_OBJECT;
    object->draw = object->draws_as = FUNCTION(fade_draw);
    object_add(object);
    return object;
}

enum { FADE_FRAMES = 32, FADE_STEP = 8 };

void fade_in_process(int32_t wait) {
    if (!fade_object_add()) return;
    g_darkness = 255;
    process_sleep(wait);
    for (int32_t i = 0; i < FADE_FRAMES; i++) {
        g_darkness = 255 - i * FADE_STEP;
        process_sleep(1);
    }
    objects_free(FADE_OBJECT);
}

void fade_out_process(int32_t wait) {
    if (!fade_object_add()) return;
    g_darkness = 0;
    process_sleep(wait);
    for (int32_t i = 0; i < FADE_FRAMES; i++) {
        g_darkness = i * FADE_STEP;
        process_sleep(1);
    }
    g_darkness = 255;
}

/* ---- the camera -------------------------------------------------------------------------------------------------- */

void view_set(void) {
    g_view_place = g_camera.place;
    g_view_place.y += g_camera_shake;
    for (int i = 0; i < 3; i++) g_view_angles[i] = g_camera.angles[i];

    matrix_for_view(g_camera.angles, &g_view);
    for (int i = 0; i < 3; i++) {
        g_view.m[0][i] = g_view.m[0][i] * 6554 / 4096 * 2;      /* A point of the picture is 1.6 times as high as it is wide. */
        g_view.m[1][i] *= 2;
    }
    struct vector moved = {-g_view_place.x, -g_view_place.y, -g_view_place.z, 0};
    ApplyMatrixLV(&g_view, &moved, &moved);
    g_view.t[0] = moved.x;
    g_view.t[1] = moved.y;
    g_view.t[2] = moved.z;
    if (g_enemies_must_look) enemies_look_again();
}

/* ---- cutting a quad into pieces ---------------------------------------------------------------------------------- */

/* A corner as a poly_gt4 has it. The first two have something more. */
struct quad_corner { uint32_t color; int16_t x, y; uint8_t u, v; uint16_t palette_or_page; };

/* The quad lies on a grid of 5 by 5 points, with its corners in those of the grid. */
struct grid_point { int16_t x, y, u, v; uint32_t color; };

static uint32_t color_between(uint32_t a, uint32_t b) {
    a >>= 1;
    b >>= 1;
    return a + b - ((a ^ b) & 0x808080);                        /* what each part has got from its neighbor */
}

static struct grid_point point_between(struct grid_point a, struct grid_point b) {
    return (struct grid_point){(a.x + b.x) >> 1, (a.y + b.y) >> 1, (a.u + b.u) >> 1, (a.v + b.v) >> 1,
                               color_between(a.color, b.color)};
}

static void corner_set(struct quad_corner *corner, struct grid_point point) {
    corner->color = point.color;
    corner->x = point.x;
    corner->y = point.y;
    corner->u = point.u;
    corner->v = point.v;
}

int32_t quad_split(struct poly_gt4 *quad, uint32_t *order, int32_t times) {
    enum { SIDE = 4 };
    struct grid_point grid[SIDE + 1][SIDE + 1] = {0};
    const struct quad_corner *given = (const struct quad_corner *)(&quad->tag + 1);
    for (int i = 0; i < 4; i++)
        grid[i / 2 * SIDE][i % 2 * SIDE] = (struct grid_point){given[i].x, given[i].y, given[i].u, given[i].v, given[i].color};

    int size = SIDE;                                            /* of a piece, in steps of the grid */
    for (; times > 0; times--, size /= 2) {
        int half = size / 2;
        for (int row = 0; row <= SIDE; row += size)
            for (int i = 0; i < SIDE; i += size) grid[row][i + half] = point_between(grid[row][i], grid[row][i + size]);
        for (int row = 0; row < SIDE; row += size)
            for (int i = 0; i <= SIDE; i += half) grid[row + half][i] = point_between(grid[row][i], grid[row + size][i]);
    }

    const uint8_t code = quad->code;
    const uint16_t palette = quad->palette, texture_page = quad->texture_page;
    struct poly_gt4 *piece = quad;
    for (int row = 0; row < SIDE; row += size) {
        for (int i = 0; i < SIDE; i += size, piece++) {
            struct quad_corner *corners = (struct quad_corner *)(&piece->tag + 1);
            corner_set(&corners[0], grid[row][i]);
            corner_set(&corners[1], grid[row][i + size]);
            corner_set(&corners[2], grid[row + size][i]);
            corner_set(&corners[3], grid[row + size][i + size]);
            piece->code = code;
            piece->palette = palette;
            piece->texture_page = texture_page;
            piece->tag = (uint32_t)(sizeof *piece / 4 - 1) << 24 | (*order & 0xFFFFFF);
            *order = ADDRESS(piece) & 0xFFFFFF;
        }
    }
    return (int32_t)(piece - quad) * (int32_t)(sizeof *piece / 4);
}

/* ---- the chain of packets ---------------------------------------------------------------------------------------- */

/* An empty entry leads to the one below it. The entries before a chain of empty ones get to lead to what follows it.
 *
 * It would not have worked: at every third entry, if something hangs on the one above, it does not go on to the next address.
 * What it takes for empty is wrong from then on, and packets get lost. */
void order_table_skip_empty(uint32_t *table, int32_t entries) {
    uint32_t *link = &table[entries - 1], *below = link - 1;
    uint32_t ahead[3] = {link[0], below[0]};                    /* entries that have been read already */
    int skipping = 1;
    for (int i = 0;; i = (i + 1) % 3) {
        uint32_t entry = ahead[i];
        if (below == table - 1) {
            if (skipping) *link = entry;
            return;
        }
        ahead[(i + 2) % 3] = below[-1];
        int empty = entry == (ADDRESS(below) & 0xFFFFFF);
        if (skipping && !empty) *link = entry;
        if (skipping || i != 0) below--;                        /* the mistake */
        if (!skipping) link = below + 2;
        skipping = empty;
    }
}

/* ---- what the level stands on ------------------------------------------------------------------------------------ */

/* Where a solid is as the camera sees it: `place` and `seen` get that, and the GTE as well. */
static void solid_see(const struct solid *solid, struct vector *place, struct matrix *seen) {
    enum { FROM_IR = 3, NOTHING_ADDED = 3 };
    place->x = solid->place.x;
    place->y = solid->place.y;
    place->z = solid->place.z;
    gte_load_rotation(GTE_RT11_12, &g_view);
    for (int column = 0; column < 3; column++) {
        for (int row = 0; row < 3; row++) gte_set(GTE_IR1 + row, solid->placed.m[row][column]);
        gte_do(GTE_MVMVA(1, 0, FROM_IR, NOTHING_ADDED, 0));
        for (int row = 0; row < 3; row++) seen->m[row][column] = gte_get(GTE_IR1 + row);
    }
    struct vector moved;
    ApplyMatrixLV(&g_view, place, &moved);
    seen->t[0] = moved.x + g_view.t[0];
    seen->t[1] = moved.y + g_view.t[1];
    seen->t[2] = moved.z + g_view.t[2];
    gte_load_matrix(seen);
}

/* Fills a surface with a color that lets through what is behind it. Near the camera the library cuts it into pieces. */
static void surface_show(const struct surface *surface, uint32_t color) {
    enum { FARTHEST = 1024, NEAR = 96, VERY_NEAR = 24 };
    const struct short_vector *corners = surface->corners;
    struct picture *picture = AT(struct picture, g_picture);
    struct poly_f4 *quad = AT(struct poly_f4, picture->next_packet);
    gte_load_vector(0, &corners[0]);
    gte_load_vector(1, &corners[1]);
    gte_load_vector(2, &corners[3]);
    quad->tag = 5u << 24 | (quad->tag & 0xFFFFFF);
    quad->code = POLY_F4 | TRANSLUCENT;
    gte_do(GTE_RTPT);
    gte_do(GTE_NCLIP);
    if ((int32_t)gte_get(GTE_MAC0) <= 0) return;                /* It is seen from behind. */
    gte_do(GTE_AVSZ3);
    int32_t distance = gte_get(GTE_OTZ);
    if (distance > FARTHEST) return;
    if (distance < NEAR) {
        color |= (uint32_t)(POLY_F4 | TRANSLUCENT) << 24;
        g_quad_divider.times = distance < VERY_NEAR ? 3 : 1;
        picture->next_packet = DivideF4(&corners[0], &corners[1], &corners[3], &corners[2], &color, picture->next_packet,
                                        picture->order, ADDRESS(&g_quad_divider));
        return;
    }
    if (gte_get_control(GTE_FLAG)) return;
    uint32_t places[4] = {gte_get(GTE_SXY0), gte_get(GTE_SXY1), gte_get(GTE_SXY2)};
    gte_load_vector(0, &corners[2]);
    gte_do(GTE_RTPS);
    places[3] = gte_get(GTE_SXY2);
    memcpy(&quad->x0, places, sizeof places);
    quad->r = color;
    quad->g = color >> 8;
    quad->b = color >> 16;
    picture->next_packet += PACKET_BYTES;
    packet_hang(quad, order_entry(0));
}

static void solids_show(const struct solid *solids, const uint16_t *list, struct vector *place, struct matrix *seen,
                        uint32_t color) {
    for (int32_t i = 1; i <= list[0]; i++) {
        const struct solid *solid = &solids[list[i]];
        solid_see(solid, place, seen);
        for (int32_t k = 0; k < solid->surface_count; k++) surface_show(AT(struct surface, solid->surfaces) + k, color);
    }
}

void walls_show(const uint16_t *list, int32_t brightness) {
    solids_show(AT(struct solid, g_walls), list, &g_wall_place, &g_wall_view, brightness);
}

void floors_show(const uint16_t *list, int32_t brightness) {
    solids_show(AT(struct solid, g_floors), list, &g_floor_place, &g_floor_view, brightness << 16);
}
