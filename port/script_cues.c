/* Cues: what the scripts of the characters' animations call at the right moment, and the special moves.
 *
 * Most cues are for the animation of the whole body: on another track, or for an object that is no character, they do nothing.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "script_cues.h"

#include "attacks_and_deaths.h"
#include "behaviors.h"
#include "blows.h"
#include "character_movement.h"
#include "controllers.h"
#include "footing.h"
#include "game_sounds.h"
#include "lengths_and_blends.h"
#include "process.h"
#include "shooting.h"
#include "walls_and_floors.h"

/* The character that a cue is for; NULL if there is nothing to do */
static struct character *cued(const struct object *object, int32_t track) {
    return track == TRACK_BODY ? AT(struct character, object->character) : NULL;
}

static void script_replace(struct animation_track *track, const int16_t *script) {
    track->at = track->script = ADDRESS(script);
}

int32_t scripts_men_count(void) { return ANIMATION_COUNT; }
int32_t scripts_women_count(void) { return ANIMATION_COUNT; }

/* ---- what the character may do ---------------------------------------------------------------------------------------- */

void cue_busy(struct object *object, int32_t unused, int32_t track) {
    struct character *character = cued(object, track);
    if (character) character->flags &= ~FLAG_CAN_ACT;
}

void cue_ready(struct object *object, int32_t unused, int32_t track) {
    struct character *character = cued(object, track);
    if (character) character->flags |= FLAG_CAN_ACT;
}

void cue_target_ready(struct object *object, int32_t unused, int32_t track) {
    struct character *character = cued(object, track);
    if (!character || !character->target) return;
    AT(struct character, AT(struct object, character->target)->character)->flags |= FLAG_CAN_ACT;
}

void cue_ready_unless_pushed(struct object *object, int16_t unused, int32_t track) {
    if (!process_find(PUSH_APART_PROCESS)) cue_ready(object, unused, track);
}

void cue_done(struct object *object, int32_t unused, int32_t track) {
    struct character *character = cued(object, track);
    if (!character) return;
    if (character->mode == MODE_GROUND) character->state = STATE_STANDS;
    character->flags |= FLAG_CAN_ACT;
}

void cue_stand(struct object *object, int32_t unused, int32_t track) {
    if (track != TRACK_BODY) return;
    struct character *character = AT(struct character, object->character);
    character->mode = MODE_GROUND;
    character->state = STATE_STANDS;
}

void cue_stand_still(struct object *object, int32_t unused, int32_t track) {
    struct character *character = cued(object, track);
    if (!character || character->mode != MODE_GROUND) return;
    character->state = STATE_STANDS;
    character->way = character->side = 0;
}

/* An animation that the character has already does not start again. After this any one does, since none has this number. */
void cue_forget_animation(struct object *object, int32_t unused, int32_t track) {
    enum { ANIMATION_FORGOTTEN = 16 };
    struct character *character = cued(object, track);
    if (character) character->animations[TRACK_BODY] = ANIMATION_FORGOTTEN;
}

void cue_nothing(void) {}
void cue_nothing_more(void) {}

void cue_mode(struct object *object, int16_t mode, int32_t track) {
    struct character *character = cued(object, track);
    if (character) character->mode = mode;
}

void cue_state(struct object *object, int16_t state, int32_t track) {
    struct character *character = cued(object, track);
    if (character) character->state = state;
}

void cue_state_too(struct object *object, int16_t state, int32_t track) { cue_state(object, state, track); }

/* ---- flags ------------------------------------------------------------------------------------------------------------ */

void cue_flags_set(struct object *object, int16_t flags, int32_t track) {
    struct character *character = cued(object, track);
    if (character) character->flags |= flags;
}

void cue_high_flags_set(struct object *object, int32_t flags, int32_t track) {
    struct character *character = cued(object, track);
    if (character) character->flags |= flags << 16;
}

void cue_flags_clear(struct object *object, int16_t flags, int32_t track) {
    struct character *character = cued(object, track);
    if (character) character->flags &= ~flags;
}

void cue_high_flags_clear(struct object *object, int32_t flags, int32_t track) {
    struct character *character = cued(object, track);
    if (character) character->flags &= ~(flags << 16);
}

void cue_flags2_set(struct object *object, int16_t flags, int32_t track) {
    struct character *character = cued(object, track);
    if (character) character->flags2 |= flags;
}

void cue_flags2_clear(struct object *object, int16_t flags, int32_t track) {
    struct character *character = cued(object, track);
    if (character) character->flags2 &= ~flags;
}

void cue_high_flags2_set(struct object *object, int32_t flags, int32_t track) {
    struct character *character = cued(object, track);
    if (character) character->flags2 |= flags << 16;
}

void cue_high_flags2_clear(struct object *object, int32_t flags, int32_t track) {
    struct character *character = cued(object, track);
    if (character) character->flags2 &= ~(flags << 16);
}

/* From the script of the arm with the weapon */
void cue_arm_flags_set(struct object *object, int16_t flags) { cue_flags2_set(object, flags, TRACK_BODY); }
void cue_arm_flags_clear(struct object *object, int16_t flags) { cue_flags2_clear(object, flags, TRACK_BODY); }

/* ---- where it goes ---------------------------------------------------------------------------------------------------- */

void cue_sidestep_to(struct object *object, int16_t left, int32_t track) {
    if (!cued(object, track)) return;
    struct animation_track *body = &object->tracks[TRACK_BODY];
    int mirrored = body->flags & TRACK_MIRRORED;
    if (left == 0) script_replace(body, mirrored ? g_script_sidestep_right_mirrored : g_script_sidestep_right);
    if (left == 1) script_replace(body, mirrored ? g_script_sidestep_left_mirrored : g_script_sidestep_left);
}

/* Forwards as the object looks; below 0 backwards */
static void object_go(struct object *object, int32_t speed) {
    object->speed = (struct point){0, 0, speed};
    vector_turn_with_object(object, &object->speed);
}

void cue_stop(struct object *object, int32_t unused, int32_t track) {
    if (cued(object, track)) object->speed = (struct point){0, 0, 0};
}

void cue_creep(struct object *object, int16_t speed, int32_t track) {
    if (cued(object, track)) object_go(object, speed);
}

void cue_fly_back(struct object *object, int32_t unused, int32_t track) {
    if (cued(object, track)) object_go(object, -16 << 12);
}

int32_t player_in_passage(void) {
    if (g_level_number != LEVEL_WAREHOUSE) return 0;
    const struct point *place = &AT(struct object, AT(struct character, g_player)->object)->place;
    return place->x >= -2717 && place->x < -2184 && place->z >= -6852 && place->z < -6191 && place->y >= 0;
}

/* These two were to go ahead at `speed` and back at 8, but not in the passage. The original asks for player_in_passage without
 * calling it, and since there is such a function, nobody goes anywhere. */
void cue_dash(struct object *object, int16_t speed, int32_t track) {
    if (cued(object, track)) object_go(object, 0);
}

void cue_slide_back(struct object *object, int32_t unused, int32_t track) {
    if (cued(object, track)) object_go(object, 0);
}

/* What moves an object besides its motion. A motion that takes it along goes on from the new place. */
static void object_shift(struct object *object, int32_t x, int32_t y, int32_t z) {
    object->travel_place.x += x;
    object->travel_place.y += y;
    object->travel_place.z += z;
    object->place.x += x;
    object->place.y += y;
    object->place.z += z;
    object_place_to_fixed(object);
}

/* cue_rise, cue_sink and cue_step_ahead say in one number for how many frames, and how far in each. */
static int32_t frames_of(int32_t how) { return how & 15; }
static int32_t step_of(int32_t how) { return how >> 4 & 15; }

static void go_down(struct object *object, int32_t frames, int32_t step) {
    struct character *character = AT(struct character, object->character);
    for (; frames > 0; frames--) {
        object_shift(object, 0, step, 0);
        process_sleep(1);
        object = AT(struct object, character->object);
    }
    process_end();
}

void rise_process(struct object *object, int32_t how) { go_down(object, frames_of(how), -step_of(how)); }
void sink_process(struct object *object, int32_t how) { go_down(object, frames_of(how), step_of(how)); }

void step_ahead_process(struct object *object, int32_t how) {
    struct character *character = AT(struct character, object->character);
    for (int32_t frames = frames_of(how); frames > 0; frames--) {
        struct short_vector way = {0, 0, step_of(how), 0};
        short_vector_turn_with_object(object, &way);
        object_shift(object, way.x, 0, way.z);
        process_sleep(1);
        object = AT(struct object, character->object);
    }
    process_end();
}

void cue_rise(struct object *object, int16_t how, int32_t track) {
    if (track == TRACK_BODY) process_start_with(MOVED_BY_CUE_PROCESS, FUNCTION(rise_process), 124, ADDRESS(object), how, 0, 0);
}

void cue_sink(struct object *object, int16_t how, int32_t track) {
    if (track == TRACK_BODY) process_start_with(MOVED_BY_CUE_PROCESS, FUNCTION(sink_process), 124, ADDRESS(object), how, 0, 0);
}

void cue_step_ahead(struct object *object, int16_t how, int32_t track) {
    if (track == TRACK_BODY) process_start_with(MOVED_BY_CUE_PROCESS, FUNCTION(step_ahead_process), 124, ADDRESS(object), how, 0, 0);
}

/* It has pulled itself up. Where no floor is it goes on as if it stood there: it will fall. */
void cue_up_there(struct object *object, int16_t ahead, int32_t track) {
    struct character *character = cued(object, track);
    if (!character) return;
    struct vector place = {0, 30, ahead, 0};
    int32_t height;
    if (ledge_ahead(character, &place, &height)) return;
    object->place = (struct point){place.x, place.y, place.z};
    object_place_to_fixed(object);
    script_replace(&object->tracks[TRACK_BODY], g_script_over);
}

void cue_keep_hips(struct object *object, int32_t unused, int32_t track) {
    if (track != TRACK_BODY) return;
    const struct part *root = AT(struct part, object->limbs[LIMB_ROOT]);
    for (int i = 0; i < 3; i++) object->hips_place[i] = root->place[i];
}

/* ---- where it turns --------------------------------------------------------------------------------------------------- */

/* The shorter way from one direction to another: -2048 to 2047 */
static int32_t turn_between(int32_t from, int32_t to) {
    int32_t turn = (to - from) & 4095;
    return turn < 2048 ? turn : turn - 4096;
}

static void turn_at(struct object *object, struct character *character, int32_t speed) {
    object->turning[0] = object->turning[2] = 0;
    character->turning[0] = character->turning[2] = 0;
    object->turning[1] = character->turning[1] = speed;
}

void cue_turn_speed(struct object *object, int32_t speed, int32_t track) {
    struct character *character = cued(object, track);
    if (character) turn_at(object, character, speed);
}

void cue_turn_in(struct object *object, int16_t frames, int32_t track) {
    struct character *character = cued(object, track);
    if (character) turn_at(object, character, turn_between(object->angles[1], character->turns_to) / frames);
}

/* Turns a character to where its blow goes, by the same angle in each frame, as long as the animation of the blow goes on. */
void turn_to_target_process(struct object *object, int32_t animation) {
    struct character *character = AT(struct character, object->character);
    if (!character) process_end();
    int32_t heading = character->blow_heading, frames = character->blow_turn_frames;
    int32_t step = frames > 0 ? turn_between(object->angles[1], heading) / frames : 0;
    while (frames > 0) {
        if (character->animations[TRACK_BODY] != animation) return;
        if (--frames == 0) break;
        object->turning[1] = step;
        object->angles[1] = (object->angles[1] + step) & 4095;
        character->turns_to = object->angles[1];
        process_sleep(1);
    }
    object->turning[1] = 0;
    object->angles[1] = heading & 4095;
    process_end();
}

void cue_turn_to_target(struct object *object, int32_t unused, int32_t track) {
    struct character *character = object ? cued(object, track) : NULL;
    if (!character) return;
    process_start_with(TURN_PROCESS, FUNCTION(turn_to_target_process), 500, ADDRESS(object), character->animations[TRACK_BODY], 0, 0);
}

void cue_face_player(struct object *object, int16_t unused, int32_t track) {
    struct character *character = cued(object, track), *player = AT(struct character, g_player);
    if (!character) return;
    const struct point *there = character == player ? &player->aim : &AT(struct object, player->object)->place;
    character->blow_heading = yaw_toward(&AT(struct object, character->object)->place, there);
    character->blow_turn_frames = 5;
    cue_turn_to_target(object, unused, track);
}

/* ---- weapons, health and sounds --------------------------------------------------------------------------------------- */

void cue_change_weapon(struct object *object) {
    struct character *character = AT(struct character, object->character);
    weapon_show_in_hand(character);
    character->weapon_in_hand = character->weapon_wanted;
}

void cue_weapon_is_out(struct object *object) {
    struct character *character = AT(struct character, object->character);
    uint32_t guns = ADDRESS(character) == g_player ? FLAG2_SHORT_GUN | FLAG2_LONG_GUN : FLAG2_SHORT_GUN;
    if (character->flags2 & guns) character->flags2 &= ~FLAG2_HAND_RETURNS;
}

void cue_join_body(struct object *object, int32_t unused, int32_t track) {
    const struct character *character = AT(struct character, object->character);
    int fast = character && character->flags2 & FLAG2_ARM_BUSY;
    script_replace(&object->tracks[track], fast ? g_script_join_body_fast : g_script_join_body);
    object->tracks[track].last = -1;
}

void cue_shoot_in_special(struct object *object) {
    AT(struct character, object->character)->flags |= FLAG_HAS_SHOT;
    cue_shoot(object);
}

void cue_cry(struct object *object, int16_t sound, int32_t track) {
    enum { DEATH_CRY = 3 };
    const struct character *character = cued(object, track);
    if (!character) return;
    if (character->health <= 0) sound = DEATH_CRY;
    if (sound >= 0) play_voice(sound, object->voice, &object->place);
}

void cue_ledge_sound(struct object *object, int32_t unused, int32_t track) {
    const struct character *character = cued(object, track);
    if (!character) return;
    const struct point *place = &object->place;
    if (place->x >= -11263 && place->x < -7936 && place->z >= -255 && place->z < 1280)
        play_sound(83, &AT(struct object, character->object)->place);
}

void cue_rumble(void) { vibration_for_character(AT(struct character, g_player), 13); }

enum { HEALTH_PORTION = 24 };

void cue_lose_health(struct object *object, int16_t amount) {
    struct character *character = AT(struct character, object->character);
    if (character) character->health = character->health < amount * HEALTH_PORTION ? 0 : character->health - amount * HEALTH_PORTION;
    character_may_lose_weapon(character, 0);
}

void health_drain_process(struct object *object, int32_t frames) {
    if (!object || !object->character) process_end();
    for (; frames > 0; frames--) {
        struct character *character = AT(struct character, object->character);
        character->health = character->health <= HEALTH_PORTION ? 0 : character->health - HEALTH_PORTION;
        process_sleep(1);
    }
}

/* ---- special moves ---------------------------------------------------------------------------------------------------- */

void special_start(struct character *character, int32_t special) {
    if (character->mode != MODE_GROUND) return;
    character->special = special;
    character->state = STATE_SPECIAL;
}

void cue_special_over(struct object *object) {
    g_known_of_player.blow_over = 0;
    AT(struct character, object->character)->state = STATE_STANDS;
}

int32_t move_special(struct character *character, struct move *move) {
    uint16_t special = character->special;
    if (special == SPECIAL_LOW_KICK) {
        move->animation = -2;
        move_low_kick(character, move);
    } else {
        move->animation = special < SPECIALS ? g_special_animations[special] : ANIMATION_FIRST_SPECIAL;
    }
    return 1;
}

/* Some special moves take a character along. This asks at two places on the way whether it can stand there. */
int32_t special_has_room(const struct character *character, int32_t special) {
    static const struct { int16_t x, z; } ways[SPECIALS][2] = {
        [0] = {{-196, 40}, {-358, 57}}, [1] = {{140, 0}, {286, 0}}, [2] = {{-196, 40}, {-338, 47}}, [3] = {{140, 0}, {257, 0}},
        [5] = {{0, 130}, {0, 265}}, [6] = {{0, 78}, {0, 150}}, [27] = {{0, 130}, {0, 265}}
    };
    if (!ways[special][0].x && !ways[special][0].z) return 1;
    const struct object *object = AT(struct object, character->object);
    for (int i = 0; i < 2; i++) {
        struct point place = {ways[special][i].x, 0, ways[special][i].z};
        int32_t height;
        vector_turn(object->angles[1], &place);
        place.x += object->place.x;
        place.y += object->place.y;
        place.z += object->place.z;
        if (!spot_free(&place, &object->place, object->radius, &height)) return 0;
    }
    return 1;
}
