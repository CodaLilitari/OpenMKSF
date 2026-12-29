/* What flies about for a moment: smoke, fire, flashes, explosions, drops of blood.
 *
 * All of them are in one array. A process moves them, and an object draws them: most as a texture that faces the camera, the
 * drops as small triangles. A piece of a body and a shock wave have an object of their own instead.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "particles.h"

#include <stdlib.h>

#include "blood_and_debris.h"
#include "body_effects.h"
#include "controllers.h"
#include "disc_streams.h"
#include "distances_and_directions.h"
#include "follow_camera.h"
#include "game_loop.h"
#include "game_sounds.h"
#include "gte_matrices.h"
#include "inventory.h"
#include "lengths_and_blends.h"
#include "level_drawing.h"
#include "limb_places.h"
#include "objects.h"
#include "packets.h"
#include "process.h"
#include "screen_drawing.h"
#include "screen_messages.h"
#include "script_cues.h"
#include "shooting.h"
#include "texture_files.h"
#include "walls_and_floors.h"

static const struct point nowhere = {0, 0, 0};

/* ---- the pool -------------------------------------------------------------------------------------------------------- */

void particles_find_textures(void) { texture_find("fxmaps", &g_particle_first_texture, &g_particle_first_palette); }

void particles_start(void) {
    enum { OBJECT_BYTES = 128, STACK_WORDS = 500 };
    processes_end(PARTICLES_PROCESS);
    struct object *drawer = object_new(OBJECT_BYTES);
    drawer->id = PARTICLES_OBJECT;
    drawer->draw = drawer->draws_as = FUNCTION(particles_draw);
    g_wounds = 0;
    object_add(drawer);
    particles_find_textures();
    g_next_particle = 0;
    memset(g_particles, 0, sizeof g_particles);
    process_start(PARTICLES_PROCESS, FUNCTION(particles_process), STACK_WORDS);
}

/* Its object goes with it. A circling flame has a character in that place. */
void particle_free(struct particle *particle) {
    if (particle->object && particle->kind != PARTICLE_CIRCLING_FLAME) object_free(AT(struct object, particle->object));
    particle->object = 0;
    particle->age = 0;
    particle->kind = -1;
    particle->scale = nowhere;
}

static void to_next_place(void) {
    if (++g_next_particle == MOST_PARTICLES) g_next_particle = 0;
}

/* For the check: at the last place there is one that stays */
CHECK_WITH(particle_new, "g_next_particle=127", "g_particles[127].kind=27")
struct particle *particle_new(void) {
    while (g_particles[g_next_particle].kind == PARTICLE_CIRCLING_FLAME) to_next_place();
    struct particle *particle = &g_particles[g_next_particle];
    particle_free(particle);
    to_next_place();
    particle->age = 1;
    return particle;
}

static struct particle *new_at(const struct point *place, int32_t kind) {
    struct particle *particle = particle_new();
    particle->kind = kind;
    particle->place = *place;
    return particle;
}

void particle_put(const struct point *place, int32_t kind) { new_at(place, kind)->speed = nowhere; }

void point_to_fixed(struct point *point) {
    point->x <<= 12;
    point->y <<= 12;
    point->z <<= 12;
}

int32_t flat_distance_squared_between(const struct point *a, const struct point *b) {
    return (a->x - b->x) * (a->x - b->x) + (a->z - b->z) * (a->z - b->z);
}

/* ---- smoke ----------------------------------------------------------------------------------------------------------- */

/* What smoke has as its age is two numbers. */
static int32_t smoke_age(const struct particle *smoke) { return smoke->age & 0xFF; }
static int32_t smoke_size(const struct particle *smoke) { return smoke->age >> 8; }
static void smoke_begins(struct particle *smoke, int32_t size) { smoke->age |= size << 8 | 1; }

static void smoke_rises(struct particle *smoke, int32_t speed, int32_t size) {
    smoke->speed = (struct point){0, -speed, 0};
    point_to_fixed(&smoke->speed);
    smoke_begins(smoke, size);
}

void smoke_puff(const struct point *place, int32_t size) {
    struct particle *smoke = new_at(place, PARTICLE_SMOKE);
    smoke_rises(smoke, 1 + random_below(5), size);
}

void smoke_puff_growing(const struct point *place, int32_t size) {
    struct particle *smoke = new_at(place, PARTICLE_GROWING_SMOKE);
    smoke_rises(smoke, 3 + random_below(2), size);
}

void smoke_puff_large(const struct point *place, int32_t less) {
    struct particle *smoke = new_at(place, PARTICLE_LARGE_SMOKE);
    smoke_rises(smoke, 1 + random_below(5), less);
}

void smoke_puff_moving(const struct point *place, const struct point *speed, int32_t size) {
    struct particle *smoke = new_at(place, PARTICLE_SMOKE);
    smoke->speed = *speed;
    smoke_begins(smoke, size);
}

void cue_smoke_from_hips(struct object *object, int16_t size, int32_t track) {
    if (track != TRACK_BODY || !limbs_locate(object, 1, LIMB_PELVIS, -1)) return;
    smoke_puff(&AT(struct part, object->limbs[LIMB_PELVIS])->spot_found, size);
}

/* ---- fire and explosions --------------------------------------------------------------------------------------------- */

void fire_put(const struct point *place) { particle_put(place, PARTICLE_FIRE); }

/* It flies as it was thrown, and a little downwards. That lessens in time, until it rises. */
void flame_throw(const struct point *place, const struct short_vector *way) {
    const struct point to = {way->x, way->y, way->z};
    struct particle *flame = new_at(place, PARTICLE_THROWN_FLAME);
    flame->size = 140 + random_both_ways(10);
    vector_set_length(&to, 32 + random_both_ways(4), &flame->speed);
    flame->speed.x += random_both_ways(3);
    flame->speed.y += random_up_to(3) + 4;
    flame->sinks = flame->speed.y * 16;
    flame->speed.z += random_both_ways(3);
    point_to_fixed(&flame->speed);
}

void flame_throw_purple(const struct point *place, const struct short_vector *way) {
    const struct point to = {way->x, way->y, way->z};
    struct particle *flame = new_at(place, PARTICLE_PURPLE_FLAME);
    flame->size = 20 + random_both_ways(10);
    vector_set_length(&to, 32, &flame->speed);
    point_to_fixed(&flame->speed);
}

static void flame_from_body(const struct point *place, const struct short_vector *speed, int32_t kind, int32_t size,
                            int32_t more) {
    struct particle *flame = particle_new();
    flame->kind = kind;
    flame->place.x = random_both_ways(20) + place->x;
    flame->place.y = random_both_ways(40) + place->y;
    flame->place.z = random_both_ways(20) + place->z;
    flame->size = random_both_ways(more) + size;
    flame->speed.x = random_both_ways(3) + speed->x;
    flame->speed.y = random_up_to(3) + speed->y + 4;
    flame->sinks = flame->speed.y * 16;
    flame->speed.z = random_both_ways(3) + speed->z;
    point_to_fixed(&flame->speed);
}

void flame_on_body(const struct point *place, const struct short_vector *speed) {
    flame_from_body(place, speed, PARTICLE_FLAME, 120, 40);
}

void flame_left_behind(const struct point *place, const struct short_vector *speed) {
    flame_from_body(place, speed, PARTICLE_FLAME_LEFT_BEHIND, 90, 80);
}

void flame_around(REF(struct character) character, int32_t radius, int32_t turn, int32_t angle) {
    struct particle *flame = particle_new();
    flame->kind = PARTICLE_CIRCLING_FLAME;
    flame->around = character;
    flame->circle = (struct flame_circle){.radius = radius, .radius_now = 64, .turn = turn, .angle = angle};
    flame->size = 10;
    flame->age = random_below(10);
}

/* The first one gets the age 0, and with that it is none. */
void fireballs_throw(const struct point *place, const struct point *way) {
    enum { FIREBALLS = 5, AGE_BETWEEN = 4 };
    for (int32_t i = 0; i < FIREBALLS; i++) {
        const int32_t x = random_below(16) - 8, z = random_below(16) - 8;
        struct particle *ball = new_at(place, PARTICLE_FIREBALL);
        ball->age = i * AGE_BETWEEN;
        ball->speed = (struct point){way->x + x, 0, way->z + z};
        point_to_fixed(&ball->speed);
    }
}

static void explosion_shines(const struct point *place, int16_t red, int16_t green, int16_t blue) {
    enum { ABOVE = 100 };
    struct moving_light *light = moving_light_new();
    if (!light) return;
    light->place.x = place->x;
    light->place.y = place->y - ABOVE;
    light->place.z = place->z;
    light->red = red;
    light->green = green;
    light->blue = blue;
    light->reach = 1280;
    light->flicker = 768;
    light->frames = 32;
}

void explosion_start(const struct point *place, int16_t kind) {
    enum { FELT_WITHIN = 2048, PURPLE_FELT_WITHIN = 1400, SOUND_OF_EXPLOSION = 171 };
    const struct point *player = &object_of(the_player())->place;
    const struct point way = {player->x - place->x, player->y - place->y, player->z - place->z};
    int is_purple = kind == PARTICLE_PURPLE_EXPLOSION;
    if (vector_length(&way) < (is_purple ? PURPLE_FELT_WITHIN : FELT_WITHIN)) vibration_for_character(the_player(), 12);
    particle_put(place, kind);
    if (kind != PARTICLE_EXPLOSION && !is_purple) return;
    play_sound(SOUND_OF_EXPLOSION, place);
    camera_shake(2, 0);
    if (is_purple) explosion_shines(place, 1024, 0, 4096);
    else explosion_shines(place, 4096, 1024, 0);
}

/* ---- shots ----------------------------------------------------------------------------------------------------------- */

enum { SMOKE_ABOVE_FLASH = 20 };

void flash_put(const struct point *place, int32_t kind) {
    particle_put(place, kind);
    const struct point above = {place->x, place->y - SMOKE_ABOVE_FLASH, place->z};
    smoke_puff(&above, 12);
}

void flash_put_drifting(struct point *place, int32_t kind) {
    particle_put(place, kind);
    place->y -= SMOKE_ABOVE_FLASH;
    if (random_up_to(10) < 4) return;
    int32_t size = 24 + random_up_to(10);
    struct particle *smoke = new_at(place, PARTICLE_SMOKE);
    int32_t x = random_both_ways(7), z = random_both_ways(7);
    smoke->speed = (struct point){x, -6, z};
    point_to_fixed(&smoke->speed);
    smoke_begins(smoke, size);
}

void casing_throw_out(const struct point *place) {
    enum { TO_THE_SIDE = 1100, MORE = 800 };
    struct particle *casing = new_at(place, PARTICLE_CASING);
    const int32_t turned = TO_THE_SIDE + random_below(MORE);
    flat_vector(10, object_of(the_player())->angles[1] + turned, &casing->speed);
    casing->speed.y = -5 - random_below(20);
    point_to_fixed(&casing->speed);
}

/* ---- smashes on the ground ------------------------------------------------------------------------------------------- */

static void dust_to_all_sides(const struct point *place) {
    enum { DIRECTIONS = 8, TURN = 4096 };
    for (int32_t i = 0; i < DIRECTIONS; i++) {
        int32_t angle = i * TURN / DIRECTIONS;
        const struct point speed = {rcos(angle) * 8, 0, rsin(angle) * 8};
        smoke_puff_moving(place, &speed, 80);
    }
}

void ground_smash(const struct point *place) {
    enum { WITHIN_SQUARED = 0x30000, ALL_HE_HAS = 32767 };
    g_energy -= GROUND_SMASH_ENERGY;
    dust_to_all_sides(place);
    struct character *it;
    for (ref at = g_characters; at; at = it->next) {
        it = AT(struct character, at);
        if (is_player(it) || flat_distance_squared_between(place, &object_of(it)->place) >= WITHIN_SQUARED) continue;
        it->health -= GROUND_SMASH_DAMAGE;
        if (it->health < 0) it->health = 0;
        character_hit_by_blast(it, place, 1, 0);
        character_may_lose_weapon(it, ALL_HE_HAS);
    }
    camera_shake(2, 0);
}

void ground_smash_dust(const struct point *place) {
    dust_to_all_sides(place);
    camera_shake(2, 0);
}

enum { WAVE_BEGINS = 12, AGE_BETWEEN_WAVES = 4 };       /* A ring is not there before that age. */

/* The rings begin one after the other, the oldest at once. The last one gets the age 0 and never begins. */
void shock_wave_start(const struct point *place) {
    enum { SOUND_OF_WAVE = 201 };
    g_energy -= SHOCK_WAVE_ENERGY;
    struct character *it;
    for (ref at = g_characters; at; at = it->next) {
        it = AT(struct character, at);
        if (!is_player(it)) it->spared = 0;
    }
    for (int32_t age = WAVE_BEGINS; age >= 0; age -= AGE_BETWEEN_WAVES) {
        struct particle *wave = particle_new();
        wave->age = age;
        wave->place = *place;
        wave->object = ADDRESS(flying_object_new(SHOCK_WAVE_MODEL, &wave->place));
        wave->kind = PARTICLE_SHOCK_WAVE;
        play_sound(SOUND_OF_WAVE, place);
        wave->speed = nowhere;
        wave->floor = place->y;
    }
}

/* ---- how each kind moves --------------------------------------------------------------------------------------------- */

/* The age of all goes up in two frames of every four. */
static int gets_older(uint32_t frame) { return frame >> 1 & 1; }

enum { SOUND_OF_DROP = 93 };

/* In this function and the others, `next` is where its speed takes it in this frame. */
static void drop_falls(struct particle *drop, const struct point *next) {
    enum { FALLS_BY = 8192, RUNS_DOWN_BY = 4096 };
    const struct point from = drop->place;
    if (random_below(100) <= 30) {                      /* Few of them get far. */
        drop->age = 0;
        return;
    }
    struct vector to = {next->x, next->y, next->z, 0}, reached;
    int32_t met = flight_meets(&to, &from, &reached, 0);
    drop->place = (struct point){reached.x, reached.y, reached.z};
    if (met & FLIGHT_MEETS_FLOOR) {
        drop->speed = nowhere;
        drop->kind = PARTICLE_DROP_ON_FLOOR;
        drop->age = 1;
    } else if (met & FLIGHT_MEETS_WALL) {
        drop->speed = (struct point){0, RUNS_DOWN_BY, 0};
        play_sound(SOUND_OF_DROP, &drop->place);
        drop->kind = PARTICLE_DROP_ON_WALL;
        drop->age = 1;
        g_drops_stop = object_of(the_player())->place.y;
    } else {
        drop->speed.y += FALLS_BY;
    }
}

/* A piece of somebody bounces until it is over with it. The black ones smoke. */
static void piece_flies(struct particle *piece, const struct point *next) {
    enum { FALLS_BY = 15424, TUMBLES_BY = 96 };
    struct item_object *object = AT(struct item_object, piece->object);
    if (!object) return;                                /* There was no room for one. */
    object->place = piece->place;
    piece->place = *next;
    if (!(object->flags & LYING_STILL)) object->angles[0] += TUMBLES_BY;
    if (piece->place.y < piece->floor) {
        piece->speed.y += FALLS_BY;
    } else {
        object->flags |= LYING_STILL;
        if (random_up_to(10) >= 9) play_sound(SOUND_OF_DROP, &piece->place);
        piece->speed.x >>= 1;
        piece->speed.y = -piece->speed.y >> 2;
        piece->speed.z >>= 1;
        piece->place.y += piece->speed.y >> 12;
    }
    int is_black = !object->color[0] && !object->color[1] && !object->color[2];
    if (is_black && random_up_to(10) >= 8) smoke_puff_large(&piece->place, 12 + random_up_to(5));
}

static void explode_nearby(const struct particle *explosion, int32_t kind, int now) {
    enum { WIDE = 250 };
    struct point place = explosion->place;
    place.x += random_below(WIDE) - WIDE / 2;
    place.y += random_below(WIDE) - WIDE / 2;
    place.z += random_below(WIDE) - WIDE / 2;
    if (now) explosion_start(&place, kind);
}

static void flame_rises(struct particle *flame, int32_t by) {
    flame->sinks -= by;
    flame->speed.y = (flame->sinks >> 4) << 12;
}

/* How far he is, is only an estimate: the longer way of the two, and half of the shorter one. */
static int touches_player(const struct particle *flame) {
    enum { HEIGHT = 300 };
    const struct object *player = object_of(the_player());
    int32_t x = abs(flame->place.x - player->place.x), z = abs(flame->place.z - player->place.z);
    int32_t distance = x >= z ? x + (z >> 1) : z + (x >> 1), height = player->place.y - flame->place.y;
    return distance < player->radius && height > 0 && height < HEIGHT;
}

/* Some flames go out one step before the others. */
static void flame_goes_out(struct particle *flame) {
    if (flame->age == 13 && random_below(2)) flame->age = 0;
}

static void thrown_flame_flies(struct particle *flame, const struct point *next, int32_t number) {
    enum { BURNS_UNTIL = 11 };
    flame_rises(flame, 32);
    flame->place = *next;
    flame_goes_out(flame);
    struct character *player = the_player();
    if (number % 2 || player->fire >= FIRE_CONSUMES || flame->age >= BURNS_UNTIL) return;       /* every other one burns nobody */
    if (player->down) flame->age = BURNS_UNTIL;
    else if (touches_player(flame)) character_catches_fire(player);
}

static void purple_flame_flies(struct particle *flame, const struct point *next) {
    flame->size += 10;
    if (flame->size > 160) flame->size = 160;
    flame->place = *next;
    flame_goes_out(flame);
}

/* It gets larger and farther away from its character. That was to go on for as long as it lives. */
static void flame_circles(struct particle *flame) {
    enum { LAST_AGE = 13, LARGEST = 140, ABOVE = 70, BURNS_WITHIN_SQUARED = 64 * 64, TURN = 4096 };
    const struct character *middle = AT(struct character, flame->around);
    struct flame_circle *circle = &flame->circle;
    if (middle->health <= 0 || !g_circling_flames_stay) {
        flame->age = LAST_AGE;
        smoke_puff(&flame->place, 96);
    } else if (flame->age == LAST_AGE) {
        flame->age = 1;
    }
    flame->size += 5;
    if (flame->size > LARGEST) flame->size = LARGEST;
    circle->angle += circle->turn;
    if (circle->angle > TURN) circle->angle -= TURN;
    if (circle->angle < 0) circle->angle += TURN;
    circle->radius_now += 10;
    if (circle->radius_now > circle->radius) circle->radius_now = circle->radius;

    const struct point *place = &object_of(middle)->place;
    flame->place.x = place->x + (circle->radius_now * rcos(circle->angle) >> 12);
    flame->place.y = place->y - ABOVE;
    flame->place.z = place->z + (circle->radius_now * rsin(circle->angle) >> 12);
    struct character *player = the_player();
    int is_near = flat_distance_squared_between(&flame->place, &object_of(player)->place) < BURNS_WITHIN_SQUARED;
    if (is_near && player->fire < FIRE_CONSUMES) character_catches_fire(player);
}

static void fireball_flies(struct particle *ball, const struct point *next) {
    if (touches_player(ball)) {
        character_catches_fire(the_player());
        ball->age = 0;
        smoke_puff(&ball->place, 48);
    }
    ball->place = *next;
}

/* Armor halves the damage so many times, but here two times less. Only one with an armor of 1 has as much of it as always. */
static void wave_hurts(const struct particle *wave, struct character *character) {
    enum { DAMAGE = 1600, DAMAGE_LATER = 1000, LATER = 5192, ALL_HE_HAS = 32767 };
    int32_t damage = wave->scale.x < LATER ? DAMAGE : DAMAGE_LATER;
    character->hit_by = 0;
    if (character->health > 0) jax_says_something();
    int32_t armor = g_character_kinds[character->who].armor;
    character->health -= damage >> (armor > 1 ? armor - 2 : armor);
    character->spared = 1;
    character_hit_by_blast(character, &wave->place, 0, 1);
    character_may_lose_weapon(character, ALL_HE_HAS);
}

static void wave_grows(struct particle *wave, const struct point *next) {
    enum { WIDEST = 8192, HIGHEST = 4096, NEARLY_OVER = 100 };
    struct item_object *ring = AT(struct item_object, wave->object);
    if (wave->age < WAVE_BEGINS) {
        wave->scale = nowhere;
    } else {
        if (ring) ring->place = wave->place;
        wave->place = *next;
        wave->scale.x += 256;
        wave->scale.y += 128;
        wave->scale.z += 256;
        if (wave->scale.x > WIDEST) {
            wave->scale.x = WIDEST;
            wave->age = NEARLY_OVER;
        }
        if (wave->scale.y > HIGHEST) wave->scale.y = HIGHEST;
        if (wave->scale.z > WIDEST) wave->scale.z = WIDEST;
    }
    if (!ring) return;                                  /* There was no room for one, but it hits people all the same. */
    ring->stretch[0] = wave->scale.x;
    ring->stretch[1] = wave->scale.y;
    ring->stretch[2] = wave->scale.z;
}

/* Everybody but the player, whom none of the rings has struck yet */
static void wave_hits(const struct particle *wave) {
    enum { HIGH = 300 };
    const int32_t reach = wave->scale.x >> 4;
    struct character *it;
    for (ref at = g_characters; at; at = it->next) {
        it = AT(struct character, at);
        if (is_player(it) || it->spared) continue;
        const struct point *place = &object_of(it)->place;
        if (abs(wave->place.y - place->y) >= HIGH) continue;
        if (flat_distance_squared_between(&wave->place, place) < reach * reach) wave_hurts(wave, it);
    }
}

static struct point next_place(const struct particle *it) {
    const struct point *place = &it->place, *speed = &it->speed;
    return (struct point){place->x + (speed->x >> 13), place->y + (speed->y >> 13), place->z + (speed->z >> 13)};
}

static void particle_moves(struct particle *it, int32_t number, uint32_t frame) {
    const struct point next = next_place(it);
    switch (it->kind) {
    case PARTICLE_DROP:
        drop_falls(it, &next);
        break;
    case PARTICLE_DROP_ON_WALL:
        it->place.y = next.y;
        if (it->place.y >= g_drops_stop) it->age = 0;
        break;
    case PARTICLE_PIECE:
        piece_flies(it, &next);
        break;
    case PARTICLE_SMOKE:
    case PARTICLE_LARGE_SMOKE:
    case PARTICLE_GROWING_SMOKE:
    case PARTICLE_OTHER_SMOKE:
        if (smoke_age(it) >= 12) it->age = 0;
        it->place = next;
        break;
    case PARTICLE_EXPLOSION:
        if (frame % 2) explode_nearby(it, PARTICLE_EXPLOSION_AROUND, 1);
        break;
    case PARTICLE_PURPLE_EXPLOSION:
        explode_nearby(it, PARTICLE_PURPLE_EXPLOSION_AROUND, it->age % 2);
        break;
    case PARTICLE_EXPLOSION_AROUND:
        if (it->age == 10 && gets_older(frame)) smoke_puff(&it->place, 96);
        break;
    case PARTICLE_CASING:
        it->speed.y += 16384;
        it->place = next;
        break;
    case PARTICLE_THROWN_FLAME:
        thrown_flame_flies(it, &next, number);
        break;
    case PARTICLE_FLAME:
        flame_rises(it, 16);
        it->place = next;
        break;
    case PARTICLE_PURPLE_FLAME:
        purple_flame_flies(it, &next);
        break;
    case PARTICLE_CIRCLING_FLAME:
        flame_circles(it);
        break;
    case PARTICLE_BLOOD:
        it->age--;
        it->speed.y += 3616;
        it->place = next;
        break;
    case PARTICLE_BLOOD_CLOUD:
        it->speed.y += 4640;
        it->place = next;
        break;
    case PARTICLE_SHOCK_WAVE:
        wave_grows(it, &next);
        wave_hits(it);
        break;
    case PARTICLE_FIREBALL:
        fireball_flies(it, &next);
        break;
    }
}

/* ---- the process ----------------------------------------------------------------------------------------------------- */

/* A blue light goes with the shock wave, from the first ring to the last. */
static struct moving_light *wave_light_new(const struct point *place) {
    struct moving_light *light = moving_light_new();
    if (!light) return NULL;
    light->place.x = place->x;
    light->place.y = place->y;
    light->place.z = place->z;
    light->red = 512;
    light->green = 0;
    light->blue = 8160;
    light->reach = 1124;
    light->flicker = 512;
    light->frames = 0;
    return light;
}

/* For the check: a shock wave where somebody else is, and a flame at the player */
CHECK_WITH(particles_process, "g_particles[0].kind=30", "g_particles[0].age=20", "g_particles[0].object=g_free_things",
           "g_particles[0].scale.x=6000", "g_particles[0].place.x=g_characters->object->place.x",
           "g_particles[0].place.y=g_characters->object->place.y", "g_particles[0].place.z=g_characters->object->place.z",
           "g_characters->spared=0")
CHECK_WITH(particles_process, "g_particles[0].kind=12", "g_particles[0].age=5", "g_player->down=0",
           "g_particles[0].place.x=g_player->object->place.x", "g_particles[0].place.y=g_player->object->place.y",
           "g_particles[0].place.z=g_player->object->place.z")
void particles_process(void) {
    int had_wave = 0;
    struct moving_light *light = NULL;
    for (uint32_t frame = 0;; frame++) {                /* The original forgets the 0: it begins anywhere. */
        int has_wave = 0;
        struct point wave_place = nowhere;
        for (int32_t i = 0; i < MOST_PARTICLES; i++) {
            struct particle *it = &g_particles[i];
            if (!it->age) continue;
            if (it->age >= g_particle_kinds[it->kind].life) {
                particle_free(it);
                continue;
            }
            const int is_wave = it->kind == PARTICLE_SHOCK_WAVE;
            particle_moves(it, i, frame);
            if (is_wave && !has_wave) {
                has_wave = 1;
                wave_place = it->place;
            }
            if (it->age && it->kind != PARTICLE_BLOOD && gets_older(frame)) it->age++;
        }
        if (has_wave && !had_wave) light = wave_light_new(&wave_place);
        if (!has_wave && had_wave && light) light->frames = 1;
        had_wave = has_wave;
        process_sleep(1);
    }
}

/* ---- drawing them ---------------------------------------------------------------------------------------------------- */

/* A drop is half of a small square with a texture; one that runs down a wall is a long triangle with its tip above. */
static void drop_draw(const struct particle *drop, const struct short_vector *place, int32_t texture_number, int32_t palette) {
    enum { NEAREST = 176, FARTHEST = 4095, NEARER = 75, SIZE = 3200, LENGTH = 40, WIDTH = 5 };
    const struct texture *texture = &g_textures[texture_number];
    struct picture *picture = AT(struct picture, g_picture);
    struct poly_ft3 *packet = AT(struct poly_ft3, picture->next_packet);
    int32_t depth_cue, flags;
    SetPolyFT3(packet);
    const int32_t depth = RotTransPers(place, (uint32_t *)&packet->x1, &depth_cue, &flags) * 4;
    if (depth < NEAREST || depth > FARTHEST) return;
    packet->r = 64;
    packet->g = 0;
    packet->b = 16;
    packet->u0 = texture->u;
    packet->v0 = texture->v;
    packet->u1 = texture->u + texture->width;
    packet->v1 = texture->v + texture->height;
    const struct short_vector tip = {place->x, drop->place.y - LENGTH, place->z, 0};
    const int32_t size = SIZE / depth;
    switch (drop->kind) {
    case PARTICLE_DROP_ON_WALL:
        RotTransPers(&tip, (uint32_t *)&packet->x0, &depth_cue, &flags);
        packet->x2 = packet->x1 + WIDTH;
        packet->y2 = packet->y1;
        packet->u2 = packet->u1;
        packet->v2 = packet->v0;
        break;
    case PARTICLE_DROP:
    case PARTICLE_DROP_ON_FLOOR:
        packet->x0 = packet->x2 = packet->x1 - size;
        packet->y0 = packet->y1 - size;
        packet->y2 = packet->y1;
        packet->u2 = packet->u0;
        packet->v2 = packet->v1;
        break;
    }
    packet->texture_page = texture->texture_page;
    packet->palette = g_palettes[palette].id;
    packet_hang(packet, order_entry(depth - NEARER));
    picture->next_packet += PACKET_BYTES;
}

static void particle_draw(const struct particle *it) {
    enum { RUNS_ON = 14 };
    const struct particle_kind *kind = &g_particle_kinds[it->kind];
    const int32_t first = g_particle_first_texture + kind->texture, palette = g_particle_first_palette + kind->palette;
    const int32_t age = it->age;
    struct short_vector place = {it->place.x, it->place.y, it->place.z, 0};
    int32_t texture = kind->moving ? first + age : first, size = kind->size;
    uint8_t color[3] = {128, 128, 128};
    if (it->kind == PARTICLE_DROP_ON_WALL) place.y += (age >> 2) - age;
    if (it->kind <= PARTICLE_DROP_ON_FLOOR) {
        drop_draw(it, &place, texture, palette);
        return;
    }
    switch (it->kind) {
    case PARTICLE_SMOKE:
        texture = first + smoke_age(it);
        size = smoke_size(it) * 8;
        break;
    case PARTICLE_GROWING_SMOKE:
        texture = first + smoke_age(it);
        size = smoke_size(it) * (smoke_age(it) < 7 ? 8 : smoke_age(it) + 2);
        break;
    case PARTICLE_LARGE_SMOKE:
    case PARTICLE_OTHER_SMOKE:
        texture = first + smoke_age(it);
        size += (30 - smoke_size(it)) * 3;
        break;
    case PARTICLE_HIT:
        world_texture_draw_dark(texture, palette, size, NEARER_NOT, &place, kind->blending);
        return;
    case PARTICLE_EXPLOSION:
    case PARTICLE_EXPLOSION_AROUND:
    case PARTICLE_PURPLE_EXPLOSION:
    case PARTICLE_PURPLE_EXPLOSION_AROUND:
        size += age * 16;
        break;
    case PARTICLE_THROWN_FLAME:
    case PARTICLE_PURPLE_FLAME:
    case PARTICLE_CIRCLING_FLAME:
    case PARTICLE_FLAME:
        size = it->size;
        break;
    case PARTICLE_FLAME_LEFT_BEHIND:
        size = 40 + age * 64;
        if (size > it->size) size = it->size;
        break;
    case PARTICLE_BLOOD:                                /* What is taken away here is green and blue, so that red stays. */
        color[0] = 0;
        color[1] = color[2] = 128 - (RUNS_ON - age) * 8;
        size += age - RUNS_ON;
        break;
    case PARTICLE_BLOOD_CLOUD:
        color[0] = 0;
        color[1] = color[2] = 32 - age;
        texture += (age >> 1) % 13;
        size -= age * 2;
        break;
    case PARTICLE_FIREBALL:                             /* as if it had a size like that of smoke, but there it always has a 0 */
        size += (30 - smoke_size(it)) * 3;
        break;
    }
    world_texture_draw(texture, palette, size, NEARER_NOT, &place, kind->blending, color);
}

/* For the check: the smoke that nothing makes */
CHECK_WITH(particles_draw, "g_particles[0].kind=23", "g_particles[0].age=0x0502")
void particles_draw(void) {
    if (g_game_state == GAME_PLAY) fight_display_draw();
    shots_draw_nothing();
    gte_load_matrix(&g_view);
    for (int32_t i = 0; i < MOST_PARTICLES; i++)
        if (g_particles[i].age) particle_draw(&g_particles[i]);
}
