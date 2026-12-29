/* How Tasia fights, the boss of the Sewers.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "tasia.h"

#include "bearings.h"
#include "bosses.h"
#include "follow_camera.h"
#include "game_sounds.h"
#include "inventory.h"
#include "lengths_and_blends.h"
#include "level_drawing.h"
#include "objects.h"
#include "particles.h"
#include "process.h"
#include "script_cues.h"
#include "shooting.h"
#include "vector_math.h"
#include "walls_and_floors.h"

enum { SOUND_OF_ORBS = 207, SOUND_OF_THROW = 216, FIRST_SOUND_OF_CRY = 242 };
enum { THROWS_EVERY = 40 };                             /* frames: g_boss_throw_wait */

static const struct point *her_place(void) { return (const struct point *)&g_tasia_places[g_tasia_place]; }

static void sounds_of_orbs_stop(void) {
    stop_sound(SOUND_OF_ORBS);
    stop_sound(SOUND_ORB_FLIES);
    stop_sound(SOUND_ORB_HOLDS);
}

/* ---- smoke and explosions ----------------------------------------------------------------------------------------------- */

static int32_t scattered(int32_t by) { return by - random_up_to(2 * by); }
static void smoke_puff_of_any_size(const struct point *place) { smoke_puff_large(place, 17 - random_up_to(10)); }

void tasia_explode(const struct point *place) {
    enum { HEIGHT = 50, SECOND_HEIGHT = 125, ASIDE = 30 };
    struct point middle = {place->x, place->y - HEIGHT, place->z};
    camera_shake(1, 0);
    explosion_start(&middle, PARTICLE_PURPLE_EXPLOSION);
    middle = (struct point){place->x, place->y - SECOND_HEIGHT, place->z};
    middle.x += random_both_ways(ASIDE);
    middle.y -= random_up_to(ASIDE);
    middle.z += random_both_ways(ASIDE);
    explosion_start(&middle, PARTICLE_PURPLE_EXPLOSION);
    camera_shake(1, 0);
    struct shot blast = {0};
    blast.place = (struct vector){place->x, place->y, place->z, 0};
    blast.ammunition = AMMUNITION_SHELLS;
    blast.frames = 1;
    blast_hurts_player(&blast);
}

static void smoke_before_she_comes(void) {
    enum { FIRST_BY = 24, MORE_BY = 6, PUFFS = 4 };
    int32_t height = g_tasia_comes_in * 5 - 200;        /* It sinks to the floor. */
    if (height < 0) height = 0;
    for (int32_t by = FIRST_BY; by < FIRST_BY + PUFFS * MORE_BY; by += MORE_BY) {
        struct point puff;
        puff.x = scattered(by) + her_place()->x;
        puff.y = scattered(by) + her_place()->y - height;
        puff.z = scattered(by) + her_place()->z;
        smoke_puff_of_any_size(&puff);
    }
}

/* Around her, when she will soon vanish */
CHECK_WITH(tasia_smoke_process, "g_tasia_smokes=1")
void tasia_smoke_process(const struct object *tasia) {
    enum { FIRST_BY = 80, MORE_BY = 6, PUFFS = 4, HEIGHT = 200 };
    const struct character *character = character_of(tasia);
    for (; character->health > 0; process_sleep(1)) {
        if (!g_tasia_smokes) continue;
        for (int32_t by = FIRST_BY; by < FIRST_BY + PUFFS * MORE_BY; by += MORE_BY) {
            struct point puff;
            puff.x = scattered(by) + object_of(character)->place.x;
            puff.y = random_up_to(2 * by) - by + object_of(character)->place.y - HEIGHT;
            puff.z = scattered(by) + object_of(character)->place.z;
            smoke_puff_of_any_size(&puff);
        }
    }
}

void tasia_clock_process(const struct object *tasia) {
    const struct character *character = character_of(tasia);
    for (;; process_sleep(1)) {
        g_tasia_stays--;
        if (g_tasia_stays < 0) g_tasia_stays = 0;
        g_tasia_smokes = g_tasia_stays < g_tasia_smokes_for && !character->unseen;
    }
}

static void start_process(ref process, ref tasia, int16_t argument) {
    process_start_with(FIGHT_EFFECT_PROCESS, process, 372, tasia, argument, 0, 0);
}

void tasia_clock_start(REF(struct object) tasia, int16_t unused) { start_process(FUNCTION(tasia_clock_process), tasia, unused); }
void tasia_smoke_start(REF(struct object) tasia, int16_t unused) { start_process(FUNCTION(tasia_smoke_process), tasia, unused); }
void tasia_orb_start(REF(struct object) tasia, int16_t number) { start_process(FUNCTION(tasia_orb_process), tasia, number); }

/* ---- her behaviors ------------------------------------------------------------------------------------------------------ */

enum { ORB_DISTANCE_AT_FIRST = 10 };

void tasia_begin(struct character *tasia) {
    g_tasia_orb_count = 4;
    g_tasia_orb_flies = 0;
    tasia->unseen = 1;
    g_tasia_begins_in--;
    for (int32_t i = 0; i < g_tasia_orb_count; i++) {
        g_tasia_orbs[i].state = ORB_AWAY;
        g_tasia_orbs[i].distance = ORB_DISTANCE_AT_FIRST;
    }
    if (g_tasia_begins_in > 0) return;

    for (int32_t i = 0; i < g_tasia_orb_count; i++) tasia_orb_start(tasia->object, i);
    tasia_smoke_start(tasia->object, 0);
    g_tasia_begins_in = 50;
    g_tasia_stays = 350;
    g_tasia_smokes_for = 90;
    g_tasia_comes_in = 5;
    g_tasia_stays_away = 10;
    g_tasia_unread_2 = 0;
    g_tasia_place = 0;
    g_tasia_place_is_chosen = 0;
    boss_does(tasia, TASIA_AWAY, 1);
    tasia->target = the_player()->object;
    tasia_clock_start(tasia->object, g_tasia_orb_count);
}

void tasia_stay_away(struct character *tasia) {
    if (--g_tasia_stays_away <= 0) {
        boss_does(tasia, TASIA_THERE, 0);
        g_tasia_place_is_chosen = 0;
        return;
    }
    tasia->unseen = 1;
    sounds_of_orbs_stop();
    for (int32_t i = 0; i < g_tasia_orb_count; i++) g_tasia_orbs[i].state = ORB_AWAY;
    object_of(tasia)->place = *(const struct point *)&g_tasia_hideout;
    object_place_to_fixed(object_of(tasia));
}

static void appear(struct character *tasia) {
    struct object *object = object_of(tasia);
    tasia->unseen = 0;
    for (int32_t i = 0; i < g_tasia_orb_count; i++) {
        g_tasia_orbs[i].state = ORB_CIRCLES;
        g_tasia_orbs[i].distance = ORB_DISTANCE_AT_FIRST;
        g_tasia_orbs[i].angle = i * 1024;
    }
    play_sound(SOUND_OF_ORBS, &object->place);          /* She is still in her hideout: it is faint. */
    object->place = *her_place();
    object_place_to_fixed(object);
    g_tasia_place_is_chosen = 0;
    character_turn(tasia, character_direction(tasia, the_player()));
    boss_does(tasia, TASIA_THERE, 1);
}

CHECK_WITH(tasia_come_back, "g_tasia_place_is_chosen=1", "g_tasia_comes_in=0")
void tasia_come_back(struct character *tasia) {
    enum { FRAMES = 100, EXPLODES_AT = 5 };
    if (!g_tasia_place_is_chosen) {
        if (++g_tasia_place >= g_tasia_place_count) g_tasia_place = 0;
        g_tasia_place_is_chosen = 1;
        g_tasia_comes_in = FRAMES;
    } else if (g_tasia_comes_in <= 0) {
        appear(tasia);
    } else if (--g_tasia_comes_in == EXPLODES_AT) {
        tasia_explode(her_place());
        g_boss_throw_wait = THROWS_EVERY;
    } else {
        smoke_before_she_comes();
    }
}

static void vanish(struct character *tasia) {
    g_tasia_stays = 450;
    g_tasia_stays_away = 60;
    g_tasia_aims = 0;
    tasia->flags &= ~(STYLE_OF_ANSWER | FLAG_LOW_PUNCH);
    tasia_explode(&object_of(tasia)->place);
    tasia->unseen = 1;
    for (int32_t i = 0; i < g_tasia_orb_count; i++) {
        g_tasia_orbs[i].state = ORB_AWAY;
        sounds_of_orbs_stop();
    }
    tasia->state = STATE_STANDS;
    boss_does(tasia, TASIA_AWAY, 1);
    g_circling_flames_stay = 0;
}

static void send_orb(const struct character *tasia) {
    for (int32_t i = 0; i < 4; i++) {
        struct tasia_orb *orb = &g_tasia_orbs[i];
        if (orb->state != ORB_CIRCLES) continue;
        orb->frames = 10;
        orb->state = ORB_FLIES;
        g_tasia_orb_flies = 1;
        play_sound(SOUND_ORB_FLIES, &object_of(tasia)->place);
        break;
    }
}

static void throw_dynamite(struct character *tasia, int32_t heading) {
    enum { FRAMES_TO_TURN = 3 };
    if (--g_boss_throw_wait > 0) return;
    g_boss_throw_wait = THROWS_EVERY;
    tasia->blow_heading = heading;
    tasia->blow_turn_frames = FRAMES_TO_TURN;
    special_start(tasia, SPECIAL_TASIA_THROWS);
}

static void strike(struct character *tasia) {
    boss_stops_blocking(tasia);
    boss_punches(tasia);
}

CHECK_WITH(tasia_fight, "g_tasia_stays=200", "g_tasia_orb_flies=0", "g_player->down=0", "g_tasia_aims=20")
CHECK_WITH(tasia_fight, "g_tasia_stays=100", "tasia->grabbed=1")
CHECK_WITH(tasia_fight, "g_tasia_stays=400", "g_tasia_orb_flies=1", "tasia->object->place.x=200", "tasia->object->place.z=0",
           "g_player->object->place.x=0", "g_player->object->place.z=0")
void tasia_fight(struct character *tasia) {
    enum { STRIKES_FROM = 160, SENDS_ORBS_FROM = 300 };
    enum { FOLLOWS_AT_LAST = 150, SENDS_ORBS_AT_LAST = 300, FRAMES_TO_AIM = 15 };       /* g_tasia_stays */
    tasia->unseen = 0;
    if (g_tasia_stays <= 0 && !the_player()->in_kombo) {
        vanish(tasia);
        return;
    }

    const struct point *player = &object_of(the_player())->place;
    const int32_t distance = characters_apart(tasia, the_player());
    if (distance < STRIKES_FROM) {
        strike(tasia);
    } else if (g_tasia_stays < FOLLOWS_AT_LAST) {
        if (character_run_to(tasia, player) < STRIKES_FROM) strike(tasia);
    } else if (g_tasia_stays < SENDS_ORBS_AT_LAST && !g_tasia_orb_flies && !the_player()->down) {
        if (++g_tasia_aims < FRAMES_TO_AIM) return;
        g_tasia_aims = 0;
        send_orb(tasia);
    } else {
        const int32_t heading = character_direction(tasia, the_player());
        character_turn(tasia, heading);
        if (distance >= SENDS_ORBS_FROM) throw_dynamite(tasia, heading);
        else if (g_tasia_orb_flies) character_run_to(tasia, player);
        else send_orb(tasia);
    }
}

void tasia_fight_again(struct character *tasia) {
    boss_does(tasia, TASIA_THERE, 1);
    g_tasia_unread_2 += 2;
}

void tasia_fight_again_twin(struct character *tasia) { tasia_fight_again(tasia); }

/* ---- the orbs ----------------------------------------------------------------------------------------------------------- */

/* Around her, and farther and farther out at first. Gives where it is, seen from her. */
static struct point orb_circles(struct tasia_orb *orb) {
    enum { FARTHEST = 256, OUTWARDS = 10 };
    orb->angle += orb->speed;
    if (orb->angle > 4096) orb->angle -= 4096;
    if (orb->angle < 0) orb->angle += 4096;
    orb->distance += OUTWARDS;
    if (orb->distance > FARTHEST) orb->distance = FARTHEST;
    struct point aside = {0};
    aside.x = orb->distance * rcos(orb->angle) >> 12;
    aside.z = orb->distance * rsin(orb->angle) >> 12;
    return aside;
}

static struct point beside(const struct character *tasia, struct point aside, int32_t height) {
    const struct point *place = &object_of(tasia)->place;
    return (struct point){place->x + aside.x, place->y - height, place->z + aside.z};
}

static void orb_goes_out(struct tasia_orb *orb, const struct flying_orb *flying) {
    smoke_puff_of_any_size(&flying->item->place);
    orb->state = ORB_AWAY;
    player_let_go();
}

static void orb_catches_player(struct tasia_orb *orb, struct flying_orb *flying) {
    enum { FRAMES = 20 };
    play_sound(SOUND_ORB_HOLDS, &object_of(the_player())->place);
    player_caught();
    orb_glows(flying, FRAMES);
    stop_sound(SOUND_ORB_HOLDS);
    orb_goes_out(orb, flying);
}

/* On its first flight it goes straight on up to a border of the hall: only there it is noted which way it follows. */
CHECK_WITH(tasia_orb_process, "number=1", "g_tasia_orbs[1].state=1", "g_tasia_orbs[1].angle=4090", "g_tasia_orbs[1].speed=64")
CHECK_WITH(tasia_orb_process, "number=1", "g_tasia_orbs[1].state=1", "g_tasia_orbs[1].angle=6", "g_tasia_orbs[1].speed=-64")
CHECK_WITH(tasia_orb_process, "number=1", "g_tasia_orbs[1].state=2")
CHECK_WITH(tasia_orb_process, "number=1", "g_tasia_orbs[1].state=2", "tasia->place.x=g_tasia_places[0].x",
           "tasia->place.z=g_tasia_places[0].z")
CHECK_WITH(tasia_orb_process, "number=1", "g_tasia_orbs[1].shines=1", "tasia->place.x=g_player->object->place.x",
           "tasia->place.z=g_player->object->place.z")
void tasia_orb_process(const struct object *tasia, int32_t number) {
    enum { ABOVE = 70, ABOVE_AT_FIRST = 75, FAR_ABOVE = 10070 };
    enum { SPEED = 20, FASTER = 22, FAR = 1024 * 1024 };
    const struct character *character = character_of(tasia);
    struct tasia_orb *orb = &g_tasia_orbs[number];
    struct point aside = {0}, next = beside(character, aside, ABOVE_AT_FIRST);
    struct flying_orb flying = {0};
    flying.item = (struct item_object *)item_place(ITEM_ORB, 0, next.x, next.y, next.z);
    if (!flying.item) return;
    orb_begin(flying.item);
    flying.target = character_of(AT(struct object, character->target));
    if (orb->shines) flying.light = moving_light_new();

    for (;; process_sleep(1)) {
        int32_t squared = orb_looks(&flying);
        if (orb->state != ORB_FLIES) orb_steps(&flying, SPEED);
        if (character->health <= 0) break;
        if (orb->state == ORB_AWAY) {
            next = beside(character, aside, FAR_ABOVE);
            if (orb->frames && --orb->frames <= 0) orb->frames = g_tasia_orb_flies = 0;
            squared = FAR;
        } else if (orb->state == ORB_CIRCLES) {
            aside = orb_circles(orb);
            next = beside(character, aside, ABOVE);
        } else if (orb->state == ORB_FLIES) {
            orb_follows(&flying, FASTER);
            next = flying.item->place;
            next.x += flying.step.x;
            next.z += flying.step.z;
        }
        orb_shines(&flying);
        flying.item->place = next;

        const struct character *player = the_player();
        if (squared < ORB_REACHES && !player->down && !player->in_kombo && !player->kombo_ends) {
            orb_catches_player(orb, &flying);
        } else if (squared < ORB_NOTICES && !flying.target->down && !g_tasia_orb_flies) {
            orb->state = ORB_FLIES;
            orb->frames = 1;
            g_tasia_orb_flies = 1;
        } else if (orb->state == ORB_FLIES) {
            orb_turns_at_border(&flying, g_tasia_hall, SPEED);
        }
    }
    sounds_of_orbs_stop();
    orb_goes_out(orb, &flying);
    object_free((struct object *)flying.item);
}

/* ---- dynamite ----------------------------------------------------------------------------------------------------------- */

void cue_tasia_throw_dynamite(const struct object *object, int16_t shines) {
    g_tasia_dynamite_shines = shines;
    process_start_with(THROWN_THING_PROCESS, FUNCTION(tasia_dynamite_process), 500, object->character, 0, 0, 0);
}

static void dynamite_shines(const struct item_object *dynamite) {
    if (!dynamite->shines) return;
    struct moving_light *light = moving_light_new();
    if (!light) return;
    light->red = 3072;
    light->green = 0;
    light->blue = 8160;
    light->frames = 2;
    light->reach = dynamite->shines;
    light->flicker = 512;
    light->place.x = dynamite->place.x;
    light->place.y = dynamite->place.y;
    light->place.z = dynamite->place.z;
}

/* One frame of its flight. 0 when it is there. */
static int dynamite_flies(struct item_object *dynamite, const struct short_vector *speed, int32_t lowest) {
    enum { NEAR_ENOUGH = 128, SMOKE = 12 };
    const struct point from = dynamite->place;
    struct vector next = {from.x + speed->x, from.y + speed->y, from.z + speed->z, 0};  /* The 0 gets into object.flags. */
    if (flight_meets(&next, &from, (struct vector *)&dynamite->place, 0) & FLIGHT_MEETS_WALL) return 0;
    if (dynamite->place.y > lowest) {
        dynamite->place.y = lowest;
        return 0;
    }
    if (distance_roughly(&dynamite->place, &object_of(the_player())->place) < NEAR_ENOUGH) return 0;
    smoke_puff(&dynamite->place, SMOKE);
    dynamite_shines(dynamite);
    return 1;
}

void tasia_dynamite_process(struct character *tasia) {
    enum { HEIGHT_AT_LAST = 75, SPEED = 50, REACH_OF_LIGHT = 1280, CRIES_OF_100 = 30, SOUNDS_OF_CRY = 1 };
    const struct point *from = &object_of(tasia)->place;
    const int32_t lowest = from->y - HEIGHT_AT_LAST;
    struct item_object *dynamite = thrown_begin(tasia, ITEM_DYNAMITE);
    if (!dynamite) return;
    if (random_up_to(100) < CRIES_OF_100) play_sound(FIRST_SOUND_OF_CRY - 1 + random_up_to(SOUNDS_OF_CRY), &dynamite->place);
    struct object *object = (struct object *)dynamite;
    *(struct vector *)&object->fixed_place = (struct vector){0};
    dynamite->flags &= ~LYING_CAN_BE_TAKEN;

    struct point target = {0};                          /* If she is shot before tasia_begin is through, she has none. */
    if (tasia->target) target = object_of(character_of(AT(struct object, tasia->target)))->place;
    const struct short_vector way = {target.x - from->x, lowest - dynamite->place.y, target.z - from->z, 0};
    struct short_vector speed = {0};
    short_vector_set_length(&way, SPEED, &speed);
    dynamite->shines = g_tasia_dynamite_shines ? REACH_OF_LIGHT : 0;
    g_tasia_dynamite_shines = 0;
    play_sound(SOUND_OF_THROW, &dynamite->place);
    while (dynamite_flies(dynamite, &speed, lowest)) process_sleep(1);

    process_sleep(1);
    dynamite->shines = 0;
    explosion_start(&dynamite->place, PARTICLE_PURPLE_EXPLOSION);
    thrown_hurts_player(dynamite, tasia, AMMUNITION_SHELLS);
    thrown_lets_go(dynamite);
    object_free(object);
}

/* ---- what is of no use -------------------------------------------------------------------------------------------------- */

void tasia_calm_2(void) { g_tasia_unread = 0; }
void tasia_alert_2(void) { g_tasia_unread = 4; }
void tasia_calm_3(void) { g_tasia_unread = 3; }
void tasia_alert_3(void) { g_tasia_unread = 0; }
void tasia_calm_4(void) { g_tasia_unread = 0; }
void tasia_alert_4(void) { g_tasia_unread = 0; }
void tasia_calm_5(void) { g_tasia_unread = 0; }
void tasia_calm_6(void) { g_tasia_unread = 9; }
void tasia_alert_6(void) { g_tasia_unread = 3; }
void tasia_sets_0(void) { g_tasia_unread = 0; }
void tasia_sets_4(void) { g_tasia_unread = 4; }
