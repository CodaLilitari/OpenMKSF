/* Blows: whom they meet, what they do there, holds and throws. blows.h has more about how the scripts call all this.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "blows.h"

#include <stdlib.h>

#include "attacks_and_deaths.h"
#include "bearings.h"
#include "behaviors.h"
#include "blood_and_debris.h"
#include "body_effects.h"
#include "controllers.h"
#include "disc_streams.h"
#include "fight_streaks.h"
#include "follow_camera.h"
#include "footing.h"
#include "game_sounds.h"
#include "lengths_and_blends.h"
#include "limb_places.h"
#include "objects.h"
#include "particles.h"
#include "process.h"
#include "script_cues.h"
#include "shooting.h"

/* ---- limbs ------------------------------------------------------------------------------------------------------------ */

/* A body can lose limbs at any time. */
static struct part *limb_of(const struct object *object, int32_t limb) { return AT(struct part, object->limbs[limb]); }

/* Works out where some limbs are in the world. */
static void limbs_find(struct object *object, const int16_t *limbs, int32_t count) {
    spots_forget(object);
    for (int32_t i = 0; i < count; i++) {
        struct part *part = limb_of(object, limbs[i]);
        if (part) part->spot_wanted = SPOT_IN_WORLD;
    }
    spots_find(object);
}

/* The first one that any of them meets; the target comes before all others. `with` says which limb it was. */
static struct object *limbs_meet(struct object *object, const int16_t *limbs, int32_t count, int32_t *with) {
    const struct character *character = AT(struct character, object->character);
    for (*with = 0; *with < count; ++*with) {
        struct object *met = limb_strikes(object, -limbs[*with], AT(struct object, character->target));
        if (met) return met;
    }
    return NULL;
}

/* Where one has been found. The original does not ask if the limb is still there, and has some random place then. */
static const struct point *limb_spot(const struct object *object, int32_t limb) {
    static const struct point nowhere = {0, 0, 0};
    const struct part *part = limb_of(object, limb);
    return part ? &part->spot_found : &nowhere;
}

static struct short_vector way_between(const struct point *from, const struct point *to) {
    return (struct short_vector){to->x - from->x, to->y - from->y, to->z - from->z, 0};
}

static struct point sum_of(const struct point *a, const struct point *b) {
    return (struct point){a->x + b->x, a->y + b->y, a->z + b->z};
}

/* ---- a blow, from the script on --------------------------------------------------------------------------------------- */

void cue_new_blow(struct object *object, int32_t unused, int32_t track) {
    struct character *character = cued(object, track);
    if (!character) return;
    character->flags2 &= ~FLAG2_STRUCK;
    memset(character->struck, 0, sizeof character->struck);
    character->late_victim = 0;
}

void cue_blow_kind(struct object *object, int32_t blow) { AT(struct character, object->character)->blow = blow; }

static void blow_begin(struct object *object, int32_t when, int32_t track, int32_t limbs) {
    struct character *character = cued(object, track);
    if (!character) return;
    process_start_with(BLOW_PROCESS, FUNCTION(blow_process), 500, ADDRESS(object), when, character->animations[TRACK_BODY], limbs);
}

static void armed_blow_begin(struct object *object, int32_t when, int32_t track, int32_t limb) {
    struct character *character = cued(object, track);
    if (!character) return;
    process_start_with(ARMED_BLOW_PROCESS, FUNCTION(armed_blow_process), 500, ADDRESS(object), when,
                       character->animations[TRACK_BODY], limb);
}

void cue_blow_right_fist(struct object *object, int16_t when, int32_t track) { blow_begin(object, when, track, LIMB_RIGHT_FIST); }
void cue_blow_left_fist(struct object *object, int16_t when, int32_t track) { blow_begin(object, when, track, LIMB_LEFT_FIST); }

void cue_blow_right_foot(struct object *object, int16_t when, int32_t track) {
    blow_begin(object, when, track, LIMB_RIGHT_FOOT | LIMB_RIGHT_CALF << 8);
}

void cue_blow_left_foot(struct object *object, int16_t when, int32_t track) {
    blow_begin(object, when, track, LIMB_LEFT_FOOT | LIMB_LEFT_CALF << 8);
}

void cue_blow_armed_hand(struct object *object, int16_t when, int32_t track) {
    armed_blow_begin(object, when, track, LIMB_RIGHT_FIST);
}

void cue_blow_right_sword(struct object *object, int16_t when, int32_t track) {
    armed_blow_begin(object, when, track, LIMB_RIGHT_THING);
}

void cue_blow_left_sword(struct object *object, int16_t when, int32_t track) {
    armed_blow_begin(object, when, track, LIMB_LEFT_THING);
}

/* A blow that meets somebody else than its target goes on, and waits for that. If it misses the target, this one gets it. */
struct blow {
    struct object *object;
    struct character *character;
    int32_t first, last;                                /* the frames in which it can land, in sixteenths as track.frame */
    int32_t waits, landed;
};

static struct blow blow_from(struct object *object, int32_t when) {
    return (struct blow){object, AT(struct character, object->character), when >> 4 & 0xFFF0, (when & 0xFF) << 4, 0, 0};
}

static int blow_can_land(const struct blow *blow) {
    int32_t frame = blow->object->tracks[TRACK_BODY].frame;
    return frame >= blow->first && frame <= blow->last;
}

/* The dead are left alone, and those that the computer plays leave each other alone. */
static int may_strike(const struct character *character, const struct object *met) {
    const struct character *other = AT(struct character, met->character);
    return other->health > 0 && (!(other->played_by & PLAYED_BY_COMPUTER) || character->played_by == PLAYED_BY_PLAYER);
}

static void blow_strikes(struct blow *blow, struct object *victim, int32_t limb, const struct point *limb_was) {
    struct character *character = blow->character;
    int is_target = !character->target || character->target == ADDRESS(victim);
    if (!is_target && !(character->blow & BLOW_MEETS_SEVERAL)) {
        blow->waits = 1;
        blow_waits(blow->object, victim, limb, limb_was);
        character->late_victim = ADDRESS(victim);
        return;
    }
    if (blow_meets_from(blow->object, victim, limb, limb_was)) blow->landed = 1;
    if (character->blow & BLOW_MEETS_SEVERAL) return;
    characters_push_apart(blow->object, victim, character->blows_at_target);
    process_end();
}

/* The one who has been met in place of the target gets it after all. */
static int32_t late_blow_lands(const struct blow *blow) {
    struct character *character = blow->character;
    return blow_meets_from(blow->object, AT(struct object, character->struck[0]), character->late_limb, &character->late_from);
}

static void push_from_first(const struct blow *blow) {
    const struct character *character = blow->character;
    characters_push_apart(blow->object, AT(struct object, character->struck[0]), character->blows_at_target);
}

static void blow_ends_without_limb(const struct blow *blow) {
    if (blow->waits && blow->character->late_victim) {
        late_blow_lands(blow);
        push_from_first(blow);
    }
    process_end();
}

/* With bare hands and feet */
void blow_process(struct object *object, int32_t when, int32_t animation, int32_t limbs) {
    struct blow blow = blow_from(object, when);
    struct character *character = blow.character;
    const int16_t striking[2] = {limbs & 0xFF, limbs >> 8};
    const int32_t count = limbs < 256 ? 1 : 2;
    struct point were[2];

    limbs_find(object, striking, count);
    for (int32_t i = 0; i < count; i++) were[i] = *limb_spot(object, striking[i]);
    process_sleep(1);
    while (character->animations[TRACK_BODY] == animation) {
        limbs_find(object, striking, count);
        if (character->flags2 & FLAG2_STRUCK) process_end();
        for (int32_t i = 0; i < count; i++)
            if (!limb_of(object, striking[i])) blow_ends_without_limb(&blow);

        if (blow_can_land(&blow)) {
            int32_t with;
            struct object *met = limbs_meet(object, striking, count, &with);
            if (met && may_strike(character, met)) blow_strikes(&blow, met, striking[with], &were[with]);
        }
        if (!(character->blow & BLOW_MEETS_SEVERAL) && character->struck[0] && --character->late_frames <= 0) {
            late_blow_lands(&blow);
            push_from_first(&blow);
            process_end();
        }

        for (int32_t i = 0; i < count; i++) were[i] = *limb_spot(object, striking[i]);
        if (ADDRESS(character) == g_player)
            for (int32_t i = 0; i < count; i++)
                if (blast_breaks(&were[i], 32, 0)) break;
        process_sleep(1);
    }
    if (character->flags2 & FLAG2_STRUCK) process_end();
    if (blow.waits && character->late_victim && late_blow_lands(&blow)) {
        blow.landed = 1;
        push_from_first(&blow);
    }
    if (!blow.landed) character->blows_at_target = 0;
    process_end();
}

/* ---- with something in the hand --------------------------------------------------------------------------------------- */

static int32_t weapon_spot_in(const struct character *character, int32_t limb) {
    if (limb == LIMB_RIGHT_FIST || limb == LIMB_RIGHT_THING) return character->right_weapon_spot;
    if (limb == LIMB_LEFT_FIST || limb == LIMB_LEFT_THING) return character->left_weapon_spot;
    return SPOT_OF_NOTHING;
}

static struct point weapon_find(struct object *object, int32_t limb, const struct weapon_spot *spot) {
    struct part *part = limb_of(object, limb);
    spots_forget(object);
    if (part) {
        part->spot_wanted = SPOT_IN_WORLD;
        memcpy(part->spot, spot->place, sizeof part->spot);
    }
    spots_find(object);
    return *limb_spot(object, limb);
}

/* Much like blow_process. But here the original forgets those whom a blow has met in place of its target: they never feel it. */
void armed_blow_process(struct object *object, int32_t when, int32_t animation, int32_t limb) {
    enum { MOST_FRAMES = 50, LIMBS_OF_THE_BODY = 16 };
    struct blow blow = blow_from(object, when);
    struct character *character = blow.character;
    const struct weapon_spot *spot = &g_weapon_spots[weapon_spot_in(character, limb)];
    const int16_t bare[1] = {limb};

    if (limb < LIMBS_OF_THE_BODY) {
        limbs_find(object, bare, 1);
    } else {
        struct point place = weapon_find(object, limb, spot);
        flash_put(&place, PARTICLE_FLASH);
    }
    struct point was = *limb_spot(object, limb);
    process_sleep(1);
    for (int32_t frames = 0; frames < MOST_FRAMES && character->animations[TRACK_BODY] == animation; frames++) {
        struct point place = weapon_find(object, limb, spot);
        if (character->flags2 & FLAG2_STRUCK) process_end();
        if (!limb_of(object, limb)) blow_ends_without_limb(&blow);
        if (blow_can_land(&blow)) {
            flash_put(&place, PARTICLE_FLASH);
            struct object *met = limb_strikes(object, -limb, AT(struct object, character->target));
            if (met) flash_put(&place, PARTICLE_FLASH);
            if (met && may_strike(character, met)) blow_strikes(&blow, met, limb, &was);
        }
        was = *limb_spot(object, limb);
        process_sleep(1);
    }
    process_end();
}

/* Tasia strikes with her swords where others strike with their fists, and who has a gun strikes with that. */
static void punch_armed(struct object *object, const int16_t *with_gun, const int16_t *with_swords) {
    const struct character *character = AT(struct character, object->character);
    struct animation_track *body = &object->tracks[TRACK_BODY];
    if (with_gun && character->flags2 & FLAG2_LONG_GUN) script_replace(body, with_gun);
    if (character->who == WHO_TASIA) script_replace(body, with_swords);
}

void cue_left_punch_armed(struct object *object) { punch_armed(object, g_script_left_punch_gun, g_script_left_punch_swords); }
void cue_right_punch_armed(struct object *object) { punch_armed(object, g_script_right_punch_gun, g_script_right_punch_swords); }
void cue_right_hook_armed(struct object *object) { punch_armed(object, NULL, g_script_left_punch_swords); }
void cue_left_hook_armed(struct object *object) { punch_armed(object, NULL, g_script_left_hook_swords); }

void cue_smash_ground(struct object *object, int16_t big) {
    struct character *character = AT(struct character, object->character);
    camera_shake(3, 1);
    limbs_locate(object, 1, LIMB_RIGHT_FIST, -1);
    struct point fist = *limb_spot(object, LIMB_RIGHT_FIST);
    vibration_for_character(character, 11);
    if (big) shock_wave_start(&fist);
    else ground_smash(&fist);
}

/* ---- where a blow lands ----------------------------------------------------------------------------------------------- */

void blow_waits(struct object *attacker, struct object *victim, int32_t limb, const struct point *limb_was) {
    struct character *character = AT(struct character, attacker->character);
    character->struck[0] = ADDRESS(victim);
    character->late_frames = 4;
    character->late_limb = limb;
    character->late_from = *limb_was;
}

int32_t blow_meets_from(struct object *attacker, struct object *victim, int32_t limb, const struct point *limb_was) {
    struct short_vector direction = way_between(limb_was, limb_spot(attacker, limb));
    return blow_meets(attacker, victim, limb, limb_was, &direction);
}

/* Notes whom the blow has hit, so that it does not hit him twice. */
int32_t blow_meets(struct object *attacker, struct object *victim, int32_t limb, const struct point *limb_was,
                   const struct short_vector *direction) {
    struct character *character = AT(struct character, attacker->character);
    int i = 0;
    while (character->struck[i]) i++;
    character->struck[i] = ADDRESS(victim);
    return blow_lands(attacker, victim, limb, direction, character->blow, 0);
}

/* Directions as somebody sees them: 0 is ahead. */
static int is_behind(int32_t direction) { return abs(direction) >= 1024; }

static const struct blow_effect *effect_of(int32_t blow, int32_t from) {
    const struct blow_effect *effect = g_blow_effects;
    for (;; effect++) {
        if (effect->blow >= 0 && effect->blow != blow) continue;
        if (effect->from_behind < 0 || effect->from_behind == is_behind(from + effect->behind_from)) return effect;
    }
}

/* What is there to hear, to see and to feel of it */
static void blow_rumbles(const struct blow_effect *effect, const struct object *victim) {
    if (effect->rumble) vibration_for_object(victim, abs(effect->rumble));
}

static void blow_bleeds(const struct blow_effect *effect, const struct object *attacker, int32_t limb,
                        const struct short_vector *direction) {
    if (effect->blood) blood_spray(limb_spot(attacker, limb), direction);
}

/* The last blow of some kombos crushes the legs or the body of whom it hits, or both. Bosses only bleed there. */
static void kombo_crushes(struct object *victim, int32_t kombo_step) {
    static const int16_t limbs[] = {
        LIMB_LEFT_FOOT, LIMB_RIGHT_FOOT, LIMB_LEFT_CALF, LIMB_RIGHT_CALF, LIMB_LEFT_THIGH, LIMB_RIGHT_THIGH,
        LIMB_WAIST, LIMB_PELVIS, LIMB_HEAD
    };
    enum { LEGS = 6, BODY = 3 };
    int is_boss = AT(struct character, victim->character)->who >= WHO_FIRST_BOSS;
    int legs = kombo_step == KOMBO_CRUSHES_LEGS, body = kombo_step == KOMBO_CRUSHES_BODY;
    if (kombo_step == KOMBO_CRUSHES_ALL) legs = body = is_boss;         /* nothing happens to the others */
    if (!legs && !body) return;
    if (is_boss) {
        const int16_t *first = legs ? limbs : limbs + LEGS;
        int32_t count = (legs ? LEGS : 0) + (body ? BODY : 0);
        limbs_find(victim, first, count);
        for (int32_t i = 0; i < count; i++) blood_cloud(limb_spot(victim, first[i]));
    } else if (legs) {
        for (int32_t what = CRUSH_FEET; what >= CRUSH_THIGHS; what--) body_crush(victim, 0, what);
    } else {
        for (int32_t what = CRUSH_WAIST; what >= CRUSH_HEAD; what--) body_crush(victim, 0, what);
    }
}

/* The victim's guard is up, and this kind of blow can be blocked. It still costs health. 0 if that was his last. */
static int blow_is_blocked(const struct blow_effect *effect, struct object *attacker, struct object *victim) {
    enum { SWEEPS = 5, SOUND_OF_BLOCK = 33 };
    struct character *striker = AT(struct character, attacker->character), *struck = AT(struct character, victim->character);
    process_start_once_with(PUSH_APART_PROCESS, FUNCTION(characters_push_apart_process), 500, ADDRESS(attacker), ADDRESS(victim),
                            0, 0);
    if (effect->sort == SWEEPS) blow_hurts(striker, struck, effect->damage, 100);
    else blow_hurts(striker, struck, -1, 5);
    if (struck->health <= 0) return 0;
    play_sound(SOUND_OF_BLOCK, &victim->place);
    vibration_for_object(victim, 7);
    struck->reaction = effect->blocked_reaction;
    return 1;
}

static void blow_is_felt(const struct blow_effect *effect, struct object *attacker, struct object *victim, int32_t limb,
                         const struct short_vector *direction, int32_t damage) {
    struct character *striker = AT(struct character, attacker->character), *struck = AT(struct character, victim->character);
    character_may_lose_weapon(struck, damage);
    blow_rumbles(effect, victim);
    if (effect->sound) {
        int is_woman = struck->who >= WHO_FIRST_WOMAN && struck->who <= WHO_LAST_WOMAN;
        if (is_woman) play_sound_of_mute(effect->sound, &victim->place);
        else play_sound(effect->sound, &victim->place);
    }
    struck->hit_direction = (struct point){direction->x, direction->y, direction->z};
    blow_bleeds(effect, attacker, limb, direction);
    if (striker->weapon_in_hand == WEAPON_NONE && struck->health > 0 && effect->blood)
        blood_burst_start(attacker, limb, limb, 2, 16, 3);
    if (struck->reaction < effect->reaction) struck->reaction = effect->reaction;
    g_blow_report.reaction = struck->reaction;
    blow_hurts(striker, struck, effect->damage, damage ? damage : 100);
    if (striker->played_by == PLAYED_BY_PLAYER) kombo_crushes(victim, striker->kombo_step);
}

int32_t blow_lands(struct object *attacker, struct object *victim, int32_t limb, const struct short_vector *direction, int32_t blow,
                   int32_t damage) {
    if (!victim) return 0;
    struct character *struck = AT(struct character, victim->character);
    if (struck->flags2 & FLAG2_UNTOUCHABLE) return 0;
    int32_t from = attacker ? yaw_between(victim->angles[1], yaw_toward(&victim->place, &attacker->place)) : 0;
    const struct blow_effect *effect = effect_of(blow, from);
    if (effect->blow == BLOW_FROM_KNEE) {               /* that is the end */
        blow_hurts(AT(struct character, attacker->character), struck, -1, 2000);
        return 1;
    }
    /* As long as somebody holds L1, whatever the player has put there, nothing makes him stagger. */
    if (ADDRESS(struck) == g_player && g_buttons & BUTTON_L1) {
        blow_hurts(AT(struct character, attacker->character), struck, effect->damage, damage);
        blow_rumbles(effect, victim);
        if (effect->sound) play_sound(effect->sound, &victim->place);
        blow_bleeds(effect, attacker, limb, direction);
        return 1;
    }

    g_blow_report.mode = struck->mode;
    if (struck->mode == MODE_HOLDS) g_blow_report.animation = struck->animations[TRACK_BODY];
    g_blow_report.from_behind = is_behind(from);
    g_blow_report.sort = effect->sort;
    struck->hit_turns = effect->turns;
    struck->hit_turns_by = effect->turns_by;
    int blocked = struck->flags & FLAG_BLOCKS && effect->blocked_reaction && blow_is_blocked(effect, attacker, victim);
    if (!blocked) blow_is_felt(effect, attacker, victim, limb, direction, damage);
    if (effect->rumble > 0) vibration_for_object(attacker, 5);
    return !blocked;
}

void cue_reaction_begins(struct object *object, int32_t unused, int32_t track) {
    struct character *character = cued(object, track);
    if (!character) return;
    object->tracks[TRACK_BODY].from_frame = character->reaction;
    character->reaction = 0;
}

void cue_reaction_over(struct object *object, int32_t unused, int32_t track) {
    struct character *character = cued(object, track);
    if (character && character->reaction == object->tracks[TRACK_BODY].from_frame) character->reaction = 0;
}

void characters_push_apart(struct object *object, struct object *other, int32_t blows_in_a_row) {
    if (blows_in_a_row < 3) return;
    process_start_once_with(PUSH_APART_PROCESS, FUNCTION(characters_push_apart_process), 500, ADDRESS(object), ADDRESS(other), 0, 0);
}

/* This was to keep the two 300 apart until one of them can act again, if the player is not in the passage. But the original asks
 * for player_in_passage without calling it, and since there is such a function, that is all. */
void characters_push_apart_process(struct object *object, struct object *other) { process_end(); }

/* ---- streaks of old --------------------------------------------------------------------------------------------------- */

void old_streak_start(struct object *object, int32_t fist, int32_t forearm, int32_t color, int32_t frames, int32_t unused) {
    process_start_with(FIGHT_EFFECT_PROCESS, FUNCTION(old_streak_process), 500, ADDRESS(object), fist + (forearm << 16), color,
                       frames + (unused << 16));
}

void cue_old_streak_right(struct object *object, int16_t frames, int32_t track) {
    if (cued(object, track)) old_streak_start(object, LIMB_RIGHT_FIST, LIMB_RIGHT_FOREARM, 1, frames, 3);
}

void cue_old_streak_left(struct object *object, int16_t frames, int32_t track) {
    if (cued(object, track)) old_streak_start(object, LIMB_LEFT_FIST, LIMB_LEFT_FOREARM, 1, frames, 3);
}

static void corner_set(struct short_vector *corner, const struct point *place) {
    corner->x = place->x;
    corner->y = place->y;
    corner->z = place->z;
}

void old_streak_process(struct object *object, int32_t limbs, int32_t color, int32_t frames) {
    enum { REMEMBERED = 8, SHOWN = 5 };
    static const uint8_t colors[4][3] = {{32, 32, 32}, {35, 27, 22}, {12, 22, 35}, {128, 0, 0}};
    int32_t fist = limbs & 0xFFFF, forearm = limbs >> 16;
    struct object *shown = object_new(FIGHT_EFFECT_BYTES);
    if (!shown) process_end();
    shown->id = EFFECT_OBJECT;
    shown->draw = shown->draws_as = FUNCTION(swing_streak_draw);
    if (color < 0 || color > 2) color = 0;
    if (AT(struct character, g_player)->kombo_ends) color = 3;
    memcpy(shown->color, colors[color], sizeof shown->color);
    object_add(shown);

    struct swing_streak *streak = (struct swing_streak *)shown;
    struct point outer[REMEMBERED], inner[REMEMBERED];
    for (int32_t time = 0; time < (frames & 0xFFFF); time++) {
        limbs_locate(object, 1, fist, forearm);
        outer[time % REMEMBERED] = *limb_spot(object, fist);
        inner[time % REMEMBERED] = *limb_spot(object, forearm);
        for (int32_t i = 0; i < SHOWN; i++) {
            int32_t then = time < i ? 0 : (time - i) % REMEMBERED;
            corner_set(&streak->outer[i], &outer[then]);
            corner_set(&streak->inner[i], &inner[then]);
        }
        process_sleep(1);
    }
    object_free(shown);
}

void cue_parry(struct object *object, int32_t unused, int32_t track) {
    struct animation_track *it = &object->tracks[track];
    if (it->script == ADDRESS(g_script_parry) || it->script == ADDRESS(g_script_after_parry)) return;
    script_replace(it, g_script_parry);
    it->frame = 0;
    it->next = 0;
    it->last = -1;
}

/* ---- catching, holding and throwing ----------------------------------------------------------------------------------- */

static int is_dead(const struct object *object) { return AT(struct character, object->character)->health <= 0; }

void cue_catch_with_legs(struct object *object, int32_t unused, int32_t track) {
    struct character *character = AT(struct character, object->character);
    if (character->flags2 & FLAG2_STRUCK) return;
    int32_t with;
    limbs_find(object, g_legs_that_catch, 4);
    struct object *held = limbs_meet(object, g_legs_that_catch, 4, &with);
    if (!held) character->flags &= ~FLAG_IS_HELD;
    if (!held || is_dead(held)) return;
    script_replace(&object->tracks[TRACK_BODY], g_script_legs_have_caught);
    character->target = ADDRESS(held);
    cue_target_reacts(object, REACTION_CAUGHT_BY_LEGS, track);
    hold_with_legs(object, 128, track);
}

void cue_catch_with_hand(struct object *object, int16_t first, int32_t track) {
    struct character *character = AT(struct character, object->character);
    if (character->flags2 & FLAG2_STRUCK) return;
    int32_t with;
    limbs_find(object, &g_hands_that_catch[first], 2);
    struct object *held = limbs_meet(object, &g_hands_that_catch[first], 2, &with);
    if (!held || is_dead(held)) return;
    script_replace(&object->tracks[TRACK_BODY], g_script_hand_has_caught);
    character->target = ADDRESS(held);
    body_take_usual_build(held);
    if (first == 0) {
        cue_target_reacts(object, REACTION_CAUGHT_BY_RIGHT_HAND, track);
        hold_with_right_hand(object, 192, track);
    } else {
        cue_target_reacts(object, REACTION_CAUGHT_BY_LEFT_HAND, track);
        hold_with_left_hand(object, 192, track);
    }
}

void cue_target_reacts(struct object *object, int32_t reaction, int32_t track) {
    struct character *character = cued(object, track);
    if (!character || !character->target) return;
    struct character *other = AT(struct character, AT(struct object, character->target)->character);
    other->reaction = reaction;
    other->hit_by = ADDRESS(character);
}

void cue_target_death(struct object *object, int32_t death, int32_t track) {
    struct character *character = cued(object, track);
    if (!character || !character->target) return;
    struct character *other = AT(struct character, AT(struct object, character->target)->character);
    if (!other) return;
    other->death = death;
    other->hit_by = ADDRESS(character);
}

void cue_over_if_missed(struct object *object, int32_t unused, int32_t track) {
    const struct character *character = cued(object, track);
    if (!character || character->late_victim) return;
    for (int i = 0; i < 7; i++)
        if (character->struck[i]) return;
    script_replace(&object->tracks[track], g_script_over);
}

void cue_over_unless_target_does(struct object *object, int16_t animation, int32_t track) {
    const struct character *character = cued(object, track);
    if (!character) return;
    const struct object *target = AT(struct object, character->target);
    const struct character *other = target ? AT(struct character, target->character) : NULL;
    if (other && other->animations[TRACK_BODY] == animation && other->hit_by == ADDRESS(character)) return;
    script_replace(&object->tracks[track], g_script_over);
}

void cue_over_unless_held_with(struct object *object, int16_t animation, int32_t track) {
    const struct character *character = cued(object, track);
    if (!character) return;
    const struct character *holder = AT(struct character, character->hit_by);
    if (holder && holder->object && holder->animations[TRACK_BODY] == animation) return;
    script_replace(&object->tracks[track], g_script_over);
}

/* It faces that way, and does not turn any further. */
static void face(struct object *object, struct character *character, int32_t heading) {
    memset(object->turning, 0, sizeof object->turning);
    memset(character->turning, 0, sizeof character->turning);
    object->angles[1] = character->angles[1] = heading;
    character->turns_to = character->angles[1];
}

void face_to_face_process(struct object *object, int32_t other_animation) {
    struct character *character = AT(struct character, object->character);
    struct object *other_object = AT(struct object, character->target);
    struct character *other = other_object ? AT(struct character, other_object->character) : NULL;
    int32_t animation = character->animations[TRACK_BODY];
    while (other && character->animations[TRACK_BODY] == animation && other->animations[TRACK_BODY] == other_animation) {
        face(object, character, yaw_toward(&object->place, &other_object->place));
        face(other_object, other, (object->angles[1] + 2048) & 4095);
        process_sleep(1);
    }
    process_end();
}

void cue_face_to_face(struct object *object, int16_t other_animation) {
    process_restart_with(FACE_TO_FACE_PROCESS, FUNCTION(face_to_face_process), 124, ADDRESS(object), other_animation, 0, 0);
}

static void hold_begin(struct object *object, int32_t distance, int32_t track, int32_t frames, int32_t own, int32_t other) {
    const struct character *character = cued(object, track);
    if (!character || !character->target) return;
    process_start_with(HOLD_PROCESS, FUNCTION(hold_face_to_face_process), 500, ADDRESS(object), character->target,
                       distance << 16 | frames, own << 16 | other);
}

void cue_throw_1(struct object *object, int32_t distance, int32_t track) {
    hold_begin(object, distance, track, 3, ANIMATION_THROWS_1, ANIMATION_THROWN_1);
}

void cue_throw_2(struct object *object, int32_t distance, int32_t track) {
    hold_begin(object, distance, track, 3, ANIMATION_THROWS_2, ANIMATION_THROWN_2);
}

void cue_throw_3(struct object *object, int32_t distance, int32_t track) {
    hold_begin(object, distance, track, 3, ANIMATION_THROWS_3, ANIMATION_THROWN_3);
}

void hold_with_legs(struct object *object, int32_t distance, int32_t track) {
    hold_begin(object, distance, track, 3, ANIMATION_LEGS_HOLD, ANIMATION_HELD_BY_LEGS);
}

void hold_with_left_hand(struct object *object, int32_t distance, int32_t track) {
    hold_begin(object, distance, track, 0, ANIMATION_LEFT_HAND_HOLDS, ANIMATION_HELD_BY_LEFT_HAND);
}

void hold_with_right_hand(struct object *object, int32_t distance, int32_t track) {
    hold_begin(object, distance, track, 4, ANIMATION_RIGHT_HAND_HOLDS, ANIMATION_HELD_BY_RIGHT_HAND);
}

void hold_from_behind_process(struct object *object, struct object *other, int32_t how, int32_t animations) {
    hold_while_both_move(object, other, how, animations, 0);
}

void hold_face_to_face_process(struct object *object, struct object *other, int32_t how, int32_t animations) {
    hold_while_both_move(object, other, how, animations, 2048);
}

void hold_at_angle_process(struct object *object, struct object *other, int32_t how, int32_t animations) {
    hold_while_both_move(object, other, how, animations, g_hold_angle);
}

static void hold_ends(struct object *object) {
    cue_done(object, 0, TRACK_BODY);
    object->tracks[TRACK_BODY].priority = 0;
    process_end();
}

void hold_while_both_move(struct object *object, struct object *other, int32_t how, int32_t animations, int32_t other_angle) {
    struct character *holder = AT(struct character, object->character), *held = AT(struct character, other->character);
    int32_t own_animation = animations >> 16, other_animation = animations & 0xFFFF;
    int32_t frames = how & 0xFFFF, angle = (how >> 24) * 8, distance = how >> 16;
    if (distance != -1) distance &= 0xFF;

    process_sleep(1);
    if (held->animations[TRACK_BODY] != other_animation) hold_ends(object);
    if (AT(struct character, g_player)->object == ADDRESS(object)) g_known_of_player.blow_landed = 1;
    for (int32_t i = 0; i < frames; i++) {
        hold_in_place(holder, held, distance, 160, 160, angle, other_angle);
        process_sleep(1);
    }
    hold_in_place(holder, held, distance, 255, 255, angle, other_angle);
    do {
        process_sleep(1);
    } while (holder->animations[TRACK_BODY] == own_animation && held->animations[TRACK_BODY] == other_animation);
    hold_ends(object);
}

static void turn_part_of_the_way(struct character *character, int32_t heading, int32_t part) {
    struct object *object = AT(struct object, character->object);
    object->angles[1] = character->angles[1] = blend_angles(object->angles[1], heading, part);
    character->turns_to = character->angles[1];
}

/* Where one of the two has to go for that distance: the one who is held, or, if there is no room for him, the holder. NULL if
 * neither can. */
static struct object *place_at_distance(const struct character *holder, const struct character *held, int32_t distance,
                                        int32_t pull, struct point *there) {
    struct object *object = AT(struct object, holder->object), *other = AT(struct object, held->object);
    struct point way = {other->place.x - object->place.x, 0, other->place.z - object->place.z};
    int32_t height;
    vector_set_length(&way, blend_numbers(vector_length(&way), distance, pull), &way);
    *there = sum_of(&object->place, &way);
    if (!spot_free(there, &other->place, other->radius, &height)) {
        const struct point back = {-way.x, -way.y, -way.z};
        *there = sum_of(&other->place, &back);
        if (!spot_free(there, &object->place, object->radius, &height)) return NULL;
        other = object;
    }
    there->y = height;
    return other;
}

static void turn_to_each_other(struct character *holder, struct character *held, int32_t turn, int32_t angle, int32_t other_angle) {
    int32_t heading = character_direction(holder, held) + angle;
    turn_part_of_the_way(holder, heading, turn);
    turn_part_of_the_way(held, heading + other_angle, turn);
}

void hold_in_place(struct character *holder, struct character *held, int32_t distance, int32_t turn, int32_t pull, int32_t angle,
                   int32_t other_angle) {
    turn_to_each_other(holder, held, turn, angle, other_angle);
    if (distance <= 0) return;
    struct point there;
    struct object *moved = place_at_distance(holder, held, distance, pull, &there);
    if (!moved) return;
    moved->place = there;
    object_place_to_fixed(moved);
}

void hold_in_place_and_push(struct character *holder, struct character *held, int32_t distance, int32_t turn, int32_t pull,
                            int32_t angle, int32_t other_angle) {
    turn_to_each_other(holder, held, turn, angle, other_angle);
    if (distance <= 0) return;
    struct point there;
    struct object *moved = place_at_distance(holder, held, distance, pull, &there);
    if (!moved) return;
    if (ADDRESS(moved) == held->object) {
        held->reaction = REACTION_PUSHED;
        process_sleep(1);
    }
    moved->place = there;
    object_place_to_fixed(moved);
}

/* ---- the one to whom it is done --------------------------------------------------------------------------------------- */

/* The holder's blow lands even if no other could. */
static void struck_by_holder(struct object *object, int32_t blow) {
    struct character *character = AT(struct character, object->character);
    if (!character->hit_by) return;
    const struct short_vector nowhere = {0};
    uint32_t untouchable = character->flags2 & FLAG2_UNTOUCHABLE;
    character->flags2 &= ~FLAG2_UNTOUCHABLE;
    blow_lands(AT(struct object, AT(struct character, character->hit_by)->object), object, LIMB_PELVIS, &nowhere, blow, 0);
    character->flags2 |= untouchable;
}

void cue_hit_by_holder(struct object *object, int16_t blow) {
    struck_by_holder(object, blow);
    AT(struct character, object->character)->frames_down = -8;
}

void cue_thrown_by_holder(struct object *object, int16_t blow) {
    struck_by_holder(object, blow);
    AT(struct character, object->character)->frames_down = -1;
}

/* A blow of the holder's to the side. The original notes its direction in him, not in the one who is hurt. */
static struct short_vector hurt_by_holder(struct character *character, struct character *holder) {
    struct short_vector way = {0, -12, 50, 0};
    short_vector_turn(AT(struct object, holder->object)->angles[1] - 400, &way);
    holder->hit_direction = (struct point){way.x, way.y, way.z};
    blow_hurts(holder, character, 2, 0);
    return way;
}

void cue_kicked_by_holder(struct object *object) {
    struct character *character = AT(struct character, object->character), *holder = AT(struct character, character->hit_by);
    if (!holder) return;
    struct short_vector way = hurt_by_holder(character, holder);
    vibration_for_character(holder, 5);
    vibration_for_character(character, 6);
    struct object *kicker = AT(struct object, holder->object);
    limbs_locate_as_process(kicker, 1, LIMB_RIGHT_FOOT, -1);
    blood_spray(limb_spot(kicker, LIMB_RIGHT_FOOT), &way);
}

void cue_shot_by_holder(struct object *object) {
    struct character *character = AT(struct character, object->character), *holder = AT(struct character, character->hit_by);
    if (!holder) return;
    hurt_by_holder(character, holder);
    vibration_for_character(holder, 10);
    vibration_for_character(character, 8);
    limbs_locate_as_process(object, 1, LIMB_PELVIS, -1);
    holder->aim = *limb_spot(object, LIMB_PELVIS);
    shot_draw_blood(holder);
    shot_draw_blood(holder);
    object->speed = (struct point){0, -8 << 12, 0};
}

void cue_thrown_up(struct object *object, int32_t unused, int32_t track) {
    struct character *character = cued(object, track);
    if (!character) return;
    character->thrown_from = object->place.y;
    character->mode = MODE_AIR;
    object->speed = (struct point){0, -44 << 12, -16 << 12};
    vector_turn_with_object(object, &object->speed);
}

void cue_blood_from_holder(struct object *object, uint16_t limbs) {
    const struct character *character = AT(struct character, object->character);
    struct object *holder = AT(struct object, AT(struct character, character->hit_by)->object);
    int32_t from = limbs & 0xFF, to = limbs >> 8;
    limbs_locate(holder, 1, from, to);
    struct short_vector way = way_between(limb_spot(holder, from), limb_spot(holder, to));
    blood_spray(limb_spot(holder, to), &way);
}

/* What these two set is the number of the track: 0 for the body. */
void cue_free_again(struct object *object, int32_t unused, int32_t track) {
    struct character *character = AT(struct character, object->character);
    if (character) character->stunned_frames = track;
}

void cue_out_of_health(struct object *object, int32_t unused, int32_t track) {
    struct character *character = AT(struct character, object->character);
    if (character) character->health = track;
}

/* ---- the end of a kombo ----------------------------------------------------------------------------------------------- */

enum { AS_GOOD_AS_DEAD = 5 };                           /* so little health is as good as none */

void cue_victim_reacts(struct object *object, int16_t how) {
    struct character *player = AT(struct character, g_player), *victim = AT(struct character, player->kombo_victim);
    if (!victim) return;
    victim->flags |= FLAG_IS_HELD;
    victim->stunned_frames = 500;
    switch (how) {
    case 0:
        victim->reaction = REACTION_FINISHED_2;
        break;
    case 1:
        if (victim->health <= AS_GOOD_AS_DEAD) victim->health = 0;
        else victim->stunned_frames = 50;
        player->kombo_victim = 0;
        victim->reaction = REACTION_FINISHED;
        break;
    case 2:
        victim->death = DEATH_BY_KOMBO;
        victim->reaction = REACTION_DIES;
        break;
    }
}

/* Something bursts at the one whom the player has beaten. If that kills him, those who stand near are thrown down as well. */
void cue_finish_victim(struct object *object, int16_t how) {
    enum { NEAR = 200 };
    struct character *player = AT(struct character, g_player), *victim = AT(struct character, player->kombo_victim);
    struct character *first = AT(struct character, g_characters);
    player->kombo_victim = 0;
    if (!victim) return;
    const struct point *from = &AT(struct object, player->object)->place;
    character_may_lose_weapon(victim, 501);
    if (victim->health <= AS_GOOD_AS_DEAD) {
        victim->health = 0;
        for (struct character *other = first; other; other = AT(struct character, other->next)) {
            if (other == player || characters_apart(other, victim) >= NEAR) continue;
            other->reaction = REACTION_FALLS_BACK;
            other->hit_by = 0;
            character_hit_by_blast(other, from, 0, how);
        }
        jax_says(0, 1);
    } else {
        for (int i = 0; i < 3; i++) {
            struct point place = AT(struct object, victim->object)->place;
            place.y += random_both_ways(64) * 4;
            smoke_puff(&place, 80);
        }
        first->hit_by = 0;                              /* whoever that is: the victim was meant */
    }
    character_hit_by_blast(victim, from, 0, how);
}

void kombo_goes_on(void) {}
