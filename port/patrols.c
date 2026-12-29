/* What enemies do as long as they have not noticed the player: they follow orders.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "patrols.h"

#include "animation_scripts.h"
#include "attacks_and_deaths.h"
#include "bearings.h"
#include "behaviors.h"
#include "distances_and_directions.h"
#include "floor_plans.h"
#include "game_sounds.h"
#include "inventory.h"
#include "objects.h"
#include "particles.h"
#include "process.h"

static struct enemy *note_of(const struct character *character) { return AT(struct enemy, character->enemy); }

/* His next command begins where the script is now. */
static void done(struct character *character) { note_of(character)->order = g_script; }

static void stand(struct character *character) {
    character->state = STATE_STANDS;
    character->pace = PACE_NONE;
    character->wants_way = 0;
    character->way = 0;
}

/* ---- commands ---------------------------------------------------------------------------------------------------------- */

void patrol_die(struct character *character) {
    fault(160);
    character->health = 0;
    character_death(object_of(character), 0, 0);
}

void patrol_count_0(struct character *character) {
    note_of(character)->count = 0;
    done(character);
}

void patrol_stand(struct character *character) {
    stand(character);
    done(character);
}

void patrol_count_random(struct character *character, int16_t below) {
    note_of(character)->count = random_below(below);
    done(character);
}

void patrol_wait(struct character *character, int16_t frames) {
    if (frames > 0) note_of(character)->count = frames;
    behavior_change(character, BEHAVIOR_WAITS);
    done(character);
}

/* The count says how many frames the way takes him, at 8 in each. */
static void walk_to_goal(struct character *character, uint8_t storey, int32_t distance) {
    AT(struct mind, character->mind)->storey = storey;
    note_of(character)->goal = character->goal;
    note_of(character)->count = distance >> 3;
    character->goal_distance = distance + 32;
    behavior_change(character, BEHAVIOR_GOES);
    done(character);
}

void patrol_walk_to_cell(struct character *character, uint8_t storey) {
    const struct point *here = &object_of(character)->place;
    struct plan_cell cell = {0};
    cell.row = script_half();
    cell.column = script_half();
    place_of_cell(&cell, &character->goal, storey);
    character->goal.y = here->y;
    walk_to_goal(character, storey, distance_roughly(here, &character->goal));
}

void patrol_walk_to_xz(struct character *character, uint8_t storey) {
    const struct point *here = &object_of(character)->place;
    character->goal.z = script_half();
    character->goal.x = script_half();
    character->goal.y = here->y;
    walk_to_goal(character, storey, distance_roughly(here, &character->goal));
}

void patrol_walk_to(struct character *character, int16_t storey) {
    character->goal.x = script_word();
    character->goal.y = script_word();
    character->goal.z = script_word();
    note_of(character)->storey = storey;
    walk_to_goal(character, storey, distance_exactly(&object_of(character)->place, &character->goal));
}

void patrol_count_cell(struct character *character, uint16_t storey) {
    uint16_t column = script_half(), row = script_half();
    note_of(character)->count = cell_is_free(storey, column, row);
    done(character);
}

void patrol_call(struct character *character, int16_t argument) {
    ref function = script_word();
    done(character);
    CALL(function, ADDRESS(character), argument);
}

static void read_words(uint32_t *words, int count) {
    for (int i = 0; i < count; i++) words[i] = script_word();
}

/* The check has a script of its own for these two. */
CHECK_WITH(patrol_call_3, "g_script=&g_messages", "g_messages[0]=smoke_puff_at", "g_messages[1]=100", "g_messages[2]=-50",
           "g_messages[3]=300")
void patrol_call_3(struct character *character, int16_t argument) {
    ref function = script_word();
    uint32_t more[3];
    read_words(more, 3);
    done(character);
    CALL(function, character->enemy, argument, more[0], more[1], more[2]);
}

CHECK_WITH(patrol_call_6, "g_script=&g_messages", "g_messages[0]=flame_throw_at", "g_messages[1]=100", "g_messages[2]=-50",
           "g_messages[3]=300", "g_messages[4]=10", "g_messages[5]=20", "g_messages[6]=30")
void patrol_call_6(struct character *character, int16_t argument) {
    ref function = script_word();
    uint32_t more[6];
    read_words(more, 6);
    done(character);
    CALL(function, character->enemy, argument, more[0], more[1], more[2], more[3], more[4], more[5]);
}

static void jump_if(struct character *character, int holds) {
    ref to = script_word();
    note_of(character)->order = holds ? to : g_script;
}

void patrol_jump(struct character *character) { jump_if(character, 1); }
void patrol_jump_plus(struct character *character, int16_t bytes) { note_of(character)->order = script_word() + bytes; }

static int16_t count_of(const struct character *character) { return note_of(character)->count; }

void patrol_jump_if(struct character *character, int16_t count) { jump_if(character, count_of(character) == count); }
void patrol_jump_if_not(struct character *character, int16_t count) { jump_if(character, count_of(character) != count); }
void patrol_jump_if_less(struct character *character, int16_t count) { jump_if(character, count_of(character) < count); }
void patrol_jump_if_more(struct character *character, int16_t count) { jump_if(character, count_of(character) > count); }
void patrol_jump_if_not_more(struct character *character, int16_t count) { jump_if(character, count_of(character) <= count); }
void patrol_jump_if_not_less(struct character *character, int16_t count) { jump_if(character, count_of(character) >= count); }

/* ---- what ORDER_CALL calls --------------------------------------------------------------------------------------------- */

void enemy_take_pose(struct character *character, int16_t pose) {
    enum { CHANCES = 10000, POSES = 13 };
    if (pose == POSE_NONE) {
        character->state = STATE_STANDS;
        character->pace = PACE_NONE;
        character->side = 0;
        character->way = 0;
    } else if (pose == POSE_STANDS_ABOUT) {
        stand(character);
        character->flags2 |= FLAG2_STANDS_ABOUT;
        character->behavior_frames = pose;              /* The original takes its number for a time. */
        behavior_change(character, BEHAVIOR_WAITS);
    } else {
        character->pose = pose >= 0 && pose < POSE_STANDS_ABOUT ? pose : random_below(CHANCES) % POSES;
        character->behavior_frames = 0;
        character->flags2 |= FLAG2_POSES;
        stand(character);
    }
}

void patrol_turn_to(struct character *character, int16_t angle) {
    note_of(character)->count = angle;
    character_turn(character, angle);
    behavior_change(character, BEHAVIOR_TURNS);
}

void patrol_walk_to_player(struct character *character) {
    const struct point *place = &object_of(the_player())->place;
    int32_t storey = storey_at(place);
    struct plan_cell cell = {0};
    cell_of_place(place, &cell, storey);
    mind_send(character, cell.column, cell.row, storey);
    behavior_change(character, BEHAVIOR_GOES);
}

void patrol_nothing(void) {}
void patrol_stop(struct character *character) { stand(character); }

/* ---- items ------------------------------------------------------------------------------------------------------------- */

enum { ABOVE_FLOOR = 50 };                              /* there an item floats, */
enum { PUFF = 48 };                                     /* and it comes and goes with so much smoke */

static const struct carried_item *level_drops(void) {
    return AT(const struct carried_item, AT(struct level, AT(struct level_file, g_level)->level)->drops);
}

void patrol_leave_item(const struct character *character, int16_t number) {
    const struct carried_item *drops = level_drops();
    if (!drops) return;
    const struct point *place = &object_of(character)->place;
    item_place(drops[number].item, drops[number].marks, place->x, place->y - ABOVE_FLOOR, place->z);
}

/* A mistake of the original: it takes the marks that it looks for as a number with a sign, so that it never finds 8000h and
 * above. */
static int is_that_item(const struct object *object, const struct carried_item *what, const struct point *place) {
    const struct item_object *item = (const struct item_object *)object;
    int16_t marks = what->marks;
    return item->id & ITEM_OBJECT && item->item == what->item && item->marks == marks &&
           item->place.x == place->x && item->place.y == place->y && item->place.z == place->z;
}

CHECK_WITH(item_appears, "number=0", "x=100", "y=100", "g_objects->id=0x40002", "g_objects->place.x=100",
           "g_objects->place.y=50", "g_objects->place.z=0", "g_objects->limbs[2]=g_level->level->drops->item")
void item_appears(const struct enemy *enemy, int16_t number, int32_t x, int32_t y, int32_t z) {
    (void)enemy;
    const struct carried_item *drops = level_drops();
    const struct point place = {x, y - ABOVE_FLOOR, z};
    if (!drops) return;
    for (ref at = g_objects; at; at = AT(struct object, at)->next)
        if (is_that_item(AT(struct object, at), &drops[number], &place)) return;
    item_place(drops[number].item, drops[number].marks, place.x, place.y, place.z);
    smoke_puff(&place, PUFF);
}

/* It has a mistake: it goes on from the object that it has just freed, and that is on another list then. */
CHECK_WITH(item_vanishes, "number=0", "x=100", "y=100", "g_objects->id=0x40002", "g_objects->place.x=100",
           "g_objects->place.y=50", "g_objects->place.z=0", "g_objects->limbs[2]=g_level->level->drops->item")
void item_vanishes(const struct enemy *enemy, int16_t number, int32_t x, int32_t y, int32_t z) {
    enum { SOUND_VANISHES = 82 };
    (void)enemy;
    const struct carried_item *drops = level_drops();
    const struct point place = {x, y - ABOVE_FLOOR, z};
    if (!drops) return;
    for (ref at = g_objects; at; at = AT(struct object, at)->next) {
        struct object *object = AT(struct object, at);
        if (!is_that_item(object, &drops[number], &place)) continue;
        play_sound(SOUND_VANISHES, &object->place);
        object_free(object);
        smoke_puff(&place, PUFF);
    }
}

void patrol_play_sound(const struct enemy *enemy, int16_t sound) { play_sound(sound, &enemy->place); }

/* ---- fire and smoke ---------------------------------------------------------------------------------------------------- */

static void start_in_place_of(int32_t process_id, ref entry, int32_t x, int32_t y, int32_t z) {
    struct process *before = process_find(process_id);
    if (before) process_free(before);
    process_start_with(process_id, entry, 500, 0, x, y, z);
}

void fire_start(const struct enemy *enemy, int16_t process_id, int32_t x, int32_t y, int32_t z) {
    (void)enemy;
    start_in_place_of(process_id, FUNCTION(fire_process), x, y, z);
}

void smoke_start(const struct enemy *enemy, int16_t process_id, int32_t x, int32_t y, int32_t z) {
    (void)enemy;
    start_in_place_of(process_id, FUNCTION(smoke_process), x, y, z);
}

void smoke_start_short(const struct enemy *enemy, int16_t process_id, int32_t x, int32_t y, int32_t z) {
    (void)enemy;
    start_in_place_of(process_id, FUNCTION(smoke_short_process), x, y, z);
}

void smoke_start_loud(const struct enemy *enemy, int16_t process_id, int32_t x, int32_t y, int32_t z) {
    (void)enemy;
    start_in_place_of(process_id, FUNCTION(smoke_loud_process), x, y, z);
}

void smoke_end_loud(const struct enemy *enemy, int16_t process_id, int32_t x, int32_t y, int32_t z) {
    (void)enemy;
    start_in_place_of(process_id, FUNCTION(smoke_loud_end_process), x, y, z);
}

static void smoke_for(const struct point *place, int puffs) {
    enum { FRAMES_BETWEEN = 10 };
    for (int i = 0; i < puffs; i++) {
        smoke_puff(place, PUFF);
        process_sleep(FRAMES_BETWEEN);
    }
}

void fire_process(int32_t unused, int32_t x, int32_t y, int32_t z) {
    const struct point place = {x, y, z};
    (void)unused;
    for (int i = 0; i < 50; i++) {
        particle_put(&place, PARTICLE_FIRE);
        smoke_for(&place, 1);
    }
    smoke_for(&place, 5);
    process_end();
}

void smoke_process(int32_t unused, int32_t x, int32_t y, int32_t z) {
    (void)unused;
    smoke_for(&(const struct point){x, y, z}, 75);
    process_end();
}

void smoke_short_process(int32_t unused, int32_t x, int32_t y, int32_t z) {
    (void)unused;
    smoke_for(&(const struct point){x, y, z}, 5);
    process_end();
}

/* The nearer the player is, the louder. Only x and z count for that. */
static int32_t smoke_volume(const struct point *place) {
    enum { LOUDEST = 120 };
    const struct point *player = &object_of(the_player())->place;
    int32_t volume = LOUDEST - (flat_length(place->x - player->x, place->z - player->z) >> 5);
    return volume < 0 ? 0 : volume;
}

void smoke_loud_process(int32_t unused, int32_t x, int32_t y, int32_t z) {
    const struct point place = {x, y, z};
    (void)unused;
    play_sound(SMOKE_SOUND, NULL);
    g_sounds_broken_off = 0;
    for (int i = 0; i < 375; i++) {
        int32_t volume = smoke_volume(&place);
        if (g_sounds_broken_off) {
            g_sounds_broken_off = 0;
            stop_sound(SMOKE_SOUND);
            play_sound(SMOKE_SOUND, NULL);
        }
        sound_group_volume(GROUP_MACHINES, 0, volume);
        smoke_puff(&place, PUFF);
        process_sleep(2);
    }
    stop_sound(SMOKE_SOUND);
    process_end();
}

void smoke_loud_end_process(int32_t unused, int32_t x, int32_t y, int32_t z) {
    (void)unused;
    smoke_for(&(const struct point){x, y, z}, 5);
    stop_sound(SMOKE_SOUND);
    process_end();
}

/* ---- effects ----------------------------------------------------------------------------------------------------------- */

void smoke_puff_at(const struct enemy *enemy, int16_t size, int32_t x, int32_t y, int32_t z) {
    (void)enemy;
    smoke_puff(&(const struct point){x, y, z}, size);
}

void flash_put_at(const struct enemy *enemy, int16_t kind, int32_t x, int32_t y, int32_t z) {
    (void)enemy;
    flash_put(&(const struct point){x, y, z}, kind);
}

void flash_put_drifting_at(const struct enemy *enemy, int16_t kind, int32_t x, int32_t y, int32_t z) {
    (void)enemy;
    flash_put_drifting(&(struct point){x, y, z}, kind);
}

void particle_put_at(const struct enemy *enemy, int16_t kind, int32_t x, int32_t y, int32_t z) {
    (void)enemy;
    particle_put(&(const struct point){x, y, z}, kind);
}

void flame_throw_at(const struct enemy *enemy, int32_t unused, int32_t x, int32_t y, int32_t z,
                    int16_t way_x, int16_t way_y, int16_t way_z) {
    (void)enemy;
    (void)unused;
    flame_throw(&(const struct point){x, y, z}, &(const struct short_vector){way_x, way_y, way_z, 0});
}
