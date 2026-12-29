/* How No Face fights, the boss of the Warehouse. Also how enemies answer to blows, and behaviors that no enemy has any more.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "no_face.h"

#include "bearings.h"
#include "behaviors.h"
#include "process.h"
#include "script_cues.h"
#include "shooting.h"

enum { STYLE_OF_ANSWER = 5 << 24 };                     /* FLAG_STYLE of the punch for somebody who has just grabbed him */
enum { NEAR_ENOUGH = 128 };                             /* to a place that he runs to */

/* ---- No Face ----------------------------------------------------------------------------------------------------------- */

/* The place in the direction that is least like that of the player, and not the one that he comes from. The original forgets
 * that angles go around, so that one in nearly the same direction can seem to be the farthest off; and if none is off at all,
 * it takes a number that is there by chance. */
void no_face_choose_place(const struct character *character) {
    const struct point *here = &object_of(character)->place;
    int32_t to_player = character_direction(character, the_player()), most = 0, best = 0;
    for (int32_t i = 0; i < g_no_face_place_count; i++) {
        if (i == g_boss_place) continue;
        int32_t off = yaw_toward(here, (const struct point *)&g_no_face_places[i]) - to_player;
        if (off < 0) off = -off;
        if (off <= most) continue;
        most = off;
        best = i;
    }
    g_boss_place = best;
}

static void run_off_again(struct character *no_face) {
    no_face->behavior = NO_FACE_RUNS_OFF;
    no_face->alert = 0;
    no_face_choose_place(no_face);
}

static void stop_blocking(struct character *no_face) { no_face->flags &= ~(FLAG_BLOCKS | FLAG_CAN_BLOCK); }

static void punch(struct character *no_face) {
    no_face->flags |= no_face->grabbed ? FLAG_LOW_PUNCH | STYLE_OF_ANSWER : FLAG_LOW_PUNCH;
}

static void spray(struct character *no_face, int32_t special) {
    character_turn(no_face, character_direction(no_face, the_player()));
    the_player()->hit_by = ADDRESS(no_face);
    special_start(no_face, special);
}

/* A player who comes near gets his fists, or his flames, but not while he still lies there from the last ones. */
static int keeps_player_off(struct character *no_face, int32_t burns_from) {
    int32_t distance = characters_apart(no_face, the_player());
    if (the_player()->spared) return 0;
    if (distance < g_no_face_strikes_from) {
        stop_blocking(no_face);
        punch(no_face);
    } else if (distance < burns_from) {
        spray(no_face, SPECIAL_AIMED_FLAMES);
    } else {
        return 0;
    }
    return 1;
}

CHECK_WITH(no_face_begin, "g_boss_delay=3")
void no_face_begin(struct character *character) {
    while (g_boss_delay > 0) {
        g_boss_delay--;
        process_sleep(1);
    }
    character->behavior = NO_FACE_RUNS_OFF;
}

void no_face_run_off(struct character *character) {
    if (keeps_player_off(character, g_no_face_burns_from)) return;
    if (character_run_to(character, (const struct point *)&g_no_face_places[g_boss_place]) >= NEAR_ENOUGH) return;
    character->behavior = NO_FACE_THROWS;
    character->alert = 1;
    g_boss_unread = 0;
    g_boss_throws = 0;
    g_boss_throw_wait = 0;
}

/* How far he has to turn to face the player, to the one side or to the other */
static int32_t turned_away(const struct character *no_face) {
    int32_t angle = (object_of(no_face)->angles[1] - character_direction(no_face, the_player())) & 0xFFF;
    return angle < 2048 ? angle : 4096 - angle;
}

static void throw_dynamite(struct character *no_face) {
    enum { FRAMES_BETWEEN = 20 };
    int32_t turned = turned_away(no_face);
    character_turn(no_face, character_direction(no_face, the_player()));
    g_boss_throw_wait--;
    if (turned >= g_facing_angle || g_boss_throw_wait > 0) return;
    g_boss_throw_wait = FRAMES_BETWEEN;
    no_face->target = the_player()->object;
    special_start(no_face, SPECIAL_DYNAMITE);
    g_boss_throws++;
}

void no_face_throw(struct character *character) {
    enum { ENOUGH = 5, SPRAYS = 2 };
    if (the_player()->spared) {
        g_boss_throws = 0;
        run_off_again(character);
    } else if (g_boss_throws >= ENOUGH) {
        character->behavior = NO_FACE_SPRAYS;
        character->alert = 0;
        g_boss_throws = 0;
        g_no_face_sprays = SPRAYS;
    } else if (!keeps_player_off(character, g_no_face_burns_from)) {
        throw_dynamite(character);
    }
}

void no_face_spray(struct character *character) {
    enum { FRAMES_BETWEEN = 30 };
    while (g_no_face_sprays > 0) {
        if (--g_no_face_spray_wait > 0) return;
        g_no_face_spray_wait = FRAMES_BETWEEN;
        spray(character, SPECIAL_FLAMES);
        g_no_face_sprays--;
    }
    no_face_choose_place(character);
    g_boss_has_goal = 0;
    character->behavior = NO_FACE_RUSHES;
    character->alert = 0;
}

/* He runs to where the player was as he began. 1 when he is there, or when the player has been burnt. */
static int rush_is_over(struct character *no_face) {
    if (the_player()->spared) return 1;
    if (!g_boss_has_goal) {
        g_rush_goal = object_of(the_player())->place;
        g_boss_has_goal = 1;
        return 0;
    }
    if (character_run_to(no_face, &g_rush_goal) >= NEAR_ENOUGH) return 0;
    spray(no_face, SPECIAL_AIMED_FLAMES);
    return 1;
}

void no_face_rush(struct character *character) {
    if (rush_is_over(character)) {
        run_off_again(character);
        g_boss_has_goal = 0;
    } else {
        keeps_player_off(character, g_no_face_burns_from_rushing);
    }
}

void no_face_fight(struct character *character) {
    int32_t distance = characters_apart(character, the_player());
    if (the_player()->spared) {
        run_off_again(character);
        return;
    }
    alert_fights(character);
    character->flags &= ~(FLAG_BLOCKS | FLAG_LOW_PUNCH | FLAG_LOW_KICK | FLAG_STYLE);        /* His own blows instead */
    if (distance < g_no_face_strikes_from) punch(character);
    else if (distance < g_no_face_burns_from) spray(character, SPECIAL_AIMED_FLAMES);
}

void no_face_fight_too(struct character *character) { no_face_fight(character); }

void no_face_stop(struct character *character) {
    if (characters_apart(character, the_player()) < g_no_face_strikes_from) {
        stop_blocking(character);
        punch(character);
    }
    character->behavior = NO_FACE_RUNS_OFF;
    character->alert = 0;
    character_turn(character, character_direction(character, the_player()));
    character_cannot_see(character, the_player());      /* Nobody uses the answer. */
}

/* ---- answers to blows -------------------------------------------------------------------------------------------------- */

CHECK_WITH(enemy_answer_blow, "character->reaction=12", "character->swept=1")
CHECK_WITH(enemy_answer_blow, "character->reaction=40", "character->grabbed=0")
CHECK_WITH(enemy_answer_blow, "character->reaction=40", "character->grabbed=1")
void enemy_answer_blow(struct character *character) {
    enum { PATIENCE = 4 };
    switch (character->reaction) {
    case REACTION_IN_FRONT: case REACTION_IN_FRONT_2: case REACTION_BEHIND: case 4: case 5: case 6:     /* He staggers. */
        if (character->blows_taken >= PATIENCE) character->flags |= FLAG_BLOCKS;
        character->blows_taken++;
        character->swept = character->grabbed = 0;
        break;
    case REACTION_SPUN: case REACTION_SPUN_2:
        character->behavior = BEHAVIOR_ORDERS;
        if (character->swept) character->flags |= FLAG_BLOCKS;
        else character->swept = 1;
        character->blows_taken = character->grabbed = 0;
        break;
    case REACTION_THROWN_1: case REACTION_THROWN_2: case REACTION_THROWN_3: case REACTION_CAUGHT_BY_LEGS:
        if (character->grabbed) character->flags |= FLAG_LOW_PUNCH;
        else character->grabbed = 1;
        character->blows_taken = character->swept = 0;
        break;
    default:
        character->blows_taken = character->swept = character->grabbed = 0;
    }
}

void enemy_forget_blows(const struct character *victim, struct character *attacker) {
    (void)victim;
    attacker->blows_taken = attacker->swept = attacker->grabbed = 0;
}

/* ---- earlier behaviors ------------------------------------------------------------------------------------------------- */

void old_alert_follows(struct character *character) { alert_follows(character); }
void old_alert_approaches(struct character *character) { alert_approaches(character); }

static void aim(struct character *character) {
    character->state = STATE_STANDS;
    character->flags2 |= FLAG2_AIMS;
}

/* Close by he punches or kicks. From farther off he takes a special move by chance, or shoots, or comes nearer. */
CHECK_WITH(old_alert_fights, "character->behavior_frames=0", "character->weapon=1", "character->mode=1")
CHECK_WITH(old_alert_fights, "character->behavior_frames=0", "character->object->place.x=256", "character->object->place.z=0",
           "g_player->object->place.x=0", "g_player->object->place.z=0")
void old_alert_fights(struct character *character) {
    enum { PUNCHES_FROM = 128, KICKS_FROM = 256 };
    enum { SPECIALS = 2, SHOTS = 8, CHANCES = 16 };     /* 0 and 1 are for special moves, 2 to 7 for shots, the rest for blows */
    int32_t distance = characters_apart(character, the_player());
    if (character->behavior_frames) {
        character->behavior_frames--;
        return;
    }
    int32_t choice = random_below(fight_choice_count());
    int32_t chance = random_below(CHANCES);
    alert_fights(character);
    if (distance < KICKS_FROM) {
        character->flags |= distance < PUNCHES_FROM ? FLAG_LOW_PUNCH : FLAG_LOW_KICK;
        return;
    }
    if (distance > KICKS_FROM) chance &= SHOTS - 1;
    if (chance < SPECIALS && special_has_room(character, g_old_fight_specials[chance])) {
        character->flags &= ~(FLAG_BLOCKS | FLAG_LOW_PUNCH | FLAG_LOW_KICK);
        special_start(character, g_old_fight_specials[chance]);
    } else if (chance >= SPECIALS && chance < SHOTS && character->weapon &&
               special_has_room(character, g_old_fight_specials[chance])) {
        character->flags &= ~(FLAG_BLOCKS | FLAG_LOW_PUNCH | FLAG_LOW_KICK | FLAG_STYLE);
        behavior_change(character, BEHAVIOR_SHOOTS);
        aim(character);
    } else if (distance <= KICKS_FROM) {
        character->flags = (character->flags & ~(FLAG_LOW_PUNCH | FLAG_LOW_KICK | FLAG_STYLE)) | g_fight_choices[choice];
    } else {
        behavior_change(character, BEHAVIOR_APPROACHES);
    }
}

void old_alert_keeps_off(struct character *character) {
    if (character->decision_frames <= g_character_kinds[character->who].patience) {
        behavior_change(character, BEHAVIOR_APPROACHES);
        return;
    }
    if (character->flags & FLAG_ON_BACK) character->flags |= FLAG_BLOCKS;
    else character->decision_frames--;
    special_start(character, special_has_room(character, 0) ? 0 : 1);
}

/* With his weapon in his hand he begins with a special move, one of six. */
CHECK_WITH(old_alert_shoots, "character->behavior_frames=0", "character->weapon=1", "character->weapon_in_hand=1")
CHECK_WITH(old_alert_shoots, "character->behavior_frames=15", "character->weapon=1")
void old_alert_shoots(struct character *character) {
    enum { FRAMES = 16 };
    if (!character->weapon) {
        behavior_change(character, BEHAVIOR_FIGHTS);
        character->tries = 0;
        return;
    }
    character->flags &= ~(FLAG_BLOCKS | FLAG_LOW_PUNCH | FLAG_LOW_KICK | FLAG_STYLE);
    if (character->behavior_frames == 0) {
        if (character->weapon_in_hand == character->weapon) {
            int32_t special = g_old_fight_specials[2 + random_below(6)];
            if (special_has_room(character, special)) {
                character->decision_frames = special;   /* as if it were a time */
                special_start(character, special);
            }
        } else {
            aim(character);
        }
    }
    character->behavior_frames++;
    character->frames_shooting++;
    if (character->behavior_frames >= FRAMES) character_stop_aiming(character);
}

CHECK_WITH(old_boss_strike, "character->who=43")
void old_boss_strike(struct character *character) {
    switch (character->who) {
    case WHO_NO_FACE:
        the_player()->hit_by = ADDRESS(character);
        special_start(character, SPECIAL_FLAMES_TOO);
        break;
    case WHO_GORO: case WHO_JAGATAI: case WHO_JONAS: case WHO_QUIN:
    case WHO_JAREK: case WHO_KANO: case WHO_TASIA: case WHO_TREMOR:
        break;
    default:
        character->flags |= FLAG_LOW_PUNCH;
    }
}
