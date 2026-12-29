/* How Jarek fights, the boss of the Office.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "jarek.h"

#include "bearings.h"
#include "behaviors.h"
#include "blood_and_debris.h"
#include "bosses.h"
#include "fight_streaks.h"
#include "game_sounds.h"
#include "kano.h"
#include "level_drawing.h"
#include "objects.h"
#include "particles.h"
#include "process.h"
#include "script_cues.h"

static const struct point *place_of(const struct character *character) { return &object_of(character)->place; }
static const struct point *his_place(void) { return (const struct point *)&g_jarek_places[g_boss_place]; }

/* ---- his behaviors ------------------------------------------------------------------------------------------------------ */

void jarek_choose_place(const struct character *jarek) { g_boss_place = boss_place_away(jarek, g_jarek_places); }

static void run_off_again(struct character *jarek) {
    boss_does(jarek, JAREK_RUNS_OFF, 0);
    jarek_choose_place(jarek);
}

static void throw_blade(struct character *jarek) { special_start(jarek, SPECIAL_JAREK_THROWS); }

static void throw_orb(struct character *jarek) {
    g_jarek_orb_flies = 1;
    special_start(jarek, SPECIAL_JAREK_ORB);
}

CHECK_WITH(jarek_begin, "g_boss_delay=3")
void jarek_begin(struct character *jarek) {
    boss_waits();
    g_jarek_taunts = 3;
    g_jarek_blade_speed = 36;
    g_jarek_orb_speed = 20;
    g_jarek_throws = 0;
    g_jarek_throw_wait = 0;
    g_jarek_orb_flies = 0;
    g_jarek_orb_is_second = 0;
    g_jarek_orb_turns = 1;
    jarek->behavior = JAREK_RUNS_OFF;
    jarek_choose_place(jarek);
}

void jarek_run_off(struct character *jarek) {
    const int32_t distance = characters_apart_exactly(jarek, the_player());
    if (jarek->state == STATE_SPECIAL) return;
    g_jarek_throws = 0;
    g_jarek_throw_wait = 0;
    if (distance > g_jarek_makes_way_from && distance < g_jarek_strikes_from && !player_is_out()) {
        boss_does(jarek, JAREK_FIGHTS, 1);
        return;
    }
    jarek->times_down = 0;
    if (distance < g_jarek_makes_way_from) jarek->passes_others = 1;
    if (character_run_to(jarek, his_place()) < BOSS_IS_THERE) boss_does(jarek, JAREK_THROWS, 1);
}

/* Each time the blades are faster than before. */
static void aim_and_throw(struct character *jarek, int32_t turned_away) {
    enum { FRAMES_BETWEEN = 2, FASTEST = 76 };
    character_turn_about(jarek, place_of(the_player()));
    if (turned_away < g_facing_angle && g_jarek_throw_wait <= 0) {
        jarek->target = the_player()->object;
        g_jarek_blade_speed += g_difficulty + 1;
        if (g_jarek_blade_speed > FASTEST) g_jarek_blade_speed = FASTEST;
        throw_blade(jarek);
        g_jarek_throw_wait = FRAMES_BETWEEN;
        g_jarek_throws++;
    }
    if (g_jarek_throw_wait > 0) g_jarek_throw_wait--;
}

void jarek_throw(struct character *jarek) {
    enum { THROWS = 4, TAUNTS = 2 };
    const struct player_seen player = boss_looks(jarek);
    const int32_t turned_away = boss_turned_away(jarek, player.heading);
    if (jarek->state == STATE_SPECIAL) return;
    if (the_player()->down || player.distance < g_jarek_makes_way_from) {
        run_off_again(jarek);
    } else if (player.distance < g_jarek_strikes_from) {
        if (jarek->times_down) boss_blocks(jarek);
        else boss_does(jarek, JAREK_FIGHTS, 0);
    } else if (g_jarek_throws >= THROWS) {
        g_jarek_taunts = TAUNTS;
        boss_does(jarek, JAREK_TAUNTS, 0);
    } else if (player.distance < g_jarek_throws_from) {
        run_off_again(jarek);
    } else {
        aim_and_throw(jarek, turned_away);
    }
}

void jarek_taunt(struct character *jarek) {
    enum { FRAMES_BETWEEN = 4, FRAME_OF_ORB = 2 };
    const struct player_seen player = boss_looks(jarek);
    if (jarek->state == STATE_SPECIAL) return;
    if (player.distance < g_jarek_makes_way_from) {
        run_off_again(jarek);
    } else if (player.distance < g_jarek_strikes_from && !player_is_out()) {
        boss_does(jarek, JAREK_FIGHTS, 1);
    } else if ((player.distance < g_jarek_throws_from && !player_is_out()) || g_jarek_taunts == 0) {
        jarek_choose_place(jarek);
        boss_does(jarek, JAREK_RUNS_OFF, 0);
    } else if (--g_jarek_taunt_wait <= 0) {
        g_jarek_taunt_wait = FRAMES_BETWEEN;
        special_start(jarek, SPECIAL_JAREK_TAUNTS);
        g_jarek_taunts--;
    } else if (g_jarek_taunt_wait == FRAME_OF_ORB) {
        character_turn_about(jarek, place_of(the_player()));
        if (!g_jarek_orb_flies && g_difficulty > DIFFICULTY_EASY) throw_orb(jarek);
    }
}

void jarek_stop(struct character *jarek) {
    const struct player_seen player = boss_looks(jarek);
    if (jarek->state == STATE_SPECIAL) return;
    if (player.distance < g_jarek_makes_way_from) {
        run_off_again(jarek);
        return;
    }
    if (player.distance < g_jarek_strikes_from && !the_player()->down) boss_strikes(jarek);
    run_off_again(jarek);
    character_turn_about(jarek, his_place());
}

void jarek_fight_alert(struct character *jarek) {
    const struct player_seen player = boss_looks(jarek);
    boss_stops_blocking(jarek);
    const int is_near = player.distance >= g_jarek_makes_way_from && player.distance < g_jarek_strikes_from;
    if (is_near && !player_is_out()) boss_punches(jarek);
    else run_off_again(jarek);
}

void jarek_fight(struct character *jarek) {
    character_direction(jarek, the_player());           /* The original asks for it and then does without. */
    const int32_t distance = character_run_to(jarek, place_of(the_player()));
    if (player_is_out()) run_off_again(jarek);
    else if (distance < g_jarek_strikes_from) boss_punches(jarek);
}

void jarek_fight_too(struct character *jarek) {
    const struct player_seen player = boss_looks(jarek);
    if (jarek->state == STATE_SPECIAL) return;
    if (player.distance < g_jarek_makes_way_from) {
        run_off_again(jarek);
    } else if (player.distance < g_jarek_strikes_from) {
        boss_punches(jarek);
        run_off_again(jarek);
    } else if (player.distance > g_jarek_throws_from && player.distance < g_jarek_throws_up_to) {
        character_turn(jarek, player.heading);
        throw_blade(jarek);
        run_off_again(jarek);
    } else {
        character_turn_about(jarek, place_of(the_player()));
        if (g_jarek_orb_flies) run_off_again(jarek);
        else throw_orb(jarek);
    }
}

/* To where the player was as it began. The original takes one of Kano's places when it breaks this off: a mistake, it seems. */
CHECK_WITH(jarek_rush, "g_boss_has_goal=1", "jarek->state=1", "g_player->spared=0", "g_jarek_orb_flies=0",
           "g_rush_goal.x=jarek->object->place.x", "g_rush_goal.z=jarek->object->place.z")
CHECK_WITH(jarek_rush, "g_boss_has_goal=1", "jarek->state=1", "g_player->spared=0", "g_player->down=0", "g_jarek_orb_flies=1",
           "g_rush_goal.x=jarek->object->place.x", "g_rush_goal.z=jarek->object->place.z",
           "g_player->object->place.x=jarek->object->place.x", "g_player->object->place.z=jarek->object->place.z")
CHECK_WITH(jarek_rush, "g_boss_has_goal=1", "jarek->state=1", "g_player->spared=0", "g_rush_goal.x=5000", "g_rush_goal.z=5000")
void jarek_rush(struct character *jarek) {
    enum { THROWS_ORB_FROM = 512 };
    const struct player_seen player = boss_looks(jarek);
    if (jarek->state == STATE_SPECIAL) return;
    if (the_player()->spared) {
        boss_does(jarek, JAREK_RUNS_OFF, 0);
        kano_choose_place(jarek);
        g_boss_has_goal = 0;
        return;
    }
    if (!g_boss_has_goal) {
        boss_marks_goal();
    } else {
        const int32_t distance = character_run_to(jarek, &g_rush_goal);
        if (distance < THROWS_ORB_FROM && !g_jarek_orb_flies) {
            character_turn(jarek, character_direction(jarek, the_player()));
            throw_orb(jarek);
            run_off_again(jarek);
            g_boss_has_goal = 0;
            return;
        }
        if (distance < g_jarek_strikes_from && player.distance < g_jarek_strikes_from && !player_is_out()) {
            boss_does(jarek, JAREK_FIGHTS, 1);
            return;
        }
    }
    if (player.distance < g_jarek_strikes_from && !player_is_out()) {
        boss_strikes(jarek);
    } else if (player.distance > g_jarek_throws_from && player.distance < g_jarek_throws_up_to) {
        character_turn(jarek, player.heading);
        throw_blade(jarek);
    }
}

/* ---- what he throws ----------------------------------------------------------------------------------------------------- */

static void throw_begins(const struct object *object, ref process) {
    process_start_with(THROWN_THING_PROCESS, process, 500, object->character, 0, 0, 0);
}

void cue_jarek_throw_orb(const struct object *object) { throw_begins(object, FUNCTION(jarek_orb_process)); }
void cue_jarek_throw_blade(const struct object *object) { throw_begins(object, FUNCTION(jarek_blade_process)); }

/* An orb that has got to the player holds him, and Jarek comes and strikes. In the middle of a kombo it fails. */
static void orb_catches_player(struct character *jarek, struct thrown *orb) {
    enum { FRAMES = 50, SMOKE = 12 };
    const struct point *place = &orb->item->place;
    int32_t frames = 1;
    if (the_player()->in_kombo) {
        smoke_puff(place, SMOKE);
        play_sound(SOUND_ORB_FAILS, place);
    } else {
        frames = FRAMES;
        play_sound(SOUND_ORB_HOLDS, place);
        boss_does(jarek, JAREK_FIGHTS, 0);
        jarek->flags |= FLAG_CAN_ACT;
        jarek->stunned_frames = 0;
        player_caught();
    }
    orb_glows(orb, frames);
    object_free((struct object *)orb->item);
    player_let_go();
    run_off_again(jarek);
}

/* The next one turns round at borders once more often, if this is a second one. */
static int32_t orb_turns(void) {
    enum { MOST = 3 };
    if (++g_jarek_orb_is_second > 1) {
        g_jarek_orb_is_second = 0;
        if (++g_jarek_orb_turns > MOST) g_jarek_orb_turns = MOST;
    }
    return g_jarek_orb_turns;
}

CHECK_WITH(jarek_orb_process, "g_jarek_orb_is_second=1", "g_jarek_orb_turns=3", "g_player->in_kombo=1", "g_player->down=0",
           "jarek->target=g_player->object", "jarek->object->place.x=g_player->object->place.x",
           "jarek->object->place.z=g_player->object->place.z")
void jarek_orb_process(struct character *jarek) {
    enum { FASTEST = 26 };
    if (++g_jarek_orb_speed > FASTEST) g_jarek_orb_speed = FASTEST;
    struct thrown orb = {0};
    orb.item = item_in_hand(jarek, ITEM_ORB);
    if (!orb.item) return;
    orb_begin(orb.item);
    orb.target = boss_target(jarek);
    int32_t squared = thrown_looks(&orb);
    thrown_turns(&orb, g_jarek_orb_speed);
    orb.light = moving_light_new();

    int32_t turns_left = orb_turns();
    play_sound(SOUND_ORB_FLIES, &orb.item->place);
    while (turns_left > 0) {
        orb_shines(&orb);
        squared = thrown_looks(&orb);
        thrown_follows(&orb, g_jarek_orb_speed);
        if (squared < THROWN_REACHES && !target_is_down(orb.target)) break;
        thrown_moves(&orb);
        if (thrown_turns_at_border(&orb, g_jarek_hall, g_jarek_orb_speed)) turns_left--;
        process_sleep(1);
    }
    process_sleep(1);
    stop_sound(SOUND_ORB_FLIES);
    if (squared < THROWN_REACHES && !target_is_down(orb.target)) {
        orb_catches_player(jarek, &orb);
    } else {
        process_sleep(1);
        object_free((struct object *)orb.item);
    }
    g_jarek_orb_flies = 0;
    if (orb.light) orb.light->frames = 1;
}

void jarek_blade_process(struct character *jarek) {
    enum { SPIN = 384, FRAMES = 480, SOUND_OF_THROW = 216, SOUND_OF_HIT = 220 };
    static const struct glow glow = {.red = 2040, .green = 1020, .reach = 1280, .flicker = 768, .frames = 2};
    struct thrown blade = {0};
    struct item_object *item = blade.item = item_in_hand(jarek, ITEM_JAREKS_BLADE);
    if (!item) return;
    item->turning[1] = SPIN;
    item->flags &= ~LYING_CAN_BE_TAKEN;
    blade.target = boss_target(jarek);
    int32_t squared = thrown_looks(&blade);
    thrown_steps(&blade, g_jarek_blade_speed);
    if (!g_jarek_blade_shines) {
        blade.light = moving_light_new();
        g_jarek_blade_shines = 1;
    }
    play_sound(SOUND_OF_THROW, &item->place);
    for (int32_t frame = 0; frame < FRAMES; frame++) {
        if (frame % 2) blade_glint_start(ADDRESS(&item->place), item->angles[1], 64, 8);
        squared = thrown_looks(&blade);
        if (squared < THROWN_REACHES && !target_is_down(blade.target)) break;
        thrown_moves(&blade);
        light_set(blade.light, &glow, &item->place);
        if (!is_in_hall(&item->place, g_jarek_hall)) break;
        process_sleep(1);
    }
    process_sleep(1);
    if (squared < THROWN_REACHES && !target_is_down(blade.target)) {
        play_sound(SOUND_OF_HIT, &item->place);
        g_boss_holds_frames = 0;
        const struct point wound = target_place(blade.target);
        blood_cloud(&wound);
        item_hurts_player(item, jarek, AMMUNITION_ROCKETS);
        item_lets_go(item);
        process_sleep(10);
    } else {
        process_sleep(1);
        smoke_puff_large(&item->place, 12);
        g_jarek_blade_shines = 0;
    }
    object_free((struct object *)item);
}
