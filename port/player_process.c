/* The player's own process: what he wants, read from the controller, and what becomes of it in each frame.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "player_process.h"

#include <stdlib.h>

#include "animation_scripts.h"
#include "attacks_and_deaths.h"
#include "bearings.h"
#include "body_effects.h"
#include "character_making.h"
#include "controllers.h"
#include "fight_moves.h"
#include "footing.h"
#include "game_sounds.h"
#include "gun_sight.h"
#include "process.h"
#include "script_cues.h"
#include "shooting.h"
#include "walls_and_floors.h"

static struct object *body_of(const struct character *character) { return AT(struct object, character->object); }

/* ---- the process ------------------------------------------------------------------------------------------------------ */

static void player_begin(struct character *character) {
    nothing_as_character_begins();
    g_look_button_frames = 0;
    g_next_press = 0;
    character->mode = MODE_GROUND;
    character->flags |= FLAG_CAN_ACT;
    character->kombo_step = 0;
    character->presses[0] = 0;
    character->press_count = 0;
    character->presses_made = 0;
    character->kombo_frames = 0;
    character->in_kombo = 0;
    character->kombo_ends = 0;
    character->kombo_victim = 0;
    character->dies_after_kombo = 0;
    character->outlived_kombo = 0;
    character->buttons_up = 0;
    character->held = 0;
    character->stunned_frames = 0;
    character->spared = 0;
    character->shove = (struct point){0, 0, 0};
    character->weapon_wait = 0;
    character->shot_only = 0;
    const struct script_set *scripts = AT(const struct script_set, character->scripts);
    animation_start(body_of(character), *AT(const ref, scripts->tables[TRACK_BODY]), TRACK_BODY);
}

/* Finds the ground below him and puts his shadow there. It answers how many frames later that is to be done again: the longer it
 * has taken, the later. `began` is the line of the picture at which this frame's work was done. */
static int32_t shadow_finds_ground(struct character *character, int32_t began) {
    struct object *body = body_of(character);
    int32_t height = body->place.y;
    if (character->mode != MODE_GROUND) {
        if (!floor_under(&body->place, &height, -100)) height = body->place.y + 50;
        began = height;                                 /* a mistake of the original, which keeps both in the same place */
    }
    shadow_place(body, height, 0);
    g_player_floor_new = 1;
    g_player_floor = height;
    struct object *player = body_of(AT(struct character, g_player));
    if (player->place.y > 20000) character_put_away_itself(player, 0, 0);
    int32_t took = (VSync(1) - began) & 0x7FFF;
    return took < 6 ? 1 : took < 20 ? 2 : took < 40 ? 3 : 6;
}

void player_process(struct character *character) {
    enum { FLOOR_BELOW = 180, FLOOR_ABOVE = -180 };
    player_begin(character);
    process_sleep(1);
    memset(character->turning, 0, sizeof character->turning);
    for (int32_t shadow_waits = 0;;) {
        struct object *body = body_of(character);
        character->last_state = character->state;
        player_reads_controller(character);
        character_move(character);
        character_choose_move(character);
        if (character->mode == MODE_GROUND || character->mode == MODE_HOLDS) {
            int32_t height;
            int32_t floor = floor_near(&body->place, &body->place, FLOOR_BELOW, FLOOR_ABOVE, 55, body->radius, &height);
            floor_carries(floor, character, height);
        }
        character_smooth_place(character);
        g_player_floor_new = 0;
        int32_t line = VSync(1);
        if (character->spared_frames && --character->spared_frames <= 0) character->spared = 0;
        if (--shadow_waits > 0) shadow_place(body, 0, 1);
        else shadow_waits = shadow_finds_ground(character, line);
        nothing_as_frame_ends();
        body->floor_kind = g_floor_kind;
        if (character->flags & FLAG_IN_STANCE && (character->stance_frames <= 0 || --character->stance_frames <= 0))
            character->flags &= ~FLAG_IN_STANCE;
        character_burns(character);
        process_sleep(1);
    }
}

void character_take_stance(struct character *character, int32_t time) {
    if (character->stance_frames < time * 5) character->stance_frames = time * 5;
    character->flags |= FLAG_IN_STANCE;
}

void others_hold_still(int32_t frames) {
    if (AT(struct character, g_player)->held) return;
    processes_end(BLOW_PROCESS);
    for (ref at = g_characters; at; at = AT(struct character, at)->next)
        if (at != g_player) AT(struct character, at)->stunned_frames = frames;
}

void player_falls_process(void) {
    play_sound(221, &body_of(AT(struct character, g_player))->place);
    process_sleep(60);
    player_death_process();
}

int32_t stride_speed(int32_t frame, const struct stride *strides) {
    while (strides->until < frame) strides++;
    return strides->speed;
}

void player_nothing(void) {}
void player_nothing_more(void) {}
void player_timing(void) { VSync(1); }

/* ---- the stick -------------------------------------------------------------------------------------------------------- */

/* The side to which the stick points: it can be so far away from right and left, and still count */
static int32_t stick_side(int32_t from_right, int32_t from_left) {
    enum { HALF_A_TURN = 2048 };
    int32_t angle = abs(g_stick_angle);
    return angle < from_right ? SIDE_RIGHT : angle > HALF_A_TURN - from_left ? SIDE_LEFT : 0;
}

static void player_reads_stick(struct character *character) {
    if (g_stick_waits == 0) {
        character->pace = g_walk_step;
        character->heading = g_walk_angle;
    } else if (g_stick_waits > 0) {
        g_stick_waits--;
    } else {
        character->pace = 0;
        character->heading = 0;
        g_stick_waits++;
    }
    if (character->flags & FLAG_LIES) character->pace = 0;
    character->wants_way = 0;
    character->wants_side = character->pace ? stick_side(300, 300) : 0;
}

static void flag_set(struct character *character, uint32_t flag, int on) {
    if (on) character->flags |= flag;
    else character->flags &= ~flag;
}

static void stick_is_ahead(struct character *character) {
    int32_t away = yaw_between(character->heading, body_of(character)->angles[1]);
    flag_set(character, FLAG_STICK_AHEAD, character->pace && abs(away) < 800);
}

/* ---- blows ------------------------------------------------------------------------------------------------------------ */

/* With the turbo button a punch becomes a smash and a kick a charge, small or big, if he has the energy for it. */
enum { NO_POWER, SMALL_POWER, BIG_POWER };

static int32_t power_of_blow(void) {
    enum { FOR_SMALL = 15, FOR_BIG = 40 };
    if (!(g_buttons & g_button_turbo) || g_energy < FOR_SMALL) return NO_POWER;
    return g_energy < FOR_BIG ? SMALL_POWER : BIG_POWER;
}

enum { STYLE_BY_BUTTON = 0x1000000, STYLE_OF_OTHERS = 0x4000000 };              /* two of the bits of FLAG_STYLE */

/* Is there a button to be answered? Each time that it is pressed that is so once. */
static int wants_blow(struct character *character, uint32_t button, uint32_t seen) {
    if (character->flags & (FLAG_BLOW_SEEN | seen) || character->health <= 0) return 0;
    if (character->flags2 & FLAG2_LOOKS || !(g_pressed & button)) return 0;
    character->flags = (character->flags | FLAG_BLOW_SEEN | seen) & ~STYLE_OF_OTHERS;
    return 1;
}

static void power_move(struct character *character, uint32_t flag, uint32_t flag2, int32_t small_charge) {
    enum { OTHERS_WAIT = 30 };
    character->flags |= flag;
    character->flags2 |= flag2;
    character->small_charge = small_charge;
    others_hold_still(OTHERS_WAIT);
}

static void player_reads_blows(struct character *character) {
    flag_set(character, STYLE_BY_BUTTON, g_pressed & g_button_style);
    if (wants_blow(character, g_button_high_punch, FLAG_HIGH_PUNCH_SEEN)) {
        int32_t power = power_of_blow();
        if (power == NO_POWER) character->flags |= FLAG_HIGH_PUNCH;
        if (power == SMALL_POWER) power_move(character, FLAG_SMASH, 0, 0);
        if (power == BIG_POWER) power_move(character, FLAG_BIG_SMASH, 0, 1);
    }
    if (wants_blow(character, g_button_low_punch, FLAG_LOW_PUNCH_SEEN)) {
        if (power_of_blow() == NO_POWER) character->flags |= FLAG_LOW_PUNCH;
        else power_move(character, FLAG_SMASH, 0, 0);
    }
    if (wants_blow(character, g_button_low_kick, FLAG_LOW_KICK_SEEN)) {
        if (power_of_blow() == NO_POWER) character->flags |= FLAG_LOW_KICK;
        else power_move(character, 0, FLAG2_CHARGE, 1);
    }
    if (wants_blow(character, g_button_high_kick, FLAG_HIGH_KICK_SEEN)) {
        int32_t power = power_of_blow();
        if (power == NO_POWER) character->flags |= FLAG_HIGH_KICK;
        if (power == SMALL_POWER) power_move(character, 0, FLAG2_CHARGE, 1);
        if (power == BIG_POWER) power_move(character, 0, FLAG2_BIG_CHARGE, 0);
        if (!(g_buttons & g_button_turbo)) character->small_charge = 0;
    }
}

/* Once no button for a blow is down, the next press counts. */
static void blows_forgotten(struct character *character) {
    enum {
        ALL_SEEN = FLAG_BLOW_SEEN | FLAG_HIGH_PUNCH_SEEN | FLAG_LOW_PUNCH_SEEN | FLAG_LOW_KICK_SEEN | FLAG_HIGH_KICK_SEEN
    };
    if (g_pressed & (g_button_hold | g_button_low_punch | g_button_high_punch | g_button_low_kick | g_button_high_kick)) return;
    character->flags &= ~(FLAGS_OF_BLOWS | ALL_SEEN | FLAG_SMASH | FLAG_BIG_SMASH);
    character->flags2 &= ~(FLAG2_CHARGE | FLAG2_BIG_CHARGE);
}

/* Whether he keeps his guard up. As long as he does, he does nothing else. */
static int player_blocks(struct character *character) {
    enum {
        NOT_WHILE_HE_BLOCKS = FLAG_HOLDS_ON | FLAG_STICK_AHEAD | FLAG_WATCHES_STICK | FLAG_SIDESTEPS | FLAG_LOW_PUNCH |
                              FLAG_HIGH_PUNCH_SEEN | FLAG_LOW_KICK | FLAG_LOW_KICK_SEEN
    };
    int wants = (g_buttons & g_button_block) != 0, on_ground = character->mode == MODE_GROUND;
    if (character->weapon_in_hand || character->weapon_wanted) {
        if (wants && on_ground) character->state = STATE_STANDS;
        if (wants && on_ground && character->health > 0) {
            character->flags |= FLAG_BLOCKS;
            return 1;
        }
        character->flags &= ~(FLAG_BLOCKS | FLAG_CAN_BLOCK);
        return 0;
    }
    if (!on_ground || character->state == STATE_RUNS || character->flags2 & FLAG2_LOOKS) {
        character->flags &= ~(FLAG_BLOCKS | FLAG_CAN_BLOCK);
        return 0;
    }
    if (!(character->flags & (FLAG_CAN_ACT | FLAG_CAN_BLOCK))) return 0;
    if (character->flags & FLAG_CAN_ACT) character->flags &= ~FLAG_CAN_BLOCK;
    character->flags &= ~FLAG_BLOCKS;
    if (!wants) return 0;
    character->state = STATE_STANDS;
    if (character->health > 0) character->flags |= FLAG_BLOCKS;
    character->flags &= ~NOT_WHILE_HE_BLOCKS;
    return 1;
}

/* ---- the weapon ------------------------------------------------------------------------------------------------------- */

static void player_reads_weapon_button(struct character *character) {
    if (g_pressed & g_button_weapon && character->weapon_in_hand == character->weapon_wanted)
        character->weapon_wanted = character->weapon_in_hand ? WEAPON_NONE : character->weapon;
    if (character->weapon_in_hand) character->flags2 |= FLAG2_ARMED;
    else character->flags2 &= ~FLAG2_ARMED;
}

static void player_reads_trigger(struct character *character) {
    int reloads = ADDRESS(character) == g_player && g_weapon_reloads;
    int ready = character->weapon_in_hand && character->weapon_in_hand == character->weapon_wanted && !reloads;
    if (ready && g_buttons & g_button_fire) {
        character->flags &= ~(FLAG_LOW_PUNCH | FLAG_LOW_KICK);
        character->flags2 |= FLAG2_FIRES;
    } else {
        character->flags2 &= ~FLAG2_FIRES;
    }
}

/* ---- what he does with it --------------------------------------------------------------------------------------------- */

/* The stick to one side: he turns that way on the spot. */
static int32_t side_to_turn_to(const struct character *character) { return character->pace ? stick_side(700, 700) : 0; }

/* The stick as he sees it: ahead, back or to a side, whichever is nearest */
static void sidestep(struct character *character) {
    int32_t direction = yaw_between(body_of(character)->angles[1], character->heading);
    character->state = STATE_SIDESTEPS;
    character->way = character->side = 0;
    if (abs(direction) <= 512) character->way = WAY_FORWARDS;
    else if (abs(direction) > 1535) character->way = WAY_BACKWARDS;
    else character->side = direction > 0 ? SIDE_RIGHT : SIDE_LEFT;
}

static void player_on_ground(struct character *character) {
    int walks = (character->flags & FLAG_WALKS) != 0, sidesteps = (character->flags & FLAG_SIDESTEPS) != 0;
    character->state = STATE_STANDS;
    if (character->flags2 & (FLAG2_FIRES | FLAG2_AIMS)) {
        character->side = side_to_turn_to(character);
    } else if (walks && sidesteps) {
        character->side = side_to_turn_to(character);
        if (character->side) character->state = STATE_TURNS;
    } else if (character->pace) {
        if (sidesteps) sidestep(character);
        else character->state = walks ? STATE_WALKS : STATE_RUNS;
    }
    if (character->pace && !(character->flags2 & FLAG2_AIMS)) character->turns_to = character->heading;

    /* Down here it is the button for a high kick that takes hold of things. */
    flag_set(character, FLAG_HOLDS_ON, character->flags & FLAG_HIGH_KICK);
    if (character->flags & FLAG_HIGH_KICK) stick_is_ahead(character);
    else character->flags &= ~FLAG_STICK_AHEAD;
}

static void player_in_air(struct character *character) {
    character->turns_to = character->heading;
    flag_set(character, FLAG_HOLDS_ON, g_pressed & g_button_hold);
}

/* On a ledge, a ladder or a crate */
static void player_holds_on(struct character *character) {
    int holds = (g_pressed & g_button_hold) != 0, up = g_stick_angle >= 725 && g_stick_angle < 1324;
    flag_set(character, FLAG_HOLDS_ON, holds);
    flag_set(character, FLAG_STICK_AHEAD, holds && character->pace && up);
    if (character->state == STATE_CLIMBS) {
        const struct climb_way none = {0, 0}, *way = character->pace ? &g_climb_ways[g_stick_angle >> 8 & 15] : &none;
        if (character->pace) character->turns_to = character->heading;
        character->way = character->wants_way = way->way;
        character->side = character->wants_side = way->side;
    }
    if (character->state == STATE_PUSHES) character->turns_to = character->heading;
}

void player_reads_controller(struct character *character) {
    enum { OUT_OF_THE_LEVEL = 3000, NEAR_ENOUGH = 100 };
    enum { NOT_WHEN_DEAD = FLAGS_OF_BLOWS | FLAG_HOLDS_ON | FLAG_STICK_AHEAD | FLAG_SIDESTEPS | FLAG_BLOCKS | 0x20000 };
    if (body_of(character)->place.y > OUT_OF_THE_LEVEL) {
        if (g_player_falls_out) return;
        g_player_falls_out = 1;
        process_start(LEVEL_PROCESS, FUNCTION(player_falls_process), 124);
        return;
    }
    if (character->flags & FLAG_GOES_TO_GOAL) {
        g_stick_waits = 1;
        if (character_walk_to(character, &character->goal) > NEAR_ENOUGH) return;
        character->state = STATE_STANDS;
        character->flags &= ~FLAG_GOES_TO_GOAL;
        g_stick_waits = 0;
        return;
    }
    if (character->flags2 & FLAG2_LED) {
        g_stick_waits = 1;
        return;
    }

    player_reads_stick(character);
    if (character->weapon_in_hand == WEAPON_NONE || ADDRESS(character) != g_player) player_reads_blows(character);
    blows_forgotten(character);
    player_reads_weapon_button(character);
    if (player_blocks(character)) {
        look_control(character);
        return;
    }
    if (character->flags & FLAG_CAN_ACT) {
        character->way = character->wants_way;
        character->side = character->wants_side;
        player_reads_trigger(character);
        flag_set(character, FLAG_WALKS, g_pressed & (g_button_walk | g_button_walk_2));
        if (character->mode == MODE_GROUND) player_on_ground(character);
        if (character->mode == MODE_AIR) player_in_air(character);
        if (character->mode == MODE_HOLDS) player_holds_on(character);
    } else if (character->mode == MODE_GROUND && character->flags & FLAG_WATCHES_STICK) {
        stick_is_ahead(character);
    }
    look_control(character);
    if (character->health <= 0) {
        if (character->flags2 & FLAG2_ARMED) character->reaction = REACTION_DIES;
        character->flags &= ~NOT_WHEN_DEAD;
    }
}
