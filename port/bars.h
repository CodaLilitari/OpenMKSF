/* The bars that show health and energy: a few lines, one below the other. The first and the last one are a little shorter, so
 * that it looks round.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKSF_BARS_H
#define MKSF_BARS_H

#include "packets.h"

/* That of the player's health and that of a boss's are the same. */
enum { HEALTH_BAR = 166, HEALTH_BAR_LINES = 6 };        /* how long it is when it is full */
static const struct color health_bar_colors[HEALTH_BAR_LINES] = {
    {162, 162, 162, 0}, {226, 226, 226, 0}, {255, 255, 255, 0}, {186, 186, 186, 0}, {156, 156, 156, 0}, {128, 128, 128, 0}
};

static inline void bar_draw(int32_t left, int32_t top, int32_t length, const struct color *colors, int lines) {
    for (int i = 0; i < lines; i++) {
        int shorter = i == 0 || i == lines - 1;
        struct line_g2 *line = packet_new();
        SetLineG2(line);
        line->r0 = line->r1 = colors[i].r;
        line->g0 = line->g1 = colors[i].g;
        line->b0 = line->b1 = colors[i].b;
        line->x0 = left + shorter;
        line->x1 = left + length - shorter;
        line->y0 = line->y1 = top + i;
        packet_hang(line, order_entry(0));
    }
}

#endif
