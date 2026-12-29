/* What a character does next: how a move is chosen from g_move_rules, and the questions that some of its rows ask.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "fight_moves.h"

#include <stdlib.h>

#include "animation_scripts.h"
#include "awaited.h"
#include "character_movement.h"
#include "controllers.h"
#include "follow_camera.h"
#include "model_objects.h"
#include "process.h"
#include "script_cues.h"

enum { ONES_OWN_WAY = 1 };                              /* character.hit_turns: a blow does not turn it */

static int is_player(const struct character *character) { return ADDRESS(character) == g_player; }
static struct object *object_of(const struct character *character) { return AT(struct object, character->object); }

/* ---- kombos ------------------------------------------------------------------------------------------------------------ */

void kombo_end(void) {
    const struct character *player = AT(struct character, g_player);
    if (player->kombo_hits >= 2) kombo_message_show(player->kombo_hits, 0, 0);
    struct character *it;
    for (ref next = g_characters; next; next = it->next) {
        it = AT(struct character, next);
        if (!it->stunned_frames) continue;
        it->stunned_frames = 0;
        it->blow_chosen = 0;
        it->waits_to_strike = 10;
        it->flags |= FLAG_BLOCKS;
        if (it->dies_after_kombo) it->health = 0;
        else it->outlived_kombo = 1;
    }
}

void victim_let_go(struct character *character) {
    if (character->kombo_victim) AT(struct character, character->kombo_victim)->held = 0;
}

static void kombo_forget(struct character *character) {
    character->kombo_frames = 0;
    character->kombo_ends = 0;
    character->kombo_step = 0;
    character->presses_made = 0;
    character->buttons_up = 0;
    character->press_count = 0;
    g_next_press = 0;
}

/* The buttons that he presses in a kombo are kept: he can be faster than its blows. */
static void kombo_keep_press(struct character *character, uint32_t wants) {
    enum { MOST_PRESSES = 16 };
    uint32_t blow = wants & FLAGS_OF_BLOWS;
    if (!(wants & FLAGS_OF_BLOW_BUTTONS)) {
        character->buttons_up = 1;
        return;
    }
    if (!character->buttons_up && (blow == character->last_press || !blow)) return;     /* it is still the same press */
    character->last_press = blow;
    character->buttons_up = 0;
    character->presses[character->press_count] = (wants & FLAGS_OF_BLOW_BUTTONS) | FLAG_CAN_ACT;
    character->press_count++;
    if (character->press_count == MOST_PRESSES) character->press_count--;
    character->presses_made++;
}

/* It is over when he takes too long, draws a weapon, or cannot see his victim any more. */
static void kombo_goes_by(struct character *character, uint32_t wants) {
    if (character->weapon_in_hand) {
        character->in_kombo = 0;
        character->kombo_frames = 1;
    }
    character->kombo_frames--;
    const struct character *victim = AT(struct character, character->kombo_victim);
    if (character->kombo_frames <= 0 || (victim && victim->unseen)) {
        character->kombo_frames = 0;
        character->kombo_step = 0;
        character->in_kombo = 0;
        character->kombo_victim = 0;
        kombo_end();
    }
    kombo_keep_press(character, wants);
}

/* What a rule that fits means for the player's kombo: it begins one, is its next blow, or breaks it off. Gives 0 if the rule is the
 * next blow, but the last one has not hit anybody. */
static int kombo_takes(struct character *player, const struct move_rule *rule, uint32_t wants) {
    if (rule->kombo_step < 0) {
        if (!player->in_kombo) kombo_forget(player);
    } else {
        if (!player->in_kombo) {
            g_blow_landed = 0;
            player->kombo_hits = 1;
            player->in_kombo = 1;
            kombo_presses_clear();
        } else if (g_blow_landed) {
            g_blow_landed = 0;
            player->kombo_hits++;
        } else {
            player->kombo_frames = 0;
            player->kombo_ends = 0;
            player->kombo_step = 0;
            return 0;
        }
        kombo_press_add(rule->move.wants);
        player->last_press = wants & FLAGS_OF_BLOWS;
        player->kombo_step = rule->next_step;
        if (rule->next_step > 0) {
            player->kombo_frames = rule->frames;
            player->kombo_ends = 0;
        } else {
            player->kombo_frames = 0;
            player->kombo_ends = 1;
            player->in_kombo = 0;
            kombo_message_show(player->kombo_hits, 1, rule->kombo);
        }
        player->presses_made = 0;
        player->buttons_up = 0;
    }
    if (player->in_kombo && rule->ends_kombo) {
        kombo_forget(player);
        player->in_kombo = 0;
        player->kombo_victim = 0;
        kombo_end();
    }
    return 1;
}

/* ---- choosing a move --------------------------------------------------------------------------------------------------- */

/* Is somebody close enough for a kombo? One who is held counts even if he is dead, and so does the player himself. */
static int32_t enemy_is_near(const struct character *player) {
    enum { NEAR = 165, SAME_HEIGHT = 164 };
    const struct character *it;
    for (ref next = g_characters; next; next = it->next) {
        it = AT(struct character, next);
        if ((it == player || it->health <= 0) && !it->held) continue;
        g_enemy_distance = characters_apart_exactly(player, it);
        if (g_enemy_distance >= NEAR || it->down) continue;
        if (abs(object_of(player)->place.y - object_of(it)->place.y) < SAME_HEIGHT) return 1;
    }
    return 0;
}

/* Is it time for another move? */
static int can_choose(struct character *character) {
    const struct animation_track *body = object_of(character)->tracks;
    if (!(character->flags & FLAG_CAN_ACT))
        return (character->reaction || character->health <= 0) && character->mode == MODE_GROUND;
    if (!(body->flags & TRACK_TURNED) || body->state != TRACK_BLENDS) return 1;
    if (character->waits_to_act) character->waits_to_act--;                     /* nobody asks for this number */
    else character->waits_to_act = 2;
    return 0;
}

static int is_same(int32_t wanted, int32_t is) { return wanted < 0 || wanted == is; }

static int rule_fits(const struct move_rule *rule, const struct character *character, uint32_t wants) {
    const struct move *move = &rule->move;
    return is_same(move->mode, character->mode) && is_same(move->state, character->state) && is_same(move->way, character->way) &&
           is_same(move->side, character->side) && (!move->wants || move->wants & wants) &&
           (!move->flags2 || move->flags2 & character->flags2) && is_same(move->reaction, character->reaction) &&
           is_same(rule->kombo_step, character->kombo_step) && is_same(rule->enemy_near, character->enemy_near) &&
           is_same(rule->held, character->held & 1) && is_same(rule->in_kombo, character->in_kombo) &&
           (rule->kombo < 0 || rule->kombo <= g_last_kombo);
}

/* The first rule that fits. The last one always does. */
static struct move find_move(struct character *character, uint32_t wants) {
    const struct move_rule *rule = &g_move_rules[character->played_by >= PLAYED_BY_COMPUTER ? FIRST_MOVE_OF_OTHERS : 0];
    if (character->in_kombo) {
        wants = FLAG_CAN_ACT;
        if (character->press_count != g_next_press) wants |= character->presses[g_next_press++];
    }
    for (;; rule++) {
        if (!rule_fits(rule, character, wants)) continue;
        struct move move = rule->move;
        if (is_player(character) && !kombo_takes(character, rule, wants)) continue;
        if (!rule->fits || CALL_AS(move_fall, rule->fits, character, &move)) return move;
    }
}

static ref script_of(const struct character *character, int32_t track, int32_t animation) {
    return AT(ref, AT(struct script_set, character->scripts)->tables[track])[animation];
}

void character_animate(struct character *character, int32_t track, int32_t animation) {
    if (track < 1 || track > 2) fault(36);
    if (character->animations[track] == animation) return;
    struct object *object = object_of(character);
    if (!character->animations[track]) {                /* its limbs were moved by a track below it */
        body_copy_track(object, animation_track_below(object, track), track);
        animation_limbs_take(object, AT(int16_t, g_track_limbs[track]), track);
    }
    animation_start(object, script_of(character, track, animation), track);
    character->animations[track] = animation;
}

static void begin_move(struct character *character, const struct move *move) {
    enum { HAS_NOTHING_TO_DO = FLAG2_POSES | FLAG2_STANDS_ABOUT };
    struct object *object = object_of(character);
    int32_t arms = move->arms;
    character->flags2 &= ~FLAG2_ARM_BUSY;
    if (move->options & OPTION_ARM_BUSY) character->flags2 |= FLAG2_ARM_BUSY;
    if (character->flags2 & FLAG2_LONG_GUN && !is_player(character) && move->options & OPTION_ARMS_HOLD &&
        (character->state != STATE_STANDS || !(character->flags2 & HAS_NOTHING_TO_DO)))
        arms = ARMS_HOLD_GUN;
    if (!move->animation) {
        animation_start(object, script_of(character, 0, 0), 0);
        character_animate(character, 1, arms);
        character->animations[0] = -1;
        object->tracks[0].priority = 0;
        character->flags |= FLAG_CAN_ACT;
    } else {
        character_animate(character, 1, arms);
        if (move->animation != character->animations[0] || character->in_kombo) {
            if (!g_animations_off) animation_start(object, script_of(character, 0, move->animation), 0);
            character->animations[0] = move->animation;
            object->tracks[0].priority = move->priority;
            character->flags &= ~FLAG_IS_HELD;
            character->flags2 &= ~FLAG2_UNTOUCHABLE;
            character_down_ends(character);
        }
    }
    character->move_options = move->options;
}

/* What the arm with the weapon does, as far as the move lets it */
static int32_t weapon_arm(const struct character *character) {
    uint32_t options = character->move_options;
    int32_t arm = ARM_IDLE;
    if (character->weapon_in_hand != character->weapon_wanted) arm = ARM_REACHES;
    else if (character->flags2 & FLAG2_HAND_RETURNS) arm = ARM_RETURNS;
    else if (character->flags2 & FLAG2_SHORT_GUN) arm = ARM_HOLDS_UP;
    else if (character->flags2 & FLAG2_LONG_GUN) {
        int has_nothing_to_do = character->flags2 & (FLAG2_POSES | FLAG2_STANDS_ABOUT);
        if (has_nothing_to_do ? character->state == STATE_STANDS : is_player(character)) arm = ARM_HOLDS_UP;
    }
    return options & (arm >= ARM_REACHES ? OPTION_DRAWS : OPTION_HOLDS_UP) ? arm : ARM_IDLE;
}

void character_choose_move(struct character *character) {
    if (g_moves_off) return;
    const struct character *player = AT(struct character, g_player);
    character_note_gun(character);
    uint32_t wants = character->flags;
    character->enemy_near = 0;
    if (character == player) character->enemy_near = enemy_is_near(player);
    else if (player->in_kombo || player->kombo_ends) wants &= ~FLAGS_OF_BLOW_BUTTONS;    /* they let him finish his kombo */

    int chooses = can_choose(character);
    if (character->in_kombo) kombo_goes_by(character, wants);
    if (character->held) {
        character->state = STATE_STANDS;
        wants = FLAG_CAN_ACT;
        chooses = 1;
        if (character->health <= 0) character->held = 0;
    }
    struct move move;
    if (chooses) {
        move = find_move(character, wants);
        if (move.priority < object_of(character)->tracks[0].priority) chooses = 0;
        else if (move.animation < 0) move.animation = 0;
    }
    character->reaction = 0;
    if (chooses) begin_move(character, &move);

    int32_t arm = weapon_arm(character);
    if (arm == ARM_IDLE) character->flags2 &= ~FLAG2_HAND_RETURNS;
    character_animate(character, 2, arm);
    if (!(character->move_options & OPTION_AIMS)) {
        character->weapon_wait = 5;
        character->flags2 &= ~(FLAG2_AIMS | FLAG2_UNUSED_1 | FLAG2_UNUSED_2);
    }
    if (character->move_options & OPTION_CAMERA_LOOKS_AT_HIM) camera_look_at_him(character);
    if (character->move_options & OPTION_SHAKES) vibration_by_speed(character, (character->move_options & OPTION_SHAKES) >> 12);
}

void character_note_gun(struct character *character) {
    character->flags2 &= ~(FLAG2_SHORT_GUN | FLAG2_LONG_GUN);
    if (!character->weapon_in_hand) return;
    int is_long = g_weapon_kinds[character->weapon_in_hand].flags & WEAPON_IS_LONG;
    character->flags2 |= is_long ? FLAG2_LONG_GUN : FLAG2_SHORT_GUN;
}

void character_down_ends(struct character *character) {
    for (const int16_t *down = g_animations_down; *down >= 0; down++)
        if (*down == character->animations[0]) return;
    character->down = 0;
    character->flags &= ~(FLAG_LIES | FLAG_ON_BACK);
}

void camera_look_at_him(struct character *character) {
    if (is_player(character)) g_camera_looks_at_him = 1;
}

void character_keep_busy(struct character *character) { character->flags &= ~FLAG_CAN_ACT; }

void character_stop(struct character *character) {
    character_take_place(character);
    character_take_angles(character);
    character->speed = (struct point){0};
    character->turning[0] = character->turning[1] = character->turning[2] = 0;
    character->flags &= ~FLAG_CAN_ACT;
    character->turns_to = character->angles[1];
    character_advance(character);
    character_put_place(character);
}

/* ---- the questions of the rules: on the floor, hit, dying -------------------------------------------------------------- */

int32_t move_get_up(struct character *character, struct move *move) {
    if (character->health <= 0) return 0;
    int32_t before = character->frames_down;
    if (before > 0) character->frames_down--;
    if (before < 0) character->frames_down++;
    if (character->frames_down) {
        move->animation = character->animations[0];
        return 1;
    }
    int late = before < 0 && !is_player(character);
    if (character->flags & FLAG_ON_BACK) move->animation = late ? ANIMATION_BACK_GETS_UP_LATE : ANIMATION_BACK_GETS_UP;
    else move->animation = late ? ANIMATION_FACE_GETS_UP_LATE : ANIMATION_FACE_GETS_UP;
    character->spared_frames = 20;
    return 1;
}

int32_t move_block(struct character *character, struct move *move) {
    if (character->health <= 0) character->flags &= ~FLAG_BLOCKS;
    int is_tasia = character->who == WHO_TASIA, now = character->animations[0];
    if (now >= ANIMATION_BLOCKS_HIT && now <= ANIMATION_BLOCKS_AGAIN)
        move->animation = is_tasia ? ANIMATION_TASIA_BLOCKS_AGAIN : ANIMATION_BLOCKS_AGAIN;
    if (is_tasia) move->arms = 0;
    return 1;
}

int32_t move_go_on(struct character *character, struct move *move) {
    move->animation = character->animations[0];
    return 1;
}

static void turn_at_once(struct character *character, int32_t direction) {
    direction &= 4095;
    character->angles[1] = object_of(character)->angles[1] = direction;
    character->turns_to = direction;
}

/* Struck from the front, it falls with its face to the other one. */
int32_t move_fall_back(struct character *character, struct move *move) {
    (void)move;
    const struct character *other = AT(struct character, character->hit_by);
    int32_t direction = object_of(character)->angles[1];
    character->flags &= ~FLAG_CAN_ACT;
    if (other && !character->hit_turns) direction = object_of(other)->angles[1] + 2048;
    else if (other && character->hit_turns != ONES_OWN_WAY) direction = character_direction(character, other);
    turn_at_once(character, direction + character->hit_turns_by);
    return 1;
}

int32_t move_fall_forward(struct character *character, struct move *move) {
    (void)move;
    const struct character *other = AT(struct character, character->hit_by);
    int32_t direction = object_of(character)->angles[1];
    character->flags &= ~FLAG_CAN_ACT;
    if (!other) return 1;
    if (!character->hit_turns) direction = object_of(other)->angles[1];
    else if (character->hit_turns != ONES_OWN_WAY) direction = character_direction(other, character);
    turn_at_once(character, direction + character->hit_turns_by);
    return 1;
}

/* It was to be one of the four by chance. */
int32_t move_reaction_41(struct character *character, struct move *move) {
    (void)character;
    random_below(4);
    move->animation = g_reaction_41_animations[0];
    return 1;
}

int32_t move_catch_fire(struct character *character, struct move *move) {
    if (!character->health) {
        move->animation = ANIMATION_BURNS;
        move->reaction = REACTION_DIES;
        return 1;
    }
    int falls_back = 1;
    character->flags2 &= ~FLAG2_CAUGHT_FIRE;
    if (character->hit_by) {                            /* the other function finds out how, and says so as a reaction */
        int32_t reaction = character->reaction;
        character_hit_by_blast(character, &object_of(AT(struct character, character->hit_by))->place, 0, 1);
        falls_back = character->reaction == REACTION_FALLS_BACK;
        character->reaction = reaction;
    }
    move->animation = falls_back ? ANIMATION_FALLS_BACK : ANIMATION_FALLS_FORWARD;
    return 1;
}

/* It always fits: the original does not say what it gives, but that is never 0. */
int32_t move_die(struct character *character, struct move *move) {
    if (character->death == DEATH_BURNING) {
        move->animation = ANIMATION_BURNS;
        return move->reaction = REACTION_DIES;
    }
    if (character->death == DEATH_OTHER) return move->animation = ANIMATION_DIES_OTHERWISE;
    return DEATH_OTHER;
}

void move_throw(struct character *character, struct move *move) {
    const struct character *victim = AT(struct character, character->kombo_victim);
    const struct point *here = &object_of(character)->place, *there = &object_of(victim)->place;
    struct point behind = {2 * here->x - there->x, here->y, 2 * here->z - there->z};
    character_direction(character, victim);             /* nobody looks at that */
    if (here->y != there->y || !place_has_room(here) || !place_has_room(there) || !place_has_room(&behind))
        move->animation = ANIMATION_THROWS_WITHOUT_ROOM;
}

/* ---- the questions of the rules: getting about ------------------------------------------------------------------------- */

static int32_t animation_standing(struct character *character) {
    enum { MODEL_OF_NO_FACE = 10, LAST_POSE = 10 };
    if (character->model == MODEL_OF_NO_FACE) return ANIMATION_NO_FACE_STANDS;
    if (character->flags2 & FLAG2_POSES) {
        if (character->pose < 0) character->pose = 0;
        if (character->pose > LAST_POSE) character->pose = LAST_POSE;
        return ANIMATION_POSES + character->pose;
    }
    if (character->flags2 & FLAG2_STANDS_ABOUT) return ANIMATION_STANDS_ABOUT;
    if (!(character->flags & FLAG_IN_STANCE)) return ANIMATION_STANDS;
    int has_gun = character->flags2 & (FLAG2_SHORT_GUN | FLAG2_LONG_GUN);
    if (is_player(character) || has_gun || !(character->flags2 & FLAG2_ON_GUARD)) return ANIMATION_STANCE;
    switch (character->who) {
    case WHO_FIRST_WOMAN: case WHO_MYSTERY_MAN: case WHO_XIAN: return ANIMATION_ON_GUARD_2;
    case WHO_GORO: return ANIMATION_GORO_ON_GUARD;
    case WHO_SKELETON: case WHO_WARRIOR: return ANIMATION_BONES_ON_GUARD;
    case WHO_TASIA: return ANIMATION_TASIA_ON_GUARD;
    default: return ANIMATION_ON_GUARD;
    }
}

int32_t move_stand(struct character *character, struct move *move) {
    if (!(character->flags2 & FLAG2_AIMS) || character->weapon_in_hand != character->weapon_wanted) {
        move->animation = animation_standing(character);
        return 1;
    }
    if (character->flags & FLAG_HAS_SHOT && character->flags2 & FLAG2_UNUSED_2)
        move->animation = g_weapon_kinds[character->weapon].animation;
    else
        move->animation = character->flags2 & FLAG2_SHORT_GUN ? ANIMATION_AIMS_SHORT_GUN : ANIMATION_AIMS_LONG_GUN;
    move->priority = 4;
    move->options &= ~(OPTION_DRAWS | OPTION_HOLDS_UP | OPTION_ARMS_HOLD);
    move->options |= OPTION_ARM_BUSY | OPTION_CAMERA_LOOKS_AT_HIM;
    return 1;
}

int32_t move_walk(struct character *character, struct move *move) {
    int has_gun = character->flags2 & (FLAG2_SHORT_GUN | FLAG2_LONG_GUN);
    if (!is_player(character) && !has_gun && character->flags2 & FLAG2_ON_GUARD) {
        move->animation = character->who == WHO_TASIA ? ANIMATION_TASIA_ON_GUARD
                          : character->pace >= 2 ? ANIMATION_STANCE_WALKS : ANIMATION_ON_GUARD;
        return 1;
    }
    /* Once he goes like somebody who is ready to fight he does so until he does something else. */
    int32_t ready;
    switch (move->animation) {
    case ANIMATION_WALKS: ready = ANIMATION_STANCE_WALKS; break;
    case ANIMATION_WALKS_BACK: ready = ANIMATION_STANCE_WALKS_BACK; break;
    case ANIMATION_STEPS_RIGHT: ready = ANIMATION_STANCE_STEPS_RIGHT; break;
    case ANIMATION_STEPS_LEFT: ready = ANIMATION_STANCE_STEPS_LEFT; break;
    default: return 1;
    }
    if (character->stance_frames || character->animations[0] == ready) move->animation = ready;
    return 1;
}

int32_t move_turn(struct character *character, struct move *move) {
    int32_t turning = object_of(character)->turning[1], now = character->animations[0];
    int ready = character->flags & FLAG_IN_STANCE || now == ANIMATION_STANCE_TURNS_RIGHT || now == ANIMATION_STANCE_TURNS_LEFT;
    if (turning > 0) move->animation = ready ? ANIMATION_STANCE_TURNS_RIGHT : ANIMATION_TURNS_RIGHT;
    else if (turning < 0) move->animation = ready ? ANIMATION_STANCE_TURNS_LEFT : ANIMATION_TURNS_LEFT;
    else move->animation = ANIMATION_STANDS;
    return 1;
}

int32_t move_fall(struct character *character, struct move *move) {
    (void)character;
    move->animation = ANIMATION_FALLS;
    return 1;
}

/* The crate moves the animation on. When he stops pushing it stops as well, where it is. */
int32_t move_push(struct character *character, struct move *move) {
    struct object *object = object_of(character);
    if (character->flags2 & FLAG2_PUSHES) {
        object->climbed = 8;
        move->animation = ANIMATION_PUSHES;
    } else if (character->flags2 & FLAG2_PULLS) {
        move->animation = ANIMATION_PULLS;
    } else if (character->animations[0] == ANIMATION_PUSHES) {
        object->climbed = 0;
        move->animation = ANIMATION_PUSHES;
    } else {
        move->animation = ANIMATION_HOLDS_CRATE;
    }
    return 1;
}

/* ---- cues -------------------------------------------------------------------------------------------------------------- */

/* The character that a cue is for, if it is one for the whole body */
static struct character *of_whole_body(struct object *object, int32_t track) {
    return track == 0 ? AT(struct character, object->character) : NULL;
}

void cue_on_feet(struct object *object, int16_t argument, int32_t track) {
    (void)argument;
    struct character *character = of_whole_body(object, track);
    if (character) character->flags &= ~(FLAG_LIES | FLAG_ON_BACK);
}

void cue_on_face(struct object *object, int16_t argument, int32_t track) {
    (void)argument;
    struct character *character = of_whole_body(object, track);
    if (!character) return;
    character->down = 1;
    character->flags = (character->flags & ~FLAG_ON_BACK) | FLAG_LIES;
    character->times_down++;
}

void cue_on_back(struct object *object, int16_t argument, int32_t track) {
    (void)argument;
    struct character *character = of_whole_body(object, track);
    if (!character) return;
    character->down = 1;
    character->flags |= FLAG_LIES | FLAG_ON_BACK;
    character->times_down++;
}
