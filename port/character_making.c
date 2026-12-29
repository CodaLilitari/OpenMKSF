/* Making characters: their bodies, the things in their hands, their shadows, and the pool they come from.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "character_making.h"

#include "attacks_and_deaths.h"
#include "behaviors.h"
#include "blows.h"
#include "draw_bodies.h"
#include "experience.h"
#include "floor_plans.h"
#include "game_loop.h"
#include "heap.h"
#include "inventory.h"
#include "lengths_and_blends.h"
#include "level_geometry.h"
#include "lists.h"
#include "model_objects.h"
#include "numbered_models.h"
#include "objects.h"
#include "player_process.h"
#include "process.h"
#include "texture_files.h"

/* ---- characters ------------------------------------------------------------------------------------------------------- */

static void forget_player(void) {
    struct known_of_player *known = &g_known_of_player;
    known->blow = known->blow_over = known->blow_began = known->blow_landed = 0;
    known->target = known->target_object = 0;
    known->blow_place = (struct point){0, 0, 0};
}

void player_make(int32_t who) {
    enum { FULL_ENERGY = 180, HIPS = -146 };
    forget_player();
    struct character *player = character_new();
    g_player = ADDRESS(player);
    if (character_set_up(player, who)) {
        struct object *object = AT(struct object, player->object);
        object->id = PLAYER_OBJECT;
        g_energy = FULL_ENERGY;
        player->played_by = 0;
        player_to_start();
        object_place_to_drawn(object);
        object_place_to_fixed(object);
        object_add(object);
        player->process = ADDRESS(process_start_with(PLAYER_PROCESS, FUNCTION(player_process), 500, ADDRESS(player), 0, 0, 0));
        object->find_matrix = FUNCTION(object_matrix_smooth);
        object->hips_place[1] = HIPS;
    }
    character_add(player);
    inventory_reset();
    experience_reset();
}

void character_hang_things(struct character *character, int32_t count, const struct hung_thing *things) {
    for (int32_t i = 0; i < count; i++)
        body_hang(character, things[i].model, things[i].limb, things[i].on, &things[i].place, &things[i].angles);
}

/* What some have in their hands from the beginning. The swords of skeletons and warriors belong to their skins. */
static void character_arm(struct character *character, int32_t model) {
    int32_t left = SPOT_OF_NOTHING, right = SPOT_OF_NOTHING;
    if (model == TASIA_MODEL) {
        character_hang_things(character, 3, g_swords);
        left = right = SPOT_OF_TASIAS_SWORD;
    } else if (model == BAD_WORKER_MODEL) {
        character_hang_things(character, 1, g_wrench);
        right = SPOT_OF_WRENCH;
    } else if (model == SKELETON_MODEL || model == WARRIOR_MODEL) {
        left = SPOT_OF_LEFT_HAND;
        right = SPOT_OF_SWORD;
    }
    character->left_weapon_spot = left;
    character->right_weapon_spot = right;
}

int32_t character_set_up(struct character *character, int32_t who) {
    const struct character_kind *kind = &g_character_kinds[who];
    const struct model_file *model = &g_model_files[kind->model];
    struct object *object = body_make(kind->model, 0);
    character->object = ADDRESS(object);
    if (!object) return 0;

    /* `hips` counts when TRACK_TURNED is set. Its w is left as it is until then. */
    for (int i = 0; i < 3; i++) object->tracks[i] = (struct animation_track){.hips.w = object->tracks[i].hips.w};
    object->track_count = 3;
    object->character = ADDRESS(character);
    character->weapon_in_hand = character->weapon_wanted = WEAPON_NONE;
    character->decision_frames = 0;
    character->target = character->last_target = 0;
    character->blows_at_target = 0;
    AT(struct character, g_player)->played_by = 0;
    character->reaction = 0;
    character->unused_A5 = 0;
    character->unused_A8 = 0;
    character->frames_run = 0;
    character->who = who;
    character->model = kind->model;
    character->scripts = model->scripts;
    shadow_make(character);

    character->gait = model->gait;
    character->flags = 0;
    character->flags2 = 0;
    character->goes = 0;
    character->small_charge = 0;
    character->unseen = 0;
    character->times_down = 0;
    character->passes_others = 0;
    character_arm(character, kind->model);

    character->on_death = FUNCTION(player_dies);
    character->on_hit = 0;
    character->hurt_by = 0;
    character->stance_frames = 0;
    character->fight_choice = 0;
    character->turn = g_next_turn;
    g_next_turn = (g_next_turn + 1) & 3;
    character->health = kind->health;
    character->weapon = kind->weapon;
    character->weapons = 1 << kind->weapon | 1 << WEAPON_NONE;
    character->shot_frames = 0;
    character->frames_shooting = 0;
    memset(character->aim_from_hand, 0, sizeof character->aim_from_hand);
    memset(character->struck, 0, sizeof character->struck);
    character->late_victim = 0;
    if (who >= WHO_FIRST_BOSS) g_boss = ADDRESS(character);
    character->enemy = 0;
    character->presence = PRESENCE_ACTS;
    character->blows_taken = 0;
    character->grabbed = 0;
    character->swept = 0;
    character->death = 0;
    return 1;
}

struct character *character_new(void) {
    struct character *character = character_from_spare();
    if (!character) return NULL;
    character->process = 0;
    character->object = 0;
    memset(character->animations, 0, sizeof character->animations);
    character->move_options = 0;
    character->flags = 0;
    character->flags2 = 0;
    character->frames_down = 0;
    character->fire = 0;
    return character;
}

void character_add(struct character *character) { list_insert(character, &g_characters); }

void character_free(struct character *character) {
    if (character) character_to_spare(character);
}

/* ---- the pool --------------------------------------------------------------------------------------------------------- */

void characters_reset(void) {
    g_characters = g_before_characters = 0;
    characters_make_spare();
}

/* 0 if there is no room for a mind. If there is one but no room for its memory, the character is without a mind all the same, and
 * `mind` leads to whatever was there before. */
static int32_t mind_make(struct character *character) {
    struct mind *mind = heap_allocate(sizeof *mind);
    if (!mind) return 0;
    void *memory = heap_allocate(MEMORY_BYTES);
    if (memory) {
        character->mind = ADDRESS(mind);
        mind->memory = ADDRESS(memory);
    } else {
        heap_free(mind);
    }
    return 1;
}

void characters_make_spare(void) {
    if (g_free_characters_list) return;
    struct character *first = heap_allocate(sizeof *first);
    g_free_characters_list = ADDRESS(first);
    if (!first) return;
    if (!mind_make(first)) {
        heap_free(first);
        g_free_characters_list = 0;
        return;
    }
    first->next = first->previous = 0;
    for (int i = 1; i < SPARE_CHARACTERS; i++) {
        struct character *another = heap_allocate(sizeof *another);
        if (!another) continue;
        if (!mind_make(another)) {
            heap_free(another);
            return;
        }
        list_insert(another, first);
    }
}

struct character *character_from_spare(void) {
    if (!g_free_characters_list) characters_make_spare();
    struct character *character = AT(struct character, g_free_characters_list);
    g_free_characters_list = character->next;
    if (character->next) AT(struct character, character->next)->previous = 0;
    return character;
}

void character_to_spare(struct character *character) {
    list_remove(character);
    if (g_free_characters_list) {
        list_insert(character, AT(struct character, g_free_characters_list));
    } else {
        character->next = character->previous = 0;
        g_free_characters_list = ADDRESS(character);
    }
}

void spare_characters_free(void) {
    while (g_free_characters_list) {
        struct character *character = AT(struct character, g_free_characters_list);
        ref next = character->next;
        struct mind *mind = AT(struct mind, character->mind);
        if (mind) mind->memory = ADDRESS(block_drop(AT(void, mind->memory)));
        character->mind = ADDRESS(block_drop(mind));
        heap_free(character);
        g_free_characters_list = next;
    }
}

/* ---- bodies ----------------------------------------------------------------------------------------------------------- */

struct object *body_make(int32_t model, int32_t without_pivot) {
    const struct model_file *file = &g_model_files[model];
    struct object *body = model_object_new_as_process(numbered_model(model));
    if (!body) return NULL;
    body->place = body->speed = (struct point){0, 0, 0};
    memset(body->angles, 0, sizeof body->angles);
    memset(body->turning, 0, sizeof body->turning);
    object_place_to_fixed(body);
    body->sight_radius = 240;
    body_turns_by_quaternions_as_process(body, TRACK_BODY);
    body->floor_kind = 0;
    body->color_age = 0;
    body->climbed = 0;
    body->lowered = file->lowered;
    body->voice = file->voice;
    body->radius = file->radius;
    body->hips_place[1] = file->hips;
    if (!without_pivot) body_add_pivot(body);
    return body;
}

/* Puts a joint between the root and the pelvis, and with that above all limbs. */
void body_add_pivot(struct object *object) {
    struct part *pivot = part_new();
    if (!pivot) return;
    pivot->limb = LIMB_PIVOT;
    memset(pivot->place, 0, sizeof pivot->place);
    pivot->point_count = pivot->first_point = 0;
    pivot_reset(pivot);
    if (object->limbs[LIMB_PELVIS]) part_put_above(AT(struct part, object->limbs[LIMB_PELVIS]), pivot);
}

void pivot_reset(struct part *pivot) {
    memset(pivot->angles, 0, sizeof pivot->angles);
    pivot->find_matrix = FUNCTION(part_matrix_zyx);
}

void body_hang(struct character *character, int32_t model, int32_t limb, int32_t on, const struct short_vector *place,
               const struct short_vector *angles) {
    body_hang_now(character, model, limb, on, place, angles);
}

/* A body can have lost the limb that something is to hang on. This is the next one that it still has, on the way inwards, or -1.
 * After a whole arm that is the other one. */
static int32_t limb_left(const struct object *body, int32_t limb) {
    const int16_t *it = g_limbs_inward;
    while (*it >= 0 && *it != limb) it++;
    while (*it >= 0 && !body->limbs[*it]) it++;
    return *it;
}

void body_hang_now(struct character *character, int32_t model, int32_t limb, int32_t on, const struct short_vector *place,
                   const struct short_vector *angles) {
    struct object *body = AT(struct object, character->object);
    if (!body->limbs[on]) {
        on = limb_left(body, on);
        if (on < 0) return;
    }
    struct part *part = part_new();
    if (!part) return;
    /* An object is made for the thing, only to see which meshes it has. */
    struct object *thing = model_object_new_as_process(numbered_model(model));
    if (!thing) {
        part_free(part);
        return;
    }
    part->mesh = ((struct item_object *)thing)->meshes;
    part->point_count = part->first_point = -1;
    part->find_matrix = FUNCTION(part_matrix_yxz);
    part->limb = limb;
    part->place[0] = place->x;
    part->place[1] = place->y;
    part->place[2] = place->z;
    part->angles[0] = angles->x;
    part->angles[1] = angles->y;
    part->angles[2] = angles->z;
    part->spot_wanted = 0;
    object_free(thing);
    body->limbs[limb] = ADDRESS(part);
    part_hang_as_process(part, AT(struct part, body->limbs[on]));
}

void body_take_off(struct character *character, int32_t limb) { body_take_off_now(character, limb); }

void body_take_off_now(struct character *character, int32_t limb) {
    struct object *body = AT(struct object, character->object);
    struct part *part = AT(struct part, body->limbs[limb]);
    if (!part) return;
    body->limbs[limb] = 0;
    part_take_off_as_process(part);
    part_free(part);
}

/* ---- shadows ---------------------------------------------------------------------------------------------------------- */

void shadow_make(struct character *character) {
    enum { DARKENS = 2 };                               /* the way of blending: the texture is taken away from what is there */
    struct object *object = model_object_new_as_process(numbered_model(SHADOW_MODEL));
    struct object *body = AT(struct object, character->object);
    body->shadow = ADDRESS(object);
    if (!object) return;
    object->id = SHADOW_OBJECT;
    object->draw = object->draws_as = FUNCTION(shadow_draw);
    object_add_last(object);
    object->sight_radius = 256;
    struct shadow *shadow = (struct shadow *)object;
    shadow->of = ADDRESS(body);
    const struct model_face *face = AT(struct model_face, AT(struct mesh, shadow->mesh)->faces);
    struct texture *texture = &g_textures[face->texture];
    int32_t page = texture->texture_page;
    texture->texture_page = GetTPage(page >> 7 & 3, DARKENS, (page & 31) << 6, (page << 4 & 0x100) + (page >> 2 & 0x200));
}

void shadow_place(struct object *object, int32_t floor, int32_t keep_height) {
    struct object *it = AT(struct object, object->shadow);
    if (!it) return;
    it->place.x = object->place.x;
    it->place.z = object->place.z;
    if (!keep_height) it->place.y = ((struct shadow *)it)->floor = floor;
    it->angles[0] = it->angles[2] = 0;
    it->angles[1] = object->angles[1];
    it->speed = (struct point){0, 0, 0};
    object_place_to_fixed(it);
}
