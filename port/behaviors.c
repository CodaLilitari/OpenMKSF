/* Behaviors: what enemies make of what they see, and what they do next.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "behaviors.h"

#include <stdlib.h>

#include "animation_scripts.h"
#include "bearings.h"
#include "floor_plans.h"
#include "game_loop.h"
#include "game_sounds.h"
#include "patrols.h"
#include "process.h"
#include "script_cues.h"
#include "vector_math.h"

enum { FISTS_REACH = 192 };

static const struct point *place_of(const struct character *character) { return &object_of(character)->place; }
static const struct point *player_place(void) { return place_of(the_player()); }
static struct mind *mind_of(const struct character *character) { return AT(struct mind, character->mind); }
static int32_t patience_of(const struct character *character) { return g_character_kinds[character->who].patience; }

/* ---- which behavior ------------------------------------------------------------------------------------------------------ */

/* It has nothing to do, and goes on looking where it looks. */
static void stand(struct character *character) {
    character->state = STATE_STANDS;
    character->wants_side = character->side = 0;
    character->wants_way = character->way = 0;
    character->turns_to = object_of(character)->angles[1];
}

static void end_pose(struct character *character) { character->flags2 &= ~(FLAG2_STANDS_ABOUT | FLAG2_POSES); }

CHECK_WITH(behavior_run, "character->health=0", "character->state=4", "character->mode=1", "character->stunned_frames=0",
           "character->flags|=1")
void behavior_run(struct character *character) {
    character->flags2 &= ~(FLAG2_KEEPS_HEIGHT | FLAG2_PASSES_WALLS);
    if (!(character->flags & FLAG_CAN_ACT) || character->stunned_frames) return;
    if (character->mode == MODE_AIR) {
        character->state = STATE_FALLS;
        character->flags &= ~FLAG_HOLDS_ON;
        return;
    }
    if (character->mode == MODE_HOLDS) {
        character->state = STATE_FALLS;
        character->mode = MODE_AIR;
        return;
    }
    if (character->mode == MODE_GROUND && character->state == STATE_FALLS) stand(character);
    if (character->health <= 0) {
        if (character->state == STATE_LANDS) stand(character);
        return;
    }

    if (character->behavior >= BEHAVIOR_COUNT || character->alert > 1 || character->who >= WHO_COUNT) {
        /* That never happens. */
        character->behavior = BEHAVIOR_ORDERS;
        enemy_becomes_calm(character);
        character->who = WHO_NEW_THUG_2;
    }
    const ref *behaviors = AT(const ref, g_behaviors_of[character->who]);
    const ref behavior = behaviors[character->behavior * 2 + character->alert];
    if (!behavior) {
        fault(40);
        return;
    }
    g_behavior_now = behavior;
    CALL(behavior, ADDRESS(character));
}

void behavior_change(struct character *character, int32_t to) {
    if (character->behavior == to) return;
    character->behavior = to;
    switch (to) {
    case BEHAVIOR_GOES:
        character->tries = 0;
        character->decision_frames = 0;
        character->behavior_frames = 0;
        if (character->alert) break;
        character->flags &= ~FLAG_SIDESTEPS;
        enemy_leave_stance(character);
        break;
    case BEHAVIOR_WAITS:
        character->decision_frames = 0;
        character->tries = 0;
        if (character->alert) mind_forget_way(character);
        else enemy_leave_stance(character);
        break;
    case BEHAVIOR_TURNS:
        if (character->alert) mind_forget_way(character);
        character->tries = 0;
        character->decision_frames = 0;
        end_pose(character);
        break;
    case BEHAVIOR_APPROACHES:
    case BEHAVIOR_SHOOTS:
        character->behavior_frames = 0;
        character->tries = 0;
        end_pose(character);
        break;
    case BEHAVIOR_FIGHTS:
        enemy_take_stance(character, g_stance_frames);
        character->decision_frames = 0;
        break;
    case BEHAVIOR_KEEPS_OFF:
        end_pose(character);
        if (character->alert) {
            enemy_take_stance(character, g_stance_frames);
            character->behavior_frames = 0;
            character->decision_frames = patience_of(character);
        } else {
            character->tries = 0;
        }
        break;
    }
}

void enemy_becomes_alert(struct character *character) { character->alert = 1; }
void enemy_becomes_calm(struct character *character) { character->alert = 0; }

/* ---- the alarm ----------------------------------------------------------------------------------------------------------- */

void alarm_tick(void) {
    if (g_known_of_player.alarm_frames) g_known_of_player.alarm_frames--;
}

static int is_woman(int32_t who) {
    return (who >= WHO_FIRST_WOMAN && who <= WHO_LAST_WOMAN) || who == WHO_XIAN || who == WHO_TASIA;
}

void alarm_raise(const struct character *by, const struct point *place, uint16_t frames) {
    if (!g_known_of_player.alarm_frames && !is_woman(by->who)) play_sound(SOUND_MAN_CALLS, place_of(by));
    g_known_of_player.seen_at = *place;
    g_known_of_player.alarm_frames = frames;
}

void alarm_keep_up(const struct point *place, uint16_t frames) {
    g_known_of_player.seen_at = *place;
    if (g_known_of_player.alarm_frames < g_alarm_frames) g_known_of_player.alarm_frames += frames;
}

uint16_t alarm_left(void) { return g_known_of_player.alarm_frames; }

int32_t alarm_is_near(const struct point *place) {
    return g_known_of_player.alarm_frames && distance_roughly(&g_known_of_player.seen_at, place) < g_enemies_notice_within;
}

void alarm_end(void) {
    g_known_of_player.seen_at = (struct point){0, 0, 0};
    g_known_of_player.alarm_frames = 0;
}

enum { WAY_ROUND = 32 };                                /* so much farther off it can get on its way to a goal */

void goal_from_alarm(struct character *character) {
    if (!alarm_left()) return;
    const struct point *seen_at = &g_known_of_player.seen_at;
    const int32_t distance = distance_exactly(place_of(character), seen_at);
    if (distance >= g_enemies_notice_within || storey_at(seen_at) != storey_at(place_of(character))) return;
    character->goal = *seen_at;
    character->goal_distance = distance + WAY_ROUND;
}

void goal_set(struct character *character, const struct point *place) {
    if (!place) return;
    character->goal = *place;
    character->goal_distance = distance_exactly(place_of(character), &character->goal) + WAY_ROUND;
}

/* ---- calm ---------------------------------------------------------------------------------------------------------------- */

/* The note of somebody who has orders, with what he is at written into it. NULL for the others. */
static struct enemy *note_of(const struct character *character, int32_t behavior) {
    struct enemy *enemy = AT(struct enemy, character->enemy);
    if (!enemy || !enemy->order) return NULL;
    enemy->behavior = behavior;
    return enemy;
}

void calm_follows_orders(struct character *character) {
    if (!character) {
        fault(17);
        return;
    }
    const struct enemy *enemy = note_of(character, BEHAVIOR_ORDERS);
    if (!enemy) return;
    g_script = enemy->order;
    const uint16_t command = script_half();
    const int16_t argument = script_half();
    if (command >= ORDER_COMMANDS) {
        fault(166);
        return;
    }
    g_patrol_command_now = command;
    CALL(g_patrol_commands[command], ADDRESS(character), argument, command);
}

static void next_order(struct character *character) {
    end_pose(character);
    behavior_change(character, BEHAVIOR_ORDERS);
}

static void go_for_player(struct character *character) {
    behavior_change(character, BEHAVIOR_APPROACHES);
    enemy_becomes_alert(character);
}

/* It hears the player, or feels that he is near. After a while it looks that way. */
static int is_curious(const struct character *character, int32_t frames) { return frames > patience_of(character) * 2; }

static void walk_on(struct character *character, const struct enemy *enemy) {
    enum { NEAR = 32 };
    const int32_t distance = distance_exactly(place_of(character), &enemy->goal);
    if (distance < NEAR || distance > character->goal_distance) behavior_change(character, BEHAVIOR_ORDERS);
    else character_stroll_to(character, &enemy->goal, distance, NEAR);
}

void calm_walks(struct character *character) {
    const int sees = !character_cannot_see(character, the_player()), hears = character_can_hear(character, the_player());
    const struct enemy *enemy = note_of(character, BEHAVIOR_GOES);
    if (!enemy) return;
    if (sees) {
        alarm_raise(character, player_place(), g_alarm_frames);
        if (!line_is_blocked(place_of(character), player_place())) {
            go_for_player(character);
            return;
        }
    }
    if (hears) {
        if (is_curious(character, character->tries)) character_turn_to(character, player_place());
        else enemy_take_pose(character, POSE_NONE);
        character->tries++;
    } else {
        walk_on(character, enemy);
    }
}

void calm_walks_without_listening(struct character *character) {
    const int sees = !character_cannot_see(character, the_player());
    const struct enemy *enemy = note_of(character, BEHAVIOR_GOES);
    if (!enemy) return;
    if (sees) {
        alarm_raise(character, player_place(), g_alarm_frames);
        go_for_player(character);
    } else {
        walk_on(character, enemy);
    }
}

void calm_walks_carelessly(struct character *character) {
    const int sees = !character_cannot_see(character, the_player());
    const struct enemy *enemy = note_of(character, BEHAVIOR_GOES);
    if (!enemy) return;
    if (sees) alarm_raise(character, player_place(), g_alarm_frames);
    walk_on(character, enemy);
}

enum { CLOSE = 192 };                                   /* The player is felt within this distance. */

static void feel_player(struct character *character) {
    if (is_curious(character, character->decision_frames)) character_turn_about(character, player_place());
    else character->decision_frames++;
}

static void wait_on(struct character *character, struct enemy *enemy) {
    if (enemy->count > 0) enemy->count--;
    else next_order(character);
}

void calm_waits(struct character *character) {
    const int32_t distance = characters_apart(character, the_player());
    struct enemy *enemy = note_of(character, BEHAVIOR_WAITS);
    if (!enemy) return;
    if (!character_cannot_see(character, the_player())) {
        alarm_raise(character, player_place(), g_alarm_frames);
        go_for_player(character);
    } else if (alarm_is_near(place_of(character))) {
        character_turn_about(character, &g_known_of_player.seen_at);
        go_for_player(character);
    } else if (distance < CLOSE) {
        feel_player(character);
    } else {
        wait_on(character, enemy);
    }
}

void calm_turns(struct character *character) {
    const int32_t distance = characters_apart(character, the_player());
    const struct enemy *enemy = note_of(character, BEHAVIOR_TURNS);
    if (!enemy) return;
    if (!character_cannot_see(character, the_player())) {
        alarm_raise(character, player_place(), g_alarm_frames);
        go_for_player(character);
    } else if (alarm_is_near(place_of(character))) {
        character_turn_about(character, &g_known_of_player.seen_at);
    } else if (distance < CLOSE) {
        feel_player(character);
    } else if (character_turn(character, enemy->count)) {
        next_order(character);
    }
}

/* The careless look up only now and then: in every fourth frame, by the count of their note. */
static int looks_up(const struct enemy *enemy) { return (enemy->count & 3) == 3; }

void calm_waits_carelessly(struct character *character) {
    const int32_t distance = characters_apart(character, the_player());
    struct enemy *enemy = note_of(character, BEHAVIOR_WAITS);
    if (!enemy) return;
    if ((looks_up(enemy) || distance < CLOSE) && !character_cannot_see(character, the_player()))
        alarm_raise(character, player_place(), g_alarm_frames);
    wait_on(character, enemy);
}

/* Here the count is the direction to turn to: with one in four they look up all the time, and with the others never. */
void calm_turns_carelessly(struct character *character) {
    const struct enemy *enemy = note_of(character, BEHAVIOR_TURNS);
    if (!enemy) return;
    if (looks_up(enemy) && !character_cannot_see(character, the_player()))
        alarm_raise(character, player_place(), g_alarm_frames);
    if (character_turn(character, enemy->count)) next_order(character);
}

/* ---- a way out ----------------------------------------------------------------------------------------------------------- */

static int step(struct character *character, int32_t direction, int32_t heading) {
    if (!step_is_free(place_of(character), direction, heading)) return 0;
    character->state = STATE_SIDESTEPS;
    character->flags |= FLAG_SIDESTEPS;
    character->side = g_ways_out[direction].side;
    character->way = g_ways_out[direction].way;
    character->flags2 &= ~FLAG2_PASSES_WALLS;
    return 1;
}

int32_t way_out_around_somebody(struct character *character, int32_t heading) {
    if (character->state != STATE_STANDS || !(character->flags & FLAG_MET_SOMEBODY)) return 0;
    step(character, g_way_out_chances[random_below(sizeof g_way_out_chances / sizeof g_way_out_chances[0])], heading);
    return 1;
}

int32_t way_out_along_wall(struct character *character, int32_t heading) {
    if (character->state != STATE_STANDS || !(character->flags2 & FLAG2_MET_WALL)) return 0;
    step(character, STEP_LEFT + random_below(2), heading);
    return 1;
}

/* ---- alert: looking for him ---------------------------------------------------------------------------------------------- */

int32_t player_is_higher_or_lower(const struct character *character) {
    enum { SAME_HEIGHT = 128 };
    return abs(player_place()->y - place_of(character)->y) > SAME_HEIGHT;
}

int32_t player_is_level_with(const struct character *character) { return place_of(character)->y == player_place()->y; }

int32_t player_is_lost(const struct character *character) {
    (void)character;
    return 0;
}

void alert_calms_down(struct character *character) {
    if (!g_alert_ends) return;
    behavior_change(character, AT(const struct enemy, character->enemy)->behavior);
    enemy_becomes_calm(character);
    enemy_leave_stance(character);
}

void alert_follows(struct character *character) {
    const int32_t distance = characters_apart(character, the_player());
    const int sees = !character_cannot_see(character, the_player());
    const int32_t heading = character_direction(character, the_player());
    if (sees) alarm_raise(character, player_place(), g_alarm_frames);
    if (way_out_around_somebody(character, heading) || way_out_along_wall(character, heading)) return;

    const struct point *here = place_of(character), *there = player_place();
    if (!line_is_blocked(here, there)) {
        if (distance <= FISTS_REACH) character_turn_to(character, there);
        else character_run_to(character, there);
        if (sees) behavior_change(character, BEHAVIOR_APPROACHES);
        return;
    }
    /* First along x and then along z, or the other way round. The original forgets the height of the second corner, so that it
     * may look at the plan of another storey. */
    const struct point corners[] = {{there->x, here->y, here->z}, {here->x, UNSET(here->y), there->z}};
    for (int i = 0; i < 2; i++) {
        if (line_is_blocked(here, &corners[i]) || line_is_blocked(&corners[i], there)) continue;
        character->goal = corners[i];
        character_run_to(character, &corners[i]);
        return;
    }
    behavior_change(character, BEHAVIOR_TURNS);
}

/* Has it look for a way */
static void send(struct character *character, const struct point *goal) {
    const uint8_t storey = storey_at(goal);
    struct plan_cell cell;
    cell_of_place(goal, &cell, storey);
    mind_send(character, cell.column, cell.row, storey);
}

CHECK_WITH(alert_returns, "character->hurt_by=0", "character->mind->lost_frames=5", "g_idle_when_lost=1")
void alert_returns(struct character *character) {
    if (!character_cannot_see(character, the_player())) {
        alarm_keep_up(player_place(), g_alarm_frames);
        if (!line_is_blocked(place_of(character), player_place())) {
            behavior_change(character, BEHAVIOR_APPROACHES);
            return;
        }
    }
    if (character->hurt_by && g_known_of_player.target == ADDRESS(character)) {
        character_turn_to(character, player_place());
        return;
    }

    const struct point *goal = &AT(const struct enemy, character->enemy)->goal;
    const struct point *here = place_of(character);
    struct point partway = {UNSET(here->x), UNSET(here->y), UNSET(here->z)};   /* The original forgets that a cell has no height. */
    if (mind_of(character)->lost_frames) {
        if (g_idle_when_lost) {
            enemy_take_pose(character, POSE_LOOKS_AT_WATCH);
            return;
        }
        if (g_partway_when_lost) {
            const struct mind *mind = mind_of(character);
            place_of_cell_number(mind->way[mind->way_at], &partway, mind->storey);
            goal = &partway;
        }
    }
    if (!character->tries && mind_is_idle(character)) {
        send(character, goal);
        character->tries++;
        mind_of(character)->lost_frames = 0;
        return;
    }
    if (mind_has_arrived(mind_of(character), here, goal)) {
        behavior_change(character, BEHAVIOR_ORDERS);
        return;
    }

    struct point spot;
    mind_next_spot(character, &spot);
    /* The next two are given an answer, 0 or 1, where a direction belongs. So they try steps as if it looked along z. */
    const int32_t faces = character_turn_to(character, &spot);
    if (way_out_around_somebody(character, faces) || way_out_along_wall(character, faces)) return;
    const int32_t distance = character_walk_to(character, &spot);
    character->tries++;
    if (distance == CANNOT_GO) enemy_take_pose(character, POSE_THINKS);
    if (character->tries > g_return_tries) character->tries = 0;
}

/* There was no way to him. If he is somewhere that one can get to, it looks again as soon as he is on the same floor. */
static void wait_for_way(struct character *character) {
    if (place_is_blocked(player_place())) {
        enemy_leave_stance(character);
        character_turn_to(character, player_place());
        enemy_take_pose(character, POSE_THINKS);
        return;
    }
    alarm_keep_up(player_place(), g_alarm_frames);
    if (player_is_higher_or_lower(character)) return;
    mind_of(character)->lost_frames = 0;
    character->tries = 0;
}

CHECK_WITH(alert_searches, "character->tries=20")
CHECK_WITH(alert_searches, "character->mind->lost_frames=5", "g_player->object->place.x=100000")
CHECK_WITH(alert_searches, "character->tries=20", "character->mind->spot_distance=65535", "character->state=2",
           "g_player->object->place.x=character->object->place.x", "g_player->object->place.y=20000",
           "g_player->object->place.z=character->object->place.z")
void alert_searches(struct character *character) {
    enum { TRIES_TO_LISTEN = 11 };
    const int32_t distance = characters_apart(character, the_player());
    const int sees = !character_cannot_see(character, the_player());
    const int32_t heading = character_direction(character, the_player());
    if (sees) alarm_raise(character, player_place(), g_alarm_frames);
    if (!player_is_higher_or_lower(character)) {
        const int is_blocked = line_is_blocked(place_of(character), player_place());
        if (sees && (!is_blocked || distance <= FISTS_REACH)) {
            character->pace = PACE_NONE;
            character->wants_way = character->way = 0;
            character->state = STATE_STANDS;
            behavior_change(character, BEHAVIOR_APPROACHES);
            mind_of(character)->lost_frames = 0;
            return;
        }
        if (!sees && !is_blocked) {
            character_turn(character, heading);
            return;
        }
    }

    if (mind_of(character)->lost_frames) {
        wait_for_way(character);
        return;
    }
    if (!character->tries || mind_is_idle(character)) {
        goal_from_alarm(character);
        send(character, &character->goal);
        character->tries++;
        return;
    }
    if (mind_has_arrived(mind_of(character), place_of(character), &character->goal)) {
        mind_of(character)->lost_frames = 0;
        behavior_change(character, BEHAVIOR_GOES);
        return;
    }
    if (way_out_around_somebody(character, heading) || way_out_along_wall(character, heading)) return;
    struct point spot;
    mind_next_spot(character, &spot);
    enemy_leave_stance(character);
    const int32_t left = character_run_to(character, &spot);
    character->tries++;
    if (left == CANNOT_GO) {
        enemy_take_pose(character, POSE_SMOKES);
        character->tries = 0;
    }
    if (character->tries >= TRIES_TO_LISTEN && character_can_hear(character, the_player()))
        alarm_keep_up(player_place(), g_alarm_frames);
}

/* ---- alert: coming nearer ------------------------------------------------------------------------------------------------ */

static int32_t frames_since_blow(void) { return g_frames - g_known_of_player.blow_began; }

/* The player is busy with somebody else. */
static int player_fights_another(const struct character *character) {
    const struct object *target = AT(const struct object, the_player()->target);
    return target && target->character && target->character != ADDRESS(character);
}

/* Who comes upon a fight does not join in at once. */
static int leaves_him_to_others(const struct character *character) {
    return player_fights_another(character) && frames_since_blow() <= patience_of(character) * 16;
}

/* Whether it goes on waiting */
static int is_patient(struct character *character) {
    if (character->behavior_frames >= patience_of(character)) return 0;
    character->behavior_frames++;
    return 1;
}

static void strike_first(struct character *character, int32_t distance) {
    behavior_change(character, BEHAVIOR_FIGHTS);
    character->flags |= distance < g_kick_distance ? FLAG_LOW_PUNCH : FLAG_LOW_KICK;
    character->tries = 0;
}

CHECK_WITH(alert_approaches, "g_stance_distance=60000", "g_player->target=0")
CHECK_WITH(alert_approaches, "g_stance_distance=60000", "g_player->target=g_player->object",
           "g_known_of_player.blow_began=g_frames")
CHECK_WITH(alert_approaches, "g_stance_distance=60000", "g_player->target=g_player->object",
           "g_known_of_player.blow_began=-100000")
CHECK_WITH(alert_approaches, "character->flags|=0x400000", "character->weapon=0")
void alert_approaches(struct character *character) {
    int32_t distance = characters_apart(character, the_player());
    const int32_t heading = character_direction(character, the_player());
    if (character_cannot_see(character, the_player())) {
        if (player_is_lost(character)) {
            enemy_leave_stance(character);
            behavior_change(character, BEHAVIOR_WAITS);
        } else {
            behavior_change(character, BEHAVIOR_TURNS);
        }
        return;
    }
    alarm_raise(character, player_place(), g_alarm_frames);
    character_turn(character, heading);
    const int he_runs = the_player()->state == STATE_RUNS;
    if (!he_runs && way_out_around_somebody(character, heading)) {
        enemy_take_stance(character, g_stance_frames);
        return;
    }
    if (way_out_along_wall(character, heading)) {
        if (distance < g_stance_distance) enemy_take_stance(character, g_stance_frames);
        return;
    }
    if (line_begins_blocked(place_of(character), player_place())) {
        behavior_change(character, BEHAVIOR_GOES);
        return;
    }

    if (distance <= FISTS_REACH) {
        if (player_is_higher_or_lower(character)) {
            behavior_change(character, BEHAVIOR_TURNS);
            return;
        }
        if (he_runs) character_run_to(character, player_place());
        else if (character->state == STATE_STANDS) character->tries = 0;
    } else if (distance < g_stance_distance) {          /* which is less than its fists reach: that never happens */
        enemy_take_stance(character, g_stance_frames);
        if (leaves_him_to_others(character)) behavior_change(character, BEHAVIOR_KEEPS_OFF);
        else character_walk_to(character, player_place());
    } else {
        distance = character_run_to(character, player_place());
        if (distance == CANNOT_GO && !character->weapon) behavior_change(character, BEHAVIOR_GOES);
    }
    if (is_patient(character)) return;

    const int in_range = character->weapon && distance < g_weapon_kinds[character->weapon].range;
    if (in_range && player_is_level_with(character)) {
        behavior_change(character, BEHAVIOR_SHOOTS);
    } else if (distance > FISTS_REACH) {
        return;
    } else if (leaves_him_to_others(character)) {
        behavior_change(character, BEHAVIOR_KEEPS_OFF);
    } else if (!he_runs || player_fights_another(character)) {
        strike_first(character, distance);
    }
}

void alert_keeps_off(struct character *character) {
    enum { FAR = 400, NEAR = 200 };
    const struct character *player = the_player();
    if (character_cannot_see(character, player)) {
        behavior_change(character, BEHAVIOR_APPROACHES);
        return;
    }
    const int32_t distance = characters_apart(character, player), heading = character_direction(character, player);
    if (player->down || player->health <= 0) {
        character_turn(character, heading);
        return;
    }
    if (way_out_around_somebody(character, heading) || way_out_along_wall(character, heading)) return;

    if (!character->decision_frames) {                  /* It has waited long enough. */
        behavior_change(character, BEHAVIOR_APPROACHES);
        character->behavior_frames = 30;
        stand(character);
        character->heading = character->turns_to;
        character->flags &= ~FLAG_SIDESTEPS;
        return;
    }
    character->decision_frames--;
    if (!character_turn(character, heading)) return;
    if (!character->behavior_frames) {
        if (step(character, STEP_BACK, heading)) character->behavior_frames++;
        return;
    }

    /* To and fro, or round him, and in every other four frames only. Whom he wants to strike comes nearer. */
    const struct object *target = AT(const struct object, player->target);
    const int is_target = target && target->character == ADDRESS(character);
    if (distance > FAR && is_target) {
        character_walk_to(character, player_place());
        return;
    }
    if (distance <= FAR && !(character->decision_frames & 4)) return;
    int32_t direction;
    if (distance <= NEAR) direction = STEP_BACK + random_below(3);
    else if (distance <= FAR && is_target) direction = random_below(4);
    else direction = STEP_LEFT + random_below(2);
    step(character, direction, heading);
}

/* ---- alert: fighting ----------------------------------------------------------------------------------------------------- */

/* g_fight_choices has rows for all, and as many more that only some kinds use. */
enum { CHOICE_BLOCK = 0, CHOICES_OF_SOME = 16 };
enum { CHOICE_FROM_FAR = 7, CHOICE_AGAINST_BLOCK = 18 };
enum { WEAK = 10 };                                     /* so little health is nearly the end */

int32_t fight_choice_count(void) { return sizeof g_fight_choices / sizeof g_fight_choices[0]; }

int32_t blows_are_alike(int32_t last, int32_t now) {
    static const struct { int16_t first, last; } alike[] = {
        {0x2, 0x3}, {0x4, 0x5}, {0x6, 0x7}, {0x8, 0x9}, {0xA, 0xB},                                             /* punches */
        {0x102, 0x105}, {0x110, 0x111}, {0x4106, 0x4107}, {0x4108, 0x4109}, {0x410A, 0x410B}, {0x410C, 0x410D}, {0x410E, 0x410F}
    };
    for (unsigned i = 0; i < sizeof alike / sizeof alike[0]; i++)
        if (now >= alike[i].first && now <= alike[i].last) return last >= alike[i].first && last <= alike[i].last;
    return 0;
}

static int is_throw(int32_t blow) {
    enum { FIRST = 14, LAST = 19, WITH_LEGS = 24 };     /* The other side has 1 more. */
    return (blow >= FIRST && blow <= LAST) || blow == WITH_LEGS || blow == WITH_LEGS + 1;
}

static int32_t block_for(struct character *character, int32_t frames) {
    character->fight_choice = CHOICE_BLOCK;
    character->decision_frames = frames;
    return CHOICE_BLOCK;
}

/* The player has just struck at it: gives what it does about that. */
static int32_t answer_blow(struct character *character, int32_t choice, int faces_him) {
    struct known_of_player *known = &g_known_of_player;
    if (is_throw(known->blow)) return character->flags & FLAG_BLOCKS ? CHOICE_BLOCK : choice;
    if (character->fight_choice != CHOICE_BLOCK && faces_him) {
        if (random_below(100) < character->blocks) choice = block_for(character, g_block_frames);
        else choice %= 6;
    }
    if (blows_are_alike(character->blow_known, known->blow)) {
        character->tries++;
        if (faces_him && character->tries > g_same_blows) choice = block_for(character, g_same_blow_block_frames);
    } else {
        character->tries = 0;
    }
    known->blow_landed = 0;
    character->blow_known = known->blow;
    return choice;
}

/* What it does instead of `choice`, by how the two are */
static int32_t think_again(struct character *character, int32_t choice, int faces_him) {
    const struct character *player = the_player();
    const int32_t since_blow = frames_since_blow();
    if (g_known_of_player.target == ADDRESS(character) && !(player->flags & FLAG_BLOCKS)) {
        g_frames_since_blow = since_blow;
        if (since_blow < g_answer_frames) choice = answer_blow(character, choice, faces_him);
    }
    if (player->flags & (FLAG_LIES | FLAG_ON_BACK)) {
        if (character->decision_frames <= 0) {
            behavior_change(character, BEHAVIOR_KEEPS_OFF);
            return choice;
        }
        character->decision_frames = 1;
        return character->fight_choice == CHOICE_BLOCK || choice == CHOICE_BLOCK ? g_choice_when_player_lies : choice;
    }
    if (player->flags & FLAG_BLOCKS) {
        if (since_blow > g_patience_with_blocks) return CHOICE_AGAINST_BLOCK;
        character->decision_frames = 4;
        character->fight_choice = 1;
        if (choice < (fight_choice_count() - CHOICES_OF_SOME) / 4) behavior_change(character, BEHAVIOR_KEEPS_OFF);
        return choice;
    }
    if (player->health < WEAK) {
        character->decision_frames = 4;
        behavior_change(character, BEHAVIOR_KEEPS_OFF);
        return choice % 6 + 1;
    }
    if (character->health < WEAK) {
        character->decision_frames = 1;
        return choice % 6;
    }
    return choice;
}

CHECK_WITH(alert_fights, "g_known_of_player.target=character", "g_known_of_player.blow_began=g_frames",
           "g_known_of_player.blow=14", "g_player->flags=1", "g_player->down=0")
CHECK_WITH(alert_fights, "g_known_of_player.target=character", "g_known_of_player.blow_began=g_frames",
           "g_known_of_player.blow=24", "g_player->flags=1", "g_player->down=0", "character->flags|=0x40000")
CHECK_WITH(alert_fights, "g_player->flags|=0x400000", "g_player->down=0", "character->decision_frames=5",
           "character->fight_choice=3")
void alert_fights(struct character *character) {
    int32_t choice = 1 + random_below(fight_choice_count() - CHOICES_OF_SOME);
    if (player_is_higher_or_lower(character)) {
        behavior_change(character, BEHAVIOR_APPROACHES);
        return;
    }
    const int32_t distance = characters_apart(character, the_player());
    const int32_t heading = character_direction(character, the_player());
    const int faces_him = abs(yaw_between(heading, object_of(character)->angles[1])) < g_sight_angle;
    character_turn(character, heading);
    if (distance > FISTS_REACH) {
        behavior_change(character, BEHAVIOR_APPROACHES);
        character->hurt_by = 0;
        return;
    }
    if (distance > g_kick_distance && choice < 6) choice = CHOICE_FROM_FAR;
    if (the_player()->down) {
        behavior_change(character, BEHAVIOR_KEEPS_OFF);
        return;
    }
    if (distance < g_answer_distance) choice = think_again(character, choice, faces_him);

    if (character->decision_frames <= 0) {
        behavior_change(character, BEHAVIOR_KEEPS_OFF);
    } else {
        character->decision_frames--;
        if (character->fight_choice == CHOICE_BLOCK) choice = CHOICE_BLOCK;
        else if (character->decision_frames >= 5) character->decision_frames = choice % 4;
    }
    character->flags &= ~(FLAG_STYLE | FLAG_BLOCKS | FLAG_LOW_PUNCH | FLAG_LOW_KICK | FLAG_LOW_KICK_SEEN);
    character->flags |= g_fight_choices[choice];
    character->fight_choice = choice;
    character->behavior_frames = 0;
}

void enemy_take_stance(struct character *character, int32_t frames) {
    if (character->stance_frames) return;
    character->stance_frames = frames;
    character->flags |= FLAG_IN_STANCE;
    end_pose(character);
    character->flags2 |= FLAG2_IN_STANCE;
}

void enemy_leave_stance(struct character *character) {
    if (character->flags & FLAG_IN_STANCE) {
        character->flags &= ~FLAG_IN_STANCE;
        character->stance_frames = 0;
    }
    character->flags2 &= ~FLAG2_IN_STANCE;
}

/* ---- alert: shooting ----------------------------------------------------------------------------------------------------- */

int32_t gunman_is_nearer(const struct character *than, int32_t distance) {
    int32_t found = NO_GUNMAN_NEARER;
    for (ref at = g_characters; at; at = AT(struct character, at)->next) {
        const struct character *other = AT(const struct character, at);
        const struct enemy *enemy = AT(const struct enemy, other->enemy);
        if (!enemy || enemy->character == ADDRESS(than) || !other->weapon) continue;
        const int32_t apart = characters_apart(other, the_player());
        if (apart < distance) return GUNMAN_NEARER;
        if (apart == distance) found = GUNMAN_AS_NEAR;
    }
    return found;
}

int32_t shooter_may_go_on(const struct character *character) { return !g_last_shooter || g_last_shooter == ADDRESS(character); }

void shooter_is_gone(const struct character *character) {
    if (g_last_shooter == ADDRESS(character)) g_last_shooter = 0;
}

void enemy_runs_and_shoots(struct character *character) { special_start(character, SPECIAL_RUNS_AND_SHOOTS); }

/* It has been hit from afar and cannot answer. */
static void shot_at_without_gun(struct character *character, int32_t distance, int32_t heading) {
    enum { FAR = 500 };
    character->behavior_frames++;
    if (character->hurt_by == HURT_BY_BLAST) {
        special_start(character, SPECIAL_REELS);
    } else if (distance <= FAR && line_begins_blocked(place_of(character), player_place())) {
        if (character->behavior_frames) character_turn(character, heading);
        else special_start(character, SPECIAL_WAVES);   /* not in the game: the frames have just been counted */
    } else if (distance <= FAR || character->hurt_by != HURT_BY_SHOT) {
        behavior_change(character, BEHAVIOR_APPROACHES);
        character->tries = 0;
    } else {
        if (character->health <= g_character_kinds[character->who].health >> 1) {
            if (!character->tries) {
                special_start(character, SPECIAL_WAVES);
                character->tries++;
            }
        } else if (!character->behavior_frames) {       /* and neither does this happen */
            special_start(character, SPECIAL_RUNS_AND_SHOOTS);
            character->tries = 0;
            character->behavior_frames++;
        }
        if (character->behavior_frames <= patience_of(character)) return;
        if (!mind_of(character)->way_length) character_turn_about(character, player_place());
        behavior_change(character, BEHAVIOR_APPROACHES);
    }
}

CHECK_WITH(alert_shoots, "character->weapon=0", "character->hurt_by=5", "character->behavior_frames=-1")
CHECK_WITH(alert_shoots, "character->weapon=0", "character->hurt_by=5", "character->behavior_frames=1000")
CHECK_WITH(alert_shoots, "character->weapon=0", "character->hurt_by=5", "character->health=1", "character->tries=0")
void alert_shoots(struct character *character) {
    enum { WAIT_FRAMES = 30 };
    const int32_t heading = character_direction(character, the_player());
    const int sees = !character_cannot_see(character, the_player());
    const int32_t distance = characters_apart(character, the_player());
    character_turn(character, heading);
    if (the_player()->health <= 0 || the_player()->down) character->break_frames = WAIT_FRAMES;
    const int32_t other = gunman_is_nearer(character, distance);
    if (other == GUNMAN_NEARER || (other == GUNMAN_AS_NEAR && !shooter_may_go_on(character)))
        character->break_frames = WAIT_FRAMES;
    if (!character->weapon) {
        shot_at_without_gun(character, distance, heading);
        return;
    }

    enemy_leave_stance(character);
    character->state = STATE_STANDS;
    character->flags &= ~(FLAG_STYLE | FLAG_BLOCKS | FLAG_LOW_PUNCH | FLAG_LOW_KICK);
    if (character->break_frames) {
        character->wants_way = character->way = 0;
        character->flags2 &= ~FLAG2_AIMS;
        character->break_frames--;
        return;
    }
    character->flags2 |= FLAG2_AIMS;
    character->behavior_frames++;
    character->frames_shooting++;
    if (!sees) {
        character->flags2 &= ~FLAG2_AIMS;
        behavior_change(character, BEHAVIOR_APPROACHES);
    }
    const struct weapon_kind *weapon = &g_weapon_kinds[character->weapon];
    if (character->shots > weapon->burst) {
        character->shots = 0;
        character->break_frames = weapon->break_frames;
    }
}
