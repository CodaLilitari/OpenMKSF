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

void boss_punches(struct character *boss) {
    boss->flags |= boss->grabbed ? FLAG_LOW_PUNCH | STYLE_OF_ANSWER : FLAG_LOW_PUNCH;
}

void boss_blocks(struct character *boss) {
    enum { FRAMES = 10 };
    boss->decision_frames = FRAMES;
    boss->stunned_frames = 0;
    boss->fight_choice = 0;
    boss->flags |= FLAG_BLOCKS;
}

/* ---- what they throw ---------------------------------------------------------------------------------------------------- */

struct item_object *thrown_begin(struct character *boss, int32_t item) {
    struct object *object = object_of(boss);
    limbs_locate(object, 1, LIMB_LEFT_FIST, -1);
    const struct point hand = AT(struct part, object->limbs[LIMB_LEFT_FIST])->spot_found;
    return (struct item_object *)item_place(item, 0, hand.x, hand.y, hand.z);
}

void thrown_hurts_player(const struct item_object *thrown, const struct character *by, int32_t ammunition) {
    struct shot blast = {0};
    blast.place = (struct vector){thrown->place.x, thrown->place.y, thrown->place.z, 0};
    blast.object = ADDRESS(thrown);
    blast.by = ADDRESS(by);
    blast.ammunition = ammunition;
    blast.frames = 1;
    blast_hurts_player(&blast);
}

void thrown_lets_go(struct item_object *thrown) {
    if (!thrown->companion) return;
    object_free(AT(struct object, thrown->companion));
    thrown->companion = 0;
}

int is_in_hall(const struct point *place, const struct vector corners[2]) {
    return place->x > corners[0].x && place->x < corners[1].x && place->z > corners[0].z && place->z < corners[1].z;
}

/* ---- orbs --------------------------------------------------------------------------------------------------------------- */

void orb_begin(struct item_object *item) {
    enum { SPIN = 320 };
    item->turning[1] = SPIN;
    item->flags = (item->flags & ~LYING_CAN_BE_TAKEN) | LYING_TRANSLUCENT;
}

int32_t orb_looks(struct flying_orb *orb) {
    const struct point *from = &orb->item->place, *to = place_of(orb->target);
    orb->toward = (struct short_vector){to->x - from->x, 0, to->z - from->z, 0};
    return VectorNormalSS(&orb->toward, &orb->toward);
}

void orb_steps(struct flying_orb *orb, int32_t speed) {
    orb->step = (struct short_vector){orb->toward.x * speed >> 12, 0, orb->toward.z * speed >> 12, 0};
}

void orb_turns(struct flying_orb *orb, int32_t speed) {
    orb_steps(orb, speed);
    orb->follows = orb->toward;
}

void orb_follows(struct flying_orb *orb, int32_t speed) {
    enum { LITTLE = 4000 };                             /* the cosine of 12 degrees */
    const int32_t ahead = (orb->toward.x * orb->follows.x + orb->toward.z * orb->follows.z) >> 12;
    if (!orb->target->down && ahead > LITTLE) orb_turns(orb, speed);
}

int orb_turns_at_border(struct flying_orb *orb, const struct vector hall[2], int32_t speed) {
    if (is_in_hall(&orb->item->place, hall)) return 0;
    orb->item->place.x -= orb->step.x;
    orb->item->place.z -= orb->step.z;
    orb_looks(orb);
    orb_turns(orb, speed);
    return 1;
}

void orb_shines(const struct flying_orb *orb) {
    struct moving_light *light = orb->light;
    if (!light) return;
    light->red = 8160;
    light->green = 4080;
    light->blue = 0;
    light->reach = 1280;
    light->flicker = 768;
    light->frames = 0;
    light->place.x = orb->item->place.x;
    light->place.y = orb->item->place.y;
    light->place.z = orb->item->place.z;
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
    light->red = color_nearer(light->red, 8160);
    light->green = color_nearer(light->green, 510);
    if (light->blue > 0) light->blue -= 128;
    if (light->blue < 0) light->blue = 0;
}

void orb_glows(struct flying_orb *orb, int32_t frames) {
    enum { SPEED = 10 };
    g_boss_holds_frames = frames;
    thrown_lets_go(orb->item);
    while (g_boss_holds_frames > 0) {
        if (orb->light) light_reddens(orb->light);
        orb_looks(orb);
        orb_steps(orb, SPEED);
        orb->item->place.x += orb->step.x;
        orb->item->place.z += orb->step.z;
        g_boss_holds_frames--;
        process_sleep(1);
    }
}
