/* What the bosses do alike: how they look for the player, strike and block, what they throw, and orbs.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "bosses.h"

#include "attacks_and_deaths.h"
#include "bearings.h"
#include "inventory.h"
#include "limb_places.h"
#include "no_face.h"
#include "objects.h"
#include "process.h"
#include "shooting.h"

static const struct point *place_of(const struct character *character) { return &object_of(character)->place; }

/* ---- behaviors ---------------------------------------------------------------------------------------------------------- */

struct player_seen boss_looks(const struct character *boss) {
    struct player_seen seen;
    seen.distance = characters_apart_exactly(boss, the_player());
    seen.heading = character_direction(boss, the_player());
    return seen;
}

int32_t boss_turned_away(const struct character *boss, int32_t heading) {
    const int32_t angle = (object_of(boss)->angles[1] - heading) & 0xFFF;
    return angle < 2048 ? angle : 4096 - angle;
}

void boss_does(struct character *boss, int32_t behavior, int32_t alert) {
    boss->behavior = behavior;
    boss->alert = alert;
}

void boss_waits(void) {
    while (g_boss_delay > 0) {
        g_boss_delay--;
        process_sleep(1);
    }
}

void boss_marks_goal(void) {
    g_rush_goal = *place_of(the_player());
    g_boss_has_goal = 1;
}

int32_t boss_place_away(const struct character *boss, const struct vector places[4]) {
    const int32_t to_player = character_direction(boss, the_player());
    int32_t most = 0, best = g_boss_place;
    for (int32_t i = 0; i < 4; i++) {
        if (i == g_boss_place) continue;
        int32_t off = yaw_toward(place_of(boss), (const struct point *)&places[i]) - to_player;
        if (off < 0) off = -off;
        if (off <= most) continue;
        most = off;
        best = i;
    }
    return best;
}

/* ---- blows -------------------------------------------------------------------------------------------------------------- */

void boss_blocks(struct character *boss) {
    enum { FRAMES = 10 };
    boss->decision_frames = FRAMES;
    boss->stunned_frames = 0;
    boss->fight_choice = 0;
    boss->flags |= FLAG_BLOCKS;
}

void boss_stops_blocking(struct character *boss) { boss->flags &= ~(FLAG_BLOCKS | FLAG_CAN_BLOCK); }

void boss_punches(struct character *boss) {
    boss->flags |= boss->grabbed ? FLAG_LOW_PUNCH | STYLE_OF_ANSWER : FLAG_LOW_PUNCH;
}

void boss_strikes(struct character *boss) {
    boss_stops_blocking(boss);
    boss_punches(boss);
}

/* ---- what they throw ---------------------------------------------------------------------------------------------------- */

struct item_object *item_in_hand(struct character *boss, int32_t item) {
    struct object *object = object_of(boss);
    limbs_locate(object, 1, LIMB_LEFT_FIST, -1);
    const struct point hand = AT(struct part, object->limbs[LIMB_LEFT_FIST])->spot_found;
    return (struct item_object *)item_place(item, 0, hand.x, hand.y, hand.z);
}

void item_lets_go(struct item_object *item) {
    if (!item->companion) return;
    object_free(AT(struct object, item->companion));
    item->companion = 0;
}

struct shot item_blast(const struct item_object *item, const struct character *by, int32_t ammunition) {
    struct shot blast = {0};
    blast.place = (struct vector){item->place.x, item->place.y, item->place.z, 0};
    blast.object = ADDRESS(item);
    blast.by = ADDRESS(by);
    blast.ammunition = ammunition;
    blast.frames = 1;
    return blast;
}

void item_hurts_player(const struct item_object *item, const struct character *by, int32_t ammunition) {
    const struct shot blast = item_blast(item, by, ammunition);
    blast_hurts_player(&blast);
}

void light_set(struct moving_light *light, const struct glow *glow, const struct point *place) {
    if (!light) return;
    light->red = glow->red;
    light->green = glow->green;
    light->blue = glow->blue;
    light->reach = glow->reach;
    light->flicker = glow->flicker;
    light->frames = glow->frames;
    light->place.x = place->x;
    light->place.y = place->y;
    light->place.z = place->z;
}

const struct character *boss_target(const struct character *boss) {
    return boss->target ? character_of(AT(struct object, boss->target)) : NULL;
}

struct point target_place(const struct character *target) { return target ? *place_of(target) : (struct point){0}; }

int32_t thrown_looks(struct thrown *thrown) {
    const struct point from = thrown->item->place, to = target_place(thrown->target);
    thrown->toward = (struct short_vector){to.x - from.x, 0, to.z - from.z, 0};
    return VectorNormalSS(&thrown->toward, &thrown->toward);
}

void thrown_steps(struct thrown *thrown, int32_t speed) {
    thrown->step = (struct short_vector){thrown->toward.x * speed >> 12, 0, thrown->toward.z * speed >> 12, 0};
}

void thrown_turns(struct thrown *thrown, int32_t speed) {
    thrown_steps(thrown, speed);
    thrown->follows = thrown->toward;
}

void thrown_follows(struct thrown *thrown, int32_t speed) {
    enum { NEARLY_IN_FRONT = 4000 };                    /* the cosine of 12 degrees */
    const int32_t in_front = (thrown->toward.x * thrown->follows.x + thrown->toward.z * thrown->follows.z) >> 12;
    if (!target_is_down(thrown->target) && in_front > NEARLY_IN_FRONT) thrown_turns(thrown, speed);
}

void thrown_moves(struct thrown *thrown) {
    thrown->item->place.x += thrown->step.x;
    thrown->item->place.z += thrown->step.z;
}

int is_in_hall(const struct point *place, const struct vector corners[2]) {
    return place->x > corners[0].x && place->x < corners[1].x && place->z > corners[0].z && place->z < corners[1].z;
}

int thrown_turns_at_border(struct thrown *thrown, const struct vector hall[2], int32_t speed) {
    if (is_in_hall(&thrown->item->place, hall)) return 0;
    thrown->item->place.x -= thrown->step.x;
    thrown->item->place.z -= thrown->step.z;
    thrown_looks(thrown);
    thrown_turns(thrown, speed);
    return 1;
}

/* ---- orbs --------------------------------------------------------------------------------------------------------------- */

void orb_begin(struct item_object *orb) {
    enum { SPIN = 320 };
    orb->turning[1] = SPIN;
    orb->flags = (orb->flags & ~LYING_CAN_BE_TAKEN) | LYING_TRANSLUCENT;
}

void orb_shines(const struct thrown *orb) {
    static const struct glow yellow = {.red = 8160, .green = 4080, .reach = 1280, .flicker = 768};
    light_set(orb->light, &yellow, &orb->item->place);
}

void player_caught(void) {
    the_player()->held = 1;
    the_player()->in_kombo = 0;
    the_player()->kombo_step = 0;
}

void player_let_go(void) {
    the_player()->held = 0;
    the_player()->flags |= FLAG_CAN_ACT;
}

/* By a step; one that goes too far is taken back. */
static int16_t color_nearer(int16_t color, int16_t to) {
    enum { STEP = 128 };
    if (color > to) color -= STEP;
    if (color < to) color += STEP;
    return color;
}

static void light_reddens(struct moving_light *light) {
    if (!light) return;
    light->red = color_nearer(light->red, 8160);
    light->green = color_nearer(light->green, 510);
    if (light->blue > 0) light->blue -= 128;
    if (light->blue < 0) light->blue = 0;
}

void orb_glows(struct thrown *orb, int32_t frames) {
    enum { SPEED = 10 };
    g_boss_holds_frames = frames;
    item_lets_go(orb->item);
    while (g_boss_holds_frames > 0) {
        light_reddens(orb->light);
        thrown_looks(orb);
        thrown_steps(orb, SPEED);
        thrown_moves(orb);
        g_boss_holds_frames--;
        process_sleep(1);
    }
}
