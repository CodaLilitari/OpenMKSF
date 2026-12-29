/* What the bosses fight with besides their hands and feet: flames, dynamite, a blade that flies, gravel and an earthquake.
 * And a cigarette, which falls as the dynamite does.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "boss_weapons.h"

#include <stdlib.h>

#include "bearings.h"
#include "blood_and_debris.h"
#include "blows.h"
#include "controllers.h"
#include "fight_streaks.h"
#include "follow_camera.h"
#include "game_sounds.h"
#include "lengths_and_blends.h"
#include "limb_places.h"
#include "objects.h"
#include "particles.h"
#include "process.h"
#include "shooting.h"
#include "walls_and_floors.h"

/* ---- places on limbs -------------------------------------------------------------------------------------------------- */

static struct part *limb_of(const struct object *object, int32_t limb) { return AT(struct part, object->limbs[limb]); }

/* Where a limb is in the world */
static const struct point *limb_find(struct object *object, int32_t limb) {
    limbs_locate(object, 1, limb, -1);
    return &limb_of(object, limb)->spot_found;
}

/* Where a point on it is, as seen from there. Others that somebody has asked for are found as well. */
static const struct point *spot_find(struct object *object, int32_t limb, const int16_t spot[3]) {
    struct part *part = limb_of(object, limb);
    part->spot_wanted = SPOT_IN_WORLD;
    memcpy(part->spot, spot, sizeof part->spot);
    spots_find(object);
    return &part->spot_found;
}

static const struct point *spot_find_alone(struct object *object, int32_t limb, const int16_t spot[3]) {
    spots_forget(object);
    return spot_find(object, limb, spot);
}

static struct short_vector way_between(const struct point *from, const struct point *to) {
    return (struct short_vector){to->x - from->x, to->y - from->y, to->z - from->z, 0};
}

/* An effect that goes on as long as the script that calls for it */
static void effect_begin(struct object *object, ref process) {
    process_start_with(BOSS_EFFECT_PROCESS, process, 500, ADDRESS(object), object->tracks[TRACK_BODY].script, 0, 0);
}

static int goes_on(const struct object *object, ref script) { return object->tracks[TRACK_BODY].script == script; }

/* ---- No Face: flames -------------------------------------------------------------------------------------------------- */

static int can_throw_flames(const struct object *object, ref script) {
    const struct character *character = character_of(object);
    return goes_on(object, script) && character && character->health > 0 && !character->down;
}

static void throw_flames(struct object *object, ref script, int at_player) {
    enum { FRAMES = 75, IN_A_FRAME = 2 };
    the_player()->spared = 0;
    play_sound(FLAMES_SOUND, NULL);
    for (int32_t frame = 0; frame < FRAMES; frame++) {
        if (at_player) character_turn(character_of(object), yaw_toward(&object->place, &object_of(the_player())->place));
        if (!can_throw_flames(object, script)) {
            stop_sound(FLAMES_SOUND);
            process_end();
        }
        for (int i = 0; i < IN_A_FRAME; i++) {
            const struct point end = *spot_find_alone(object, LIMB_RIGHT_FIST, g_flame_spots[0]);
            const struct short_vector way = way_between(spot_find_alone(object, LIMB_RIGHT_FIST, g_flame_spots[1]), &end);
            flame_throw(&end, &way);
        }
        process_sleep(1);
    }
}

void flames_aimed_process(struct object *object, ref script) { throw_flames(object, script, 1); }
void flames_process(struct object *object, ref script) { throw_flames(object, script, 0); }
void cue_flames_aimed(struct object *object) { effect_begin(object, FUNCTION(flames_aimed_process)); }
void cue_flames(struct object *object) { effect_begin(object, FUNCTION(flames_process)); }
void cue_flames_end(void) { stop_sound(FLAMES_SOUND); }

/* ---- things that are thrown ------------------------------------------------------------------------------------------- */

static void thing_begin(struct object *object, ref process) {
    process_start_with(THROWN_THING_PROCESS, process, 500, object->character, 0, 0, 0);
}

/* An item in the left hand that the player cannot take */
static struct object *thing_in_hand(struct character *thrower, int32_t item) {
    const struct point hand = *limb_find(object_of(thrower), LIMB_LEFT_FIST);
    struct object *thing = item_place(item, 0, hand.x, hand.y, hand.z);
    if (thing) ((struct item_object *)thing)->flags &= ~LYING_CAN_BE_TAKEN;
    return thing;
}

static void companion_free(struct object *thing) {
    struct item_object *item = (struct item_object *)thing;
    if (!item->companion) return;
    object_free(AT(struct object, item->companion));
    item->companion = 0;
}

/* One frame of its flight. It answers whether there was a wall in the way: then it is where it met that. */
static int thing_flies(struct object *thing, const struct short_vector *speed, struct vector *there) {
    const struct point from = thing->place;
    *there = (struct vector){from.x + speed->x, from.y + speed->y, from.z + speed->z, 0};
    return flight_meets(there, &from, (struct vector *)&thing->place, 0) & 1;
}

/* It falls faster and faster until it lies at the height `ground`, and smokes. From a wall it comes back at half the speed. */
static void thing_falls(struct object *thing, struct short_vector speed, int32_t ground, int32_t smoke) {
    for (int hit = 0;; process_sleep(1)) {
        const struct point from = thing->place;
        struct vector there;
        int hit_before = hit;
        hit = thing_flies(thing, &speed, &there);
        if (hit && !hit_before) {
            if (abs(speed.x) > abs(speed.z)) speed.x = -speed.x / 2;
            else speed.z = -speed.z / 2;
            thing->place.x = from.x + (thing->place.x - from.x) / 2;
            thing->place.z = from.z + (thing->place.z - from.z) / 2;
        }
        thing->place.y += speed.y;
        if (thing->place.y > ground) break;
        speed.y += 2;
        smoke_puff(&thing->place, smoke);
    }
    thing->place.y = ground;
}

/* What hurts others is always a shot. */
static struct shot shot_with(const struct object *thing, const struct character *by, int32_t ammunition) {
    struct shot shot = {0};
    shot.place = (struct vector){thing->place.x, thing->place.y, thing->place.z, 0};
    shot.object = ADDRESS(thing);
    shot.by = ADDRESS(by);
    shot.ammunition = ammunition;
    shot.frames = 1;
    return shot;
}

void cue_throw_dynamite(struct object *object) { thing_begin(object, FUNCTION(dynamite_process)); }

void dynamite_process(struct character *thrower) {
    enum { SPEED = 50, UPWARDS = -10, SOUND_OF_THROW = 204 };
    int32_t ground = object_of(thrower)->place.y - 75;
    struct object *dynamite = thing_in_hand(thrower, ITEM_DYNAMITE);
    if (!dynamite) return;
    const struct point *from = &object_of(thrower)->place;
    const struct point *target = &object_of(character_of(AT(struct object, thrower->target)))->place;
    const struct short_vector way = {target->x - from->x, 0, target->z - from->z, 0};
    struct short_vector speed = {0};
    short_vector_set_length(&way, SPEED, &speed);
    speed.y = UPWARDS;
    play_sound(SOUND_OF_THROW, &dynamite->place);
    thing_falls(dynamite, speed, ground, 12);
    process_sleep(30);
    explosion_start(&dynamite->place, PARTICLE_EXPLOSION);
    const struct shot shot = shot_with(dynamite, thrower, AMMUNITION_SHELLS);
    blast_hurts_all(&shot);
    companion_free(dynamite);
    object_free(dynamite);
}

/* ---- Kano's blade ----------------------------------------------------------------------------------------------------- */

void cue_throw_three_blade(struct object *object) { thing_begin(object, FUNCTION(three_blade_process)); }

/* The direction from the blade to its target, with 4096 for 1. The result is the distance, squared. */
static int32_t blade_aims(const struct object *blade, const struct character *target, struct short_vector *way) {
    *way = way_between(&blade->place, &object_of(target)->place);
    way->y = 0;
    return VectorNormalSS(way, way);
}

static struct short_vector blade_speed(const struct short_vector *way) {
    return (struct short_vector){way->x * 7 >> 10, 0, way->z * 7 >> 10, 0};
}

/* It follows its target, but only as long as that does not get too far to the side. If the game is hard, walls throw it back
 * at him. */
void three_blade_process(struct character *thrower) {
    enum { FRAMES = 120, TURNING = 384, NEAR = 64, NEARLY_AHEAD = 4000, SOUND_OF_THROW = 216, SOUND_OF_HIT = 220 };
    struct object *blade = thing_in_hand(thrower, ITEM_KANOS_BLADE);
    if (!blade) return;
    blade->turning[1] = TURNING;
    const struct character *target = character_of(AT(struct object, thrower->target));
    struct short_vector way, flies;
    blade_aims(blade, target, &way);
    flies = way;
    play_sound(SOUND_OF_THROW, &object_of(target)->place);

    int is_there = 0;
    for (int32_t frame = 0; frame < FRAMES; frame++) {
        if (frame % 2) blade_glint_start(ADDRESS(&blade->place), blade->angles[1], 64, 8);
        is_there = blade_aims(blade, target, &way) < NEAR * NEAR;
        if (!target->down && (way.x * flies.x + way.z * flies.z) >> 12 > NEARLY_AHEAD) flies = way;
        if (is_there && !target->down) break;
        const struct short_vector speed = blade_speed(&flies);
        struct vector there;
        if (thing_flies(blade, &speed, &there)) {
            if (g_difficulty < DIFFICULTY_HARD) break;
            blade->place = (struct point){there.x - speed.x, there.y - speed.y, there.z - speed.z};
            blade_aims(blade, target, &flies);
        }
        process_sleep(1);
    }
    if (is_there && !target->down) {
        play_sound(SOUND_OF_HIT, &object_of(target)->place);
        blood_cloud(&object_of(target)->place);
        const struct shot shot = shot_with(blade, thrower, AMMUNITION_ROCKETS);
        blast_hurts_player(&shot);
        companion_free(blade);
        process_sleep(10);
    }
    object_free(blade);
}

/* ---- Tremor ----------------------------------------------------------------------------------------------------------- */

void cue_dust_at_hand(struct object *object, int16_t hand) {
    smoke_puff(limb_find(object, hand == 2 ? LIMB_LEFT_FIST : LIMB_RIGHT_FIST), 24);
}

void cue_dust_at_hips(struct object *object) { smoke_puff(limb_find(object, LIMB_PELVIS), 12); }

/* From where the left hand was when somebody asked for it last: cue_dust_at_hand comes before. */
void cue_throw_gravel(struct object *object) {
    enum { SPEED = 80 };
    const struct point *hand = &limb_of(object, LIMB_LEFT_FIST)->spot_found, *player = &object_of(the_player())->place;
    int32_t distance = distance_roughly(hand, player);
    struct point way = {player->x - hand->x, 0, player->z - hand->z};
    if (distance) {
        way.x = way.x * SPEED / distance;
        way.z = way.z * SPEED / distance;
    }
    fireballs_throw(hand, &way);
}

void cue_quake(struct object *object) {
    camera_shake(3, 1);
    const struct point fist = *limb_find(object, LIMB_RIGHT_FIST);
    vibration_for_character(NULL, 11);                  /* The original forgets for whom: nothing shakes. */
    ground_smash_dust(&fist);
    const struct short_vector nowhere = {0};            /* and to say in which direction the blow goes */
    blow_lands(object, object_of(the_player()), LIMB_PELVIS, &nowhere, BLOW_QUAKE, 0);
}

/* ---- Tasia ------------------------------------------------------------------------------------------------------------ */

enum { SWORD_FRAMES = 30, SPOTS_IN_A_FRAME = 2 };

void cue_left_sword_trail(struct object *object) { effect_begin(object, FUNCTION(left_sword_trail_process)); }
void cue_right_sword_sparks(struct object *object) { effect_begin(object, FUNCTION(right_sword_sparks_process)); }

CHECK_WITH(left_sword_trail_process, "script=object->tracks[0].script")
void left_sword_trail_process(struct object *object, ref script) {
    for (int32_t frame = 0; frame < SWORD_FRAMES; frame++) {
        if (!goes_on(object, script)) process_end();
        for (int i = 0; i < SPOTS_IN_A_FRAME; i++) {
            const struct point place = *spot_find_alone(object, LIMB_LEFT_THING, g_sword_spots[0]);
            flash_put(&place, PARTICLE_FLASH);
        }
        process_sleep(1);
    }
}

/* From somewhere along the blade */
void right_sword_sparks_process(struct object *object, ref script) {
    enum { LENGTH = 50, UPWARDS = -50 };
    for (int32_t frame = 0; frame < SWORD_FRAMES; frame++) {
        if (!goes_on(object, script)) process_end();
        for (int i = 0; i < SPOTS_IN_A_FRAME; i++) {
            struct part *sword = limb_of(object, LIMB_RIGHT_THING);
            spots_forget(object);
            sword->spot_wanted = SPOT_IN_WORLD;
            sword->spot[0] = g_sword_spots[0][0];
            int32_t along = random_below(LENGTH);
            sword->spot[1] = g_sword_spots[0][1] + along;
            sword->spot[2] = g_sword_spots[0][2];
            spots_find(object);
            const struct point place = sword->spot_found;
            struct short_vector way = way_between(&place, &object_of(the_player())->place);
            way.y = UPWARDS;
            flame_throw_purple(&place, &way);
        }
        process_sleep(1);
    }
}

/* ---- a smoke ---------------------------------------------------------------------------------------------------------- */

void cue_smoke(struct object *object) { smoke_puff_growing(spot_find(object, LIMB_HEAD, (const int16_t *)&g_mouth_spot), 6); }
void cue_drop_cigarette(struct object *object) { thing_begin(object, FUNCTION(cigarette_process)); }

/* From the hand to the ground beside the foot, where it lies for a moment. It looks like a stick of dynamite. */
void cigarette_process(struct character *smoker) {
    struct object *body = object_of(smoker), *cigarette = thing_in_hand(smoker, ITEM_DYNAMITE);
    if (!cigarette) return;
    companion_free(cigarette);
    const struct point hand = limb_of(body, LIMB_LEFT_FIST)->spot_found;
    const struct point ground = *spot_find(body, LIMB_RIGHT_FOOT, (const int16_t *)&g_cigarette_drop);
    struct short_vector speed = way_between(&hand, &ground);
    speed.x /= g_cigarette_frames;
    speed.y = 0;
    speed.z /= g_cigarette_frames;
    thing_falls(cigarette, speed, ground.y, 3);
    process_sleep(15);
    companion_free(cigarette);
    object_free(cigarette);
}
