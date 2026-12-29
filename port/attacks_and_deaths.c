/* Attacks and deaths: whom a character strikes at, with what, whom that hits and what it costs, and what is done with the dead.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "attacks_and_deaths.h"

#include "limb_places.h"
#include "walls_and_floors.h"

/* ---- whom a blow hits -------------------------------------------------------------------------------------------------- */

/* A blow strikes nobody twice, and nobody who is being thrown or cannot be touched. */
static int can_be_struck(const struct character *attacker, const struct object *object) {
    const struct character *victim = character_of(object);
    for (int i = 0; i < 7; i++) if (attacker->struck[i] == ADDRESS(object)) return 0;
    return !victim || (victim->state != STATE_THROWN && !(victim->flags2 & FLAG2_UNTOUCHABLE));
}

static int limb_reaches(const struct object *object, int32_t limb, const struct object *other) {
    enum { MARGIN = 700, HIGHEST = 299, CHEST = 128 };
    const struct point *spot = &AT(struct part, object->limbs[limb])->spot_found;
    int32_t x = other->place.x - spot->x, z = other->place.z - spot->z, above_feet = other->place.y - spot->y;
    if (x * x + z * z >= other->radius * other->radius + MARGIN || above_feet <= 0 || above_feet > HIGHEST) return 0;
    struct point from = object->place, to = other->place;
    from.y -= CHEST;
    to.y -= CHEST;
    return !line_blocked(&from, &to);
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
