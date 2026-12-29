/* Body effects: what a move does to a character besides turning its limbs, and what fire and broken bones do to it.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "body_effects.h"

#include <stdlib.h>

#include "blood_and_debris.h"
#include "blows.h"
#include "disc_streams.h"
#include "follow_camera.h"
#include "footing.h"
#include "game_sounds.h"
#include "level_drawing.h"
#include "library.h"
#include "limb_places.h"
#include "model_objects.h"
#include "numbered_models.h"
#include "particles.h"
#include "process.h"
#include "shooting.h"
#include "vector_math.h"

enum { STACK_WORDS = 372, SMALL_STACK_WORDS = 124 };

static struct part *limb_of(const struct object *body, int32_t limb) { return AT(struct part, body->limbs[limb]); }

/* ---- lunges -------------------------------------------------------------------------------------------------------------- */

enum { HALF_TURN = 2048 };

/* So far behind the body, or in front of it if `back` is below 0, as the world has it */
static struct point way_back(const struct object *body, int32_t back) {
    struct point way = {0, 0, back};
    vector_turn(yaw_between(HALF_TURN, body->angles[1]), &way);
    return way;
}

static void shove(struct character *character, const struct point *way) {
    character->shove = (struct point){way->x << 12, way->y << 12, way->z << 12};
}

void push_process(struct object *body, uint32_t unused, int32_t back, int32_t frames) {
    (void)unused;
    struct character *character = character_of(body);
    const struct point way = way_back(body, back);
    for (int32_t i = 0; i < frames; i++) {
        shove(character, &way);
        process_sleep(1);
    }
}

/* It shines on what is around him as he charges. */
static void light_follow(struct moving_light *light, const struct object *body) {
    enum { HEIGHT = 100 };
    light->place.x = body->place.x;
    light->place.y = body->place.y - HEIGHT;
    light->place.z = body->place.z;
}

static struct moving_light *charge_light(const struct object *body, int32_t frames) {
    enum { FRAMES_MORE = 24 };
    struct moving_light *light = moving_light_new();
    if (!light) return NULL;
    light_follow(light, body);
    light->frames = frames + FRAMES_MORE;
    light->red = 4096;
    light->green = 1024;
    light->blue = 0;
    light->reach = 768;
    light->flicker = 512;
    return light;
}

static void charge_hits(const struct object *body, struct character *victim) {
    enum { DAMAGE_OF_SMALL = 400, DAMAGE = 1600, SOUND_MAN_HIT = 42, LOSES_WEAPON = 32767 };
    character_may_lose_weapon(victim, LOSES_WEAPON);
    victim->hit_by = 0;
    if (victim->who < WHO_FIRST_WOMAN || victim->who > WHO_LAST_WOMAN) play_sound(SOUND_MAN_HIT, &body->place);
    if (character_of(body)->small_charge) {
        victim->health -= DAMAGE_OF_SMALL;
    } else {
        jax_says_something();
        const int32_t armor = g_character_kinds[victim->who].armor;
        victim->health -= DAMAGE >> (armor > 1 ? armor - 2 : armor);            /* So 2 are as good as none. */
    }
    character_hit_by_blast(victim, &body->place, character_of(body)->small_charge != 0, 0);
}

void charge_process(struct object *body, uint32_t unused, int32_t back, int32_t half_frames) {
    enum { SOUND_CHARGE = 111, SOUND_SMALL_CHARGE = 113, ENERGY = 40, ENERGY_OF_SMALL = 15, SMOKE = 48 };
    (void)unused;
    struct character *character = character_of(body);
    const int32_t frames = half_frames * 2;
    struct point way = way_back(body, back / 2);
    struct moving_light *light = NULL;
    if (character->small_charge) {
        g_energy -= ENERGY_OF_SMALL;
        play_sound(SOUND_SMALL_CHARGE, &body->place);
    } else {
        g_energy -= ENERGY;
        light = charge_light(body, frames);
        play_sound(SOUND_CHARGE, &body->place);
    }
    for (int32_t i = 0; i < frames; i++) {
        if (character_of(body)->small_charge) {
            smoke_puff(&body->place, SMOKE);
        } else {
            if (light) light_follow(light, body);
            fire_put(&body->place);
        }
        if (character->flags2 & FLAG2_MET_WALL || character->held) way = (struct point){0, 0, 0};
        shove(character, &way);
        const struct object *victim = others_touched(body, &body->fixed_place);
        if (victim) charge_hits(body, character_of(victim));
        process_sleep(1);
    }
}

static void rush_hits(const struct character *character, const struct short_vector *to_him) {
    enum { SOUND_RUSH_HITS = 171 };
    camera_shake(2, 0);
    smoke_puff(&object_of(character)->place, 64);
    smoke_puff(&object_of(character)->place, 96);
    smoke_puff(&object_of(character)->place, 120);
    play_sound(SOUND_RUSH_HITS, &object_of(character)->place);
    blow_lands(object_of(character), object_of(the_player()), LIMB_WAIST, to_him, BLOW_RUSH, 1);
}

/* Whoever is in his way makes him slower, until that is the end of it. */
CHECK_WITH(rush_player_process, "body->character->state=18", "g_player->object->place.x=body->character->object->place.x",
           "g_player->object->place.z=body->character->object->place.z")
void rush_player_process(struct object *body, uint32_t unused, uint32_t unused_2, int32_t frames) {
    enum { SPEED = 112, SLOWER = 48, REACH = 190, QUARTER_TURN = 1024, SOUND_RUSH = 228 };
    (void)unused, (void)unused_2;
    struct character *character = character_of(body);
    play_sound(SOUND_RUSH, &object_of(character)->place);
    int32_t speed = SPEED;
    for (int32_t i = 0; i < frames; i++) {
        if (character->state != STATE_SPECIAL) return;
        if (character->flags & FLAG_MET_SOMEBODY) {
            speed -= SLOWER;
            if (speed < SLOWER) return;
        }
        const struct object *here = object_of(character), *player = object_of(the_player());
        const int32_t heading = yaw_toward(&here->place, &player->place);
        struct point way = {0, 0, -speed};
        vector_turn(heading + HALF_TURN, &way);
        const struct short_vector to_him = {player->place.x - here->place.x, 0, player->place.z - here->place.z, 0};
        const int reaches_him = to_him.x * to_him.x + to_him.z * to_him.z < REACH * REACH;
        if (reaches_him && abs(yaw_between(here->angles[1], heading)) < QUARTER_TURN) {
            rush_hits(character, &to_him);
            return;
        }
        shove(character, &way);
        process_sleep(1);
    }
}

static void start_effect(ref process, const struct object *body, int32_t b, int32_t c, int32_t d) {
    process_start_with(FIGHT_EFFECT_PROCESS, process, STACK_WORDS, ADDRESS(body), b, c, d);
}

void cue_push_back(struct object *body, int16_t frames) { start_effect(FUNCTION(push_process), body, 0, 16, frames); }
void cue_push_forward(struct object *body, int16_t frames) { start_effect(FUNCTION(push_process), body, 0, -16, frames); }
void cue_lunge(struct object *body, int16_t frames) { start_effect(FUNCTION(push_process), body, 0, -48, frames); }
void cue_charge(struct object *body, int16_t half_frames) { start_effect(FUNCTION(charge_process), body, 0, -128, half_frames); }
void cue_rush_player(struct object *body, int16_t frames) { start_effect(FUNCTION(rush_player_process), body, 0, 16, frames); }

/* ---- smoke and others ---------------------------------------------------------------------------------------------------- */

static int32_t somewhere_near(const int32_t *here, int32_t spread) {
    const int32_t by = spread - random_up_to(2 * spread);
    return *here + by;
}

CHECK_WITH(kombo_smoke_process, "g_kombo_smoke_on=1", "g_kombo_smoke=-1")
void kombo_smoke_process(void) {
    enum { FRAMES = 150, HEIGHT = 250 };
    const struct character *victim = AT(const struct character, the_player()->kombo_victim);
    for (int32_t left = FRAMES; g_kombo_smoke_on; left--) {
        for (int32_t i = 0; i < g_kombo_smoke + 1; i++) {
            const struct point *here = &object_of(victim)->place;
            const int32_t spread = 24 + 6 * i;
            struct point place;
            place.x = somewhere_near(&here->x, spread);
            place.y = somewhere_near(&here->y, spread) - HEIGHT;
            place.z = somewhere_near(&here->z, spread);
            smoke_puff_large(&place, 17 - random_up_to(10));
        }
        if (left < 0) g_kombo_smoke_on = 0;
        process_sleep(1);
    }
}

void cue_kombo_smoke(struct object *body, int16_t on) {
    g_kombo_smoke_on = on;
    if (on) start_effect(FUNCTION(kombo_smoke_process), body, 0, 16, on);
    else g_kombo_smoke = 0;
}

void cue_kombo_smoke_more(void) {
    enum { MOST = 3 };
    if (++g_kombo_smoke == MOST + 1) g_kombo_smoke = MOST;
}

void smoke_up_process(struct object *body, int32_t frames) {
    enum { HEIGHT = 160 };
    for (int32_t i = 0; i < frames; i++) {
        struct particle *puff = particle_new();
        puff->kind = PARTICLE_LARGE_SMOKE;
        puff->age = 1;
        puff->place = body->place;
        puff->place.y -= HEIGHT;
        puff->speed.x = random_both_ways(256);
        puff->speed.y = -128 - random_up_to(100);
        puff->speed.z = random_both_ways(256);
        struct vector *speed = (struct vector *)&puff->speed;
        VectorNormal(speed, speed);
        process_sleep(1);
    }
}

void cue_smoke_up(struct object *body, int16_t frames) { start_effect(FUNCTION(smoke_up_process), body, frames, 0, 0); }

void cue_drop_weapon(struct object *body) {
    enum { SURELY = 500 };
    character_may_lose_weapon(character_of(body), SURELY);
}

void camera_nears_process(int32_t frames) {
    enum { USUAL = 768, NEAR = 640 };
    for (; frames > 0; frames--) {
        g_camera_distance = NEAR;                       /* Others may set it as well. */
        process_sleep(1);
    }
    g_camera_distance = USUAL;
}

void cue_camera_nears(struct object *body, int16_t frames) {
    (void)body;
    process_start_with(CAMERA_NEARS_PROCESS, FUNCTION(camera_nears_process), SMALL_STACK_WORDS, frames, 0, 0, 0);
}

/* ---- fire ---------------------------------------------------------------------------------------------------------------- */

void character_catches_fire(struct character *character) {
    enum { SOUND_CATCHES_FIRE = 231 };
    if (!character->fire) play_sound(SOUND_CATCHES_FIRE, &object_of(character)->place);
    if (!character->fire || character->fire == FIRE_BURNS || character->fire == FIRE_GOES_OUT) {
        character->fire = FIRE_CATCHES;
        character->fire_frames = 0;
    }
    character->flags2 |= FLAG2_BURNS;
    if (character->health > 0 && !character->spared) {
        character->spared = 1;
        character->flags2 |= FLAG2_CAUGHT_FIRE;
    }
}

/* Once it burns the count begins at 50. It goes up to 80 where he stands or walks, but down to 0 as long as he runs or falls: so
 * that does not put the fire out sooner, but later. */
static void burn(struct character *character) {
    enum { DAMAGE = 20, FRAMES_CATCHING = 9, FROM = 50, TO = 80, FRAMES_GOING_OUT = 7, SOUND_BURNING = 185 };
    if (character->health > DAMAGE) {
        character->health -= DAMAGE;
    } else {
        character->death = DEATH_BURNING;
        character->health = 0;
    }
    switch (character->fire) {
    case FIRE_CATCHES:
        if (++character->fire_frames < FRAMES_CATCHING) break;
        character->fire = FIRE_BURNS;
        character->fire_frames = FROM;
        break;
    case FIRE_BURNS:
        if (character->mode == MODE_AIR || (character->mode == MODE_GROUND && character->state == STATE_RUNS)) {
            character->fire_frames--;
        } else {
            if (character->fire_frames < FROM) character->fire_frames = FROM;
            character->fire_frames++;
        }
        if (character->fire_frames > 0 && character->fire_frames < TO) break;
        character->fire = FIRE_GOES_OUT;
        character->fire_frames = 0;
        break;
    case FIRE_GOES_OUT:
        if (++character->fire_frames < FRAMES_GOING_OUT) break;
        stop_sound(SOUND_BURNING);
        character->fire = 0;
        break;
    }
}

/* Flames come out of some of his limbs, each by chance in one of so many frames. */
static void put_flames(struct character *character) {
    struct object *body = object_of(character);
    const int lies_there = character->fire >= FIRE_CONSUMES;
    const int16_t *limbs = lies_there ? g_limbs_that_are_consumed : g_limbs_that_burn;
    int32_t one_in = 4;
    if (character->fire == FIRE_CATCHES) {
        limbs = g_limbs_that_catch_fire;
        one_in = character->fire_frames < 6 ? 1 : 2;
    } else if (character->fire == FIRE_GOES_OUT) {
        one_in += character->fire_frames >> 2;
    }
    spots_forget(body);
    for (const int16_t *limb = limbs; *limb >= 0; limb++) limb_of(body, *limb)->spot_wanted = SPOT_IN_WORLD;
    spots_find(body);

    /* The flames read three halves, and the original hands them the first three of whole numbers. So they only go along with him
     * in x: what they take for the speed along z is the one at which he falls. */
    const int32_t x = lies_there ? 0 : body->speed.x >> 12, y = lies_there ? 0 : body->speed.y >> 12;
    const struct short_vector speed = {x, x >> 16, y, 0};
    for (const int16_t *limb = limbs; *limb >= 0; limb++) {
        if (random_below(one_in)) continue;
        if (lies_there) flame_on_body(&limb_of(body, *limb)->spot_found, &speed);
        else flame_left_behind(&limb_of(body, *limb)->spot_found, &speed);
    }
}

CHECK_WITH(character_burns, "character->fire=2", "character->mode=2")
CHECK_WITH(character_burns, "character->fire=2", "character->mode=1", "character->state=1", "character->fire_frames=20")
void character_burns(struct character *character) {
    if (character->mode == 4 || character->mode == 5) character->fire = 0;      /* in water, perhaps: nothing sets these modes */
    if (character->fire) burn(character);
    if (character->fire) put_flames(character);
    else character->flags2 &= ~FLAG2_BURNS;
}

/* ---- broken bones -------------------------------------------------------------------------------------------------------- */

/* Where a limb begins is so many times nearer to what it hangs on. */
static void shorten(struct object *body, int32_t limb, int32_t times) {
    for (int i = 0; i < 3; i++) limb_of(body, limb)->place[i] /= times;
}

static void put_at_joint(struct object *body, int32_t limb) {
    memset(limb_of(body, limb)->place, 0, sizeof limb_of(body, limb)->place);
}

/* With shorter legs the body stands lower. */
static void shorten_legs(struct object *body, int32_t left, int32_t right) {
    const int32_t length = limb_of(body, left)->place[1];
    shorten(body, left, 2);
    body->lowered += length - limb_of(body, left)->place[1];
    shorten(body, right, 2);
}

void body_crush(struct object *body, uint32_t unused, uint32_t what) {
    (void)unused;
    switch (what) {
    case CRUSH_HEAD: shorten(body, LIMB_HEAD, 2); break;
    case CRUSH_CHEST: shorten(body, LIMB_CHEST, 2); break;
    case CRUSH_WAIST: shorten(body, LIMB_WAIST, 2); break;
    case CRUSH_THIGHS: shorten_legs(body, LIMB_LEFT_THIGH, LIMB_RIGHT_THIGH); break;
    case CRUSH_SHINS: shorten_legs(body, LIMB_LEFT_CALF, LIMB_RIGHT_CALF); break;
    case CRUSH_FEET: shorten_legs(body, LIMB_LEFT_FOOT, LIMB_RIGHT_FOOT); break;
    case CRUSH_LEFT_ARM:
        shorten(body, LIMB_LEFT_FIST, 80);
        shorten(body, LIMB_LEFT_FOREARM, 80);
        shorten(body, LIMB_LEFT_ARM, 80);
        break;
    case CRUSH_RIGHT_ARM:
        put_at_joint(body, LIMB_RIGHT_FIST);
        put_at_joint(body, LIMB_RIGHT_FOREARM);
        put_at_joint(body, LIMB_RIGHT_ARM);
        break;
    case CRUSH_NECK: put_at_joint(body, LIMB_HEAD); break;
    }
}

void body_take_usual_build(struct object *body) {
    enum { FIRST_MODEL = 0 };
    if (!body->character) return;
    body_take_build(numbered_model(FIRST_MODEL), body);
    body->lowered = g_model_files[FIRST_MODEL].lowered;
}
