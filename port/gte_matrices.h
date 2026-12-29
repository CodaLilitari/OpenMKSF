/* The GTE's matrices and vectors. The library has calls for these too (SetRotMatrix and the like), but the game mostly loads them
 * by itself. Then these stand for it: a call of the library is one that others can see.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKSF_GTE_MATRICES_H
#define MKSF_GTE_MATRICES_H

#include "game.h"
#include "library.h"

/* The rotation of a matrix, as the five registers from `first` on: GTE_RT11_12 for the one that points are turned by, GTE_L11_12
 * for that of the lights, GTE_LR1_2 for that of their colors */
static inline void gte_load_rotation(int first, const struct matrix *m) {
    uint32_t words[5];
    memcpy(words, m, sizeof words);
    for (int i = 0; i < 5; i++) gte_set_control(first + i, words[i]);
}

static inline void gte_load_translation(const struct matrix *m) {
    for (int i = 0; i < 3; i++) gte_set_control(GTE_TRX + i, (uint32_t)m->t[i]);
}

/* What points are turned and moved by */
static inline void gte_load_matrix(const struct matrix *m) {
    gte_load_rotation(GTE_RT11_12, m);
    gte_load_translation(m);
}

/* Turns the three columns of a matrix by the rotation that the GTE has. The result may lie in the same place. */
static inline void gte_turn_columns(const struct matrix *of, struct matrix *result) {
    for (int column = 0; column < 3; column++) {
        for (int row = 0; row < 3; row++) gte_set(GTE_IR1 + row, of->m[row][column]);
        gte_do(GTE_MVMVA(1, 0, 3, 3, 0));
        for (int row = 0; row < 3; row++) result->m[row][column] = gte_get(GTE_IR1 + row);
    }
}

/* What leads from something to the camera, if it is `placed` in what `view` leads from: the GTE gets it as well. */
static inline void gte_see_placed(const struct matrix *view, const struct matrix *placed, const struct vector *place,
                                  struct matrix *seen) {
    struct vector moved;
    gte_load_rotation(GTE_RT11_12, view);
    gte_turn_columns(placed, seen);
    ApplyMatrixLV(view, place, &moved);
    seen->t[0] = moved.x + view->t[0];
    seen->t[1] = moved.y + view->t[1];
    seen->t[2] = moved.z + view->t[2];
    gte_load_matrix(seen);
}

/* One of its three vectors: 0 to 2 */
static inline void gte_load_vector(int which, const struct short_vector *v) {
    uint32_t words[2];
    memcpy(words, v, sizeof words);
    gte_set(GTE_VXY0 + 2 * which, words[0]);
    gte_set(GTE_VZ0 + 2 * which, words[1]);
}

/* A vector turned and moved by that matrix: whole numbers, without the 12 bits behind the point */
static inline struct point gte_transform(const struct short_vector *v) {
    gte_load_vector(0, v);
    gte_do(GTE_MVMVA(1, 0, 0, 0, 0));
    return (struct point){(int32_t)gte_get(GTE_MAC1), (int32_t)gte_get(GTE_MAC2), (int32_t)gte_get(GTE_MAC3)};
}

#endif
