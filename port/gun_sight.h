/* Through Jax's own eyes. While the look button is down he stands still, turns his head and the weapon with the stick, and a
 * sight is drawn over the picture. With a telescopic sight he can see things nearer.
 *
 * The camera goes to a place behind his eyes and stays with them: CAMERA_LOOKS.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKSF_GUN_SIGHT_H
#define MKSF_GUN_SIGHT_H

#include "game.h"
#include "library.h"

enum { SIGHT_BYTES = 100 };

/* A part of the picture, 512 by 240: a line or a bar that grows from its first end to the other one */
struct sight_line {
    int16_t kind;                                       /* SIGHT_... */
    int16_t begins, speed;                              /* when it begins to grow, and how far in a frame */
    int16_t x0, y0, x1, y1;
    uint8_t r, g, b, pad;
};
enum { SIGHT_LINE_ACROSS, SIGHT_LINE_DOWN, SIGHT_BAR_ACROSS, SIGHT_BAR_DOWN };  /* anything below 0 ends the list */

DATA(800aa80c, struct sight_line g_sight_lines[24])
DATA(800b52a0, REF(struct object) g_sight)              /* its place.x says how far it has opened, place.y counts to 42 */
DATA(800b5280, int32_t g_look_farthest)                 /* how far g_look_zoom_wanted can go: to what he looks at */
DATA(800b5284, int32_t g_look_magnifies)                /* 4096 for 1 */
DATA(800b5288, int32_t g_look_button_frames)            /* frames until the button counts */
DATA(800b528c, int32_t g_look_frames)                   /* since he began, up to 14: then he can turn */
DATA(800b5290, int32_t g_look_turning)                  /* sideways, in a frame */
DATA(800b5294, int32_t g_look_tilting)                  /* up, or down below 0 */
DATA(800b5298, int32_t g_look_zoom)                     /* LOOK_PLAIN for none. It follows the next two. */
DATA(800b52c0, int32_t g_look_zoom_shown)
DATA(800b52c4, int32_t g_look_zoom_wanted)
DATA(800b52a8, int32_t g_look_leans_to)                 /* to the side. Always 0: something that was left out. */
DATA(800b52bc, int32_t g_look_lean)
DATA(800b52b0, int32_t g_look_angle)                    /* the direction, and up and down */
DATA(800b52b4, int32_t g_look_tilt)                     /* -568, which is down, to 685 */
DATA(80114da0, struct point g_look_eyes)
DATA(80114db0, struct vector g_look_camera)             /* 60 behind them, or as far as the walls let it */
DATA(800b5388, int16_t g_look_on_head)                  /* the telescopic sight is on somebody's head */
enum { LOOK_PLAIN = 200, LOOK_FARTHEST = 2010 };        /* how near he sees things: as they are, and at most */

/* 8004fa94 */ void look_control(struct character *character);                /* may he look, does he want to, and a frame of it */
/* 8004eb4c */ void look_begin(struct character *character);
/* 8004ed98 */ void look_end(struct character *character);
/* 8004f360 */ void look_around(struct character *character);
/* 8004f948 */ void look_move_camera(void);
/* 8004ee5c */ int32_t look_at_head(void);          /* with the telescopic sight: 1 if it is on one; and shoots if the button is down */
/* 8004f09c */ void look_shoot(struct character *character);                  /* at whom he looks at, or straight ahead */

/* The sight. It opens as he begins to look, and closes again. */
/* 8004eaf8 */ struct object *sight_new(void);
/* 8004e274 */ void sight_draw(struct object *sight);
/* 8004ecec */ void sight_close_process(void);
/* 8004db98 */ void sight_draw_lines(const struct sight_line *lines, int32_t time);
/* 8004dbf0 */ void sight_draw_line(const struct sight_line *line, int32_t time);
/* 8004de58 */ void sight_draw_frame(int32_t width, int32_t height, int32_t r, int32_t g, int32_t b);        /* around the middle */
/* 8004df50 */ void sight_draw_corners(int32_t width, int32_t height, int32_t across, int32_t down, int32_t r, int32_t g, int32_t b);
/* 8004e124 */ void sight_draw_stroke(int32_t x0, int32_t y0, int32_t x1, int32_t y1, int32_t r, int32_t g, int32_t b);
/* 8004e1c4 */ void sight_draw_bar(int32_t x0, int32_t y0, int32_t x1, int32_t y1, int32_t r, int32_t g, int32_t b);
/* 8004ea28 */ void sight_darken(int32_t left, int32_t right, int32_t top, int32_t bottom);
GONE(8004e908, "nothing calls it; it would draw a figure of green lines from a list, larger or smaller, at a place of the picture")

#endif
