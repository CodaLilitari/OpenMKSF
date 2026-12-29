/* What happens when an item is taken or used: weapons, their ammunition, medipaks, the detonator.
 *
 * inventory_take puts what is new behind the last item on the list, calls `take` of its kind, and then counts it. Of ammunition
 * and medipaks there is only one on the list, whatever their number is. If it is there already, `take` lowers the count: the new
 * one stays behind the last, where the next one takes its place.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "items_taken_and_used.h"

#include "blood_and_debris.h"
#include "character_making.h"
#include "distances_and_directions.h"
#include "experience.h"
#include "follow_camera.h"
#include "game_sounds.h"
#include "inventory.h"
#include "level_drawing.h"
#include "level_start.h"
#include "limb_places.h"
#include "objects.h"
#include "particles.h"
#include "process.h"
#include "sewers.h"
#include "shooting.h"
#include "walls_and_floors.h"

static int is_one_of(int32_t item, int32_t first, int32_t last) { return item >= first && item <= last; }
static int32_t weapon_of(int32_t item) { return item - 1; }
static int16_t item_of(int32_t weapon) { return weapon + 1; }

static void keep_one_of_a_kind(int32_t item) {
    for (int32_t i = 0; i < g_carried_count; i++) {
        if (g_carried[i].item != item) continue;
        g_carried_count--;
        return;
    }
}

int32_t carried_item_amount(int32_t place) {
    int32_t item = g_carried[place].item;
    if (is_one_of(item, ITEM_9MM_CLIP, ITEM_DETONATOR)) return g_ammunition[item - ITEM_9MM_CLIP];
    if (is_one_of(item, ITEM_SMALL_MEDIPAK, ITEM_FREE_LIFE)) return g_medipaks[item - ITEM_SMALL_MEDIPAK];
    if (is_one_of(item, ITEM_MACHINE_GUN, ITEM_GRENADE_LAUNCHER)) return g_ammunition[g_weapon_kinds[weapon_of(item)].ammunition];
    return -1;
}

/* ---- weapons ------------------------------------------------------------------------------------------------------- */

int32_t item_or_its_ammunition(int16_t item) {
    int has_it = is_one_of(item, ITEM_MACHINE_GUN, ITEM_DYNAMITE) && (the_player()->weapons & (1 << weapon_of(item)));
    if (!has_it) return item;
    g_took_ammunition_instead = 1;
    return (int16_t)(ITEM_9MM_CLIP + g_weapon_kinds[weapon_of(item)].ammunition);
}

/* If his hand is empty, it is the next one that he draws. */
void weapon_take(int32_t item) {
    struct character *player = the_player();
    int32_t weapon = weapon_of(item);
    g_weapon_taken = weapon;
    player->weapons |= 1 << weapon;
    if (!player->weapon_in_hand) player->weapon = weapon;
    message_add(ADDRESS(&g_weapon_messages[weapon]), 1);
}

void jaxhammer_take(int32_t item) {
    enum { MARK_OF_JAXHAMMER = 0x80 };
    g_level_marks |= MARK_OF_JAXHAMMER;
    weapon_take(item);
}

void weapon_use(int32_t place) {
    struct character *player = the_player();
    int32_t weapon = weapon_of(g_carried[place].item);
    player->weapon = weapon;
    player->weapon_wanted = weapon;
    player->shot_frames = g_weapon_kinds[weapon].shot_frames;
    player->weapon_wait = 5;
    player->in_kombo = 0;
}

void weapon_put_away(void) { the_player()->weapon_wanted = 0; }

/* It goes up from his hand a little and then falls down, until it hangs above the floor like all that can be taken. The state for the
 * check is right beside a wall in the Tunnels. */
CHECK_WITH(weapon_falls_process, "character->object->place.x=6144", "character->object->place.y=0", "character->object->place.z=3348")
void weapon_falls_process(struct character *character) {
    enum { ABOVE_FLOOR = 75, UP = 6, FASTER = 2, RADIUS = 32 };
    if (ADDRESS(character) == g_boss || is_player(character)) return;
    int32_t weapon = character->weapon;
    if (!weapon) return;
    struct object *body = object_of(character);
    int32_t lowest = body->place.y - ABOVE_FLOOR;
    limbs_locate(body, 1, LIMB_RIGHT_THING, -1);
    const struct part *thing = AT(struct part, body->limbs[LIMB_RIGHT_THING]);
    /* If he has not drawn it, the original looks for the height where nothing is, and finds a 0. */
    int32_t height = thing ? thing->spot_found.y : 0;
    body_take_off(character, LIMB_RIGHT_THING);
    character->weapon_wanted = character->weapon_in_hand = 0;
    struct item_object *lying = (struct item_object *)item_place(item_of(weapon), 0, body->place.x, height, body->place.z);
    character->weapon = 0;
    if (!lying) return;                                 /* There are too many objects already. */
    lying->flags &= ~LYING_CAN_BE_TAKEN;

    /* It was to fly away from the player, too: the original works out the way, and then clears it. */
    for (int32_t speed = -UP;; speed += FASTER) {
        const struct point from = lying->place;
        struct vector to = {from.x, from.y + speed, from.z, 0}, reached;
        int32_t met = flight_meets(&to, &from, &reached, RADIUS);
        lying->place = (struct point){reached.x, reached.y, reached.z};
        if (met & FLIGHT_MEETS_WALL) play_sound(SOUND_THING_FALLS, &lying->place);
        lying->place.y += speed;                        /* for the second time in this frame */
        if (lying->place.y > lowest) break;
        process_sleep(1);
    }
    play_sound(SOUND_THING_FALLS, &lying->place);
    lying->place.y = lowest;
    lying->flags |= LYING_CAN_BE_TAKEN;
}

void weapon_taken_away(struct character *character) {
    body_take_off(character, LIMB_RIGHT_THING);
    inventory_take(item_of(character->weapon), 0);
    character->weapon = 0;
    play_sound(SOUND_ITEM_TAKEN, &object_of(character)->place);
}

/* ---- ammunition ---------------------------------------------------------------------------------------------------- */

void ammunition_take(int32_t item) {
    ammunition_add(item - ITEM_9MM_CLIP);
    keep_one_of_a_kind(item);
}

/* In the fight at the end of the sewers there is nothing but detonators, one at a time. */
void ammunition_add(int32_t kind) {
    int16_t rounds = g_ammunition_kinds[kind].rounds;
    if (g_took_ammunition_instead) {
        g_ammunition[kind] += rounds >> 2;
    } else if (g_level_number == LEVEL_SEWER_BOSS) {
        g_detonator_taken = 1;
        g_ammunition[kind]++;
    } else {
        g_ammunition[kind] += rounds;
    }
}

/* ---- medipaks and lives -------------------------------------------------------------------------------------------- */

static int32_t most_health(void) { return g_character_kinds[the_player()->who].health; }

int32_t medipak_is_wasted(int32_t item) {
    return is_one_of(item, ITEM_SMALL_MEDIPAK, ITEM_FREE_LIFE) && the_player()->health == most_health();
}

void medipak_take(int32_t item) {
    g_medipaks[item - ITEM_SMALL_MEDIPAK]++;
    keep_one_of_a_kind(item);
}

void free_life_take(void) { g_lives++; }

void medipak_use(int32_t place, uint32_t full_health, int32_t item) {
    struct character *player = the_player();
    if ((int16_t)item != ITEM_FREE_LIFE && player->health == (uint16_t)full_health) return;
    int32_t used = g_carried[place].item, more = 0;
    uint16_t most = most_health();
    switch (used) {
    case ITEM_SMALL_MEDIPAK: more = most / 4; break;
    case ITEM_MEDIUM_MEDIPAK: more = most / 2; break;
    case ITEM_LARGE_MEDIPAK: more = most; break;
    case ITEM_FREE_LIFE: g_lives++; break;
    default: return;
    }
    player->health += more;
    if (player->health > most) player->health = most;
    if (--g_medipaks[used - ITEM_SMALL_MEDIPAK] == 0) inventory_remove(place);
    play_sound(SOUND_MEDIPAK, &object_of(player)->place);
}

/* ---- the detonator ------------------------------------------------------------------------------------------------- */

static void detonator_blink(const struct point *place) {
    struct moving_light *light = moving_light_new();
    if (light) {
        light->place.x = place->x;
        light->place.y = place->y;
        light->place.z = place->z;
        light->red = 2048;
        light->green = light->blue = 384;
        light->reach = 768;
        light->flicker = 512;
        light->frames = 4;
    }
    play_sound(SOUND_DETONATOR_BEEPS, place);
}

static struct point somewhere_around(struct point middle, int32_t most_up) {
    enum { MOST_ASIDE = 300 };
    middle.x += random_both_ways(MOST_ASIDE);
    middle.y -= random_up_to(most_up);
    middle.z += random_both_ways(MOST_ASIDE);
    return middle;
}

void detonator_process(int32_t x, int32_t y, int32_t z) {
    enum { STEP = 100, ABOVE_FLOOR = 96, BREAKS_WITHIN = 768, FORCE = 32000 };
    const struct object *player = object_of(the_player());
    struct point lies = {0};
    flat_vector(STEP, player->angles[1], &lies);
    lies = (struct point){lies.x + player->place.x, player->place.y - ABOVE_FLOOR, lies.z + player->place.z};
    struct object *detonator = item_place(ITEM_DETONATOR, 0, lies.x, lies.y, lies.z);
    if (detonator) {                                    /* else there are too many objects already */
        struct item_object *item = (struct item_object *)detonator;
        item->flags &= ~LYING_CAN_BE_TAKEN;
        item->flags |= LYING_STILL;
    }
    process_sleep(15);
    for (int i = 0; i < 3; i++) {
        detonator_blink(&lies);
        process_sleep(30);
    }

    const struct point ground = {x, y, z}, middle = {x, y - ABOVE_FLOOR, z};
    camera_shake(1, 0);
    explosion_start(&middle, PARTICLE_EXPLOSION);
    struct point another = somewhere_around((struct point){x, y - 64, z}, 200);
    explosion_start(&another, PARTICLE_EXPLOSION);
    another = somewhere_around(middle, 128);
    process_sleep(2);
    explosion_start(&another, PARTICLE_EXPLOSION);
    another = somewhere_around(middle, 192);
    explosion_start(&another, PARTICLE_EXPLOSION);
    if (detonator) object_free(detonator);

    struct shot shot = {0};
    shot.place = (struct vector){lies.x, lies.y, lies.z, 0};
    shot.ammunition = AMMUNITION_DETONATORS;
    if (g_level_number == LEVEL_SEWER_BOSS) {
        sewer_boss_blast_process(&shot);
        return;
    }
    blast_hurts_all(&shot);
    process_sleep(2);
    blast_breaks(&ground, BREAKS_WITHIN, FORCE);
    camera_shake(1, 0);
    if (g_ammunition[AMMUNITION_DETONATORS] == 0) {
        process_sleep(150);
        detonator_comes_back();
    }
}

void detonator_comes_back(void) {
    const struct level *level = AT(const struct level, AT(const struct level_file, g_level)->level);
    for (const struct placed_item *it = AT(const struct placed_item, level->items); it->item != NO_MORE_ITEMS; it++) {
        if (it->item != ITEM_DETONATOR) continue;
        item_place(it->item, it->marks, it->place.x, it->place.y, it->place.z);
        return;
    }
}
