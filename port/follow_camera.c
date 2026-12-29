/* Moving the camera: along with the player, to where he was put, or so that all who fight a boss are in the picture. It always
 * looks the same way and stays inside the area of the floor below. Shaking it. And ways to go from one number toward another.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "follow_camera.h"

#include "enemy_presence.h"
#include "gun_sight.h"
#include "lengths_and_blends.h"
#include "library.h"
#include "process.h"
#include "vector_math.h"
#include "walls_and_floors.h"

enum { USUAL_DISTANCE = 768 };
enum { ALONG_X = 1024, STRAIGHT_DOWN = -1024 };         /* angles: a quarter of a turn */

void camera_start(void) {
    g_camera_unread_1 = -656;
    g_camera_begins = 1;
    g_camera_slope = -512;
    g_camera_looks_at_him = 0;
    g_camera_unread_2 = 0;
    g_camera_distance = USUAL_DISTANCE;
    process_start(CAMERA_PROCESS, FUNCTION(camera_process), 2000);
}

CHECK_WITH(camera_process, "g_camera_mode=4")
CHECK_WITH(camera_process, "g_camera_mode=9")
void camera_process(void) {
    g_camera_shake = 0;
    g_shake_rank = 0;
    object_place_to_fixed(&g_camera);
    for (;; process_sleep(1)) {
        if (g_camera_begins) {
            g_camera_begins = 0;
            continue;
        }
        switch (g_camera_mode) {
        case CAMERA_FOLLOWS: camera_follow(); break;
        case CAMERA_WATCHES_FIGHT: camera_watch_fight(); break;
        case CAMERA_LOOKS: look_move_camera(); break;
        case CAMERA_LEFT_ALONE: break;
        default:                                        /* ways that are not there any more */
            if (g_camera_mode < 10) g_camera_mode = CAMERA_FOLLOWS;
        }
    }
}

/* ---- areas ----------------------------------------------------------------------------------------------------------- */

/* If two have the same number, the first one counts. */
void camera_areas_find(void) {
    const struct surface *surfaces = AT(const struct surface, g_floor_surfaces);
    int32_t highest = 0;
    for (int32_t i = 0; i < g_floor_surface_count; i++) {
        int32_t number = surfaces[i].flags & CAMERA_AREA_NUMBER;
        if (surfaces[i].flags & FLOOR_CAMERA_AREA && number > highest) highest = number;
    }
    if (highest >= MOST_CAMERA_AREAS) fault(0);
    for (int32_t i = g_floor_surface_count - 1; i >= 0; i--)
        if (surfaces[i].flags & FLOOR_CAMERA_AREA) g_camera_areas[surfaces[i].flags & CAMERA_AREA_NUMBER] = ADDRESS(&surfaces[i]);
}

/* What keeps the camera in while somebody is at a place: the area that the surface for the camera there names, or that surface
 * itself if there is no such area. It also says how slowly the camera is to go. */
static const struct surface *area_at(struct point *place, struct camera_area *notes) {
    REF(struct solid) solid;
    const struct surface *names_it = camera_floor_at(place, place, 400, -300, &solid);
    if (!names_it) return NULL;
    int32_t ease = names_it->camera_ease & 3;
    notes->ease = ease ? ease : 3;
    const struct surface *area = AT(const struct surface, g_camera_areas[names_it->camera_area]);
    return area ? area : names_it;
}

/* ---- moving it ------------------------------------------------------------------------------------------------------- */

/* The notes of one of the functions that move the camera */
struct notes {
    struct camera_area *area;
    struct camera_room *room;
    struct vector *goal, *was;
    struct short_vector *angles;
};

static struct object *player(void) { return object_of(the_player()); }

static void widen(int32_t *low, int32_t *high, int32_t to) {
    if (to < *low) *low = to;
    if (to > *high) *high = to;
}

/* Finds out how far an area goes, and takes that over if it is another one than before. 1 for the eight times after that. */
static int stay_in(const struct notes *my, const struct surface *area) {
    enum { BEGINS = 9 };
    struct camera_area *now = my->area;
    struct camera_room *room = my->room;
    if (now->surface != ADDRESS(area)) now->is_new = BEGINS;
    room->bounds.low_x = room->bounds.high_x = area->corners[0].x;
    room->bounds.low_z = room->bounds.high_z = area->corners[0].z;
    for (int i = 1; i < 4; i++) {
        widen(&room->bounds.low_x, &room->bounds.high_x, area->corners[i].x);
        widen(&room->bounds.low_z, &room->bounds.high_z, area->corners[i].z);
    }
    if (!now->is_new) return 0;
    if (now->is_new-- != BEGINS) return 1;
    now->floor = area->corners[0].y;
    room->limits.low_x = room->bounds.low_x;
    room->limits.high_x = room->bounds.high_x;
    room->limits.low_z = room->bounds.low_z;
    room->limits.high_z = room->bounds.high_z;
    return 0;
}

/* How much of the camera's distance goes back, or up */
static int32_t along_slope(int32_t part) { return part * g_camera_distance >> 12; }

/* Keeps the goal inside the limits. If the camera cannot be as far back from him as it should, it is that much higher. */
static void limit_goal(const struct notes *my, int32_t his_x, int32_t ahead_x) {
    struct vector *goal = my->goal;
    int32_t low_x = my->room->limits.low_x, high_x = my->room->limits.high_x;
    if (goal->z < my->room->limits.low_z) goal->z = my->room->limits.low_z;
    if (goal->z > my->room->limits.high_z) goal->z = my->room->limits.high_z;
    if (goal->x > high_x) {
        goal->x = high_x;
    } else if (goal->x < low_x) {
        goal->x = low_x;
        int32_t back = his_x - low_x + (ahead_x < 0 ? ahead_x : 0);
        if (back < 0) back = 0;
        int32_t up = SquareRoot0(g_camera_distance * g_camera_distance - back * back);
        goal->y = my->area->floor - up;
    }
}

static struct vector with_flags(const struct object *object) {
    return (struct vector){object->place.x, object->place.y, object->place.z, object->flags};
}

static void be_at_goal(const struct notes *my) {
    g_camera.place = (struct point){my->goal->x, my->goal->y, my->goal->z};
}

/* A part of the way, but all of it the first time since the game was started */
static void go_to_goal(const struct notes *my, const struct surface *area) {
    if (!my->area->surface && area) {
        enemies_must_look(0);
        be_at_goal(my);
        return;
    }
    g_camera.place.x = ease_toward(g_camera.place.x, my->goal->x, my->area->ease);
    g_camera.place.z = ease_toward(g_camera.place.z, my->goal->z, my->area->ease);
    g_camera.place.y = ease_toward(g_camera.place.y, my->goal->y, my->area->ease);
}

/* The camera only turns up and down. It looks a little above a place. */
static void look_above(const struct notes *my, struct point place) {
    place.y -= 200;
    angles_toward(&g_camera.place, &place, (int16_t *)my->angles);
    int32_t height = g_camera.place.y - place.y;
    my->angles->x = ratan2(place.x - g_camera.place.x, height < 0 ? -height : height) + STRAIGHT_DOWN;
    if (my->angles->x < STRAIGHT_DOWN) my->angles->x = STRAIGHT_DOWN;
    g_camera.angles[0] = my->angles->x;
    g_camera.angles[1] = ALONG_X;
    g_camera.angles[2] = 0;
}

/* What is ahead of him gets more room: the camera goes along to that side, or back if he comes toward it. */
void camera_follow(void) {
    enum { LOOKS_AHEAD = 256 };
    const struct notes my = {&g_follow_area, &g_follow_room, &g_follow_goal, &g_follow_was, &g_follow_angles};
    const struct surface *area = area_at(&player()->place, my.area);
    my.area->ease = 3;                                  /* so it does not matter what the level says about that */
    if (area) stay_in(&my, area);
    int32_t back = along_slope(rcos(g_camera_slope));
    my.goal->x = player()->place.x - back;
    struct short_vector ahead = {.z = area && !g_camera_looks_at_him ? LOOKS_AHEAD : 0};
    g_camera_looks_at_him = 0;
    short_vector_turn_with_object(player(), &ahead);
    g_follow_ahead_x = ease_toward(g_follow_ahead_x, ahead.x, my.area->ease);
    g_follow_ahead_z = ease_toward(g_follow_ahead_z, ahead.z, my.area->ease);
    if (g_follow_ahead_x < 0) my.goal->x += g_follow_ahead_x;
    int32_t up = along_slope(rsin(g_camera_slope));
    my.goal->y = my.area->floor + up;
    my.goal->z = player()->place.z + g_follow_ahead_z;
    limit_goal(&my, player()->place.x, g_follow_ahead_x);
    struct point him = player()->place;
    *my.was = with_flags(&g_camera);
    go_to_goal(&my, area);
    look_above(&my, him);
    my.area->surface = ADDRESS(area);
}

CHECK_WITH(camera_jump, "g_jump_area.surface=g_follow_area.surface", "g_jump_area.is_new=5")
void camera_jump(void) {
    const struct notes my = {&g_jump_area, &g_jump_room, &g_jump_goal, &g_jump_was, &g_jump_angles};
    const struct surface *area = area_at(&player()->place, my.area);
    /* This is made for somebody who comes here in every frame. So it leaves out the jump to another area, and has only the next
     * eight jumps inside it. */
    if (area && stay_in(&my, area)) enemies_must_look(0);
    int32_t back = along_slope(rcos(g_camera_slope));
    my.goal->x = player()->place.x - back;
    int32_t up = along_slope(rsin(g_camera_slope));
    my.goal->y = my.area->floor + up;
    my.goal->z = player()->place.z;
    limit_goal(&my, player()->place.x, 0);
    struct point him = player()->place;
    *my.was = with_flags(&g_camera);
    be_at_goal(&my);
    look_above(&my, him);
    my.area->surface = ADDRESS(area);
}

/* This also sets how far away the camera is. It goes by the last one on the list, not by the one who is farthest off. */
static void find_middle_of_fight(void) {
    const struct object *jax = player();
    int32_t count = 1;
    g_fight_middle = with_flags(jax);
    for (ref at = g_characters; at; at = AT(const struct character, at)->next) {
        const struct character *character = AT(const struct character, at);
        if (at == g_player || character->unseen || character->health <= 0) continue;
        const struct point *place = &object_of(character)->place;
        g_fight_middle.x += place->x;
        g_fight_middle.y += place->y;
        g_fight_middle.z += place->z;
        int32_t x = place->x - jax->place.x, z = place->z - jax->place.z;
        g_camera_distance = (SquareRoot0(x * x + z * z) >> 1) + USUAL_DISTANCE;
        count++;
    }
    g_fight_middle.x /= count;
    g_fight_middle.y /= count;
    g_fight_middle.z /= count;
}

/* The same as camera_follow, but for the middle of the fight, and without looking ahead */
void camera_watch_fight(void) {
    const struct notes my = {&g_fight_area, &g_fight_room, &g_fight_goal, &g_fight_was, &g_fight_angles};
    find_middle_of_fight();
    const struct surface *area = area_at((struct point *)&g_fight_middle, my.area);
    my.area->ease = 3;
    if (area) stay_in(&my, area);
    int32_t back = along_slope(rcos(g_camera_slope));
    my.goal->x = g_fight_middle.x - back;
    struct short_vector ahead = {0};
    g_camera_looks_at_him = 0;
    short_vector_turn_with_object(player(), &ahead);
    if (ahead.x < 0) my.goal->x += ahead.x;
    int32_t up = along_slope(rsin(g_camera_slope));
    my.goal->y = my.area->floor + up;
    my.goal->z = g_fight_middle.z + ahead.z;
    limit_goal(&my, g_fight_middle.x, ahead.x);
    *my.was = with_flags(&g_camera);
    struct point middle = {g_fight_middle.x, g_fight_middle.y, g_fight_middle.z};
    go_to_goal(&my, area);
    look_above(&my, middle);
    my.area->surface = ADDRESS(area);
}

/* ---- shaking --------------------------------------------------------------------------------------------------------- */

void camera_shake(int32_t shake, int32_t rank) {
    if (process_find(CAMERA_SHAKE_PROCESS) && rank < g_shake_rank) return;
    process_restart_with(CAMERA_SHAKE_PROCESS, FUNCTION(camera_shake_process), 124, shake, 0, 0, 0);
    g_shake_rank = rank;
}

/* The last one is held twice as long. */
void camera_shake_process(int32_t shake) {
    enum { FRAMES = 2 };
    for (const int8_t *up = AT(const int8_t, g_shakes[shake]); *up != END_OF_SHAKE; up++) {
        g_camera_shake = *up;
        process_sleep(FRAMES);
    }
    process_sleep(FRAMES);
    g_camera_shake = 0;
    process_end();
}

/* ---- from one number toward another ---------------------------------------------------------------------------------- */

static int32_t size_of(int32_t way) { return way < 0 ? -way : way; }

int32_t ease_toward(int32_t now, int32_t goal, int32_t shift) {
    int32_t way = goal - now;
    return size_of(way) <= 1 << shift ? now : now + (way >> shift);
}

int32_t slide_toward(int32_t goal, int32_t now, int32_t shift, int32_t most) {
    int32_t way = now - goal, step = way >> shift;
    if (size_of(way) <= 1 << shift) return goal;
    if (step > most) step = most;
    if (step < -most) step = -most;
    return now - step;
}

int32_t step_toward(int32_t now, int32_t goal, int32_t most) {
    int32_t way = goal - now;
    return way > most ? now + most : way < -most ? now - most : goal;
}

int32_t step_toward_twin(int32_t now, int32_t goal, int32_t most) { return step_toward(now, goal, most); }

int32_t half_way_toward(int32_t now, int32_t goal) {
    int32_t way = goal - now;
    return size_of(way) < 2 ? goal : now + (way >> 1);
}

int32_t eighth_way_toward(int32_t now, int32_t goal) {
    int32_t way = goal - now;
    return size_of(way) < 9 ? goal : now + (way >> 3);
}

int32_t all_the_way_toward(int32_t now, int32_t goal) {
    (void)now;
    return goal;
}
