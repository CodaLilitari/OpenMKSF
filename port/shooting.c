/* Shooting: where somebody aims, what the shot hits, the rockets and grenades that fly, and the ammunition.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "shooting.h"

#include "bearings.h"
#include "blood_and_debris.h"
#include "blows.h"
#include "character_making.h"
#include "controllers.h"
#include "distances_and_directions.h"
#include "experience.h"
#include "follow_camera.h"
#include "game_sounds.h"
#include "gun_sight.h"
#include "inventory.h"
#include "items_taken_and_used.h"
#include "lengths_and_blends.h"
#include "level_drawing.h"
#include "limb_places.h"
#include "objects.h"
#include "particles.h"
#include "picture_buffers.h"
#include "process.h"
#include "walls_and_floors.h"

enum {
    SOUND_IS_EMPTY = 95, SOUND_BULLET_IN_WALL = 149, SOUND_HITS_PLAYER = 105, SOUND_BOUNCES = 191,
    SOUND_HEAD_SHOT = 247, SOUND_IS_SHOT = 250
};

static struct character *shot_target(void) { return AT(struct character, g_shot_target); }
static const struct point *place_of_player(void) { return &object_of(the_player())->place; }

/* Where its chest is and where its weapon is, as limbs_locate has found them last */
static const struct point *spot_of(const struct character *character, int32_t limb) {
    return &AT(struct part, object_of(character)->limbs[limb])->spot_found;
}
static const struct point *chest_of(const struct character *character) { return spot_of(character, LIMB_CHEST); }
static const struct point *weapon_of(const struct character *character) { return spot_of(character, LIMB_RIGHT_THING); }

static struct short_vector *aim_from_hand_of(struct character *character) {
    return (struct short_vector *)character->aim_from_hand;
}

/* ---- weapons and ammunition --------------------------------------------------------------------------------------------- */

void weapon_show_in_hand(struct character *character) {
    enum { HAND_IS_EMPTY = 1 };                         /* in `weapons` */
    if (!character->weapon_wanted) {
        character_aim_ahead(character);
        body_take_off(character, LIMB_RIGHT_THING);
        character->weapons |= HAND_IS_EMPTY;
        return;
    }
    body_take_off(character, LIMB_RIGHT_THING);
    character->weapons &= ~HAND_IS_EMPTY;
    int32_t model = g_weapon_kinds[character->weapon].model_in_hand;
    if (model)
        body_hang(character, model, LIMB_RIGHT_THING, LIMB_RIGHT_FIST, &g_weapon_in_hand_place, &g_weapon_in_hand_angles);
}

void ammunition_reset(void) {
    for (int i = 0; i < AMMUNITION_KINDS; i++) g_ammunition[i] = 0;
}

static void use_round(int32_t kind) {
    if (g_ammunition[kind] != NO_END_OF_AMMUNITION) g_ammunition[kind]--;
}

void detonator_use(int32_t place, int32_t item) {
    (void)place, (void)item;
    if (process_find(DETONATOR_PROCESS)) {
        play_sound(SOUND_NO_USE, NULL);
        return;
    }
    play_sound(SOUND_MENU_CHOSEN, NULL);
    if (!g_ammunition[AMMUNITION_DETONATORS]) return;
    use_round(AMMUNITION_DETONATORS);
    const struct point *at = place_of_player();
    process_start_with(DETONATOR_PROCESS, FUNCTION(detonator_process), 500, at->x, at->y, at->z, 0);
}

void character_may_lose_weapon(struct character *character, int32_t damage) {
    enum { WEAK = 250, HARD = 500 };
    if (character->health > WEAK && (damage < HARD || is_player(character))) return;
    if (character->weapon)
        process_start_with(THROWN_THING_PROCESS, FUNCTION(weapon_falls_process), 500, ADDRESS(character), 0, 0, 0);
}

/* ---- aiming ------------------------------------------------------------------------------------------------------------- */

static void aim_seen_from_hand(struct character *character) {
    const struct point *weapon = weapon_of(character);
    character->aim_from_hand[0] = (int16_t)(character->aim.x - weapon->x);
    character->aim_from_hand[1] = (int16_t)(character->aim.y - weapon->y);
    character->aim_from_hand[2] = (int16_t)(character->aim.z - weapon->z);
}

CHECK_WITH(character_aim, "character=g_player", "g_player->object->limbs[24]=g_player->object->limbs[9]", "character->flags|=1",
           "g_shot_target=g_characters")
void character_aim(struct character *character) {
    if (!(character->flags & FLAG_CAN_ACT)) return;
    if (!is_player(character)) {
        enemy_aim(character);
        return;
    }
    limbs_locate_as_process(object_of(character), 1, LIMB_CHEST, -1);
    /* Rockets and grenades find no target. For the others it has been found before: player_lock_on. */
    int finds_target = character->weapon != WEAPON_ROCKET_LAUNCHER && character->weapon != WEAPON_GRENADE_LAUNCHER;
    if (finds_target && g_shot_target && !line_blocked(chest_of(character), &character->aim)) {
        character->shot_meets = SHOT_MEETS_TARGET;
        player_aim_at_target();
    } else {
        character->shot_meets = SHOT_MEETS_WALL;
        character_aim_ahead(character);
    }
}

CHECK_WITH(player_aim_at_target, "g_player->object->limbs[24]=g_player->object->limbs[9]", "g_shot_target=g_characters")
void player_aim_at_target(void) {
    struct character *player = the_player();
    player->aim = object_of(shot_target())->place;
    limbs_locate(object_of(player), 1, LIMB_RIGHT_THING, -1);
    aim_seen_from_hand(player);
}

/* What a shot from a place meets that goes along `aim_from_hand`. The machine gun does not shoot straight. */
static void aim_along(struct character *character, const struct point *from) {
    enum { SPREAD = 150 };
    if (character->weapon == WEAPON_MACHINE_GUN)
        for (int i = 0; i < 3; i++) {
            int32_t aside = random_below(2 * SPREAD);
            character->aim_from_hand[i] += SPREAD - aside;
        }
    struct point to = {
        from->x + character->aim_from_hand[0], from->y + character->aim_from_hand[1], from->z + character->aim_from_hand[2]
    };
    if (shot_meets(from, &to, &character->aim)) return;
    character->aim = to;
    character->shot_meets = SHOT_MEETS_NOTHING;
}

enum { AIMS_AHEAD = 4000 };

void character_aim_ahead(struct character *character) {
    flat_short_vector(AIMS_AHEAD, object_of(character)->angles[1], aim_from_hand_of(character));
    character->aim_from_hand[1] = 0;
    limbs_locate(object_of(character), 1, LIMB_RIGHT_THING, -1);
    struct point from = *weapon_of(character);
    aim_along(character, &from);
}

void enemy_aim(struct character *character) {
    character->aim = *place_of_player();
    limbs_locate(object_of(character), 1, LIMB_RIGHT_THING, -1);
    if (character->weapon == WEAPON_ROCKET_LAUNCHER) {
        int32_t aside = random_below(256) - 128;
        character->aim.x += aside;
        aside = random_below(256) - 128;
        character->aim.z += aside;
    }
    aim_seen_from_hand(character);
}

/* How far beside the player a bullet goes. A miss goes farther, and more often to one side. */
static int32_t beside_player(int hits) {
    if (hits) return random_both_ways(48);
    int32_t aside = random_below(200);
    return aside - random_below(100);
}

void enemy_aim_machine_gun(struct character *character) {
    enum { NEAR = 800, MIDDLE = 1500 };
    const struct point *from = &object_of(character)->place, *to = place_of_player();
    character->shot_meets = SHOT_MEETS_WALL;
    int32_t distance = (int32_t)flat_distance_squared(from->x, from->z, to->x, to->z);
    int hits = distance < NEAR * NEAR || random_below(100) < (distance <= MIDDLE * MIDDLE ? 75 : 30);
    if (hits) character->shot_meets = SHOT_MEETS_TARGET;
    int32_t aside = beside_player(hits);
    character->aim.x = place_of_player()->x + aside;
    character->aim.y = place_of_player()->y;
    aside = beside_player(hits);
    character->aim.z = place_of_player()->z + aside;
}

struct object *player_find_target(void) {
    enum { SAME_HEIGHT = 128, FARTHEST_SQUARED = 9999999 };
    struct character *player = the_player(), *target = NULL;
    uint32_t nearest = FARTHEST_SQUARED;
    for (ref at = ADDRESS(&g_characters); at; at = AT(struct character, at)->next) {
        struct character *character = AT(struct character, at);
        if (is_player(character) || character->health <= 0) continue;
        const struct point *place = &object_of(character)->place, *from = &object_of(player)->place;
        if (absolute_difference(place->y, from->y) >= SAME_HEIGHT) continue;
        uint32_t distance = flat_distance_squared(place->x, place->z, from->x, from->z);
        if (distance >= nearest) continue;
        limbs_locate_as_process(object_of(character), 1, LIMB_CHEST, -1);
        if (line_blocked(chest_of(player), chest_of(character)) || !place_in_front(player, place)) continue;
        target = character;
        nearest = distance;
    }
    if (!target) return NULL;
    player->aim = *chest_of(target);
    g_shot_target = ADDRESS(target);
    return object_of(target);
}

void player_lock_on(void) {
    limbs_locate_as_process(object_of(the_player()), 1, LIMB_CHEST, -1);
    struct object *target = player_find_target();
    if (!target) {
        g_shot_target = 0;
        return;
    }
    limbs_locate_as_process(target, 1, LIMB_CHEST, -1);
    g_lock_on_place = AT(struct part, target->limbs[LIMB_CHEST])->spot_found;
}

/* ---- a shot ------------------------------------------------------------------------------------------------------------- */

void cue_shoot(struct object *object) {
    struct character *character = character_of(object);
    character->shots++;
    character_shoot(character);
}

/* Finds out where the player's shot goes, unless he aims himself. 0 if he still has to wait for his weapon: without the sight
 * that has been asked before, by player_reads_controller. */
static int player_aims(struct character *player) {
    if (g_shot_from_sight) {
        g_burst_at_target = 0;
        if (g_weapon_reloads) return 0;
        process_start(SHOTS_PROCESS, FUNCTION(weapon_reload_process), 124);
        return 1;
    }
    if (g_shot_target && player->weapon == WEAPON_MACHINE_GUN && !g_burst_at_target) g_burst_at_target = 1;
    character_aim(player);
    if (!g_weapon_reloads && player->weapon != WEAPON_MACHINE_GUN)
        process_start(SHOTS_PROCESS, FUNCTION(weapon_reload_process), 124);
    return 1;
}

/* An enemy shoots only at what is in front of it, and with a machine gun only at what it can see on its own height. */
static int enemy_aims(struct character *enemy) {
    enum { SAME_HEIGHT = 65 };
    struct character *player = the_player();
    int sees = 1;
    if (enemy->weapon == WEAPON_MACHINE_GUN) {
        if (absolute_difference(place_of_player()->y, object_of(enemy)->place.y) >= SAME_HEIGHT) return 0;
        limbs_locate_as_process(object_of(enemy), 1, LIMB_CHEST, -1);
        limbs_locate_as_process(object_of(player), 1, LIMB_CHEST, -1);
        sees = !line_blocked(chest_of(enemy), chest_of(player));
    }
    if (!sees || !place_in_front(enemy, place_of_player())) {
        character_stop_aiming(enemy);
        return 0;
    }
    g_last_shooter = ADDRESS(enemy);
    if (enemy->weapon == WEAPON_MACHINE_GUN) enemy_aim_machine_gun(enemy);
    else enemy_aim(enemy);
    return 1;
}

/* For the three women there is another sound. */
static void is_heard(const struct character *victim, int32_t sound) {
    const struct point *place = &object_of(victim)->place;
    if (victim->who >= WHO_FIRST_WOMAN && victim->who <= WHO_LAST_WOMAN) play_sound_of_mute(sound, place);
    else play_sound(sound, place);
}

static void shot_lands(const struct character *character, const struct character *victim, int32_t blow, int32_t damage) {
    struct object *object = object_of(victim);
    blow_lands(object_of(character), object, 0, (const struct short_vector *)object->angles, blow, damage);
}

static void bullet_hits(const struct character *character, struct character *victim) {
    shot_draw_blood(character);
    int32_t kind = g_weapon_kinds[character->weapon].ammunition;
    int32_t damage = g_ammunition_kinds[kind].damage >> g_character_kinds[victim->who].armor;
    if (character->weapon == WEAPON_SNIPER_RIFLE) {
        if (g_look_on_head) {
            damage *= 16;
            is_heard(victim, SOUND_HEAD_SHOT);
            process_start_with(SHOTS_PROCESS, FUNCTION(head_shot_bleeds_process), 248, ADDRESS(victim), 0, 0, 0);
        } else {
            is_heard(victim, SOUND_IS_SHOT);
        }
    } else if (is_player(character)) {                  /* So many bullets hit that not each of them is heard. */
        if (g_bullets_that_hit++ % 4 == 0) is_heard(victim, SOUND_IS_SHOT);
    } else {
        if (g_bullets_that_hit++ % 8 == 0) play_sound(SOUND_HITS_PLAYER + random_up_to(1), &object_of(victim)->place);
    }
    shot_lands(character, victim, character->weapon == WEAPON_SNIPER_RIFLE ? BLOW_BY_SNIPER : BLOW_BY_AMMUNITION, damage);
}

/* For a machine gun or a sniper rifle */
static void bullet_flies(struct character *character, struct shot *shot, struct character *victim) {
    switch (character->shot_meets) {
    case SHOT_MEETS_NOTHING: break;
    case SHOT_MEETS_WALL: case SHOT_MEETS_WALL_IN_SIGHT:
        flash_put(&character->aim, PARTICLE_HIT);
        particle_put(&character->aim, PARTICLE_BULLET_HOLE);
        process_start_with(SHOTS_PROCESS, FUNCTION(sound_later_process), 124, SOUND_BULLET_IN_WALL, 5, ADDRESS(&character->aim),
                           0);
        break;
    default:
        if (victim && !victim->in_kombo && !victim->kombo_ends && !victim->unseen) bullet_hits(character, victim);
    }
    shot->frames = 0;
    if (!g_shot_from_sight) shot_light_up(character);
}

/* The farther away, the less the shells do. From close by the player's throw one back. */
static void shells_fly(struct character *character, struct shot *shot, struct character *victim) {
    enum { LEAST = 11, THROWS_BACK = 1201 };
    if (!is_player(character)) character->shot_meets = SHOT_MEETS_TARGET;
    /* It asks for the player, not for the one who is hit. */
    if (character->shot_meets == SHOT_MEETS_TARGET && !the_player()->in_kombo && !the_player()->kombo_ends) {
        int32_t damage = g_ammunition_kinds[AMMUNITION_SHELLS].damage - characters_apart(character, victim);
        damage >>= g_character_kinds[victim->who].armor;
        if (damage >= LEAST) {
            is_heard(victim, SOUND_IS_SHOT);
            shot_draw_blood(character);
        } else {
            damage = 0;
        }
        if (damage >= THROWS_BACK && is_player(character)) {
            short_vector_set_length(aim_from_hand_of(character), 70, &g_shotgun_push);
            process_start_with(SHOTS_PROCESS, FUNCTION(shotgun_throws_back_process), 372, ADDRESS(victim), damage, 0, 0);
        } else if (damage) {
            shot_lands(character, victim, BLOW_BY_AMMUNITION, damage);
        }
    }
    if (!g_shot_from_sight) shot_light_up(character);
    shot->frames = 0;
}

/* Rockets and grenades are items that fly. NULL if a wall is right before an enemy: it does not shoot then. */
static struct item_object *shot_flies(struct character *character, struct shot *shot, int32_t speed) {
    short_vector_set_length(aim_from_hand_of(character), speed, &shot->speed);
    if (!is_player(character) && shot_blocked(shot)) return NULL;
    struct object *item = item_place(ITEM_9MM_CLIP + shot->ammunition, 0, shot->place.x, shot->place.y, shot->place.z);
    shot->object = ADDRESS(item);
    return (struct item_object *)item;
}

/* The model of a rocket lies across, so it is turned by a quarter more. How far that of an enemy is tipped is seen along the
 * axis that is nearest to its way. */
static void rocket_turn(struct item_object *rocket, const struct character *character) {
    enum { QUARTER = 1024 };
    const int16_t *way = character->aim_from_hand;
    rocket->angles[0] = 0;
    if (is_player(character)) {
        if (g_shot_from_sight) {
            rocket->angles[1] = g_camera.angles[1] + QUARTER;
            rocket->angles[2] = g_camera.angles[0];
        } else {
            rocket->angles[1] = object_of(character)->angles[1] + QUARTER;
            rocket->angles[2] = 0;
        }
        return;
    }
    rocket->angles[1] = object_of(character)->angles[1] + QUARTER;
    int32_t tipped;
    switch (character_faces_axis(character)) {
    case FACES_MINUS_X: tipped = ratan2(way[1], way[0]) + 2 * QUARTER; break;
    case FACES_PLUS_X: tipped = ratan2(way[0], way[1]) + 3 * QUARTER; break;
    case FACES_MINUS_Z: tipped = ratan2(way[1], way[2]) + 2 * QUARTER; break;
    default: tipped = ratan2(way[2], way[1]) + 3 * QUARTER;
    }
    rocket->angles[2] = (int16_t)tipped;
}

static void light_goes_along(struct moving_light *light, const struct shot *shot) {
    light->place.x = shot->place.x;
    light->place.y = shot->place.y;
    light->place.z = shot->place.z;
}

static void rocket_light_up(const struct shot *shot) {
    if (g_rocket_light) return;
    struct moving_light *light = moving_light_new();
    g_rocket_light = ADDRESS(light);
    if (!light) return;
    light_goes_along(light, shot);
    light->red = 4096;
    light->green = 4096;
    light->blue = 768;
    light->reach = 768;
    light->frames = 0;
    light->flicker = 512;
}

static int rocket_flies(struct character *character, struct shot *shot) {
    struct item_object *rocket = shot_flies(character, shot, 60);
    if (!rocket) return 0;
    rocket_turn(rocket, character);
    rocket->flags = (rocket->flags & ~LYING_CAN_BE_TAKEN) | LYING_STILL;
    rocket_light_up(shot);
    return 1;
}

static int grenade_flies(struct character *character, struct shot *shot) {
    struct item_object *grenade = shot_flies(character, shot, 100);
    if (!grenade) return 0;
    grenade->turning[0] = grenade->turning[1] = 1024;
    grenade->flags &= ~LYING_CAN_BE_TAKEN;
    return 1;
}

/* With all weapons: the recorded runs only have some. */
CHECK_WITH(character_shoot, "character=g_player", "g_player->object->limbs[24]=g_player->object->limbs[9]", "g_player->weapon=1",
           "g_ammunition[0]=9", "g_shot_from_sight=1", "g_player->shot_meets=1", "g_shot_target=g_characters",
           "g_shot_target->who=7")
CHECK_WITH(character_shoot, "character=g_player", "g_player->object->limbs[24]=g_player->object->limbs[9]", "g_player->weapon=2",
           "g_ammunition[1]=9", "g_shot_from_sight=1", "g_player->shot_meets=1", "g_shot_target=g_characters")
CHECK_WITH(character_shoot, "character=g_player", "g_player->object->limbs[24]=g_player->object->limbs[9]", "g_player->weapon=4",
           "g_ammunition[4]=9", "g_shot_from_sight=1", "g_player->shot_meets=1", "g_shot_target=g_characters", "g_look_on_head=1")
CHECK_WITH(character_shoot, "character=g_player", "g_player->object->limbs[24]=g_player->object->limbs[9]", "g_player->weapon=4",
           "g_ammunition[4]=9", "g_shot_from_sight=1", "g_player->shot_meets=1", "g_shot_target=g_characters", "g_look_on_head=0")
CHECK_WITH(character_shoot, "character=g_player", "g_player->object->limbs[24]=g_player->object->limbs[9]", "g_player->weapon=3",
           "g_ammunition[2]=9", "g_shot_from_sight=1")
CHECK_WITH(character_shoot, "character=g_player", "g_player->object->limbs[24]=g_player->object->limbs[9]", "g_player->weapon=5",
           "g_ammunition[3]=9", "g_shot_from_sight=0")
CHECK_WITH(character_shoot, "character=g_characters->next", "character->object->limbs[24]=character->object->limbs[9]",
           "character->weapon=3", "character->object->place.x=g_player->object->place.x",
           "character->object->place.z=g_player->object->place.z", "character->object->angles[1]=600")
void character_shoot(struct character *character) {
    if (!(is_player(character) ? player_aims(character) : enemy_aims(character))) return;
    if (!limbs_locate(object_of(character), 1, LIMB_RIGHT_THING, -1)) return;

    int32_t ammunition = g_weapon_kinds[character->weapon].ammunition;
    if (is_player(character) && !g_ammunition[ammunition]) {
        play_sound(SOUND_IS_EMPTY, &object_of(character)->place);
        weapon_put_away();
        return;
    }
    struct shot *shot = &g_shots[g_next_shot];
    const struct point *from = is_player(character) && g_shot_from_sight ? &g_camera.place : weapon_of(character);
    shot->place.x = from->x;
    shot->place.y = from->y;
    shot->place.z = from->z;
    if (is_player(character)) use_round(ammunition);
    shot->ammunition = (int16_t)ammunition;
    shot->frames = 1;
    shot->by = ADDRESS(character);

    struct character *victim = is_player(character) ? shot_target() : the_player();
    switch (character->weapon) {
    case WEAPON_MACHINE_GUN: case WEAPON_SNIPER_RIFLE: bullet_flies(character, shot, victim); break;
    case WEAPON_SHOTGUN: shells_fly(character, shot, victim); break;
    case WEAPON_ROCKET_LAUNCHER: if (!rocket_flies(character, shot)) return; break;
    case WEAPON_GRENADE_LAUNCHER: if (!grenade_flies(character, shot)) return; break;
    }
    vibration_for_character(character, g_weapon_kinds[character->weapon].vibration);
    play_sound(g_weapon_kinds[character->weapon].sound, weapon_of(character));
    if (++g_next_shot == MOST_SHOTS) g_next_shot = 0;
    character->shot_meets = SHOT_MEETS_WALL;
    character_stop_aiming(character);
}

CHECK_WITH(player_shoot_at, "g_player->object->limbs[24]=g_player->object->limbs[9]", "g_player->weapon=4", "g_ammunition[4]=9")
void player_shoot_at(struct character *target) {
    g_shot_from_sight = 1;
    g_shot_target = ADDRESS(target);
    the_player()->shot_meets = SHOT_MEETS_TARGET;
    player_aim_at_target();
    character_shoot(the_player());
    g_shot_from_sight = 0;
}

void player_shoot_ahead(const struct point *from, const struct short_vector *direction) {
    struct character *player = the_player();
    g_shot_from_sight = 1;
    player->shot_meets = SHOT_MEETS_WALL_IN_SIGHT;
    short_vector_set_length(direction, AIMS_AHEAD, aim_from_hand_of(player));
    aim_along(player, from);
    character_shoot(player);
    g_shot_from_sight = 0;
}

void character_stop_aiming(struct character *character) {
    character->aim_from_hand[0] = character->aim_from_hand[1] = character->aim_from_hand[2] = 0;
    character->flags &= ~FLAG_HAS_SHOT;
    character->flags2 &= ~FLAG2_AIMS;
}

void weapon_reload_process(void) {
    int32_t frames = g_weapon_kinds[the_player()->weapon].shot_frames;
    g_weapon_reloads = 1;
    process_sleep(frames);
    g_weapon_reloads = 0;
}

void shot_light_up(struct character *character) {
    if (!limbs_locate(object_of(character), 1, LIMB_RIGHT_THING, -1)) return;
    const struct point from = *weapon_of(character);
    struct moving_light *light = moving_light_new();
    if (light) {
        light->place = (struct vector){from.x, from.y - 100, from.z, 0};
        light->red = 8192;
        light->green = 5888;
        light->blue = 0;
        light->reach = 128;
        light->flicker = 256;
        light->frames = 3;
    }
    shot_smoke(character);
}

void shot_smoke(const struct character *character) {
    struct point place = *weapon_of(character);
    struct short_vector ahead;
    flat_short_vector(50, object_of(character)->angles[1], &ahead);
    place.x += ahead.x;
    place.z += ahead.z;
    flash_put_drifting(&place, PARTICLE_FLASH);
}

/* The blood does not fly to any side: the length is 0. While the player looks through his own eyes, he does not see his own. */
void shot_draw_blood(const struct character *character) {
    const struct point *weapon = weapon_of(character);
    struct short_vector way = {(int16_t)(weapon->x - character->aim.x), 0, (int16_t)(weapon->z - character->aim.z), 0};
    short_vector_set_length(&way, 0, &way);
    if (!is_player(character) && g_camera_mode == CAMERA_LOOKS) return;
    struct point place = character->aim;
    place.y -= 160;
    blood_spray(&place, &way);
    blood_cloud_small(&place);
}

void sound_later_process(int32_t sound, int32_t frames, const struct point *place) {
    process_sleep(frames);
    play_sound(sound, place);
}

/* ---- rockets and grenades ----------------------------------------------------------------------------------------------- */

static const struct point *place_of(const struct shot *shot) { return (const struct point *)&shot->place; }

int32_t shot_blocked(struct shot *shot) {
    struct vector there = {
        shot->place.x + shot->speed.x * 8, shot->place.y + shot->speed.y * 8, shot->place.z + shot->speed.z * 8, 0
    }, met;
    if (!flight_meets(&there, place_of(shot), &met, 0)) return 0;
    shot->frames = 0;
    return 1;
}

enum { MEETS_SOMEBODY = 4, TIME_IS_OVER = 8 };          /* why something goes off */

int32_t shot_meets_somebody(const struct shot *shot) {
    enum { ASIDE = 150, HIGH = 300 };
    const struct vector *place = &shot->place;
    for (ref at = ADDRESS(&g_characters); at; at = AT(struct character, at)->next) {
        const struct character *character = AT(struct character, at);
        if (at == shot->by || character->health <= 0) continue;
        const struct point *feet = &object_of(character)->place;
        if (place->x >= feet->x - ASIDE && place->x <= feet->x + ASIDE && place->y >= feet->y - HIGH && place->y <= feet->y &&
            place->z >= feet->z - ASIDE && place->z <= feet->z + ASIDE) return MEETS_SOMEBODY;
    }
    return 0;
}

struct step { struct point from; struct vector to; };   /* how far it flies in a frame */

static struct step step_of(const struct shot *shot) {
    const struct vector *from = &shot->place;
    return (struct step){*place_of(shot), {from->x + shot->speed.x, from->y + shot->speed.y, from->z + shot->speed.z, 0}};
}

/* Moves it on, with what is shown there. Gives what is in the way, as flight_meets. */
static int32_t shot_moves(struct shot *shot, struct step *step) {
    int32_t met = flight_meets(&step->to, &step->from, &shot->place, 0);
    AT(struct object, shot->object)->place = *place_of(shot);
    return met;
}

static void shot_goes_off(struct shot *shot) {
    explosion_start(place_of(shot), PARTICLE_EXPLOSION);
    blast_hurts_all(shot);
    object_free(AT(struct object, shot->object));
    shot->frames = 0;
}

static void rocket_goes_on(struct shot *shot) {
    struct step step = step_of(shot);
    smoke_puff(place_of(shot), 24);
    if (g_rocket_light) light_goes_along(AT(struct moving_light, g_rocket_light), shot);
    int is_late = shot->frames >= g_ammunition_kinds[AMMUNITION_ROCKETS].frames;
    if (!is_late && !shot_meets_somebody(shot) && !shot_moves(shot, &step)) return;
    if (g_rocket_light) {
        AT(struct moving_light, g_rocket_light)->frames = 1;
        g_rocket_light = 0;
    }
    shot_goes_off(shot);
}

/* Off a wall it flies on with half its speed, like a ball: as far to the other side. */
static void grenade_leaves_wall(struct shot *shot, const struct point *from) {
    play_sound(SOUND_BOUNCES, place_of(shot));
    int32_t into_wall = ratan2(g_wall_direction_x, g_wall_direction_z);
    int32_t way = ratan2(shot->speed.x, shot->speed.z);
    struct short_vector bounced;
    flat_short_vector(flat_length(shot->speed.x, shot->speed.z) >> 1, (int16_t)(2 * into_wall - 2048 - way), &bounced);
    shot->speed.x = bounced.x;
    shot->speed.z = bounced.z;
    shot->place.x = from->x + (shot->speed.x >> 1);
    shot->place.y = from->y - 4;
    shot->place.z = from->z + (shot->speed.z >> 1);
}

static void grenade_leaves_floor(struct shot *shot, int32_t floor) {
    enum { LIES = -2 };                                 /* It has hardly any speed left. */
    shot->speed.y = -(shot->speed.y >> 1);
    shot->place.y = floor - 32;
    if (shot->speed.y >= LIES) {
        shot->speed.y = 0;
        return;
    }
    play_sound(SOUND_BOUNCES, place_of(shot));
    shot->place.y += shot->speed.y - 10;
}

static void grenade_goes_on(struct shot *shot) {
    enum { GRAVITY = 2 };
    struct step step = step_of(shot);
    int32_t why = shot->frames < g_ammunition_kinds[AMMUNITION_GRENADES].frames ? 0 : TIME_IS_OVER;
    if (shot->frames % 4) smoke_puff(place_of(shot), 12);
    if (!why) why = shot_meets_somebody(shot);
    if (!why) {
        int32_t met = shot_moves(shot, &step), floor;
        if (met & 3) grenade_leaves_wall(shot, &step.from);
        if (shot->speed.y > 0 && floor_at(place_of(shot), place_of(shot), 32, -32, &floor)) grenade_leaves_floor(shot, floor);
        shot->speed.y += GRAVITY;
        why = met;                                      /* A wall with nothing but one of these two flags sets it off, too. */
    }
    if (why == MEETS_SOMEBODY || why == TIME_IS_OVER) shot_goes_off(shot);
}

CHECK_WITH(shots_process, "g_shots[0].object=g_objects", "g_shots[0].by=g_player", "g_shots[0].place.x=g_player->object->place.x",
           "g_shots[0].place.y=g_player->object->place.y", "g_shots[0].place.z=g_player->object->place.z",
           "g_shots[0].ammunition=2", "g_shots[0].frames=9", "g_rocket_light=g_moving_lights")
CHECK_WITH(shots_process, "g_shots[0].object=g_objects", "g_shots[0].by=g_player", "g_shots[0].place.x=g_player->object->place.x",
           "g_shots[0].place.y=g_player->object->place.y", "g_shots[0].place.z=g_player->object->place.z",
           "g_shots[0].ammunition=3", "g_shots[0].frames=8", "g_shots[0].speed.x=400", "g_shots[0].speed.y=20")
void shots_process(void) {
    for (;;) {
        for (struct shot *shot = g_shots; shot < g_shots + MOST_SHOTS; shot++) {
            if (!shot->frames) continue;
            switch (shot->ammunition) {
            case AMMUNITION_9MM: shot->frames = 0; break;               /* that is no place for bullets */
            case AMMUNITION_ROCKETS: rocket_goes_on(shot); break;
            case AMMUNITION_GRENADES: grenade_goes_on(shot); break;
            }
            if (shot->frames) shot->frames++;
        }
        process_sleep(1);
    }
}

/* ---- what goes off ------------------------------------------------------------------------------------------------------ */

void blast_hurts_all(const struct shot *shot) {
    for (ref at = ADDRESS(&g_characters); at; at = AT(struct character, at)->next) {
        struct character *character = AT(struct character, at);
        if (character->health <= 0) continue;
        blast_hurts(character, distance_squared(&object_of(character)->place, place_of(shot)), shot->ammunition, shot);
    }
}

void blast_hurts_player(const struct shot *shot) {
    struct character *player = the_player();
    if (!player || player->health <= 0) return;
    blast_hurts(player, distance_squared(&object_of(player)->place, place_of(shot)), shot->ammunition, shot);
}

static void blast_lands(struct character *character, int32_t ammunition, int32_t damage) {
    shot_lands(the_player(), character, BLOW_BY_AMMUNITION + ammunition, damage);
}

/* It is always the player who strikes this blow, whoever shot. */
void blast_hurts(struct character *character, uint32_t distance_squared, int16_t ammunition, const struct shot *shot) {
    enum { UNIT = 32, NEAR = 680 };                     /* of distances squared. This one is 147. */
    const struct ammunition_kind *kind = &g_ammunition_kinds[ammunition];
    int32_t damage = kind->damage >> g_character_kinds[character->who].armor;
    if (kind->reach_squared == -1) {
        blast_lands(character, ammunition, damage);
        return;
    }
    uint32_t distance = distance_squared / UNIT, reach = (uint32_t)kind->reach_squared / UNIT;
    if (distance >= reach) return;
    blast_lands(character, ammunition, (int32_t)((reach - distance) * (uint32_t)damage / reach));
    if (character->health <= 0) {
        if (!is_player(character)) character_bursts(character, 0);
        return;
    }
    if (ammunition != AMMUNITION_ROCKETS && ammunition != AMMUNITION_GRENADES && ammunition != AMMUNITION_DETONATORS) return;
    if (distance >= NEAR && g_level_number == LEVEL_SEWER_BOSS) return;
    if (character->hurt_by != HURT_BY_BLAST) character_hit_by_blast(character, place_of(shot), 0, 1);
}

void enemies_blow_up(void) {
    for (ref at = ADDRESS(&g_characters); at; at = AT(struct character, at)->next) {
        struct character *character = AT(struct character, at);
        if (!is_player(character) && character->played_by >= PLAYED_BY_COMPUTER) character_bursts(character, 0);
    }
}

void shots_draw_nothing(void) {}

/* ---- with a level ------------------------------------------------------------------------------------------------------- */

void effects_begin_anew(void) {
    effects_end();
    effects_begin();
}

void effects_end(void) {
    processes_end(PARTICLES_PROCESS);
    processes_end(SHOTS_PROCESS);
    processes_end(THROWN_THING_PROCESS);
}

void effects_begin(void) {
    particles_start();
    shots_begin();
    messages_clear();
    message_add(g_level_messages[g_level_number], 1);
    process_start(THROWN_THING_PROCESS, FUNCTION(nothing_as_effects_begin), 124);
}

void shots_begin(void) {
    g_rocket_light = 0;
    g_weapon_reloads = 0;
    g_burst_at_target = 0;
    g_next_shot = 0;
    for (int i = 0; i < MOST_SHOTS; i++) g_shots[i].ammunition = 0, g_shots[i].frames = 0;
    process_start(SHOTS_PROCESS, FUNCTION(shots_process), 500);
}

void nothing_as_effects_begin(void) {}
