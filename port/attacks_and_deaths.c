/* Attacks and deaths: whom a character strikes at, with which punch or kick, whom that hits and what it costs; how a character
 * dies, and how one goes who is out of sight.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "attacks_and_deaths.h"

#include <stdlib.h>

#include "bearings.h"
#include "behaviors.h"
#include "blood_and_debris.h"
#include "blows.h"
#include "character_making.h"
#include "enemy_posts.h"
#include "enemy_presence.h"
#include "experience.h"
#include "extras.h"
#include "game_loop.h"
#include "game_sounds.h"
#include "gte_matrices.h"
#include "limb_places.h"
#include "model_objects.h"
#include "objects.h"
#include "pause_menus.h"
#include "picture_buffers.h"
#include "player_process.h"
#include "process.h"
#include "screen_messages.h"
#include "shooting.h"
#include "walls_and_floors.h"

/* Is there something between the chest of the one and that of the other? */
static int is_hidden(const struct object *object, const struct object *other) {
    enum { CHEST = 128 };
    struct point from = object->place, to = other->place;
    from.y -= CHEST;
    to.y -= CHEST;
    return line_blocked(&from, &to);
}

/* ---- the target -------------------------------------------------------------------------------------------------------- */

enum { TARGET_LIES = 1, TARGET_NEAR = 2, TARGET_IN_REACH = 4 };                 /* what is worth more counts more */

/* 0 for one who cannot be the target. One who lies there counts from however far away. */
static int32_t worth_as_target(const struct character *character, const struct character *other) {
    enum { REACH = 165, NEAR = 800, OTHER_FLOOR = 301 };
    const struct object *object = object_of(character), *its_object = object_of(other);
    int32_t distance = characters_apart_exactly(character, other);
    int32_t worth = distance < REACH ? TARGET_IN_REACH : distance < NEAR ? TARGET_NEAR : 0;
    if (other->flags & FLAG_LIES) worth |= TARGET_LIES;
    if (!worth || abs(object->place.y - its_object->place.y) >= OTHER_FLOOR || is_hidden(object, its_object)) return 0;
    return worth;
}

/* In a kombo he only strikes at the one it began with. Of two who are worth the same he takes the one for whom he has to turn
 * less. */
void target_find(struct character *character, REF(struct character) *target, int32_t *in_reach) {
    if (character->played_by != PLAYED_BY_PLAYER) {
        *target = g_player;
        *in_reach = 1;
        return;
    }
    ref only = character->kombo_victim, best = 0;
    int32_t best_worth = 0, best_turn = 0;
    for (ref next = only ? only : g_characters; next;) {
        const struct character *it = AT(struct character, next);
        next = only ? 0 : it->next;
        if (it == character || it->health <= 0 || it->flags2 & FLAG2_UNTOUCHABLE) continue;
        int32_t worth = worth_as_target(character, it);
        if (!worth || worth < best_worth) continue;
        int32_t ahead = character->pace ? character->heading : object_of(character)->angles[1];
        int32_t turn = abs(yaw_between(ahead, character_direction(character, it)));
        if (worth == best_worth && turn >= best_turn) continue;
        best = ADDRESS(it);
        best_worth = worth;
        best_turn = turn;
    }
    if (is_player(character)) {
        *target = best;
        g_known_of_player.target = best;
        if (best) g_known_of_player.target_object = AT(struct character, best)->object;
    }
    *in_reach = (best_worth & TARGET_IN_REACH) != 0;
}

static void forget_known_target(void) {
    g_known_of_player.target = 0;
    g_known_of_player.target_object = 0;
}

/* Finds a new target and counts how many blows in a row were meant for the same one. */
static struct character *take_target(struct character *character, int32_t *in_reach) {
    REF(struct character) found = 0;
    if (is_player(character)) {
        forget_known_target();
        character->blows_at_target = 0;
    }
    target_find(character, &found, in_reach);
    struct character *target = AT(struct character, found);
    int is_same = target && target->object == character->last_target;
    character->target = character->last_target = target ? target->object : 0;
    character->blows_at_target = is_same ? character->blows_at_target + 1 : 0;
    return target;
}

/* ---- punches and kicks ------------------------------------------------------------------------------------------------- */

int32_t blow_animation(int32_t blow, int32_t side) {
    for (const struct blow_animations *it = g_blow_animations; it->blow > 0; it++)
        if (it->blow == (blow & ~1)) return it->sides[side != 0];
    return ANIMATION_LOW_PUNCH;
}

int32_t blow_pick(const int16_t *choices) { return choices[random_up_to(choices[0])]; }

/* The others can know when Jax strikes. The place stays 0. */
static void let_know_of_blow(void) {
    g_known_of_player.blow_over = 0;
    g_known_of_player.blow_landed = 0;
    g_known_of_player.blow_place = (struct point){0};
    g_known_of_player.blow_began = g_frames;
}

static int32_t does_not_strike(struct character *character) {
    character->flags &= ~(FLAG_LOW_PUNCH | FLAG_LOW_KICK);
    return 0;
}

/* It turns to the target as it strikes. Somebody behind it gets a back punch or a back kick if the choice has that. If not, it
 * strikes ahead rather than turn too far. */
static int32_t strike(struct character *character, struct move *move, const struct character *target, int32_t blow,
                      int32_t options, int32_t back_blow) {
    enum { STANCE_TIME = 50, BEHIND = 1200, TOO_FAR_ROUND = 1600 };
    struct object *object = object_of(character);
    character_take_stance(character, STANCE_TIME);
    int32_t direction = target && options & CHOICE_TURNS ? character_direction(character, target) : object->angles[1];
    int32_t turn = yaw_between(object->angles[1], direction), side;
    if (abs(turn) > BEHIND && options & CHOICE_BACK) blow = back_blow;
    else if (abs(turn) > TOO_FAR_ROUND) direction = object->angles[1];
    if (blow == back_blow) {
        side = turn < 0;
        character->blow_turn_frames = 8;
    } else {
        side = (options & CHOICE_OTHER_SIDE ? ~character->blow : character->blow) & 1;
        character->blow_turn_frames = 5;
    }
    character->turns_to = character->blow_heading = direction;
    character->turning[1] = object->turning[1] = 0;
    character->blow = blow + side;
    character->flags &= ~FLAG_CAN_ACT;
    move->animation = blow_animation(blow, side);
    if (is_player(character)) {
        let_know_of_blow();
        g_known_of_player.blow = character->blow;
    }
    return 1;
}

/* He runs, and has done so for a while. */
static int gets_away(const struct character *target) { return target->frames_run > 10; }

/* The style says which punch it is. 0, the usual one, means `first`, or any of several from the third in a row at the same target
 * on. Jax has no other style, and never gets to the third, since his count begins again each time. */
static int32_t punch(struct character *character, struct move *move, int32_t first) {
    enum { ANSWER = 5, THROUGH_BLOCKS = 6 };            /* the first is that of No Face, for somebody who has grabbed him */
    int32_t in_reach = 0, style = (character->flags & FLAG_STYLE) >> 24;
    struct character *target = take_target(character, &in_reach);
    const struct blow_choice *choice = &g_punches[style][g_character_kinds[character->who].punches];
    int32_t blow = choice->blow;
    if (!style) blow = character->blows_at_target < 2 ? first : blow_pick(g_repeated_punches);
    else if (style == ANSWER) blow = 0;                 /* the original forgets this one, and 0 is what is there by chance */
    if (!(choice->options & CHOICE_ALWAYS)) {
        if (!target || gets_away(target) || !in_reach) return does_not_strike(character);
        if (target->grabbed) {                          /* it strikes back at once */
            does_not_strike(character);
            target->flags |= FLAG_LOW_PUNCH;
            return 0;
        }
        if (target->flags & FLAG_BLOCKS) {
            if (style != ANSWER && style != THROUGH_BLOCKS) return does_not_strike(character);
            target->flags &= ~FLAG_BLOCKS;
            target->decision_frames = 0;
        }
    }
    return strike(character, move, target, blow, choice->options, BLOW_BACK_PUNCH);
}

int32_t move_low_punch(struct character *character, struct move *move) { return punch(character, move, BLOW_LOW_PUNCH); }
int32_t move_high_punch(struct character *character, struct move *move) { return punch(character, move, BLOW_HIGH_PUNCH); }

int32_t move_low_kick(struct character *character, struct move *move) {
    int32_t in_reach = 0, style = (character->flags & FLAG_STYLE) >> 24;
    const struct character *target = take_target(character, &in_reach);
    const struct blow_choice *choice = &g_kicks[style][g_character_kinds[character->who].kicks];
    if (!(choice->options & CHOICE_ALWAYS) && (!target || gets_away(target) || !in_reach)) return does_not_strike(character);
    return strike(character, move, target, choice->blow, choice->options, BLOW_BACK_KICK);
}

/* The animation is known here, and he turns at once. The original looks up in g_animation_blows which blow that is, and then
 * forgets it again: character.blow is 0 until the animation itself says it. */
int32_t move_named_blow(struct character *character, struct move *move) {
    (void)move;
    struct object *object = object_of(character);
    REF(struct character) found = 0;
    int32_t in_reach;
    forget_known_target();                              /* even if it is not Jax who strikes */
    target_find(character, &found, &in_reach);
    const struct character *target = AT(struct character, found);
    character->blow_turn_frames = 1;
    if (!target) {
        character->turns_to = character->blow_heading = object->angles[1];
        return 1;
    }
    character->target = character->last_target = target->object;
    character->blows_at_target = 0;
    character->turns_to = character->blow_heading = object->angles[1] = character_direction(character, target);
    character->turning[1] = object->turning[1] = 0;
    character->flags &= ~FLAG_CAN_ACT;
    character->blow = 0;
    let_know_of_blow();
    return 1;
}

/* A sweep turns its victim sideways, to the side that is nearer. How it goes down depends on which leg came from there. */
int32_t move_spin(struct character *character, struct move *move) {
    enum { QUARTER = 1024 };
    const struct character *kicker = AT(struct character, character->hit_by);
    struct object *object = object_of(character);
    character->flags &= ~FLAG_CAN_ACT;
    int32_t there = character_direction(character, kicker);
    int32_t right = (there + QUARTER) & 0xFFF, left = (there - QUARTER) & 0xFFF;
    int turns_right = abs(yaw_between(object->angles[1], right)) < abs(yaw_between(object->angles[1], left));
    character->turns_to = character->angles[1] = object->angles[1] = turns_right ? right : left;
    move->animation = kicker->blow == (turns_right ? BLOW_SWEEP : BLOW_SWEEP + 1) ? ANIMATION_SPUN : ANIMATION_SPUN_2;
    return 1;
}

void player_blow_over_process(void) {
    process_sleep(14);
    const struct object *object = object_of(the_player());
    g_known_of_player.blow_over = 1;
    g_known_of_player.blow_began = g_frames;
    g_known_of_player.blow_place.x = object->place.x;
    g_known_of_player.blow_place.z = object->place.z;
}

/* ---- whom a blow hits -------------------------------------------------------------------------------------------------- */

/* A blow strikes nobody twice, and nobody who is being thrown or cannot be touched. */
static int can_be_struck(const struct character *attacker, const struct object *object) {
    const struct character *victim = character_of(object);
    for (int i = 0; i < 7; i++) if (attacker->struck[i] == ADDRESS(object)) return 0;
    return !victim || (victim->state != STATE_THROWN && !(victim->flags2 & FLAG2_UNTOUCHABLE));
}

static int limb_reaches(const struct object *object, int32_t limb, const struct object *other) {
    enum { MARGIN = 700, HIGHEST = 299 };               /* the first is added to the square of its radius */
    const struct point *spot = &AT(struct part, object->limbs[limb])->spot_found;
    int32_t x = other->place.x - spot->x, z = other->place.z - spot->z, above_feet = other->place.y - spot->y;
    if (x * x + z * z >= other->radius * other->radius + MARGIN || above_feet <= 0 || above_feet > HIGHEST) return 0;
    return !is_hidden(object, other);
}

/* The first one on the list, or `only` that one */
static struct object *first_met(const struct object *object, int32_t limb, const struct object *only) {
    for (struct object *it = AT(struct object, g_objects); it; it = AT(struct object, it->next)) {
        if ((it->id & ~0xFFFFu) != CHARACTER_OBJECTS || (only ? it != only : it == object)) continue;
        if (can_be_struck(character_of(object), it) && limb_reaches(object, limb, it)) return it;
    }
    return NULL;
}

/* The target was meant to come first with every blow. But the original asks a variable that it has not set whether the target has
 * been struck already. Only with a weapon in the hand that happens to be 0. So a punch or a kick at one of two enemies who stand
 * side by side can hit the other one: whoever comes first on the list. This stays, since one can see it. */
struct object *limb_meets(struct object *object, int32_t limb, struct object *target, int target_first) {
    if (!target) return NULL;
    if (limb >= 0) limbs_locate(object, 1, limb, -1);
    else limb = -limb;
    struct object *met = target_first ? first_met(object, limb, target) : NULL;
    if (met || target == object) return met;
    return first_met(object, limb, NULL);
}

struct object *limb_strikes(struct object *object, int32_t limb, struct object *target) {
    return limb_meets(object, limb, target, 0);
}

/* ---- what it costs ----------------------------------------------------------------------------------------------------- */

static int32_t damage_by_difficulty(int32_t damage) {
    switch (g_difficulty) {
    case DIFFICULTY_EASY: return damage * 3 / 4;
    case DIFFICULTY_HARD: return damage * 2;
    default: return damage;
    }
}

/* Whoever is struck in a kombo lives until it is over. */
static void take_health(struct character *attacker, struct character *victim, int32_t left) {
    enum { STUNNED = 50, KEPT_FOR_NOW = 5 };
    if (attacker->in_kombo) {
        victim->stunned_frames = STUNNED;
        if (!attacker->kombo_victim) attacker->kombo_victim = ADDRESS(victim);
        kombo_goes_on();
        if (left <= 0) {
            victim->dies_after_kombo = 1;
            left = KEPT_FOR_NOW;
        }
        victim->health = left;
    } else if (attacker->kombo_ends) {
        attacker->kombo_victim = 0;
        victim->health = left;
        victim->reaction = REACTION_FALLS_BACK;
    } else {
        victim->health = left;
        if (victim->enemy) AT(struct enemy, victim->enemy)->health = left;
    }
}

void blow_hurts(struct character *attacker, struct character *victim, int32_t how_hard, int32_t damage) {
    enum { MOST = 20000 };
    victim->hit_by = ADDRESS(attacker);
    victim->flags2 |= FLAG2_STRUCK;
    if (how_hard < 0) how_hard = -how_hard;
    else damage = g_character_kinds[attacker->who].damage[how_hard];
    if (!is_player(attacker)) damage = damage_by_difficulty(damage);
    if (damage > MOST) damage = MOST;
    if (is_player(attacker)) {
        g_blow_landed = 1;
        g_known_of_player.blow_landed = 1;
    } else {
        victim->in_kombo = 0;
        victim->kombo_victim = 0;
        victim->press_count = 0;
        victim->kombo_frames = 0;
        if (attacker->on_hit) CALL(attacker->on_hit, ADDRESS(victim), ADDRESS(attacker), how_hard, damage);
    }
    if (g_blows_harmless) damage = 0;
    if (victim->held) {                                 /* by a boss: he has to let go of him */
        victim->hit_by = ADDRESS(attacker);
        victim->health -= damage;
        g_boss_holds_frames = 0;
        character_hit_by_blast(victim, &object_of(attacker)->place, 1, 0);
        victim->held = 0;
        return;
    }
    if (victim->health) {
        take_health(attacker, victim, victim->health - damage);
        if (victim->on_hit) CALL(victim->on_hit, ADDRESS(victim), ADDRESS(attacker), how_hard, damage);
    }
    character_may_lose_weapon(victim, 0);
}

/* Most who are struck dead on the ground fall to the back or to the front. Whoever hangs on something falls off. */
int32_t blow_deadly_hit(struct character *victim, const struct blow_report *report) {
    switch (report->mode) {
    case MODE_GROUND:
        switch (report->reaction) {
        case REACTION_FALLS_FORWARD: case REACTION_FALLS_BACK: case REACTION_FINISHED: case REACTION_SPUN: case REACTION_SPUN_2:
        case REACTION_THROWN_1: case REACTION_THROWN_2: case REACTION_THROWN_3:
        case REACTION_CAUGHT_BY_LEGS: case REACTION_CAUGHT_BY_LEFT_HAND: case REACTION_CAUGHT_BY_RIGHT_HAND:
            return report->reaction;
        }
        return report->from_behind ? REACTION_DIES : REACTION_DIES_IN_FRONT;
    case MODE_HOLDS:
        /* These are states, but the report has the number of an animation here. */
        if (report->animation == STATE_GRABS || report->animation == STATE_HANGS || report->animation == STATE_CLIMBS) {
            victim->mode = MODE_AIR;
            victim->state = STATE_FALLS;
        }
        return report->reaction;
    case MODE_AIR:
        return report->reaction;
    }
    return REACTION_DIES_IN_FRONT;
}

/* ---- deaths ------------------------------------------------------------------------------------------------------------- */

void player_dies(struct character *character, int32_t reaction) {
    if (!is_player(character) && character->played_by < PLAYED_BY_COMPUTER) {           /* there is nobody like that */
        character->health = g_character_kinds[character->who].health;
        return;
    }
    character->reaction = reaction;
    if (!is_player(character)) level_event_death(character);
}

void player_death_process(void) {
    g_lives--;
    if (g_lives) {
        process_start_with(LEVEL_PROCESS, FUNCTION(fade_out_process), 124, 0, 0, 0, 0);
        process_sleep(34);
        level_end_as_process();
        loading_message_show();
        pause_game(PAUSE_LEAVING);
        level_end_as_process();
        g_game_state = GAME_LEAVES;
        enemies_start_over();
        g_goes_to = TO_CHECKPOINT;
    } else {
        pause_game(PAUSE_GAME_OVER);
    }
    g_player_falls_out = 0;
    process_end();
}

void cue_die_if_killed(struct object *object, int16_t argument, int32_t track) {
    enum { ONLY_FALLS = 0, CRIES_OUT = 1, DEATH_CRY = 3 };
    struct character *character = character_of(object);
    if (!character || track != TRACK_BODY || character->health > 0) return;
    if (argument == ONLY_FALLS) {
        character->reaction = REACTION_DIES;
        return;
    }
    if (argument == CRIES_OUT) play_voice(DEATH_CRY, object->voice, &object->place);
    character_death(object, argument, track);
}

void cue_die_if_killed_quietly(struct object *object, int16_t argument, int32_t track) {
    const struct character *character = character_of(object);
    if (character && track == TRACK_BODY && character->health <= 0) character_death(object, argument, track);
}

/* If it is Jax who goes, a life is lost, and that is all. Gives 1 for one of the computer's: then there is more to do. */
static int is_an_enemy(struct character *character) {
    if (is_player(character)) {
        process_start(PLAYER_DEATH_PROCESS, FUNCTION(player_death_process), 124);
        character->goes = 1;
        return 0;
    }
    if (character->played_by >= PLAYED_BY_COMPUTER) return 1;
    fault(300);
    return 0;
}

/* The one that looks for ways for it, and its own */
static void end_processes_of(struct character *character) {
    struct mind *mind = AT(struct mind, character->mind);
    if (mind && mind->process) {
        process_free(AT(struct process, mind->process));
        mind->process = 0;
    }
    if (character->process) {
        process_free(AT(struct process, character->process));
        character->process = 0;
    }
}

static void end_shadow(struct object *object) {
    if (!object->shadow) return;
    object_free(AT(struct object, object->shadow));
    object->shadow = 0;
}

static void one_enemy_less(void) {
    if (g_enemies_there) g_enemies_there--;
}

static void end_character(struct object *object, int body_may_stay) {
    character_free(character_of(object));
    object->character = 0;
    if (!body_may_stay || !extra_keeps_body(object)) object_free_as_process(object);
    one_enemy_less();
}

void character_death(struct object *object, int16_t argument, int32_t track) {
    (void)argument;
    struct character *character = character_of(object);
    if (!character || track != TRACK_BODY || !is_an_enemy(character)) return;
    if (character->on_death) CALL(character->on_death, ADDRESS(character), 0);
    end_processes_of(character);
    if (character->goes) return;
    process_start_with(DEATH_PROCESS, FUNCTION(dead_body_process), 248, ADDRESS(object), 0, 0, 0);
    character->goes = 1;
}

/* The body lies there for 120 ticks, or until nobody sees it. Then the player gets his points. */
void dead_body_process(struct object *object) {
    enum { LOOKS = 15, TICKS_BETWEEN = 8 };
    end_shadow(object);
    gte_load_matrix(&g_view);
    if (!object->character) {
        object_free_as_process(object);
        one_enemy_less();
        return;
    }
    struct enemy *enemy = AT(struct enemy, character_of(object)->enemy);
    if (enemy) enemy->health = 0;
    for (int looks = 0; looks < LOOKS; looks++) {
        struct matrix there;
        process_sleep(TICKS_BETWEEN);
        CALL_AS(object_matrix, object->find_matrix, object, &g_view, &there);
        if (sphere_out_of_view((const struct point *)there.t, object->sight_radius)) break;
    }

    struct character *character = character_of(object);
    enemy = AT(struct enemy, character->enemy);
    if (enemy) {
        enemy->character = 0;
        enemy->health = 0;
        enemy->alert = 0;
        shooter_is_gone(character);
        enemy_free(enemy);
        character->enemy = 0;
        if (g_enemy_count) g_enemy_count--;
    }
    process_start_with(SHOTS_PROCESS, FUNCTION(beaten_points_process), 124, character->who, 0, 0, 0);
    if (ADDRESS(character) == g_boss) g_boss = 0;
    end_character(object, 1);
    process_end();
}

/* ---- out of sight ------------------------------------------------------------------------------------------------------- */

void character_put_away(struct object *object, int16_t argument, int32_t track) {
    (void)argument;
    struct character *character = character_of(object);
    if (!character || track != TRACK_BODY || !is_an_enemy(character)) return;
    character->presence = PRESENCE_ENDS;
    end_processes_of(character);
    if (!character->goes) character_store(object);
}

void character_put_away_itself(struct object *object, int16_t argument, int32_t track) {
    (void)argument;
    struct character *character = character_of(object);
    if (!character || track != TRACK_BODY || !is_an_enemy(character)) return;
    character->presence = PRESENCE_ENDS;
    end_processes_of(character);
    if (character->goes) return;
    process_start_with(DEATH_PROCESS, FUNCTION(character_store_process), 248, ADDRESS(object), 0, 0, 0);
    character->goes = 1;
}

void character_store(struct object *object) {
    const struct character *character = character_of(object);
    struct enemy *enemy = character ? AT(struct enemy, character->enemy) : NULL;
    if (enemy) {
        enemy->place = object_of(character)->place;
        enemy->weapon = character->weapon;
        enemy->health = character->health;
        enemy->alert = character->alert;
        enemy->character = 0;
        shooter_is_gone(character);
    }
    end_shadow(object);
    end_character(object, 0);
}

void character_store_process(struct object *object) {
    character_store(object);
    process_end();
}
