/* What some kinds of enemies do otherwise than the rest: brawlers, gunmen, the careless, stayers and sentries.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "behaviors_by_kind.h"

#include "bearings.h"
#include "behaviors.h"
#include "floor_plans.h"
#include "game_loop.h"
#include "no_face.h"
#include "patrols.h"
#include "script_cues.h"
#include "vector_math.h"

enum { FISTS_REACH = 192 };

static const struct point *place_of(const struct character *character) { return &object_of(character)->place; }
static const struct point *player_place(void) { return place_of(the_player()); }
static const struct weapon_kind *weapon_of(const struct character *character) { return &g_weapon_kinds[character->weapon]; }

/* Whether it goes on waiting: each kind has its own patience. */
static int is_patient(struct character *character) {
    if (character->behavior_frames >= g_character_kinds[character->who].patience) return 0;
    character->behavior_frames++;
    return 1;
}

/* ---- brawlers --------------------------------------------------------------------------------------------------------- */

void brawler_approaches(struct character *character) {
    character->flags &= ~(FLAG_BLOCKS | FLAG_LOW_PUNCH);
    if (character_cannot_see(character, the_player())) {
        behavior_change(character, BEHAVIOR_GOES);
        return;
    }
    const int32_t distance = AT(struct enemy, character->enemy)->distance;
    const int32_t heading = character_direction(character, the_player());
    alarm_raise(character, player_place(), g_alarm_frames);
    character_turn(character, heading);
    const int is_blocked = line_begins_blocked(place_of(character), player_place());
    if (way_out_around_somebody(character, heading)) {
        behavior_change(character, BEHAVIOR_KEEPS_OFF);
        return;
    }
    if (way_out_along_wall(character, heading)) return;

    if (distance <= FISTS_REACH) {
        character->tries = 0;
        if (is_patient(character)) return;
        behavior_change(character, BEHAVIOR_FIGHTS);
        character->tries = 0;
    } else if (is_blocked) {
        behavior_change(character, BEHAVIOR_GOES);
    } else {
        character_run_to(character, player_place());
    }
}

/* A row of g_fight_choices: from too far off for a fist, one of three kicks or a punch, and never the same twice */
int32_t brawl_choose(const struct character *character, int32_t distance) {
    enum { ROWS = 4, ROWS_BEHIND = 1 };
    if (distance <= g_kick_distance) return g_brawl_choice;
    const int32_t choice = fight_choice_count() - ROWS_BEHIND - ROWS + random_below(ROWS);
    return choice == character->fight_choice ? choice - 1 : choice;
}

int32_t brawl_answer(struct character *character, int32_t distance, int32_t *choice) {
    enum { DECIDED_FRAMES = 20, WEAK = 10 };
    const struct character *player = the_player();
    if (player->presses_made >= 2) {
        *choice = g_brawl_choice;
        character->decision_frames = DECIDED_FRAMES;
    }
    if (player->flags & (FLAG_LIES | FLAG_ON_BACK)) return BRAWL_ENDS;

    if (player->flags & FLAG_BLOCKS) {
        const int32_t blocks_for = g_frames - g_known_of_player.blow_began;
        if (blocks_for <= g_character_kinds[character->who].patience * 32) {
            character->decision_frames = DECIDED_FRAMES;
            if (!random_below(4)) behavior_change(character, BEHAVIOR_KEEPS_OFF);
        } else if (distance <= g_kick_distance) {
            *choice = g_brawl_choice_against_block;
        } else {
            character->state = STATE_SIDESTEPS;
            character->way = WAY_FORWARDS;
            character->side = 0;
            character->flags = (character->flags & ~FLAGS_OF_BRAWL) | FLAG_SIDESTEPS;
            return BRAWL_STEPS_AHEAD;
        }
    } else if (player->health < WEAK) {
        *choice = g_brawl_choice;
        character->decision_frames = DECIDED_FRAMES;
    } else if (character->health < WEAK) {
        *choice = g_brawl_choice;
        character->decision_frames = 1;
    }
    return BRAWL_GOES_ON;
}

void brawl_strike(struct character *character, int32_t choice) {
    character->flags = (character->flags & ~FLAGS_OF_BRAWL) | g_fight_choices[choice];
    character->fight_choice = choice;
    character->behavior_frames = 0;
}

static void brawler_stops(struct character *character) {
    character->flags &= ~FLAGS_OF_BRAWL;
    behavior_change(character, BEHAVIOR_KEEPS_OFF);
}

CHECK_WITH(brawler_fights, "g_player->flags|=0x40000", "g_known_of_player.blow_began=g_frames")
CHECK_WITH(brawler_fights, "g_player->flags|=0x40000", "g_known_of_player.blow_began=-100000",
           "character->object->place.x=g_player->object->place.x", "character->object->place.z=g_player->object->place.z")
CHECK_WITH(brawler_fights, "character->state=1", "character->flags|=0x400")
void brawler_fights(struct character *character) {
    if (player_is_higher_or_lower(character)) {
        behavior_change(character, BEHAVIOR_APPROACHES);
        return;
    }
    if (the_player()->health <= 0) {
        brawler_stops(character);
        return;
    }
    const int32_t distance = characters_apart(character, the_player());
    const int32_t heading = character_direction(character, the_player());
    character_turn(character, heading);
    alarm_raise(character, player_place(), g_alarm_frames);
    if (distance > g_brawl_distance) {
        behavior_change(character, BEHAVIOR_APPROACHES);
        character->hurt_by = 0;
        return;
    }
    if (distance > FISTS_REACH) {
        character->flags &= ~(FLAG_BLOCKS | FLAG_LOW_PUNCH);
        if (way_out_around_somebody(character, heading)) {
            behavior_change(character, BEHAVIOR_KEEPS_OFF);
        } else if (!way_out_along_wall(character, heading)) {
            character_run_to(character, player_place());
            character->hurt_by = 0;
        }
        return;
    }

    int32_t choice = brawl_choose(character, distance);
    if (the_player()->down) return;
    if (distance < g_answer_distance) {
        const int32_t answer = brawl_answer(character, distance, &choice);
        if (answer == BRAWL_ENDS) brawler_stops(character);
        if (answer != BRAWL_GOES_ON) return;
    }
    if (character->decision_frames > 0) {
        character->decision_frames--;
        if (!character->fight_choice) choice = g_brawl_choice;
    }
    brawl_strike(character, choice);
}

void brawler_does_nothing(void) {}

/* ---- gunmen ----------------------------------------------------------------------------------------------------------- */

/* Those who are calm and near `by`. Whoever is `last` hears nothing any more, nor do those behind. The player ends the list. */
static void call_others(const struct character *by, int32_t distance, int32_t behavior, int32_t last) {
    for (ref at = g_characters; ; at = AT(struct character, at)->next) {
        struct character *other = AT(struct character, at);
        if (other->played_by < PLAYED_BY_COMPUTER || other == by || other->who == last) return;
        if (other->alert || characters_apart(other, by) >= distance) continue;
        behavior_change(other, behavior);
        enemy_becomes_alert(other);
        other->hurt_by = HURT_BY_SHOT;
    }
}

void enemy_calls_others(const struct character *by, int32_t distance) {
    call_others(by, distance, BEHAVIOR_APPROACHES, WHO_COUNT);
}

void gunman_approaches(struct character *character) {
    enum { POSE = 7 };
    const int is_unseen = character_cannot_see(character, the_player());
    const int32_t distance = characters_apart(character, the_player());
    const int32_t heading = character_direction(character, the_player());
    if (is_unseen) {
        if (character->hurt_by == HURT_BY_SHOT || character->weapon || distance < g_enemies_notice_within)
            behavior_change(character, BEHAVIOR_GOES);
        else enemy_take_pose(character, POSE);
        return;
    }

    alarm_raise(character, player_place(), g_alarm_frames);
    character_turn(character, heading);
    if (distance > g_stance_distance) enemy_leave_stance(character);
    const int32_t range = weapon_of(character)->range;
    if (distance < g_call_distance) {
        enemy_calls_others(character, g_call_distance);
        const int waits = character->behavior_frames < g_character_kinds[character->who].patience;
        if (waits || distance > range || !character->weapon) {
            if (way_out_around_somebody(character, heading) || way_out_along_wall(character, heading)) return;
            if (!line_is_blocked(place_of(character), player_place())) character_run_to(character, player_place());
            else if (!character->weapon || !player_is_level_with(character)) behavior_change(character, BEHAVIOR_GOES);
        }
    }

    if (is_patient(character) || distance >= range) return;
    if (character->weapon && player_is_level_with(character)) {
        behavior_change(character, BEHAVIOR_SHOOTS);
    } else if (distance < FISTS_REACH) {
        enemy_take_stance(character, g_stance_frames);
        behavior_change(character, BEHAVIOR_FIGHTS);
    }
}

/* BEHAVIOR_SHOOTS for one who has no gun: it was hit from afar and cannot answer. A blast is its end. */
static void shot_at_without_gun(struct character *character, int32_t distance, int32_t heading) {
    enum { NEAR = 500 };
    enum { SPECIAL_SHOT_AT = 8, SPECIAL_SHOT_AT_WEAK = 20, SPECIAL_BLOWN_UP = 21 };
    const struct character_kind *kind = &g_character_kinds[character->who];
    character->behavior_frames++;
    if (character->hurt_by == HURT_BY_BLAST) {
        special_start(character, SPECIAL_BLOWN_UP);
    } else if (distance <= NEAR && line_begins_blocked(place_of(character), player_place())) {
        if (character->behavior_frames) character_turn(character, heading);
        else special_start(character, SPECIAL_SHOT_AT_WEAK);
    } else if (distance <= NEAR || character->hurt_by != HURT_BY_SHOT) {
        behavior_change(character, BEHAVIOR_APPROACHES);
        character->tries = 0;
    } else {
        if (character->health <= kind->health >> 1) {
            if (!character->tries) {
                special_start(character, SPECIAL_SHOT_AT_WEAK);
                character->tries++;
            }
        } else if (!character->behavior_frames) {
            special_start(character, SPECIAL_SHOT_AT);
            character->tries = 0;
            character->behavior_frames++;
        }
        if (character->behavior_frames <= kind->patience) return;
        character_turn_about(character, player_place());
        behavior_change(character, BEHAVIOR_APPROACHES);
    }
}

CHECK_WITH(gunman_shoots, "character->weapon=0", "character->hurt_by=5", "character->behavior_frames=-1")
CHECK_WITH(gunman_shoots, "character->weapon=0", "character->hurt_by=5", "character->behavior_frames=1000")
CHECK_WITH(gunman_shoots, "character->weapon=0", "character->hurt_by=5", "character->health=1", "character->tries=0")
CHECK_WITH(gunman_shoots, "character->weapon=0", "character->hurt_by=6")
CHECK_WITH(gunman_shoots, "character->weapon=0", "character->hurt_by=0")
CHECK_WITH(gunman_shoots, "character->break_frames=0", "character->shots=1000")
void gunman_shoots(struct character *character) {
    enum { WAIT_FRAMES = 30 };
    const int32_t heading = character_direction(character, the_player());
    const int is_unseen = character_cannot_see(character, the_player());
    const int32_t distance = characters_apart(character, the_player());
    character_turn(character, heading);
    if (the_player()->health <= 0 || the_player()->down) character->break_frames = WAIT_FRAMES;
    if (is_unseen) {
        behavior_change(character, BEHAVIOR_GOES);
        character->break_frames = WAIT_FRAMES;
        return;
    }
    const int32_t nearer = gunman_is_nearer(character, distance);
    if (nearer == 1 || (nearer == 2 && !shooter_may_go_on(character))) character->break_frames = WAIT_FRAMES;
    if (!character->weapon) {
        shot_at_without_gun(character, distance, heading);
        return;
    }

    enemy_leave_stance(character);
    character->flags &= ~(FLAG_STYLE | FLAG_BLOCKS | FLAG_LOW_PUNCH | FLAG_LOW_KICK);
    character->state = STATE_STANDS;
    character->wants_way = character->way = 0;
    if (character->break_frames) {
        character->flags2 &= ~FLAG2_AIMS;
        character->break_frames--;
        return;
    }
    character->pace = 0;
    character->flags2 |= FLAG2_AIMS;
    character->frames_shooting++;
    character->behavior_frames++;
    if (character->shots > weapon_of(character)->burst_of_others) {
        character->shots = 0;
        character->break_frames = weapon_of(character)->break_of_others;
    }
}

void gunman_searches(struct character *character) {
    const int is_unseen = character_cannot_see(character, the_player());
    character_turn(character, character_direction(character, the_player()));
    if (is_unseen) {
        if (character->tries <= g_return_tries) character->tries++;
        else behavior_change(character, BEHAVIOR_WAITS);
        return;
    }
    alarm_raise(character, player_place(), g_alarm_frames);
    character->pace = 0;
    character->wants_way = character->way = 0;
    character->state = STATE_STANDS;
    behavior_change(character, BEHAVIOR_APPROACHES);
}

/* ---- stayers and sentries ----------------------------------------------------------------------------------------------- */

void stayer_returns(struct character *character) {
    if (!character_cannot_see(character, the_player())) {
        alarm_keep_up(player_place(), g_alarm_frames);
        if (!line_is_blocked(place_of(character), player_place())) {
            behavior_change(character, BEHAVIOR_APPROACHES);
            return;
        }
    }
    const struct point *post = &AT(struct enemy, character->enemy)->goal;
    const struct mind *mind = AT(struct mind, character->mind);
    if (mind_has_arrived(mind, place_of(character), post)) behavior_change(character, BEHAVIOR_ORDERS);
    else if (!line_is_blocked(place_of(character), post)) character_walk_to(character, post);
}

void stayer_searches(struct character *character) {
    if (character_cannot_see(character, the_player())) {
        character_turn(character, character_direction(character, the_player()));
        return;
    }
    alarm_keep_up(player_place(), g_alarm_frames);
    behavior_change(character, BEHAVIOR_APPROACHES);
}

void stayer_approaches(struct character *character) {
    const int32_t heading = character_direction(character, the_player());
    if (character_cannot_see(character, the_player()) && character->hurt_by != HURT_BY_SHOT) {
        character_turn(character, heading);
        return;
    }
    alarm_raise(character, player_place(), g_alarm_frames);
    character_turn(character, heading);
    const int32_t distance = characters_apart(character, the_player());
    if (distance < g_call_distance) {
        enemy_calls_others(character, g_call_distance);
        const int in_range = distance <= weapon_of(character)->range;
        if (!in_range || distance > FISTS_REACH) {
            if (!line_begins_blocked(place_of(character), player_place())) character_run_to(character, player_place());
            else if (!in_range) behavior_change(character, BEHAVIOR_GOES);
        }
    }

    if (is_patient(character)) return;
    if (character->weapon) {
        behavior_change(character, BEHAVIOR_SHOOTS);
        return;
    }
    enemy_take_stance(character, g_stance_frames);
    if (distance < FISTS_REACH) behavior_change(character, BEHAVIOR_FIGHTS);
}

void sentry_approaches(struct character *character) {
    const int32_t heading = character_direction(character, the_player());
    const int is_unseen = character_cannot_see(character, the_player());
    character_turn(character, heading);
    if (is_unseen && character->hurt_by != HURT_BY_SHOT) return;
    alarm_raise(character, player_place(), g_alarm_frames);
    if (is_patient(character)) return;
    if (character->weapon && weapon_of(character)->range && !the_player()->down) behavior_change(character, BEHAVIOR_SHOOTS);
    else enemy_take_stance(character, g_stance_frames);
}

void sentry_returns(struct character *character) { behavior_change(character, BEHAVIOR_APPROACHES); }
void sentry_searches(struct character *character) { behavior_change(character, BEHAVIOR_APPROACHES); }
void sentry_follows(struct character *character) { behavior_change(character, BEHAVIOR_APPROACHES); }

/* ---- when a blow or a shot meets them ----------------------------------------------------------------------------------- */

static void note_hit(struct character *victim) {
    victim->tries = 0;
    victim->flags2 &= ~(FLAG2_KEEPS_HEIGHT | FLAG2_PASSES_WALLS);
}

static void note_hit_by(struct character *victim, const struct character *by, int32_t hurt_by) {
    alarm_keep_up(place_of(by), g_alarm_frames_of_hit);
    enemy_becomes_alert(victim);
    victim->hurt_by = hurt_by;
    note_hit(victim);
}

/* The player was hit. Whoever fights him has forgotten how he struck it before. */
static void note_success(const struct character *player, struct character *by) {
    if (by->behavior >= BEHAVIOR_APPROACHES && by->behavior <= BEHAVIOR_KEEPS_OFF) enemy_forget_blows(player, by);
}

/* Who was about to fight fights now. All others only raise their fists. */
static void face_attacker(struct character *victim, const struct character *by) {
    if (victim->behavior == BEHAVIOR_APPROACHES || victim->behavior == BEHAVIOR_KEEPS_OFF)
        behavior_change(victim, BEHAVIOR_FIGHTS);
    if (victim->behavior == BEHAVIOR_FIGHTS) enemy_answer_blow(victim);
    else enemy_take_stance(victim, g_stance_frames);
    character_turn_about(victim, place_of(by));
}

void prisoner_takes_hit(struct character *victim, struct character *by, int32_t hurt_by, int32_t damage) {
    if (is_player(victim)) {
        note_success(victim, by);
        return;
    }
    note_hit_by(victim, by, hurt_by);
    if (hurt_by == HURT_BY_SHOT || hurt_by == HURT_BY_BLAST) {
        if (damage < victim->health) enemy_calls_others(victim, g_call_distance);
        const int is_near = hurt_by == HURT_BY_SHOT && characters_apart(victim, the_player()) < g_shoots_back_distance;
        behavior_change(victim, is_near ? BEHAVIOR_FIGHTS : BEHAVIOR_SHOOTS);
    }
    face_attacker(victim, by);
}

CHECK_WITH(careless_calls_others, "g_characters->who=8")
void careless_calls_others(const struct character *by, int32_t distance) {
    call_others(by, distance, BEHAVIOR_TURNS, WHO_BIKINI_SILVER);
}

void careless_takes_hit(struct character *victim, struct character *by, int32_t hurt_by, int32_t damage) {
    if (is_player(victim)) {
        note_success(victim, by);
        return;
    }
    note_hit_by(victim, by, hurt_by);
    if (damage < victim->health) careless_calls_others(victim, g_call_distance);
    const int is_near = characters_apart(victim, the_player()) < g_shoots_back_distance;
    behavior_change(victim, is_near ? BEHAVIOR_FIGHTS : BEHAVIOR_TURNS);
    face_attacker(victim, by);
}

void silver_takes_hit(struct character *victim, struct character *by, int32_t hurt_by, int32_t damage) {
    (void)hurt_by, (void)damage;
    note_hit(victim);
    character_turn_about(victim, place_of(by));
}

void careless_does_nothing(void) {}
