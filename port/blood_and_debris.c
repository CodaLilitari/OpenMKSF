/* What comes apart: people and walls.
 *
 * Blood and the pieces of a body are particles (particles.h), a piece with an object to show it. Walls break into chunks. Those
 * and sparks have a pool each, which is given out by a process that moves them; an object of that process draws them.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "blood_and_debris.h"

#include <stdlib.h>

#include "attacks_and_deaths.h"
#include "blows.h"
#include "distances_and_directions.h"
#include "draw_meshes.h"
#include "fight_streaks.h"
#include "follow_camera.h"
#include "game_sounds.h"
#include "gte_matrices.h"
#include "heap.h"
#include "inventory.h"
#include "lengths_and_blends.h"
#include "level_drawing.h"
#include "level_geometry.h"
#include "level_start.h"
#include "limb_places.h"
#include "model_objects.h"
#include "numbered_models.h"
#include "objects.h"
#include "packets.h"
#include "particles.h"
#include "picture_buffers.h"
#include "process.h"
#include "screen_drawing.h"
#include "texture_files.h"
#include "walls_and_floors.h"

/* ---- directions ------------------------------------------------------------------------------------------------------ */

/* Makes a way as long as the library's 1, which is 4096. */
static void make_unit(struct point *way) {
    struct vector vector = {way->x, way->y, way->z, 0};
    VectorNormal(&vector, &vector);
    *way = (struct point){vector.x, vector.y, vector.z};
}

static void make_faster(struct particle *particle, int32_t times) {
    particle->speed.x *= times;
    particle->speed.y *= times;
    particle->speed.z *= times;
}

/* ---- blood ----------------------------------------------------------------------------------------------------------- */

/* Drops in threes, one behind the other on the same way: `way`, but a little to all sides, and up */
static void drops_throw(const struct point *place, const struct point *way, int32_t kind, int32_t age, int32_t threes) {
    enum { ASIDE = 256, UP = 1024 };
    for (int32_t i = 0; i < threes; i++) {
        struct particle *last = particle_new();
        last->kind = kind;
        last->age = age;
        last->place = *place;
        last->speed.x = way->x + random_both_ways(ASIDE);
        last->speed.y = way->y - random_up_to(UP);
        last->speed.z = way->z + random_both_ways(ASIDE);
        make_unit(&last->speed);
        struct particle *middle = particle_new();
        *middle = *last;
        int32_t speed = 24 + random_up_to(12);
        make_faster(last, speed);
        struct particle *first = particle_new();
        *first = *middle;
        make_faster(middle, speed + 1);
        make_faster(first, speed + 2);
    }
}

void blood_spray(const struct point *place, const struct short_vector *way) {
    enum { LONG = 32768 };                              /* The square of its length would not fit into 32 bits. */
    struct point to = {way->x, way->y, way->z};
    if (abs(to.x) + abs(to.y) + abs(to.z) > LONG) to = (struct point){to.x >> 8, to.y >> 8, to.z >> 8};
    make_unit(&to);
    drops_throw(place, &to, PARTICLE_BLOOD, 10, 4);
}

static const struct point nowhere = {0, 0, 0};

void blood_cloud(const struct point *place) { drops_throw(place, &nowhere, PARTICLE_BLOOD_CLOUD, 7, 32); }
void blood_cloud_small(const struct point *place) { drops_throw(place, &nowhere, PARTICLE_BLOOD_CLOUD, 15, 2); }

void blood_drop_from_above(const struct point *place) {
    enum { ABOVE = 200 };
    struct particle *drop = particle_new();
    drop->kind = PARTICLE_BLOOD;
    drop->age = 14;
    drop->place = (struct point){place->x, place->y - ABOVE, place->z};
    drop->speed = nowhere;
    struct point way;
    way.x = 1280 + random_both_ways(256);
    way.z = random_both_ways(224);
    way.y = random_both_ways(192);
    make_unit(&way);
    int32_t speed = 16 + random_up_to(21);
    drop->speed = way;
    make_faster(drop, speed);
}

/* Its textures come round again, and it gets smaller. */
void blood_burst_draw(const struct blood_burst *burst) {
    enum { FIRST_TEXTURE = 33, TEXTURES = 7, PALETTE = 8, SMALLEST = 2 };
    int32_t texture = FIRST_TEXTURE + (burst->time >> 1) % TEXTURES + (burst->time & 1), size = burst->size - 2 * burst->time;
    gte_load_matrix(&g_view);
    world_texture_draw(g_particle_first_texture + texture, g_particle_first_palette + PALETTE, size < SMALLEST ? SMALLEST : size,
                       NEARER_NOT, &burst->place, BLENDS_TAKES_AWAY, burst->color);
}

/* What limbs_locate has found. If there is no such limb, it is the place that the original finds at the address 0. */
static struct point spot_of(const struct object *body, int32_t limb) {
    const struct part *part = AT(struct part, body->limbs[limb]);
    return part ? part->spot_found : nowhere;
}

/* Drops from two of his limbs in turn, a fist before the foot on the same side. Feet alone do not count. */
void wounds_drip_process(void) {
    enum { LEFT_FIST = 1, RIGHT_FIST = 2, LEFT_FOOT = 4, RIGHT_FOOT = 8, NO_LIMB = -1, DROPS = 12 };
    process_sleep(30);
    if (!(g_wounds & (LEFT_FIST | RIGHT_FIST))) return;
    struct object *body = object_of(the_player());
    int32_t left = g_wounds & LEFT_FIST ? LIMB_LEFT_FIST : g_wounds & LEFT_FOOT ? LIMB_LEFT_FOOT : NO_LIMB;
    int32_t right = g_wounds & RIGHT_FIST ? LIMB_RIGHT_FIST : g_wounds & RIGHT_FOOT ? LIMB_RIGHT_FOOT : NO_LIMB;
    if (left == NO_LIMB) {
        left = right;
        right = NO_LIMB;
    }
    if (!limbs_locate(body, 1, left, right)) return;
    if (right == NO_LIMB) right = left;
    struct particle *drop = NULL;
    for (int32_t i = 0; i < DROPS; i++) {
        drop = particle_new();
        drop->kind = PARTICLE_DROP;
        drop->place = spot_of(body, i % 2 ? left : right);
        drop->speed = (struct point){0, i, 0};
    }
    g_wounds = 0;
    point_to_fixed(&drop->speed);                       /* The original forgets the others, so they hardly move. */
}

/* ---- shots ----------------------------------------------------------------------------------------------------------- */

void head_shot_bleeds_process(struct character *character) {
    const struct short_vector no_way = {0};
    for (int i = 0; i < 60; i++) {
        struct object *body = object_of(character);
        limbs_locate(body, 1, LIMB_HEAD, -1);
        const struct point place = spot_of(body, LIMB_HEAD);
        blood_spray(&place, &no_way);
        process_sleep(1);
    }
}

static void bleed_from_belly(struct object *body, const struct short_vector *way) {
    limbs_locate_as_process(body, 1, LIMB_WAIST, -1);
    const struct point place = spot_of(body, LIMB_WAIST);
    blood_spray(&place, way);
}

void shotgun_throws_back_process(struct character *character, int32_t damage) {
    enum { FRAMES = 10, BLEEDS_ON = 50, STEP = 180 };
    if (character->flags2 & FLAG2_FLUNG) return;
    const struct short_vector push = {g_shotgun_push.x, 0, g_shotgun_push.z, 0};
    struct short_vector ahead = {.y = -10};
    character->flags2 |= FLAG2_FLUNG;
    const struct short_vector *angles = (const struct short_vector *)object_of(character)->angles;      /* odd, as a direction */
    blow_lands(object_of(the_player()), object_of(character), LIMB_ROOT, angles, BLOW_BY_AMMUNITION, damage);

    int in_the_air = 0;                                 /* Once there is no floor below him, he stays where he is. */
    for (int i = 0; i < FRAMES; i++) {
        struct object *body = object_of(character);
        flat_short_vector(70, body->angles[1], &ahead);
        if (!in_the_air) {
            const struct point from = body->place;
            struct vector to = {from.x + push.x, from.y, from.z + push.z, 0}, unused;
            int32_t met = flight_meets(&to, &from, &unused, 0);
            if (met & FLIGHT_MEETS_WALL) break;
            if (met & FLIGHT_MEETS_FLOOR) {
                int32_t height;
                body->place.x += push.x;
                body->place.z += push.z;
                /* It has to be as high as the last one. */
                if (!floor_at(&body->place, &body->place, STEP, -STEP, &height) || height != body->place.y) break;
                object_place_to_fixed(body);
                object_place_to_drawn(body);
            } else {
                in_the_air = 1;
            }
        }
        bleed_from_belly(body, &ahead);
        process_sleep(1);
    }
    character->unused_14C = 0;
    character->flags2 &= ~FLAG2_FLUNG;
    for (int i = 0; i < BLEEDS_ON; i++) {
        bleed_from_belly(object_of(character), &ahead);
        process_sleep(1);
    }
}

/* ---- explosions ------------------------------------------------------------------------------------------------------ */

/* Throws somebody over, away from the blast, or tears him to pieces if that is his end. */
void character_hit_by_blast(struct character *character, const struct point *from, int32_t stays_whole, int32_t burnt) {
    enum { SOUND_OF_MAN = 144, QUARTER = 1024, HALF = 2048 };
    int is_man = character->who < WHO_FIRST_WOMAN || character->who > WHO_LAST_WOMAN;
    if (is_man) play_sound(SOUND_OF_MAN, &object_of(character)->place);
    character->flags &= ~(FLAG_CAN_ACT | FLAG_BLOCKS | FLAG_CAN_BLOCK);
    if (character->health <= 0 && !stays_whole) {
        character_bursts(character, burnt);
        return;
    }
    struct object *body = object_of(character);
    if (character->state == STATE_SPECIAL) character->state = STATE_STANDS;
    int32_t x = from->x - body->place.x, z = from->z - body->place.z;
    /* If the blast is exactly to the side of him, the original has the wrong way round what the library would give. */
    int32_t away = (z ? ratan2(-x, -z) : x > 0 ? QUARTER : -QUARTER) & 4095;
    if (character->state == STATE_CLIMBS) return;
    if (abs(body->angles[1] - away) <= QUARTER) {
        body->angles[1] = away;
        character->reaction = REACTION_FALLS_FORWARD;
    } else {
        body->angles[1] = away - HALF;
        character->reaction = REACTION_FALLS_BACK;
    }
    character->hit_by = 0;
}

struct object *flying_object_new(int32_t model, const struct point *place) {
    enum { TURNS_BY = 512, SIGHT_RADIUS = 240 };
    struct object *object = model_object_new_as_process(numbered_model(model));
    if (!object) return NULL;
    struct item_object *flying = (struct item_object *)object;
    flying->translucent = 0;
    if (model == SHOCK_WAVE_MODEL) {
        flying->find_matrix = FUNCTION(object_matrix_stretched);
        flying->stretch[0] = flying->stretch[1] = flying->stretch[2] = 0;
        flying->translucent = 1;
    }
    flying->draw = FUNCTION(debris_draw);
    flying->id = ITEM_OBJECT;
    flying->place = *place;
    flying->speed = nowhere;
    for (int i = 0; i < 3; i++) flying->angles[i] = flying->turning[i] = 0;
    flying->turning[1] = TURNS_BY;
    flying->near = 0;
    flying->flags = 0;
    object_place_to_fixed(object);
    flying->sight_radius = SIGHT_RADIUS;
    object_add(object);
    return object;
}

static struct color *color_of(struct object *object) { return (struct color *)object->color; }

/* Some piece, half as bright as the body, and blood that flies the same way but slower */
static void piece_throw(struct object *body, int32_t burnt, int toward_player) {
    enum { ABOVE = 200, ASIDE = 512, UP = 512, AND_UP = 768 };
    struct particle *piece = particle_new();
    piece->age = 1;
    piece->place.x = body->place.x;
    const int32_t lower = random_up_to(128);
    piece->place.y = body->place.y + lower - ABOVE;
    piece->place.z = body->place.z;
    struct object *object = flying_object_new(g_body_pieces[random_up_to(7)], &piece->place);
    piece->object = ADDRESS(object);
    piece->kind = PARTICLE_PIECE;
    if (object) {
        *color_of(object) = *color_of(body);
        for (int i = 0; i < 3; i++) object->color[i] = burnt ? 0 : object->color[i] / 2;
    }
    piece->floor = body->place.y;
    if (toward_player) {
        piece->speed.x = object_of(the_player())->place.x - body->place.x;
        piece->speed.y = -UP - random_up_to(AND_UP);
        piece->speed.z = object_of(the_player())->place.z - body->place.z;
    } else {
        piece->speed.x = random_both_ways(ASIDE);
        piece->speed.y = -UP - random_up_to(AND_UP);
        piece->speed.z = random_both_ways(ASIDE);
    }
    make_unit(&piece->speed);
    int32_t speed = (toward_player ? 28 : 18) + random_up_to(12);
    if (!burnt) {
        struct particle *blood = particle_new();
        *blood = *piece;
        blood->object = 0;
        blood->kind = PARTICLE_BLOOD_CLOUD;
        blood->age = 1;
        make_faster(blood, speed - 10);
    }
    make_faster(piece, speed);
}

static void burst(struct object *body, int32_t burnt, int toward_player) {
    enum { PIECES = 8 };
    for (int i = 0; i < PIECES; i++) {
        struct point smoke = body->place;
        smoke.y += random_both_ways(64) * 4;
        smoke_puff(&smoke, 80);
        piece_throw(body, burnt, toward_player);
    }
    camera_shake(2, 0);
}

void character_bursts(struct character *character, int32_t burnt) {
    struct object *body = object_of(character);
    processes_end(BLOW_PROCESS);
    if (!(body->id & g_drawn_ids)) return;              /* it has already */
    body->id &= ~g_drawn_ids;
    if (!character->goes) character_death(body, 0, 0);
    burst(body, burnt, 0);
}

void character_bursts_toward_player(struct character *character, int32_t burnt) {
    struct object *body = object_of(character);
    body->id &= ~g_drawn_ids;
    character_death(body, 0, 0);
    burst(body, burnt, 1);
}

/* ---- pools ----------------------------------------------------------------------------------------------------------- */

static int drawer_add(uint32_t id, ref draw) {
    enum { BYTES = 128 };
    struct object *object = object_new(BYTES);
    if (!object) return 0;
    object->id = id;
    object->draw = object->draws_as = draw;
    object_add(object);
    return 1;
}

/* Memory for so many things, as a list: each begins with the address of the next one. 0 if there is no room. */
static ref pool_new(int32_t count, int32_t bytes) {
    const ref first = ADDRESS(heap_allocate(count * bytes));
    if (!first) return 0;
    for (int32_t i = 0; i < count; i++) *AT(ref, first + i * bytes) = i < count - 1 ? first + (i + 1) * bytes : 0;
    return first;
}

/* ---- breaking a part of the level ------------------------------------------------------------------------------------ */

static ref address_of_fixture(int32_t fixture) { return g_fixtures + fixture * (int32_t)sizeof(struct fixture); }
static struct fixture *fixture_at(int32_t fixture) { return AT(struct fixture, address_of_fixture(fixture)); }

/* For the check: in front of a wall in the Warehouse */
CHECK_WITH(blast_breaks, "place->x=-1920", "place->y=-2100", "place->z=775", "radius=100", "force=32000")
int32_t blast_breaks(const struct point *place, int32_t radius, int32_t force) {
    enum { WEAK = 2048, BREAKS_BELOW = -1024, STACK_WORDS = 1000 };
    if (!(wall_find_special(place, place, radius) & WALL_CAN_BREAK)) return 0;
    g_breaking_speed.x = 4096;
    g_breaking_speed.y = -28672;
    g_breaking_speed.z = 4096;
    g_breaking_color.r = g_breaking_color.g = g_breaking_color.b = 128;
    const struct solid *wall = AT(struct solid, g_walls) + g_wall_met;
    struct fixture *fixture = fixture_at(wall->fixture);
    if (fixture->toughness & FIXTURE_NEEDS_BLAST && force < WEAK) return 0;
    if (fixture->strength - force >= BREAKS_BELOW) {
        fixture->strength -= force;
        return -1;
    }
    if (process_find(BREAKING_PROCESS)) return 0;       /* one at a time */
    g_chunks_floor = wall->place.y;
    process_start_with(BREAKING_PROCESS, FUNCTION(fixture_breaks_process), STACK_WORDS, wall->fixture, ADDRESS(&g_breaking_speed),
                       0, 0);
    return 1;
}

void fixture_breaks_process(int32_t fixture, const struct vector *speed) {
    const struct color as_it_is = {128, 128, 128, 0};
    fixture_shatter(fixture, fixture_at(fixture)->rare_chunk, fixture_at(fixture)->chunk, speed, &as_it_is);
}

static struct short_vector step_between(const struct short_vector *from, const struct short_vector *to, int32_t steps) {
    return (struct short_vector){(to->x - from->x) / steps, (to->y - from->y) / steps, (to->z - from->z) / steps, 0};
}

static struct short_vector step_on(struct short_vector from, struct short_vector step, int32_t times) {
    return (struct short_vector){from.x + step.x * times, from.y + step.y * times, from.z + step.z * times, 0};
}

/* The middle of a piece of a face that begins at `corner`, where it is in the world. The GTE has the fixture's matrix. */
static struct point middle_of(struct short_vector corner, struct short_vector across, struct short_vector down) {
    const struct short_vector next = step_on(corner, across, 1);
    const struct short_vector corners[4] = {corner, next, step_on(next, down, 1), step_on(corner, down, 1)};
    struct point sum = {0, 0, 0};
    for (int i = 0; i < 4; i++) {
        const struct point at = gte_transform(&corners[i]);
        sum.x += at.x;
        sum.y += at.y;
        sum.z += at.z;
    }
    return (struct point){sum.x >> 2, sum.y >> 2, sum.z >> 2};
}

/* It flies up, with a puff of dust. */
static void chunk_throw(struct chunk *chunk, struct point from, const struct vector *speed) {
    chunk->place.x = from.x << 12;
    chunk->place.y = from.y << 12;
    chunk->place.z = from.z << 12;
    chunk->speed = *speed;
    chunk->speed.x -= random_up_to(16) << 12;
    chunk->speed.y -= random_up_to(96) << 12;
    chunk->speed.z += random_up_to(16) << 12;
    const struct point dust = {(chunk->place.x + 2 * chunk->speed.x) >> 12, (chunk->place.y + chunk->speed.y) >> 12,
                               (chunk->place.z + 2 * chunk->speed.z) >> 12};
    smoke_puff(&dust, 40 + random_up_to(48));
}

/* A face comes apart in four rows of four chunks. One in each row looks different. */
static void face_shatter(const struct level_face *face, int32_t rare_chunk, int32_t chunk_model, const struct vector *speed,
                         const struct color *color) {
    enum { SIDE = 4, ASIDE = 24576 };
    const struct short_vector across = step_between(&face->corners[0], &face->corners[1], SIDE);
    const struct short_vector down = step_between(&face->corners[0], &face->corners[3], SIDE);
    for (int32_t row = 0; row < SIDE; row++) {
        const struct short_vector first = step_on(face->corners[0], down, row);
        const int32_t rare = random_up_to(SIDE) - 1;
        for (int32_t column = 0; column < SIDE; column++) {
            const struct point middle = middle_of(step_on(first, across, column), across, down);
            struct chunk *chunk = chunk_new();
            if (!chunk) continue;
            chunk->flags = CHUNK_OF_LEVEL;
            if (rare_chunk == -1 && chunk_model == -1) {
                chunk->model = 0;                       /* All else is left as it was with the last one that was here. */
                continue;
            }
            chunk_throw(chunk, middle, speed);
            chunk->turns = 48;
            if (column == rare) {
                chunk->model = address_of_fixture(rare_chunk);
            } else {
                chunk->speed.x -= ASIDE;
                chunk->speed.y -= ASIDE;
                chunk->speed.z += ASIDE;
                chunk->model = address_of_fixture(chunk_model);
            }
            chunk->color = *color;
            chunk->flags |= CHUNK_SMOKES;
        }
    }
}

void fixture_shatter(int32_t fixture, int32_t rare_chunk, int32_t chunk, const struct vector *speed, const struct color *color) {
    enum { SOUND_OF_GLASS = 234, OUT_OF_THE_WAY = 32000, BYTES_TO_NEXT_FACE = 40 };
    struct fixture *it = fixture_at(fixture);
    g_chunks_middle.x = it->place.x;
    g_chunks_middle.y = it->place.y;
    g_chunks_middle.z = it->place.z;
    g_chunks_radius = 1024;
    if (g_level_number == LEVEL_OFFICE_2) play_sound(SOUND_OF_GLASS, NULL);
    gte_load_matrix(&it->placed);
    /* A mistake of the original: a face has 56 bytes. So the second one begins inside of the first, and so on. */
    for (int32_t i = 0; i < it->face_count; i++)
        face_shatter(AT(const struct level_face, it->faces + i * BYTES_TO_NEXT_FACE), rare_chunk, chunk, speed, color);

    g_broken_fixtures[g_area][fixture >> 3] |= 1 << (fixture & 7);
    if (it->broken == -1) {
        it->face_count = 0;
    } else {
        it->face_count = fixture_at(it->broken)->face_count;
        it->faces = fixture_at(it->broken)->faces;
    }
    struct solid *wall = AT(struct solid, g_walls) + it->solid;
    wall->place.y = OUT_OF_THE_WAY;
    solid_moved(wall);
    wall_tests_forget();
}

int32_t difference_or_0(int32_t a, int32_t b) { return a - b < 0 ? 0 : a - b; }

/* ---- chunks ---------------------------------------------------------------------------------------------------------- */

struct chunk *chunk_new(void) {
    struct chunk *chunk = AT(struct chunk, g_free_chunks);
    if (!chunk) return NULL;
    g_free_chunks = chunk->next;
    chunk->next = g_chunks;
    g_chunks = ADDRESS(chunk);
    return chunk;
}

/* It bounces, but it is also over with it: the next turn takes it away. */
static void chunk_lands(struct chunk *chunk) {
    enum { SOUND_OF_CHUNK = 200 };
    chunk->place.y = g_chunks_floor << 12;
    const struct point place = {chunk->place.x >> 12, chunk->place.y >> 12, chunk->place.z >> 12};
    play_sound(SOUND_OF_CHUNK, &place);
    chunk->turns = -1;
    if (chunk->flags & CHUNK_SMOKES && random_up_to(4) == 4) smoke_puff(&place, 40 + random_up_to(48));
    chunk->speed.x >>= 1;
    chunk->speed.y = -(chunk->speed.y >> 2);
    chunk->speed.z >>= 1;
}

static void chunks_move(void) {
    enum { FALLS_BY = 34816 };
    REF(struct chunk) *at = &g_chunks;
    while (*at) {
        struct chunk *chunk = AT(struct chunk, *at);
        if (chunk->turns-- < 0) {
            *at = chunk->next;
            chunk->next = g_free_chunks;
            g_free_chunks = ADDRESS(chunk);
            continue;
        }
        chunk->speed.y += FALLS_BY;
        chunk->place.x += chunk->speed.x;
        chunk->place.y += chunk->speed.y;
        chunk->place.z += chunk->speed.z;
        if (chunk->place.y >> 12 > g_chunks_floor) chunk_lands(chunk);
        at = &chunk->next;
    }
}

void chunks_process(void) {
    if (!drawer_add(CHUNKS_OBJECT, FUNCTION(chunks_draw))) return;
    g_chunks = 0;
    g_free_chunks = pool_new(MOST_CHUNKS, sizeof(struct chunk));
    if (!g_free_chunks) return;
    for (;;) {
        chunks_move();
        process_sleep(2);
    }
}

/* What leads from a chunk to the camera. As angles it has the lower halves of its place, so it tumbles as it flies. */
static void chunk_find_view(const struct chunk *chunk, struct matrix *view) {
    const struct vector place = {chunk->place.x >> 12, chunk->place.y >> 12, chunk->place.z >> 12, 0};
    const struct short_vector angles = {chunk->place.x, chunk->place.y, chunk->place.z, 0};
    struct vector there = {0};
    RotMatrix(&angles, view);
    gte_load_rotation(GTE_RT11_12, &g_view);
    for (int column = 0; column < 3; column++) {
        for (int row = 0; row < 3; row++) gte_set(GTE_IR1 + row, view->m[row][column]);
        gte_do(GTE_MVMVA(1, 0, 3, 3, 0));
        for (int row = 0; row < 3; row++) view->m[row][column] = gte_get(GTE_IR1 + row);
    }
    ApplyMatrixLV(&g_view, &place, &there);
    view->t[0] = there.x + g_view.t[0];
    view->t[1] = there.y + g_view.t[1];
    view->t[2] = there.z + g_view.t[2];
}

/* A struct poly_gt4 as words. The GPU wants the corners in this order. */
struct face_packet {
    uint32_t tag;
    struct { uint32_t color, point, uv; } corner_0, corner_1;                   /* with the palette, and with the texture page */
    struct { uint32_t color, point; uint16_t uv, pad; } corner_3, corner_2;
};

/* All corners have the color of the chunk. */
static void thing_face_draw(const struct model_face *face, const struct color *color) {
    enum { NEAREST = 20, FARTHEST = 4096 };
    gte_load_vector(0, &face->corners[0]);
    gte_load_vector(1, &face->corners[1]);
    gte_load_vector(2, &face->corners[2]);
    gte_do(GTE_RTPT);
    gte_do(GTE_NCLIP);
    if ((int32_t)gte_get(GTE_MAC0) <= 0) return;        /* One sees its back. */
    /* The original wants the last corner's depth as well, but looks for it too early: nobody has set it there. */
    int32_t depth = 0;
    for (int i = 0; i < 3; i++) if ((int32_t)gte_get(GTE_SZ1 + i) > depth) depth = gte_get(GTE_SZ1 + i);
    if (depth < NEAREST || depth > FARTHEST) return;

    const struct texture *texture = &g_textures[face->texture];
    struct face_packet *packet = packet_new();
    PACKET_BEGIN((struct poly_gt4 *)packet, POLY_GT4);
    packet->corner_0.color = packet->corner_1.color = packet->corner_2.color = packet->corner_3.color =
        color->r | color->g << 8 | color->b << 16 | POLY_GT4 << 24;
    packet->corner_0.point = gte_get(GTE_SXY0);
    packet->corner_1.point = gte_get(GTE_SXY1);
    packet->corner_2.point = gte_get(GTE_SXY2);
    gte_load_vector(0, &face->corners[3]);
    gte_do(GTE_RTPS);
    packet->corner_3.point = gte_get(GTE_SXY2);
    packet->corner_0.uv = (face->uv_0 + texture->uv) | (uint32_t)g_palettes[face->palette].id << 16;
    packet->corner_1.uv = (face->uv_1 + texture->uv) | (uint32_t)texture->texture_page << 16;
    packet->corner_2.uv = face->uv_2 + texture->uv;
    packet->corner_3.uv = face->uv_3 + texture->uv;
    packet_hang(packet, order_entry(depth));
}

static void chunk_draw(const struct chunk *chunk) {
    struct matrix view = {0};
    chunk_find_view(chunk, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    if (chunk->flags & CHUNK_OF_LEVEL) {
        const struct fixture *fixture = AT(struct fixture, chunk->model);
        const struct level_face *faces = AT(struct level_face, fixture->faces);
        struct picture *picture = AT(struct picture, g_picture);
        picture->next_packet = faces_draw(faces, fixture->face_count, picture->next_packet, picture->order);
    } else if (chunk->flags & CHUNK_OF_THING) {
        const struct mesh *mesh = AT(struct mesh, chunk->model);
        for (int32_t i = 0; i < mesh->face_count; i++) thing_face_draw(AT(struct model_face, mesh->faces) + i, &chunk->color);
    }
}

/* For the check: one where the player is, first of the level, then of a thing */
CHECK_WITH(chunks_draw, "g_chunks=g_free_chunks", "g_free_chunks=g_chunks->next", "g_chunks->next=0", "g_chunks->flags=1",
           "g_chunks->model=g_fixtures", "g_chunks->place.x=g_player->object->fixed_place.x", "g_chunks_radius=30000",
           "g_chunks->place.y=g_player->object->fixed_place.y", "g_chunks->place.z=g_player->object->fixed_place.z")
CHECK_WITH(chunks_draw, "g_chunks=g_free_chunks", "g_free_chunks=g_chunks->next", "g_chunks->next=0", "g_chunks->flags=2",
           "g_chunks->model=g_models[31]->meshes", "g_chunks->place.x=g_player->object->fixed_place.x", "g_chunks_radius=30000",
           "g_chunks->place.y=g_player->object->fixed_place.y", "g_chunks->place.z=g_player->object->fixed_place.z")
void chunks_draw(void) {
    gte_load_matrix(&g_view);
    if (sphere_in_view_from_world(&g_chunks_middle, g_chunks_radius) == NOT_IN_VIEW) return;
    for (ref at = g_chunks; at; at = AT(struct chunk, at)->next)
        if (AT(struct chunk, at)->model) chunk_draw(AT(struct chunk, at));
}

/* ---- sparks ---------------------------------------------------------------------------------------------------------- */

/* Nothing in the game makes any. For the check, a chunk serves as one. */
CHECK_WITH(spark_new, "g_free_sparks=g_free_chunks")
void spark_new(const struct point *place, const struct vector *speed, const struct color *color, int32_t turns) {
    struct spark *spark = AT(struct spark, g_free_sparks);
    if (!spark) return;
    g_free_sparks = spark->next;
    spark->next = g_sparks;
    g_sparks = ADDRESS(spark);
    spark->place.x = place->x << 12;
    spark->place.y = place->y << 12;
    spark->place.z = place->z << 12;
    spark->speed = *speed;
    spark->color = *color;
    spark->turns = turns;
}

static void sparks_move(void) {
    enum { FALLS_BY = 22528 };
    REF(struct spark) *at = &g_sparks;
    while (*at) {
        struct spark *spark = AT(struct spark, *at);
        if (spark->turns-- < 0) {
            *at = spark->next;
            spark->next = g_free_sparks;
            g_free_sparks = ADDRESS(spark);
            continue;
        }
        spark->speed.y += FALLS_BY;
        spark->place.x += spark->speed.x;
        spark->place.y += spark->speed.y;
        spark->place.z += spark->speed.z;
        if (spark->place.y >> 12 > g_sparks_floor) {
            spark->place.y = g_sparks_floor << 12;
            spark->speed.y = -(spark->speed.y >> 2);
        }
        at = &spark->next;
    }
}

void sparks_process(void) {
    if (!drawer_add(SPARKS_OBJECT, FUNCTION(sparks_draw))) return;
    g_sparks = 0;
    g_free_sparks = pool_new(MOST_SPARKS, sizeof(struct spark));
    if (!g_free_sparks) return;
    for (;;) {
        sparks_move();
        process_sleep(2);
    }
}

/* Each is a line from where it is to where it is going. */
CHECK_WITH(sparks_draw, "g_sparks=g_free_chunks", "g_sparks->next=0", "g_sparks->place.x=g_player->object->fixed_place.x",
           "g_sparks->place.y=g_player->object->fixed_place.y", "g_sparks->place.z=g_player->object->fixed_place.z")
void sparks_draw(void) {
    enum { NEAREST = 32, FARTHEST = 3000 };
    gte_load_matrix(&g_view);
    if (sphere_in_view_from_world(&g_sparks_middle, g_sparks_radius) == NOT_IN_VIEW) return;
    const struct spark *spark;
    for (ref at = g_sparks; at; at = spark->next) {
        spark = AT(struct spark, at);
        const struct vector *place = &spark->place, *speed = &spark->speed;
        const struct short_vector from = {place->x >> 12, place->y >> 12, place->z >> 12, 0};
        const struct short_vector to = {(place->x + speed->x) >> 12, (place->y + speed->y) >> 12, (place->z + speed->z) >> 12, 0};
        gte_load_vector(0, &from);
        gte_load_vector(1, &to);
        gte_load_vector(2, &from);
        gte_do(GTE_RTPT);
        const int32_t depth = gte_get(GTE_SZ3);
        if (depth < NEAREST || depth > FARTHEST) continue;
        struct line_f2 *line = packet_new();
        PACKET_BEGIN(line, LINE_F2 | TRANSLUCENT);
        line->r = spark->color.r;
        line->g = spark->color.g;
        line->b = spark->color.b;
        const uint32_t start = gte_get(GTE_SXY0), end = gte_get(GTE_SXY1);
        line->x0 = start;
        line->y0 = start >> 16;
        line->x1 = end;
        line->y1 = end >> 16;
        packet_hang(line, order_entry(depth));
    }
}
