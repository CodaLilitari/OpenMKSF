/* How Kano fights, the last boss.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "kano.h"

#include "bearings.h"
#include "behaviors.h"
#include "bosses.h"
#include "script_cues.h"

static const struct point *place_of(const struct character *character) { return &object_of(character)->place; }
static const struct point *his_place(void) { return (const struct point *)&g_kano_places[g_boss_place]; }

/* The way from one place to another over the floor, 4096 long */
static struct short_vector way_between(const struct point *from, const struct point *to) {
    struct short_vector way = {to->x - from->x, 0, to->z - from->z, 0};
    VectorNormalSS(&way, &way);
    return way;
}

void kano_choose_place(const struct character *character) {
    enum { MORE_THAN_ANY = 12000 };
    const struct point *here = place_of(character);
    character_direction(character, the_player());       /* The original asks for it and then does without. */
    const struct short_vector from_player = way_between(place_of(the_player()), here);
    int32_t least = MORE_THAN_ANY, best = 0;
    for (int32_t i = 0; i < 4; i++) {
        if (i == g_boss_place) continue;
        const struct short_vector from_there = way_between((const struct point *)&g_kano_places[i], here);
        const int32_t alike = (from_player.x * from_there.x + from_player.z * from_there.z) >> 12;
        if (alike >= least) continue;
        least = alike;
        best = i;
    }
    g_boss_place = best;
}

/* `behavior` is KANO_RUNS_OFF or KANO_TAUNTS: with both he runs there. */
static void change_place(struct character *kano, int32_t behavior) {
    boss_does(kano, behavior, 0);
    kano_choose_place(kano);
}

CHECK_WITH(kano_begin, "g_boss_delay=3")
void kano_begin(struct character *kano) {
    boss_waits();
    g_kano_throws = 0;
    g_kano_leaps = 0;
    g_kano_throw_wait = 0;
    kano->behavior = KANO_RUNS_OFF;
    kano_choose_place(kano);
}

void kano_run_off(struct character *kano) {
    const int32_t distance = characters_apart_exactly(kano, the_player());
    if (kano->state == STATE_SPECIAL) return;
    g_kano_throws = 0;
    g_kano_leaps = 0;
    g_kano_throw_wait = 0;
    if (distance < g_kano_strikes_from && !player_is_out()) {
        boss_does(kano, KANO_FIGHTS, 1);
        return;
    }
    kano->times_down = 0;
    if (character_run_to(kano, his_place()) >= BOSS_IS_THERE) return;
    boss_does(kano, KANO_THROWS, 1);
    g_boss_unread = 0;
    g_boss_throws = 0;
    g_boss_throw_wait = 0;
}

/* After he has been knocked down he blocks before he strikes again. */
static void block_or_strike(struct character *kano) {
    enum { FRAMES = 60 };
    if (!(kano->flags & FLAG_BLOCKS)) {
        g_kano_blocks = 0;
    } else if (g_kano_blocks++ > FRAMES) {
        kano->times_down = 0;
        kano->flags &= ~FLAG_BLOCKS;
        boss_punches(kano);
        return;
    }
    boss_blocks(kano);
}

static void throw_blade(struct character *kano, int32_t turned_away) {
    enum { FRAMES_BETWEEN = 8 };
    character_turn_about(kano, place_of(the_player()));
    if (turned_away < g_facing_angle && g_kano_throw_wait <= 0) {
        kano->target = the_player()->object;
        special_start(kano, SPECIAL_KANO_THROWS);
        g_kano_throw_wait = FRAMES_BETWEEN;
        g_kano_throws++;
    }
    if (g_kano_throw_wait > 0) g_kano_throw_wait--;
}

static void leap(struct character *kano, int32_t turned_away) {
    character_turn_about(kano, place_of(the_player()));
    if (turned_away >= g_facing_angle) return;
    special_start(kano, SPECIAL_KANO_LEAPS);
    g_kano_leaps++;
}

CHECK_WITH(kano_throw, "kano->state=1", "g_player->down=0", "kano->times_down=1", "kano->flags|=0x40000", "g_kano_blocks=60",
           "kano->object->place.x=g_player->object->place.x", "kano->object->place.z=g_player->object->place.z")
CHECK_WITH(kano_throw, "kano->state=1", "g_player->down=0", "kano->times_down=1", "kano->flags|=0x40000", "g_kano_blocks=61",
           "kano->object->place.x=g_player->object->place.x", "kano->object->place.z=g_player->object->place.z")
CHECK_WITH(kano_throw, "kano->state=1", "g_player->down=0", "g_kano_throws=2", "g_kano_leaps=0", "kano->object->angles[1]=4000",
           "kano->object->place.x=0", "kano->object->place.z=0", "g_player->object->place.x=0", "g_player->object->place.z=400")
void kano_throw(struct character *kano) {
    enum { THROWS = 2 };
    const struct player_seen player = boss_looks(kano);
    const int32_t turned_away = boss_turned_away(kano, player.heading);
    if (kano->state == STATE_SPECIAL) return;
    if (the_player()->down) {
        change_place(kano, g_kano_leaps > 0 ? KANO_TAUNTS : KANO_RUNS_OFF);
    } else if (player.distance < g_kano_strikes_from) {
        if (kano->times_down) block_or_strike(kano);
        else boss_does(kano, KANO_FIGHTS, 0);
    } else if (g_kano_throws < THROWS) {
        if (player.distance >= g_kano_throws_from) throw_blade(kano, turned_away);
        else change_place(kano, KANO_RUNS_OFF);
    } else if (player.distance < g_kano_leaps_from) {
        change_place(kano, KANO_RUNS_OFF);
    } else if (player.distance > g_kano_leaps_up_to) {
        character_run_to(kano, place_of(the_player()));
    } else if (g_kano_leaps > 0) {
        change_place(kano, KANO_TAUNTS);
    } else {
        leap(kano, turned_away);
    }
}

/* He does so once he is at the place. */
CHECK_WITH(kano_taunt, "kano->state=1")
void kano_taunt(struct character *kano) {
    boss_looks(kano);                                   /* and does not care */
    if (kano->state == STATE_SPECIAL || character_run_to(kano, his_place()) >= BOSS_IS_THERE) return;
    special_start(kano, SPECIAL_KANO_TAUNTS);
    boss_does(kano, KANO_RUNS_OFF, 0);
}

static void strike(struct character *kano) {
    boss_stops_blocking(kano);
    boss_punches(kano);
}

void kano_stop(struct character *kano) {
    const struct player_seen player = boss_looks(kano);
    if (kano->state == STATE_SPECIAL) return;
    if (player.distance < g_kano_strikes_from && !the_player()->down) strike(kano);
    boss_does(kano, KANO_RUNS_OFF, 0);
    character_turn_about(kano, his_place());
}

void kano_fight(struct character *kano) {
    const struct player_seen player = boss_looks(kano);
    if (player_is_out() || player.distance >= g_kano_strikes_from) change_place(kano, KANO_RUNS_OFF);
    else if (kano->times_down) block_or_strike(kano);
    else boss_punches(kano);
}

static void leap_if_right(struct character *kano, struct player_seen player) {
    if (player.distance <= g_kano_leaps_from || player.distance >= g_kano_leaps_up_to) return;
    character_turn(kano, player.heading);
    special_start(kano, SPECIAL_KANO_LEAPS);
}

void kano_fight_too(struct character *kano) {
    const struct player_seen player = boss_looks(kano);
    if (kano->state == STATE_SPECIAL) return;
    if (player_is_out()) {
        change_place(kano, KANO_RUNS_OFF);
        return;
    }
    alert_fights(kano);
    kano->flags &= ~(FLAG_BLOCKS | FLAG_LOW_PUNCH | FLAG_LOW_KICK | FLAG_STYLE);            /* His own blows instead */
    if (player.distance < g_kano_strikes_from) boss_punches(kano);
    else leap_if_right(kano, player);
}

static int rush_is_over(struct character *kano) {
    enum { NEAR_ENOUGH = 128 };
    if (the_player()->spared) return 1;
    if (!g_boss_has_goal) {
        boss_marks_goal();
        return 0;
    }
    if (character_run_to(kano, &g_rush_goal) >= NEAR_ENOUGH) return 0;
    character_turn(kano, character_direction(kano, the_player()));
    return 1;
}

void kano_rush(struct character *kano) {
    const struct player_seen player = boss_looks(kano);
    if (kano->state == STATE_SPECIAL) return;
    if (rush_is_over(kano)) {
        change_place(kano, KANO_RUNS_OFF);
        g_boss_has_goal = 0;
    } else if (player.distance < g_kano_strikes_from && !player_is_out()) {
        strike(kano);
    } else {
        leap_if_right(kano, player);
    }
}
