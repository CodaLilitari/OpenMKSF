/* How Tremor fights, the boss of the Gateway.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "tremor.h"

#include "bearings.h"
#include "behaviors.h"
#include "behaviors_by_kind.h"
#include "bosses.h"
#include "script_cues.h"

enum { FIGHTS_WITHIN = 577, NEAR = 192, MAKES_WAY_FROM = 40 };                  /* distances from the player */

static const struct point *place_of(const struct character *character) { return &object_of(character)->place; }

void tremor_go_on(struct character *tremor, int32_t with) {
    if (with < TREMOR_BEGINS || with > TREMOR_THROWS) with = TREMOR_BEGINS;
    const int is_alert = with >= TREMOR_WAITS;
    boss_does(tremor, is_alert ? with - TREMOR_WAITS : with, is_alert);
}

void tremor_choose_place(const struct character *tremor) { g_boss_place = boss_place_away(tremor, g_tremor_places); }

static void run_off_again(struct character *tremor) {
    tremor_choose_place(tremor);
    tremor_go_on(tremor, TREMOR_RUNS_OFF);
}

void tremor_begin(struct character *tremor) {
    enum { FIRST_PLACE = 2 };
    g_boss_delay = 0;
    tremor_go_on(tremor, TREMOR_RUNS_OFF);
    g_boss_place = FIRST_PLACE;
}

/* On the way he strikes a player who is in reach. What he does when he is there depends on how far off the player is. */
void tremor_run_off(struct character *tremor) {
    enum { NEAR_ENOUGH = 128 };
    const struct character *player = the_player();
    const int32_t distance = characters_apart(tremor, player);
    character_direction(tremor, player);                /* The original asks for it and then does without. */
    if (!player->down) {
        if (distance > MAKES_WAY_FROM && distance < NEAR) {
            tremor_go_on(tremor, TREMOR_FIGHTS);
            return;
        }
        if (distance < MAKES_WAY_FROM) tremor->passes_others = 1;
    }
    if (character_run_to(tremor, (const struct point *)&g_tremor_places[g_boss_place]) >= NEAR_ENOUGH) return;
    if (player->down) tremor_go_on(tremor, TREMOR_QUAKES);
    else if (distance <= NEAR) tremor_go_on(tremor, TREMOR_TURNS_AWAY);
    else if (!character_turn_to(tremor, place_of(player))) character_turn_about(tremor, place_of(player));
    else tremor_go_on(tremor, distance < FIGHTS_WITHIN ? TREMOR_QUAKES : TREMOR_THROWS);
}

void tremor_turn_away(struct character *tremor) {
    tremor->flags &= ~FLAGS_OF_BRAWL;
    run_off_again(tremor);
}

void tremor_wait(void) {}

CHECK_WITH(tremor_fight, "g_player->health=100", "g_player->down=0", "tremor->fight_choice=26", "g_player->object->place.x=0",
           "g_player->object->place.z=0", "tremor->object->place.x=300", "tremor->object->place.z=0")
CHECK_WITH(tremor_fight, "g_player->health=100", "g_player->down=0", "g_player->flags=0x40000",
           "g_known_of_player.blow_began=-100000", "g_player->object->place.x=0", "g_player->object->place.z=0",
           "tremor->object->place.x=140", "tremor->object->place.z=0")
void tremor_fight(struct character *tremor) {
    const struct character *player = the_player();
    if (player->health <= 0) {
        tremor->flags &= ~FLAGS_OF_BRAWL;
        tremor_go_on(tremor, TREMOR_KEEPS_OFF);
        return;
    }
    if (player->down) {
        tremor_go_on(tremor, TREMOR_TURNS_AWAY);
        return;
    }
    const int32_t distance = characters_apart(tremor, player);
    character_turn(tremor, character_direction(tremor, player));
    if (distance >= FIGHTS_WITHIN) {
        tremor_go_on(tremor, TREMOR_TURNS_AWAY);
        tremor->hurt_by = 0;
        return;
    }
    int32_t choice = brawl_choose(tremor, distance);
    if (distance < MAKES_WAY_FROM) {
        tremor->passes_others = 1;
        run_off_again(tremor);
        return;
    }
    if (distance < g_answer_distance) {
        const int32_t answer = brawl_answer(tremor, distance, &choice);
        if (answer == BRAWL_ENDS) tremor_go_on(tremor, TREMOR_TURNS_AWAY);
        if (answer != BRAWL_GOES_ON) return;
    }
    if (!tremor->fight_choice) choice = g_brawl_choice;
    brawl_strike(tremor, choice);
}

void tremor_approach(struct character *tremor) {
    const struct character *player = the_player();
    int32_t distance = characters_apart(tremor, player);
    const int32_t heading = character_direction(tremor, player);
    if (player->down) {
        run_off_again(tremor);
        return;
    }
    if (way_out_along_wall(tremor, heading)) return;
    if (distance >= NEAR) distance = character_run_to(tremor, place_of(player));
    if (character_turn(tremor, heading) && distance < NEAR) tremor_go_on(tremor, TREMOR_FIGHTS);
}

/* As soon as he faces the player. If that one lies there or is dead he only turns away sooner: he does it all the same. */
static void special_at_player(struct character *tremor, int32_t special) {
    struct character *player = the_player();
    const int32_t heading = character_direction(tremor, player);
    if (player->down || player->health <= 0) tremor_go_on(tremor, TREMOR_TURNS_AWAY);
    if (!character_turn(tremor, heading)) return;
    player->hit_by = ADDRESS(tremor);
    special_start(tremor, special);
    tremor_go_on(tremor, TREMOR_TURNS_AWAY);
}

void tremor_throw(struct character *tremor) { special_at_player(tremor, SPECIAL_TREMOR_THROWS); }
void tremor_quake(struct character *tremor) { special_at_player(tremor, SPECIAL_TREMOR_QUAKES); }

/* ---- something else ------------------------------------------------------------------------------------------------------ */

void program_prepare(void) {}
