/* Points, directions and turns, what is in the picture, and random numbers.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "vector_math.h"

#include "controllers.h"
#include "game.h"

/* ---- turning vectors ------------------------------------------------------------------------------------------------------ */

/* The vectors of the library have a fourth number, which the game's points do not. */
static void apply_matrix(const struct matrix *matrix, const struct point *from, struct point *to) {
    struct vector vector = {from->x, from->y, from->z, 0};
    ApplyMatrixLV(matrix, &vector, &vector);
    *to = (struct point){vector.x, vector.y, vector.z};
}

void vector_turn(int32_t yaw, struct point *vector) {
    const struct short_vector angles = {.y = yaw};
    struct matrix matrix = {0};
    RotMatrix_gte(&angles, &matrix);
    apply_matrix(&matrix, vector, vector);
}

void short_vector_turn(int32_t yaw, struct short_vector *vector) {
    const struct short_vector angles = {.y = yaw};
    struct matrix matrix = {0};
    RotMatrix_gte(&angles, &matrix);
    ApplyMatrixSV(&matrix, vector, vector);
}

void short_vector_turn_both(int32_t pitch, int32_t yaw, struct short_vector *vector) {
    const struct short_vector angles = {.x = pitch, .y = yaw};
    struct matrix matrix = {0};
    RotMatrixYXZ_gte(&angles, &matrix);
    ApplyMatrixSV(&matrix, vector, vector);
}

void vector_turn_with_object(const struct object *object, struct point *vector) {
    const struct short_vector angles = {.y = object->angles[1]};
    struct matrix matrix = {0};
    RotMatrix(&angles, &matrix);
    apply_matrix(&matrix, vector, vector);
}

static int16_t farther_from_0(int16_t a, int16_t b) {
    if (a >= 0 && b >= 0) return a > b ? a : b;
    return a < b ? a : b;
}

/* The library always rounds down. So this turns the vector, and then its mirror image the other way, and takes the larger one of
 * both results: left and right come out alike. */
void short_vector_turn_with_object(const struct object *object, struct short_vector *vector) {
    struct short_vector angles = {.y = object->angles[1]}, turned = {0}, mirrored = {0};
    struct matrix matrix = {0};
    RotMatrix(&angles, &matrix);
    ApplyMatrixSV(&matrix, vector, &turned);
    angles.y = -angles.y;
    vector->x = -vector->x;
    RotMatrix(&angles, &matrix);
    ApplyMatrixSV(&matrix, vector, &mirrored);
    vector->x = farther_from_0(turned.x, -mirrored.x);
    vector->y = farther_from_0(turned.y, mirrored.y);
    vector->z = mirrored.z;
}

void matrix_transform(const struct matrix *matrix, const struct point *point, struct point *result) {
    apply_matrix(matrix, point, result);
    result->x += matrix->t[0];
    result->y += matrix->t[1];
    result->z += matrix->t[2];
}

void matrix_for_view(const int16_t angles[3], struct matrix *result) {
    const struct short_vector back = {-angles[0], -angles[1], -angles[2], 0};
    RotMatrixZXY(&back, result);
}

/* ---- directions -------------------------------------------------------------------------------------------------------------- */

static struct point way_between(const struct point *from, const struct point *to) {
    return (struct point){to->x - from->x, to->y - from->y, to->z - from->z};
}

static int32_t length_in_plane(struct point way) { return SquareRoot12((way.x * way.x + way.z * way.z) >> 12); }

int32_t yaw_toward(const struct point *from, const struct point *to) { return ratan2(to->x - from->x, to->z - from->z); }

void angles_toward(const struct point *from, const struct point *to, int16_t angles[2]) {
    struct point way = way_between(from, to);
    angles[0] = ratan2(-way.y, length_in_plane(way));
    angles[1] = ratan2(way.x, way.z);
}

void angles_back(const struct point *from, const struct point *to, int16_t angles[2]) {
    struct point way = way_between(from, to);
    angles[0] = ratan2(way.y, length_in_plane(way));
    angles[1] = ratan2(-way.x, -way.z);
}

/* What is between two rows of the table is on the line between them. */
int32_t arc_cosine(int32_t of) {
    int32_t row = of >> 3, rest = of & 7, angle = g_arc_cosines[row];
    if (!rest) return angle;
    return (int16_t)(angle + (((g_arc_cosines[row + 1] - angle) * rest + 4) >> 3));
}

int32_t arc_sine(int32_t of) {
    enum { QUARTER = 1024 };
    return (int16_t)(of < 0 ? arc_cosine(-of) - QUARTER : QUARTER - arc_cosine(of));
}

/* ---- quaternions --------------------------------------------------------------------------------------------------------------- */

void quaternion_between(const struct quaternion *from, const struct quaternion *to, int32_t part, struct quaternion *result) {
    struct quaternion nearer;
    quaternion_nearer(from, to, &nearer);
    quaternion_between_as_given(from, &nearer, part, result);
}

/* On the arc from one to the other; or on a straight line, if they are so close that it makes no difference. */
void quaternion_between_as_given(const struct quaternion *from, const struct quaternion *to, int32_t part,
                                 struct quaternion *result) {
    enum { ONE = 4096, CLOSE = 4032 };
    int32_t of_from = ONE - part, of_to = part;
    int32_t cosine = (from->x * to->x + from->y * to->y + from->z * to->z + from->w * to->w) >> 12;
    if (cosine < CLOSE) {
        int32_t angle = (int16_t)arc_cosine(cosine), sine = rsin(angle);
        if (sine) {
            of_from = (rsin((of_from * angle) >> 12) << 12) / sine;
            of_to = (rsin((of_to * angle) >> 12) << 12) / sine;
        }
    }
    result->x = (from->x * of_from + to->x * of_to) >> 12;
    result->y = (from->y * of_from + to->y * of_to) >> 12;
    result->z = (from->z * of_from + to->z * of_to) >> 12;
    result->w = (from->w * of_from + to->w * of_to) >> 12;
}

static int32_t square(int32_t n) { return n * n; }

void quaternion_nearer(const struct quaternion *to, const struct quaternion *quaternion, struct quaternion *result) {
    const struct quaternion q = *quaternion;
    int32_t away = square(to->x - q.x) + square(to->y - q.y) + square(to->z - q.z) + square(to->w - q.w);
    int32_t negative_away = square(to->x + q.x) + square(to->y + q.y) + square(to->z + q.z) + square(to->w + q.w);
    *result = negative_away < away ? (struct quaternion){-q.x, -q.y, -q.z, -q.w} : q;
}

/* ---- what is in the picture -------------------------------------------------------------------------------------------------------- */

/* Half of the picture and a margin of ten points, for something that is 256 away */
enum { VIEW_HALF_WIDTH = 256 + 10, VIEW_HALF_HEIGHT = 120 + 10 };

/* Across and down, the place counts half here, and in the next function it does not. So that one says IN_VIEW less often than it
 * could. */
int32_t sphere_out_of_view(const struct point *middle, int32_t radius) {
    int32_t end = middle->z + radius, x = middle->x >> 1, y = middle->y >> 1;
    if (end <= 0 || middle->z - radius >= VIEW_DEPTH) return 1;
    int32_t scale = 0x10000 / end;
    return (x - radius) * scale > VIEW_HALF_WIDTH * 256 || (x + radius) * scale < -VIEW_HALF_WIDTH * 256
        || (y - radius) * scale > VIEW_HALF_HEIGHT * 256 || (y + radius) * scale < -VIEW_HALF_HEIGHT * 256;
}

int32_t sphere_in_view(const struct point *middle, int32_t radius) {
    if (sphere_out_of_view(middle, radius)) return NOT_IN_VIEW;
    int32_t front = middle->z - radius;
    if (front <= 0 || middle->z + radius >= VIEW_DEPTH) return PARTLY_IN_VIEW;
    int crosses_edge = ((middle->x + radius) << 12) / front > VIEW_HALF_WIDTH * 16
                    || ((middle->x - radius) << 12) / front < -VIEW_HALF_WIDTH * 16
                    || ((middle->y + radius) << 12) / front > VIEW_HALF_HEIGHT * 16
                    || ((middle->y - radius) << 12) / front < -VIEW_HALF_HEIGHT * 16;
    return crosses_edge ? PARTLY_IN_VIEW : IN_VIEW;
}

int32_t sphere_in_view_from_world(const struct short_vector *middle, int32_t radius) {
    gte_set(GTE_VXY0, (uint16_t)middle->x | (uint32_t)middle->y << 16);
    gte_set(GTE_VZ0, middle->z);
    gte_do(GTE_MVMVA(1, 0, 0, 0, 0));
    struct point seen = {gte_get(GTE_MAC1), gte_get(GTE_MAC2), gte_get(GTE_MAC3)};
    return sphere_in_view(&seen, radius);
}

/* ---- random numbers ----------------------------------------------------------------------------------------------------------------- */

/* The demo has to go the same way each time. */
static int nothing_is_random(void) { return g_demo == DEMO_PLAYS || g_demo == DEMO_RECORDS; }

int32_t random_below(int32_t n) { return nothing_is_random() ? 0 : (bios_rand() * n) >> 15; }
int32_t random_up_to(int32_t n) { return nothing_is_random() ? 1 : ((bios_rand() * n) >> 15) + 1; }
int32_t random_both_ways(int32_t n) { return nothing_is_random() ? 0 : n - ((bios_rand() * n) >> 14); }
