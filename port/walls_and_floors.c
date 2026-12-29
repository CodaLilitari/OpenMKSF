/* Walls and floors: what stops whoever goes through a level, and what he stands on.
 *
 * All tests come down to one question: does a line meet a surface? surface_crossed finds the point where it goes through the
 * surface's plane, and surface_holds says whether that is on the surface. A body is a line, too: for each wall the line goes
 * farther than the body by its radius, straight into that wall, so it meets the wall as soon as the body would touch it.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "walls_and_floors.h"

#include "gte_matrices.h"
#include "lists.h"
#include "picture_buffers.h"

enum {
    BODY_MIDDLE = 45,                                   /* bodies meet walls so much above the place where they stand */
    LEVEL = 4096                                        /* plane.y of a floor that is level: it points straight down */
};

static int32_t absolute(int32_t n) { return n < 0 ? -n : n; }
static struct point point_of(const struct vector *v) { return (struct point){v->x, v->y, v->z}; }

/* The square of how far two places are from each other in the plane */
static int32_t distance_squared_from_above(const struct point *a, const struct point *b) {
    int32_t x = a->x - b->x, z = a->z - b->z;
    return x * x + z * z;
}

/* ---- all surfaces on a list ------------------------------------------------------------------------------------------- */

/* A list, as walls_near and floors_near give it, has the number of its solids and then the solids by their numbers. This goes
 * through all of their surfaces. */
struct visit {
    const uint16_t *list;                               /* may be NULL */
    REF(struct solid) solids;                           /* all there are */
    int32_t place, number;                              /* the place on the list, and which solid that is */
    int32_t index;
    struct solid *solid;
    struct surface *surface;
};

static struct visit walls_on(const uint16_t *list) { return (struct visit){.list = list, .solids = g_walls}; }
static struct visit floors_on(const uint16_t *list) { return (struct visit){.list = list, .solids = g_floors}; }

static int next_surface(struct visit *at) {
    at->index++;
    while (!at->solid || at->index >= at->solid->surface_count) {
        if (!at->list || at->place >= at->list[0]) return 0;
        at->number = at->list[1 + at->place++];
        at->solid = AT(struct solid, at->solids + at->number * sizeof(struct solid));
        at->index = 0;
    }
    at->surface = AT(struct surface, at->solid->surfaces) + at->index;
    return 1;
}

/* Does a line meet the surface? `met` is where. */
static int line_meets(const struct point *start, const struct point *end, const struct visit *at, struct point *met) {
    struct point minus;
    int crossed = surface_crossed(-start->x, -start->y, -start->z, -end->x, -end->y, -end->z, at->surface,
                                  &minus.x, &minus.y, &minus.z);
    if (!crossed || !surface_holds(minus.x, minus.y, minus.z, at->surface, at->solid)) return 0;
    *met = (struct point){-minus.x, -minus.y, -minus.z};
    return 1;
}

/* A level floor has the same height everywhere. Is it there at a place, whatever the height of that? */
static int32_t level_height(const struct surface *floor) { return -floor->plane.distance; }
static int level_floor_holds(const struct visit *at, const struct point *place) {
    return surface_holds(-place->x, -level_height(at->surface), -place->z, at->surface, at->solid);
}

/* ---- surfaces and solids ----------------------------------------------------------------------------------------------- */

/* The point that is `part` of the way from one end of a line to the other, 4096 for all of it */
static struct point point_between(const struct point *start, const struct point *end, int32_t part) {
    gte_set(GTE_IR0, part);
    gte_set(GTE_MAC1, start->x);
    gte_set(GTE_MAC2, start->y);
    gte_set(GTE_MAC3, start->z);
    gte_set(GTE_IR1, end->x - start->x);
    gte_set(GTE_IR2, end->y - start->y);
    gte_set(GTE_IR3, end->z - start->z);
    gte_do(GTE_GPL);
    return (struct point){(int32_t)gte_get(GTE_MAC1), (int32_t)gte_get(GTE_MAC2), (int32_t)gte_get(GTE_MAC3)};
}

static int32_t crossed_at(struct point at, int32_t *x, int32_t *y, int32_t *z) {
    *x = at.x;
    *y = at.y;
    *z = at.z;
    return 1;
}

int32_t surface_crossed(int32_t x0, int32_t y0, int32_t z0, int32_t x1, int32_t y1, int32_t z1, const struct surface *surface,
                        int32_t *x, int32_t *y, int32_t *z) {
    const struct point start = {x0, y0, z0}, end = {x1, y1, z1};
    int32_t before, after;                              /* how far the two ends are from the plane, below 0 on one side of it */

    if (surface->flags & SURFACE_RECTANGLE) {           /* x, y or z is the same everywhere on it */
        const struct short_vector *corner = &surface->corners[0];
        if (surface->flags & SURFACE_ACROSS_X) before = x0 + corner->x, after = x1 + corner->x;
        else if (surface->flags & SURFACE_ACROSS_Y) before = y0 + corner->y, after = y1 + corner->y;
        else before = z0 + corner->z, after = z1 + corner->z;
        if ((before < 0 && after < 0) || (before > 0 && after > 0)) return 0;
        if (!before) return crossed_at(start, x, y, z);
        if (!after) return crossed_at(end, x, y, z);
        /* A wrong sign puts this point on the other side of the start. It is worked out once more below. */
        crossed_at(point_between(&start, &end, (before << 12) / (after - before)), x, y, z);
    }

    /* The two ends are rows of a matrix for the GTE, which so finds both distances at once. */
    const struct plane *plane = &surface->plane;
    const struct matrix ends = {.m = {{x0, y0, z0}, {x1, y1, z1}}, .t = {-plane->distance, -plane->distance, 0}};
    gte_load_matrix(&ends);
    const struct point distances = gte_transform(&(struct short_vector){plane->x, plane->y, plane->z, 0});
    before = distances.x;
    after = distances.y;
    if (!before) return crossed_at(start, x, y, z);
    if (!after) return crossed_at(end, x, y, z);
    if ((before < 0) == (after < 0)) return 0;
    return crossed_at(point_between(&start, &end, -(before << 12) / (after - before)), x, y, z);
}

/* A point as one sees it who looks along an axis: what is left are two coordinates. */
struct flat { int32_t a, b; };

static struct flat seen_along(int32_t axis, int32_t x, int32_t y, int32_t z) {
    if (axis & AXIS_X) return (struct flat){y, z};
    if (axis & AXIS_Y) return (struct flat){x, z};
    return (struct flat){x, y};
}

/* The quarter in which a corner lies, seen from a point. They are counted all around it, from 0 to 3. */
static int32_t quarter(const struct flat *corner, const struct flat *point) {
    if (corner->a > point->a) return corner->b > point->b ? 0 : 3;
    return corner->b > point->b ? 1 : 2;
}

/* Do the corners go around the point? Who stands there and looks at one after the other turns around once; from outside he only
 * looks to and fro. */
static int32_t corners_surround(const struct flat corners[4], const struct flat *point) {
    int32_t turned = 0, last = quarter(&corners[0], point);
    for (int i = 1; i <= 4; i++) {
        const struct flat *from = &corners[i - 1], *to = &corners[i & 3];
        int32_t now = quarter(to, point), turn = now - last;
        if (turn == 2 || turn == -2) {                  /* the opposite one: on which side does the edge pass by? */
            int32_t slope = ((from->a - to->a) << 8) / (from->b - to->b);
            if (point->a < to->a - (((to->b - point->b) * slope) >> 8)) turn = -turn;
        } else if (turn == 3) {
            turn = -1;
        } else if (turn == -3) {
            turn = 1;
        }
        turned += turn;
        last = now;
    }
    return turned == 4 || turned == -4;
}

int32_t surface_holds(int32_t x, int32_t y, int32_t z, const struct surface *surface, const struct solid *solid) {
    const uint32_t flags = surface->flags;
    x = -x, y = -y, z = -z;
    if (flags & SURFACE_FIXED && flags & SURFACE_RECTANGLE) {
        const int32_t axis = flags & SURFACE_ACROSS_X ? AXIS_X : flags & SURFACE_ACROSS_Y ? AXIS_Y : AXIS_Z;
        const struct flat point = seen_along(axis, x, y, z);
        return point.a >= surface->low_1 && point.a <= surface->high_1 && point.b >= surface->low_2 && point.b <= surface->high_2;
    }

    const struct flat point = seen_along(surface->axis, x, y, z);
    struct flat corners[4];
    if (!(flags & SURFACE_FIXED)) gte_load_matrix(&solid->placed);
    for (int i = 0; i < 4; i++) {
        const struct short_vector *corner = &surface->corners[i];
        struct point at = {corner->x, corner->y, corner->z};
        if (!(flags & SURFACE_FIXED)) {                 /* It is where its solid is now. */
            at = gte_transform(corner);
            g_surface_corners[i].x = at.x;
            g_surface_corners[i].y = at.y;
            g_surface_corners[i].z = at.z;
        }
        corners[i] = seen_along(surface->axis, at.x, at.y, at.z);
    }
    return corners_surround(corners, &point);
}

void plane_from_edges(const struct point *edge, const struct point *next_edge, struct plane *plane) {
    enum { MOST = 16384 };                              /* The library squares them. */
    struct vector product = {edge->y * next_edge->z - edge->z * next_edge->y, edge->z * next_edge->x - edge->x * next_edge->z,
                             edge->x * next_edge->y - edge->y * next_edge->x, 0};
    while (absolute(product.x) > MOST || absolute(product.y) > MOST || absolute(product.z) > MOST) {
        product.x >>= 1;
        product.y >>= 1;
        product.z >>= 1;
    }
    VectorNormalS(&product, (struct short_vector *)plane);
}

/* A corner of a solid, where that is now */
static struct point corner_in_level(const struct solid *solid, const struct short_vector *corner) {
    const struct vector from = {corner->x, corner->y, corner->z, 0};
    struct vector turned;
    ApplyMatrixLV(&solid->placed, &from, &turned);
    return (struct point){turned.x + solid->place.x, turned.y + solid->place.y, turned.z + solid->place.z};
}

static int32_t one_with_sign_of(int32_t n) { return n < 0 ? -4096 : 4096; }

void solid_moved(struct solid *solid) {
    for (int32_t i = 0; i < solid->surface_count; i++) {
        struct surface *surface = AT(struct surface, solid->surfaces) + i;
        struct plane *plane = &surface->plane;
        const struct point a = corner_in_level(solid, &surface->corners[0]), b = corner_in_level(solid, &surface->corners[1]),
                           c = corner_in_level(solid, &surface->corners[2]);
        const struct point edge = {b.x - a.x, b.y - a.y, b.z - a.z}, next_edge = {c.x - b.x, c.y - b.y, c.z - b.z};
        plane_from_edges(&edge, &next_edge, plane);
        int32_t distance = -(plane->x * a.x >> 12) - (plane->y * a.y >> 12) - (plane->z * a.z >> 12);

        /* Along an axis it has to point exactly. */
        if (!plane->x && !plane->y) plane->z = one_with_sign_of(plane->z);
        else if (!plane->y && !plane->z) plane->x = one_with_sign_of(plane->x);
        else if (!plane->x && !plane->z) plane->y = one_with_sign_of(plane->y);

        int32_t x = absolute(plane->x), y = absolute(plane->y), z = absolute(plane->z);
        surface->axis = x > y && x > z ? AXIS_X : y > x && y > z ? AXIS_Y : AXIS_Z;
        plane->distance = distance;
    }
}

int32_t objects_distance(const struct object *a, const struct object *b) {
    return SquareRoot0(distance_squared_from_above(&a->place, &b->place));
}

/* ---- walls ------------------------------------------------------------------------------------------------------------- */

int32_t wall_meets_character(const struct character *character, const struct point *place, const struct point *from,
                             int32_t radius) {
    return character->flags2 & FLAG2_PASSES_WALLS ? 0 : wall_meets(place, from, radius);
}

/* A line across the wall through a place, as far as `reach` on both sides. It ends on the side where `from` is. */
static void line_across_wall(const struct surface *wall, const struct point *place, const struct point *from, int32_t reach,
                             struct point *start, struct point *end) {
    const struct plane *plane = &wall->plane;
    int32_t x = reach * plane->x >> 12, z = reach * plane->z >> 12;
    if (((plane->x * from->x + plane->z * from->z) >> 12) + plane->distance >= 0) x = -x, z = -z;
    *start = (struct point){place->x + x, from->y - BODY_MIDDLE, place->z + z};
    *end = (struct point){place->x - x, from->y - BODY_MIDDLE, place->z - z};
}

static void note_wall(const struct surface *wall, const struct point *met) {
    g_wall_met_x = met->x;
    g_wall_met_z = met->z;
    g_wall_direction_x = wall->plane.x;
    g_wall_direction_z = wall->plane.z;
}

static void turn_wall_direction(void) {
    g_wall_direction_x = -g_wall_direction_x;
    g_wall_direction_z = -g_wall_direction_z;
}

/* Is somebody behind the wall that he has met: does its plane point to him? Above 0 if so. */
static int32_t behind_wall(const struct surface *wall, const struct point *from, const struct point *met) {
    return wall->plane.x * (from->x - met->x) + wall->plane.z * (from->z - met->z);
}

int32_t wall_find(const struct point *place, const struct point *from, int32_t radius) {
    enum { SPECIAL = 0xFFFFF, FARTHEST = 128 };         /* The rest of WALL_SPECIAL does not count here. No wall has it. */
    if (g_no_walls) return 0;
    g_wall_met_x = g_wall_met_z = NO_WALL_MET;

    /* In one step he may go farther than he is wide, and still must not get past a wall. */
    int32_t way = distance_squared_from_above(place, from), reach = radius;
    if (way > radius * radius) {
        reach = SquareRoot0(way);
        if (reach > FARTHEST) reach = FARTHEST;
    }

    int32_t nearest = INT32_MAX, result = 0;
    for (struct visit at = walls_on(walls_near(from)); next_surface(&at);) {
        struct point start, end, met;
        line_across_wall(at.surface, place, from, reach, &start, &end);
        if (!line_meets(&start, &end, &at, &met)) continue;
        int32_t distance = distance_squared_from_above(from, &met);
        if (distance >= nearest) continue;
        nearest = distance;
        note_wall(at.surface, &met);
        result = 1;
        if (at.surface->flags & SPECIAL) {
            result = at.surface->flags;
            g_wall_met = at.number;
        }
        if (behind_wall(at.surface, from, &met) > 0) turn_wall_direction();
    }
    return result;
}

int32_t wall_find_special(const struct point *place, const struct point *from, int32_t radius) {
    if (g_no_walls) return 0;
    int32_t any = 0;
    for (struct visit at = walls_on(walls_near(from)); next_surface(&at);) {
        struct point start, end, met;
        line_across_wall(at.surface, place, from, radius, &start, &end);
        if (!line_meets(&start, &end, &at, &met)) continue;
        note_wall(at.surface, &met);
        if (at.surface->flags & WALL_SPECIAL) {
            g_wall_met = at.number;
            return at.surface->flags;
        }
        any = 1;
    }
    if (!any) return 0;
    turn_wall_direction();                              /* odd: only for a wall that is not special */
    return (int32_t)0x80000000;
}

/* A line that goes straight through the wall at a place, from in front of it to behind it */
static void line_through_wall(const struct surface *wall, const struct point *place, int32_t radius, struct point *start,
                              struct point *end) {
    const struct plane *plane = &wall->plane;
    int32_t x = radius * plane->x >> 12, y = radius * plane->y >> 12, z = radius * plane->z >> 12;
    *start = (struct point){place->x - x, place->y - y, place->z - z};
    *end = (struct point){place->x + x, place->y + y, place->z + z};
}

int32_t walls_count(const struct point *place, const struct point *from, int32_t radius) {
    enum { SEEN_FROM_ITS_FRONT = 1000, FLOOR_WITHIN = 170 };
    if (g_no_walls) return 0;
    int32_t count = 0;
    const struct point low = {place->x, place->y + BODY_MIDDLE, place->z};          /* perhaps it was to be above, as elsewhere */
    for (struct visit at = walls_on(walls_near(place)); next_surface(&at);) {
        struct point start, end, met;
        int32_t height;
        line_through_wall(at.surface, &low, radius, &start, &end);
        if (!line_meets(&start, &end, &at, &met)) continue;
        if (floor_at(&start, &start, FLOOR_WITHIN, -FLOOR_WITHIN, &height)) continue;
        note_wall(at.surface, &met);
        count += behind_wall(at.surface, from, &met) < 0 ? SEEN_FROM_ITS_FRONT : 1;
    }
    return count;
}

/* Where a body gets that goes farther by its radius, straight into a surface */
static struct point reach_into(const struct surface *surface, const struct vector *place, int32_t radius) {
    const struct plane *plane = &surface->plane;
    return (struct point){place->x + (radius * plane->x >> 12), place->y + (radius * plane->y >> 12),
                          place->z + (radius * plane->z >> 12)};
}

/* Where that body is when it goes back by as much as the end of its line has gone past the point where it met the surface */
static struct vector back_from(const struct vector *place, const struct point *reached, const struct point *met) {
    return (struct vector){place->x + met->x - reached->x, place->y + met->y - reached->y, place->z + met->z - reached->z, 0};
}

/* The line for a body that goes from one place to another: does it touch the wall? `back` is where it stays off the wall then.
 * But the line is above it by BODY_MIDDLE, and nobody takes that off again: back->y is so much too high. */
static int body_meets(const struct visit *at, const struct point *from, const struct vector *place, int32_t radius,
                      struct vector *back) {
    const struct point reached = reach_into(at->surface, place, radius);
    const struct point start = {from->x, from->y - BODY_MIDDLE, from->z}, end = {reached.x, reached.y - BODY_MIDDLE, reached.z};
    struct point met;
    if (!line_meets(&start, &end, at, &met)) return 0;
    *back = back_from(place, &reached, &met);
    return 1;
}

/* Puts a body back along x or z only, whichever the wall points along more */
static void put_back(const struct surface *wall, const struct vector *back, struct vector *result) {
    if (absolute(wall->plane.z) >= absolute(wall->plane.x)) result->z = back->z;
    else result->x = back->x;
}

/* `count` is how many walls it has met before those of this list. */
static int32_t keep_off(const uint16_t *walls, const struct vector *place, const struct point *from, struct vector *result,
                        int32_t radius, int32_t count) {
    enum { MOST_NOTED = 4 };
    for (struct visit at = walls_on(walls); next_surface(&at);) {
        struct vector back;
        if (!body_meets(&at, from, place, radius, &back)) continue;
        put_back(at.surface, &back, result);
        count++;
        if (count > MOST_NOTED) continue;
        g_wall_directions[count - 1] = (struct flat_point){at.surface->plane.x, at.surface->plane.z};
        g_walls_met_count = count;
    }
    return count;
}

int32_t walls_keep_off(const struct vector *place, const struct point *from, struct vector *result, int32_t radius) {
    *result = *place;
    if (g_no_walls) return 0;
    const uint16_t *walls = walls_near(from);
    int32_t count = keep_off(walls, place, from, result, radius, 0);
    const struct point there = point_of(place);
    const uint16_t *others = walls_near(&there);
    if (others != walls) count = keep_off(others, place, from, result, radius, count);
    return count > 0;
}

/* ---- the memory of wall_meets ------------------------------------------------------------------------------------------ */

void wall_tests_forget(void) {
    g_wall_tests[0].next = g_wall_tests[0].previous = 0;
    g_free_wall_tests = ADDRESS(&g_wall_tests[0]);
    g_kept_wall_tests = 0;
    g_kept_wall_test_count = 0;
    for (int i = 0; i < MOST_WALL_TESTS; i++) {
        struct wall_test *test = &g_wall_tests[i];
        test->place = test->from = (struct point){0, 0, 0};
        test->radius = 0;
        test->result = 0;
        test->direction_x = test->direction_z = 0;
        test->met_x = test->met_z = 0;
        test->wall = 0;
        test->worth = 0;
        if (i) list_insert(test, AT(struct wall_test, g_free_wall_tests));
    }
}

struct wall_test *wall_test_new(void) {
    struct wall_test *test = AT(struct wall_test, g_free_wall_tests);
    if (!test) return NULL;
    g_free_wall_tests = test->next;
    if (test->next) AT(struct wall_test, test->next)->previous = 0;
    return test;
}

static void put_on(struct wall_test *test, REF(struct wall_test) *list) {
    if (*list) {
        list_insert(test, AT(struct wall_test, *list));
    } else {
        *list = ADDRESS(test);
        test->next = test->previous = 0;
    }
}

void wall_test_free(struct wall_test *test) {
    if (ADDRESS(test) == g_kept_wall_tests) {
        g_kept_wall_tests = test->next;
        test->previous = 0;                             /* perhaps that of the next one was meant */
    } else {
        list_remove(test);
    }
    put_on(test, &g_free_wall_tests);
}

void wall_test_keep(struct wall_test *test) {
    g_kept_wall_test_count++;
    put_on(test, &g_kept_wall_tests);
}

static int same_question(const struct wall_test *a, const struct wall_test *b) {
    return a->place.x == b->place.x && a->place.y == b->place.y && a->place.z == b->place.z &&
           a->from.x == b->from.x && a->from.y == b->from.y && a->from.z == b->from.z && a->radius == b->radius;
}

struct wall_test *wall_test_find(const struct wall_test *question) {
    enum { MOST_WORTH = 1000 };
    for (ref at = g_kept_wall_tests; at; at = AT(struct wall_test, at)->next) {
        struct wall_test *test = AT(struct wall_test, at);
        if (same_question(test, question)) {
            if (test->worth < MOST_WORTH) test->worth += g_wall_test_worth;
            return test;
        }
        if (test->worth > 0) test->worth--;
    }
    return NULL;
}

void wall_tests_free_worthless(void) {
    for (ref at = g_kept_wall_tests, next; at; at = next) {
        struct wall_test *test = AT(struct wall_test, at);
        next = test->next;
        if (test->worth > 0) {
            test->worth--;
        } else {
            g_kept_wall_test_count--;
            wall_test_free(test);
        }
    }
}

int32_t wall_meets(const struct point *place, const struct point *from, int32_t radius) {
    enum { WORTH_AT_FIRST = 30 };
    if (!place || !from || g_keep_no_wall_tests) return wall_find(place, from, radius);
    struct wall_test *test = wall_test_new();
    if (!test) {                                        /* There is room again for the next one who asks. */
        wall_tests_free_worthless();
        return wall_find(place, from, radius);
    }
    test->place = *place;
    test->from = *from;
    test->radius = radius;

    int32_t result;
    const struct wall_test *known = wall_test_find(test);
    if (known && known->met_x > NO_WALL_MET && known->met_z > NO_WALL_MET) {
        result = known->result;
        g_wall_direction_x = known->direction_x;
        g_wall_direction_z = known->direction_z;
        g_wall_met_x = known->met_x;
        g_wall_met_z = known->met_z;
        g_wall_met = known->wall;
    } else {
        result = wall_find(place, from, radius);
        if (!known && g_wall_met_x > NO_WALL_MET && g_wall_met_z > NO_WALL_MET) {   /* Only a wall is worth to be kept. */
            test->result = result;
            test->direction_x = g_wall_direction_x;
            test->direction_z = g_wall_direction_z;
            test->met_x = g_wall_met_x;
            test->met_z = g_wall_met_z;
            test->wall = g_wall_met;
            test->worth = WORTH_AT_FIRST;
            wall_test_keep(test);
            return result;
        }
    }
    wall_test_free(test);
    return result;
}

/* ---- floors ------------------------------------------------------------------------------------------------------------ */

struct highest_floor { int32_t found, height, flags; };

/* Goes on with the search for the highest floor at a place. `from` only counts for floors that are level. */
static void find_highest(const uint16_t *floors, const struct point *place, const struct point *from, int32_t below,
                         int32_t above, struct highest_floor *highest) {
    const struct point bottom = {place->x, place->y + below, place->z}, top = {place->x, place->y + above, place->z};
    for (struct visit at = floors_on(floors); next_surface(&at);) {
        const uint32_t flags = at.surface->flags;
        if (flags & (FLOOR_NOT_REAL | FLOOR_BELT) || (flags & FLOOR_CEILING && !g_ceilings_too)) continue;
        const int is_level = at.surface->plane.y == LEVEL;
        int32_t height = level_height(at.surface);
        if (is_level) {
            if (height >= bottom.y || height <= from->y + above || !level_floor_holds(&at, place)) continue;
        } else {
            struct point met;
            if (!line_meets(&bottom, &top, &at, &met)) continue;
            height = met.y;
        }
        if (highest->found && height >= highest->height) continue;
        if (!is_level && height < g_highest_floor) g_highest_floor = height;
        highest->found = 1;
        highest->height = height;
        highest->flags |= flags;
        g_floor_kind = flags & FLOOR_KIND;
        if (highest->flags & FLOOR_CARRIES) g_floor_carries = at.solid->carries;
    }
}

int32_t floor_at(const struct point *place, const struct point *from, int32_t below, int32_t above, int32_t *height) {
    const struct point over = {place->x, place->y + above, place->z}, under = {place->x, place->y - above, place->z};
    struct highest_floor highest = {0, 1000000, 0};
    const uint16_t *floors = floors_near(&over);
    find_highest(floors, place, from, below, above, &highest);
    const uint16_t *others = floors_near(&under);
    if (others != floors || !highest.found) find_highest(others, place, from, below, above, &highest);
    if (!highest.found) return 0;
    *height = highest.height;
    return highest.flags ? highest.flags : 1;
}

int32_t floor_under(const struct point *place, int32_t *height, int32_t above) {
    const struct point top = {place->x, place->y + above - 50, place->z}, bottom = {place->x, place->y + 1000, place->z};
    struct point met;
    if (!line_meets_floor(&top, &bottom, &met)) return 0;
    *height = met.y;
    return 1;
}

/* Does somebody who goes from `from` to `place` come upon a floor of a list? Then `height` is that of the floor, if it is above
 * what `height` was. */
static int32_t fall_on(const uint16_t *floors, const struct vector *place, const struct point *from, int32_t *height) {
    const struct point start = {from->x, from->y - BODY_MIDDLE, from->z}, end = point_of(place);
    int32_t any = 0;
    for (struct visit at = floors_on(floors); next_surface(&at);) {
        const uint32_t flags = at.surface->flags;
        struct point met = {.y = level_height(at.surface)};
        if (flags & FLOOR_NOT_REAL) continue;
        if (flags & FLOOR_BELT) {
            if (level_floor_holds(&at, &end)) g_belt_height = met.y;
            continue;
        }
        if (at.surface->plane.y == LEVEL) {
            if (met.y <= start.y || met.y > end.y || !level_floor_holds(&at, &end)) continue;
        } else if (!line_meets(&start, &end, &at, &met)) {
            continue;
        }
        if (met.y >= *height) continue;
        *height = met.y;
        any = FLIGHT_MEETS_FLOOR;
    }
    return any;
}

int32_t fall_meets(const struct vector *place, const struct point *from, struct vector *result) {
    struct vector at = *place;
    const struct point there = point_of(place);
    const uint16_t *floors = floors_near(from);
    int32_t any = fall_on(floors, place, from, &at.y);
    const uint16_t *others = floors_near(&there);
    if (others != floors) any |= fall_on(others, place, from, &at.y);
    *result = at;
    return any;
}

/* The line goes from below `place` to above `from`, which may be somewhere else. But if it meets a floor that leans, only the
 * height of that point is taken, as if it were right at `place`. */
static struct surface *find_camera_floor(const uint16_t *floors, const struct point *place, const struct point *from,
                                         int32_t below, int32_t above, REF(struct solid) *solid) {
    const struct point bottom = {place->x, place->y + below, place->z}, top = {from->x, from->y + above, from->z};
    for (struct visit at = floors_on(floors); next_surface(&at);) {
        if (!(at.surface->flags & FLOOR_FOR_CAMERA)) continue;
        if (at.surface->plane.y == LEVEL) {
            const int32_t height = level_height(at.surface);
            if (height >= bottom.y || height <= top.y || !level_floor_holds(&at, place)) continue;
        } else {
            struct point minus;
            int crossed = surface_crossed(-bottom.x, -bottom.y, -bottom.z, -top.x, -top.y, -top.z, at.surface,
                                          &minus.x, &minus.y, &minus.z);
            if (!crossed || !surface_holds(-place->x, minus.y, -place->z, at.surface, at.solid)) continue;
        }
        *solid = ADDRESS(at.solid);
        return at.surface;
    }
    return NULL;
}

struct surface *camera_floor_at(const struct point *place, struct point *from, int32_t below, int32_t above,
                                REF(struct solid) *solid) {
    const struct point over = {place->x, place->y + above, place->z};
    const uint16_t *floors = floors_near(&over);
    struct surface *found = find_camera_floor(floors, place, from, below, above, solid);
    if (found) return found;
    from->y += below;                                   /* All who call this give the same variable for both. */
    const uint16_t *others = floors_near(place);
    from->y -= below;
    return others == floors ? NULL : find_camera_floor(others, place, from, below, above, solid);
}

/* ---- what flies ---------------------------------------------------------------------------------------------------------- */

static int same_place(const struct vector *a, const struct vector *b) { return a->x == b->x && a->y == b->y && a->z == b->z; }

/* The first of the four parts of flight_meets: the walls near where it comes from. They change `place`, too, and each goes on
 * from where the one before has put it. The flags of a wall that is special end it; for others `any` is set. */
static int32_t fly_by_walls(const uint16_t *walls, struct vector *place, const struct point *from, struct vector *result,
                            int32_t radius, int32_t *any) {
    for (struct visit at = walls_on(walls); next_surface(&at);) {
        const struct plane *plane = &at.surface->plane;
        struct vector back;
        if (!body_meets(&at, from, place, radius, &back)) continue;
        if (plane->y) {                                 /* It leans: that puts it up or down as well. */
            if (same_place(&back, place)) continue;
            *place = *result = back;
        } else {
            if (back.x == place->x && back.z == place->z) continue;
            place->x = result->x = back.x;
            place->z = result->z = back.z;
        }
        g_wall_direction_x = plane->x;
        g_wall_direction_z = plane->z;
        if (at.surface->flags & WALL_SPECIAL) return at.surface->flags;
        *any = FLIGHT_MEETS_WALL;
    }
    return 0;
}

/* The second: the walls where it goes, if those are others. The first one ends it. */
static int32_t fly_into_wall(const uint16_t *walls, const struct vector *place, const struct point *from, struct vector *result,
                             int32_t radius) {
    enum { SPECIAL_FARTHER_OFF = 0x80 };
    for (struct visit at = walls_on(walls); next_surface(&at);) {
        struct vector back;
        if (!body_meets(&at, from, place, radius, &back)) continue;
        result->y = back.y;                             /* whether the wall leans or not */
        put_back(at.surface, &back, result);
        g_wall_direction_x = at.surface->plane.x;
        g_wall_direction_z = at.surface->plane.z;
        return at.surface->flags & WALL_SPECIAL ? SPECIAL_FARTHER_OFF : FLIGHT_MEETS_WALL;
    }
    return 0;
}

/* The third and the fourth: the floors, near where it comes from and where it goes. The latter change only its height. */
static int32_t fly_into_floors(const uint16_t *floors, const struct vector *place, const struct point *from,
                               struct vector *result, int32_t radius, int only_height) {
    int32_t any = 0;
    for (struct visit at = floors_on(floors); next_surface(&at);) {
        if (at.surface->flags & FLOOR_NOT_REAL) continue;
        const struct point reached = reach_into(at.surface, place, radius);
        struct point met;
        if (!line_meets(from, &reached, &at, &met)) continue;
        const struct vector back = back_from(place, &reached, &met);
        if (only_height) result->y = back.y;
        else if (same_place(&back, place)) continue;
        else *result = back;
        any = FLIGHT_MEETS_FLOOR;
    }
    return any;
}

int32_t flight_meets(struct vector *place, const struct point *from, struct vector *result, int32_t radius) {
    *result = *place;
    const uint16_t *walls = walls_near(from);
    int32_t met = 0, special = fly_by_walls(walls, place, from, result, radius, &met);
    if (special) return special;

    const struct point there = point_of(place);
    const uint16_t *other_walls = walls_near(&there);
    if (other_walls != walls) {
        int32_t wall = fly_into_wall(other_walls, place, from, result, radius);
        if (wall) return wall;
    }
    if (met) return met;

    const uint16_t *floors = floors_near(from);
    met = fly_into_floors(floors, place, from, result, radius, 0);
    const uint16_t *other_floors = floors_near(&there);
    if (other_floors != floors) met |= fly_into_floors(other_floors, place, from, result, radius, 1);
    return met;
}

/* ---- lines through the level ----------------------------------------------------------------------------------------------- */

int32_t walls_on_line(const struct point *from, const struct point *to, const uint16_t *walls, struct point *met) {
    int32_t nearest = INT32_MAX;
    for (struct visit at = walls_on(walls); next_surface(&at);) {
        struct point here;
        if (!line_meets(from, to, &at, &here)) continue;
        int32_t distance = distance_squared_from_above(from, &here);
        if (distance >= nearest) continue;
        nearest = distance;
        if (met) *met = here;
    }
    return nearest != INT32_MAX;
}

int32_t floors_on_line(const struct point *from, const struct point *to, const uint16_t *floors, struct point *met) {
    for (struct visit at = floors_on(floors); next_surface(&at);) {
        struct point here;
        if (at.surface->flags & (FLOOR_NOT_REAL | FLOOR_BELT) || !line_meets(from, to, &at, &here)) continue;
        if (met) *met = here;
        return 1;
    }
    return 0;
}

static struct point halfway(const struct point *a, const struct point *b) {
    return (struct point){(a->x + b->x) >> 1, (a->y + b->y) >> 1, (a->z + b->z) >> 1};
}

int32_t walls_on_line_halved(const int32_t *depth, const struct point *from, const struct point *to, const struct point *start,
                             const uint16_t *at_start, const struct point *end, const uint16_t *at_end, struct point *met) {
    if (depth[1] > MOST_HALVINGS) return 0;
    const struct point middle = halfway(start, end);
    const uint16_t *walls = walls_near(&middle);
    if (walls == at_start || walls == at_end) return 0;
    return walls_on_line(from, to, walls, met) ||
           walls_on_line_halved(depth + 1, from, to, start, at_start, &middle, walls, met) ||
           walls_on_line_halved(depth + 1, from, to, &middle, walls, end, at_end, met);
}

int32_t floors_on_line_halved(const int32_t *depth, const struct point *from, const struct point *to, const struct point *start,
                              const uint16_t *at_start, const struct point *end, const uint16_t *at_end, struct point *met) {
    if (depth[1] > MOST_HALVINGS) return 0;
    const struct point middle = halfway(start, end);
    const uint16_t *floors = floors_near(&middle);
    if (floors == at_start || floors == at_end) return 0;
    return floors_on_line(from, to, floors, met) ||
           floors_on_line_halved(depth + 1, from, to, start, at_start, &middle, floors, met) ||
           floors_on_line_halved(depth + 1, from, to, &middle, floors, end, at_end, met);
}

/* For the first call of one of these two: with each halving they go on to the next word. */
static const int32_t depths[MOST_HALVINGS + 2] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9};

/* The walls where the line begins, those where it ends, and then those on its way */
static int32_t line_meets_wall(const struct point *from, const struct point *to, struct point *met) {
    const uint16_t *walls = walls_near(from);
    if (walls_on_line(from, to, walls, met)) return 1;
    const uint16_t *others = walls_near(to);
    if (others != walls && walls_on_line(from, to, others, met)) return 1;
    if (others == walls && walls) return 0;
    return walls_on_line_halved(depths, from, to, from, walls, to, others, met);
}

int32_t line_meets_floor(const struct point *from, const struct point *to, struct point *met) {
    const struct point end = *to;                       /* It may be the variable that `met` goes to. */
    const uint16_t *floors = floors_near(from);
    if (floors_on_line(from, &end, floors, met)) return 1;
    const uint16_t *others = floors_near(&end);
    if (others != floors && floors_on_line(from, &end, others, met)) return 1;
    if (others == floors && floors) return 0;
    return floors_on_line_halved(depths, from, &end, from, floors, &end, others, met);
}

int32_t line_blocked(const struct point *from, const struct point *to) {
    return line_meets_wall(from, to, NULL) || line_meets_floor(from, to, NULL);
}

int32_t shot_meets(const struct point *from, const struct point *to, struct point *met) {
    struct point end = *to;
    int32_t wall = line_meets_wall(from, &end, met);
    if (wall) end = *met;                               /* Behind it no floor counts. */
    return line_meets_floor(from, &end, met) || wall;
}

/* The same for a look into a direction: the third column of the matrix */
int32_t look_meets(const struct point *from, int32_t distance, const struct matrix *direction, struct point *met) {
    struct vector ahead = {0, 0, distance, 0};
    ApplyMatrixLV(direction, &ahead, &ahead);
    const struct point to = {from->x + ahead.x, from->y + ahead.y, from->z + ahead.z};
    return shot_meets(from, &to, met);
}

/* ---- nothing calls these any more ------------------------------------------------------------------------------------------- */

int32_t limits_hold(const struct point *place, const int32_t limits[6]) {
    enum { MORE = 96 };
    return place->x >= limits[0] - MORE && place->x <= limits[1] + MORE && place->y >= limits[2] - MORE &&
           place->y <= limits[3] + MORE && place->z >= limits[4] - MORE && place->z <= limits[5] + MORE;
}

/* How far the camera stays from a wall: 34 to 120, as they are turned to each other */
static int32_t camera_margin(const struct surface *wall, const struct matrix *camera) {
    int32_t turned = (camera->m[0][2] * wall->plane.x + camera->m[0][0] * wall->plane.z) >> 13;
    int32_t margin = ((turned + 2080) >> 3) + 30;
    return margin > 120 ? 120 : margin;
}

static int32_t keep_camera_off(const uint16_t *walls, const struct point *from, struct vector *at, int near) {
    int32_t count = 0;
    for (struct visit wall = walls_on(walls); next_surface(&wall);) {
        const struct short_vector angles = {0, g_camera.angles[1], 0, 0};
        struct matrix camera;
        RotMatrix_gte(&angles, &camera);
        int32_t margin = near ? 90 : camera_margin(wall.surface, &camera);
        int32_t x = margin * wall.surface->plane.x >> 12, z = margin * wall.surface->plane.z >> 12;
        const struct point start = {from->x, from->y - BODY_MIDDLE, from->z};
        const struct point end = {at->x + x, at->y - BODY_MIDDLE, at->z + z};
        struct point met;
        if (!line_meets(&start, &end, &wall, &met)) continue;
        at->x = met.x - x;
        at->z = met.z - z;
        count++;
    }
    return count;
}

int32_t walls_keep_camera_off(const struct vector *place, const struct point *from, struct vector *result) {
    struct vector at = *place;
    const struct point there = point_of(place);
    const uint16_t *walls = walls_near(from);
    int32_t count = keep_camera_off(walls, from, &at, 1);
    const uint16_t *others = walls_near(&there);
    if (others != walls) count += keep_camera_off(others, from, &at, 0);
    *result = at;
    return count;
}

enum { WALL_SEEN = 1, WALL_FROM_BEHIND = 2 };

/* Notes a wall that was met. WALL_SEEN is enough to know. */
static int32_t look_at_wall(const struct surface *wall, const struct point *from, const struct point *met) {
    note_wall(wall, met);
    return behind_wall(wall, from, met) > 0 ? WALL_FROM_BEHIND : WALL_SEEN;
}

static int32_t look_for_wall(const uint16_t *walls, const struct point *place, const struct point *from) {
    int32_t result = 0;
    for (struct visit at = walls_on(walls); result != WALL_SEEN && next_surface(&at);) {
        struct point met;
        if (line_meets(from, place, &at, &met)) result = look_at_wall(at.surface, from, &met);
    }
    return result;
}

int32_t wall_on_way(const struct point *place, const struct point *from) {
    const uint16_t *walls = walls_near(place);
    int32_t result = look_for_wall(walls, place, from);
    if (result == WALL_SEEN) return result;
    const uint16_t *others = walls_near(from);
    int32_t other_result = others == walls ? 0 : look_for_wall(others, place, from);
    return other_result ? other_result : result;
}

int32_t wall_within(const struct point *place, const struct point *from, int32_t radius) {
    int32_t result = 0;
    for (struct visit at = walls_on(walls_near(place)); result != WALL_SEEN && next_surface(&at);) {
        struct point start, end, met;
        line_through_wall(at.surface, place, radius, &start, &end);
        if (line_meets(&start, &end, &at, &met)) result = look_at_wall(at.surface, from, &met);
    }
    return result;
}

/* `nearest` is how far away the one is that was found so far, if there is any: `found`. */
static int32_t find_plain_wall(const uint16_t *walls, const struct point *from, const struct point *to, struct point *met,
                               int32_t *nearest, int32_t found) {
    for (struct visit at = walls_on(walls); next_surface(&at);) {
        struct point here;
        if (at.surface->flags & WALL_SPECIAL || !line_meets(from, to, &at, &here)) continue;
        const int32_t squared = distance_squared_from_above(from, &here);
        const int32_t distance = found ? SquareRoot0(squared) : 0;
        if (found && distance >= *nearest) continue;
        *met = here;
        g_plain_wall_plane = ADDRESS(&at.surface->plane);
        *nearest = found ? distance : SquareRoot0(squared);
        found = 1;
    }
    return found;
}

int32_t plain_wall_on_line(const struct point *from, const struct point *to, struct point *met) {
    if (g_no_walls) return 0;
    int32_t nearest;
    const uint16_t *walls = walls_near(from);
    int32_t found = find_plain_wall(walls, from, to, met, &nearest, 0);
    const uint16_t *others = walls_near(to);
    return others == walls ? found : find_plain_wall(others, from, to, met, &nearest, found);
}

int32_t belt_at(const struct point *place, int32_t *height, struct point *way) {
    enum { NO_HEIGHT = 32000, WITHIN = 400 };
    *way = (struct point){0, 0, 0};
    for (struct visit at = floors_on(floors_near(place)); next_surface(&at);) {
        const struct surface *belt = at.surface;
        if (!(belt->flags & FLOOR_BELT)) continue;
        if (!level_floor_holds(&at, place)) continue;
        *height = level_height(belt);
        if (absolute(belt->plane.y) != LEVEL) {
            struct point minus;
            if (!surface_crossed(-place->x, -place->y + WITHIN, -place->z, -place->x, -place->y - WITHIN, -place->z, belt,
                                 &minus.x, &minus.y, &minus.z)) {
                *height = NO_HEIGHT;
                continue;
            }
            *height = -minus.y;
        }
        if (belt->flags & BELT_MOVES) {
            const struct belt_way *direction = &g_belt_ways[(belt->flags & BELT_WAY) >> 12];
            int32_t speed = (belt->flags & BELT_SPEED) >> 9;
            if (speed == 1) speed = 0;
            way->x = direction->x * speed >> 10;
            way->z = direction->z * speed >> 10;
        }
        return 1;
    }
    return 0;
}
