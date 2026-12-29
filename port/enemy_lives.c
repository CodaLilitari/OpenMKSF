/* The lives of the enemies: how one becomes a character, his process, and what happens when he is hit or dies.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "enemy_lives.h"

#include "animation_scripts.h"
#include "bearings.h"
#include "behaviors.h"
#include "behaviors_by_kind.h"
#include "character_making.h"
#include "character_movement.h"
#include "enemy_posts.h"
#include "experience.h"
#include "fight_moves.h"
#include "floor_plans.h"
#include "game_sounds.h"
#include "heap.h"
#include "inventory.h"
#include "lengths_and_blends.h"
#include "no_face.h"
#include "objects.h"
#include "process.h"
#include "script_cues.h"
#include "walls_and_floors.h"

static const struct level *this_level(void) { return AT(const struct level, AT(const struct level_file, g_level)->level); }
static const struct point *place_of(const struct character *character) { return &object_of(character)->place; }

/* ---- how one comes to be there ------------------------------------------------------------------------------------------- */

void enemy_set_up(struct character *character) {
    character->played_by = PLAYED_BY_COMPUTER;
    character->blocks = g_character_kinds[character->who].blocks;
    character->behavior = BEHAVIOR_ORDERS;
    character->behavior_frames = 0;
    character->alert = 0;
    character->tries = 0;
    character->unused_114 = 0;
    character->unused_18A[0] = character->unused_18A[1] = 0;
    character->on_death = FUNCTION(enemy_dies);
    character->held = 0;
    character->stunned_frames = 0;
    character->spared = 0;
    character->goes = 0;
    character->small_charge = 0;
    character->unseen = 0;
    character->in_kombo = 0;
    character->kombo_hits = 0;
    character->kombo_ends = 0;
    character->kombo_victim = 0;
    character->dies_after_kombo = 0;
    character->outlived_kombo = 0;
    struct character *player = the_player();            /* His last victim can have been at the same place in memory. */
    if (player && player->kombo_victim == ADDRESS(character)) player->kombo_victim = 0;
    if (character->mind) mind_reset(AT(struct mind, character->mind));
}

static void put_at(struct object *object, int32_t x, int32_t y, int32_t z) {
    object->place = (struct point){x, y, z};
    object_place_to_drawn(object);
    object_place_to_fixed(object);
}

CHECK_WITH(enemy_make, "g_free_characters_list->mind=0", "g_free_characters=0", "g_free_blocks.next=0")
struct character *enemy_make(uint32_t storey, int32_t who, int32_t x, int32_t y, int32_t z) {
    enum { STACK_WORDS = 500 };
    struct character *character = character_new();
    if (!character) return NULL;
    if (!character_set_up(character, who)) {
        heap_free(character);
        return NULL;
    }
    struct object *object = object_of(character);
    character->down = 0;
    character->times_down = 0;
    character->passes_others = 0;
    character->shove = character->speed = object->speed = (struct point){0, 0, 0};
    memset(character->turning, 0, sizeof character->turning);
    enemy_set_up(character);
    character->has_note = 0;
    character->state = STATE_FALLS;                     /* until he stands on the floor */
    object->id = ENEMY_OBJECT;
    object->flags = 0;
    put_at(AT(struct object, object->shadow), x, y, z);
    put_at(object, x, y, z);
    object_add(object);
    character->process =
        ADDRESS(process_start_with(ENEMY_PROCESS, FUNCTION(enemy_process), STACK_WORDS, ADDRESS(character), 0, 0, 0));
    character->drops = DROPS_NOTHING;
    if (character->mind) mind_begin(character, x, z, storey);
    character_add(character);
    return character;
}

/* What happens when he is hit and when he dies. Most of them have the same. */
static void choose_ends(struct character *character, const struct enemy *enemy) {
    character->on_hit = FUNCTION(enemy_takes_hit);
    switch (enemy->who) {
    case WHO_THUG_WHO_COMES_AGAIN:
        character->on_death = FUNCTION(enemy_dies_and_another_comes);
        break;
    case WHO_BIKINI:
    case WHO_BIKINI_YELLOW:
    case WHO_XIAN:
        character->on_hit = FUNCTION(careless_takes_hit);
        break;
    case WHO_BIKINI_SILVER:
        character->on_hit = FUNCTION(silver_takes_hit);
        break;
    case WHO_PRISONER:
    case WHO_PRISONER_BK:
    case WHO_PRISONER_BL:
        character->on_hit = FUNCTION(prisoner_takes_hit);
        break;
    case WHO_KANO:
    case WHO_NO_FACE:
    case WHO_TREMOR:
        g_warehouse_boss = BOSS_FIGHTS;
        character->alert = 0;
        character->on_death = FUNCTION(boss_dies);
        if (enemy->who == WHO_NO_FACE) play_sound(SOUND_MAN_CALLS, &enemy->place);
        break;
    }
}

CHECK_WITH(enemy_make_from_note, "g_free_characters_list->mind=0", "enemy->drops=3")
CHECK_WITH(enemy_make_from_note, "g_free_characters_list->mind=0", "enemy->who=4",
           "g_character_kinds[4].model=g_character_kinds[34].model")
struct character *enemy_make_from_note(struct enemy *enemy) {
    if (!enemy) return NULL;
    struct character *character = enemy_make(enemy->storey, enemy->who, enemy->place.x, enemy->place.y, enemy->place.z);
    if (!character) return NULL;
    character->has_note = 1;
    character->enemy = ADDRESS(enemy);
    character->health = enemy->health;
    character->weapon = enemy->weapon;
    character->weapon_wanted = enemy->weapon;
    goal_set(character, &enemy->goal);
    if (enemy->drops != DROPS_NOTHING) character->drops = enemy->drops;
    if (enemy->alert) {
        character->alert = 1;
        behavior_change(character, BEHAVIOR_APPROACHES);
    } else {                                            /* One who was turning goes on to his next order. */
        const int goes_on = enemy->behavior == BEHAVIOR_GOES || enemy->behavior == BEHAVIOR_WAITS;
        behavior_change(character, goes_on ? enemy->behavior : BEHAVIOR_ORDERS);
    }
    choose_ends(character, enemy);
    return character;
}

/* ---- his process --------------------------------------------------------------------------------------------------------- */

/* What he keeps in mind for his shadow: how high he was in the last frame, and the floor that was last found below him. It stays
 * there while none is. */
struct shadow_height { int32_t his, floor; };

/* While he goes up or down the shadow has to be looked for, else it only follows him. */
static void shadow_follow(const struct character *character, struct shadow_height *height) {
    struct object *object = object_of(character);
    if (object->place.y == height->his) {
        struct object *shadow = AT(struct object, object->shadow);
        shadow->place.x = object->place.x;
        shadow->place.z = object->place.z;
        return;
    }
    enum { FROM_ABOVE = -100 };
    height->his = object->place.y;
    const int is_on_ground = character->mode == MODE_GROUND;
    if (!is_on_ground) floor_under(&object->place, &height->floor, FROM_ABOVE);
    shadow_place(object, is_on_ground ? height->his : height->floor, 0);
}

/* A frame of his life. 1 if he is to have another one at once: then he has slept in between. */
static int live(struct character *character, struct shadow_height *height) {
    enum { BELOW_ALL = 20000, STACK_WORDS = 124, REST_FRAMES = 120 };
    if (place_of(character)->y > BELOW_ALL) {           /* He has fallen out of the level: the player gets his points. */
        character->presence = PRESENCE_WAITS;
        character->health = 0;
        process_start_with(SHOTS_PROCESS, FUNCTION(beaten_points_process), STACK_WORDS, character->who, 0, 0, 0);
        return 0;
    }
    if (character->stunned_frames > 0) {
        character->stunned_frames--;
        character->flags = (character->flags | FLAG_CAN_BLOCK) & ~(FLAG_BLOCKS | FLAG_UNUSED);
    }
    if (character->presence != PRESENCE_ACTS) {
        character->presence = PRESENCE_WAITS;
        return 0;
    }
    if (object_of(character)->flags & OBJECT_WAITS) {
        process_sleep(REST_FRAMES);
        object_of(character)->flags &= ~OBJECT_WAITS;
        return 1;
    }
    object_of(character)->flags &= ~(OBJECT_HIDDEN | OBJECT_STANDS_STILL);
    character->passes_others = 0;
    character->last_state = character->state;
    behavior_run(character);
    character_move(character);
    character_choose_move(character);
    shadow_follow(character, height);
    return 0;
}

CHECK_WITH(enemy_process, "character->object->flags|=4")
void enemy_process(struct character *character) {
    if (the_player()->kombo_victim == ADDRESS(character)) fault(301);
    nothing_as_character_begins();
    character->mode = MODE_GROUND;
    character->shots = 0;
    character->break_frames = 0;
    character->flags |= FLAG_CAN_ACT;
    const struct script_set *scripts = AT(const struct script_set, character->scripts);
    animation_start(object_of(character), *AT(const ref, scripts->tables[TRACK_BODY]), TRACK_BODY);
    const int32_t y = place_of(character)->y;
    struct shadow_height height = {.his = y + 100, .floor = UNSET(y)};     /* another one than his own, so that the shadow is put there */
    for (;;) {
        process_sleep(1);
        while (live(character, &height)) continue;
    }
}

/* ---- when he is hit ------------------------------------------------------------------------------------------------------ */

void enemy_takes_hit(struct character *victim, struct character *by, int32_t hurt_by, int32_t damage) {
    (void)damage;
    if (is_player(victim)) {
        if (by->behavior >= BEHAVIOR_APPROACHES && by->behavior <= BEHAVIOR_KEEPS_OFF) enemy_forget_blows(victim, by);
        return;
    }
    alarm_keep_up(place_of(by), g_alarm_frames_of_hit);
    enemy_becomes_alert(victim);
    victim->hurt_by = hurt_by;
    victim->tries = 0;
    victim->flags2 &= ~(FLAG2_KEEPS_HEIGHT | FLAG2_PASSES_WALLS);
    if (hurt_by == HURT_BY_SHOT) {
        const int is_far = characters_apart(victim, the_player()) >= g_shoots_back_distance;
        behavior_change(victim, is_far ? BEHAVIOR_SHOOTS : BEHAVIOR_FIGHTS);
    } else if (hurt_by == HURT_BY_BLAST) {
        behavior_change(victim, BEHAVIOR_SHOOTS);
    }
    if (victim->behavior == BEHAVIOR_APPROACHES || victim->behavior == BEHAVIOR_KEEPS_OFF)
        behavior_change(victim, BEHAVIOR_FIGHTS);
    if (victim->behavior == BEHAVIOR_FIGHTS) enemy_answer_blow(victim);
    else enemy_take_stance(victim, g_stance_frames);
    character_turn_about(victim, place_of(by));
}

/* ---- when he dies -------------------------------------------------------------------------------------------------------- */

void enemy_dies_with_nothing(struct character *character, int32_t reaction) {
    character->reaction = reaction;
    level_event_death(character);
}

void enemy_dies(struct character *character, int32_t reaction) {
    enum { HEIGHT = 50 };
    enemy_dies_with_nothing(character, reaction);
    const struct carried_item *drops = AT(const struct carried_item, this_level()->drops);
    if (character->drops == DROPS_NOTHING || !drops) return;
    const struct carried_item *item = &drops[character->drops];
    const struct point *place = place_of(character);
    item_place(item->item, item->marks, place->x, place->y - HEIGHT, place->z);
    character->drops = DROPS_NOTHING;
}

/* Quin has enemy_dies now, but perhaps was a boss once. */
void boss_dies(struct character *character, int32_t reaction) {
    enemy_dies(character, reaction);
    if (character->who == WHO_QUIN || character->who == WHO_NO_FACE) g_warehouse_boss = BOSS_IS_DEAD;
}

/* His post counts as empty. */
void enemy_dies_and_another_comes(struct character *character, int32_t reaction) {
    enemy_dies_with_nothing(character, reaction);
    const struct enemy *enemy = AT(const struct enemy, character->enemy);
    if (!enemy) return;
    const struct enemy_posts *posts = AT(const struct enemy_posts, this_level()->posts);
    struct enemy_post *post = &AT(struct enemy_post, AT(const struct enemy_area, posts->areas)[g_area].posts)[enemy->post];
    if (post->made) post->made--;
}

/* ---- off and on ---------------------------------------------------------------------------------------------------------- */

void character_switch_off(struct character *character) {
    object_of(character)->flags |= OBJECT_HIDDEN | OBJECT_STANDS_STILL | OBJECT_WAITS;
}

void character_switch_on(struct character *character) {
    object_of(character)->flags &= ~(OBJECT_HIDDEN | OBJECT_STANDS_STILL | OBJECT_WAITS);
}
