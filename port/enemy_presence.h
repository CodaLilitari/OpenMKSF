/* Which of the enemies are there, and when they come out.
 *
 * A level has more of them than can be shown at a time. So an enemy is only a note at first (enemy_posts.h): where he is, how
 * strong he is, and his orders. He gets a body and a mind, and with them becomes a character, when Jax is near enough and
 * cannot see it happen: at the edge of the picture. Three may be there at a time. When another one needs the room, one whom Jax
 * does not see goes back into his note.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKSF_ENEMY_PRESENCE_H
#define MKSF_ENEMY_PRESENCE_H

#include "enemy_posts.h"
#include "game.h"

enum { ENEMIES_PROCESS = 116 };

/* enemy.seen. Bosses always count as seen at the edge. */
enum { ENEMY_UNSEEN, ENEMY_AT_EDGE, ENEMY_IN_VIEW };

DATA(800b458c, uint16_t g_enemies_there)                /* how many are there as characters */
DATA(800b458e, uint16_t g_most_enemies_there)           /* 3; 0 while the player goes from one area to the next */
DATA(800b4590, int16_t g_player_storey)
DATA(800b4594, int32_t g_enemies_in_view_within)        /* 2600: farther off, everybody in the picture is at the edge, too */
DATA(800b4598, int32_t g_enemies_seen_within)           /* beyond that nobody comes out; the area says how far that is */
DATA(800b459c, struct short_vector g_enemy_angles)      /* 0, 0, 0 */
DATA(800b45a4, int32_t g_enemy_at_goal_within)          /* 128: as near as that to his goal, he is there */
DATA(800b45a8, int16_t g_enemies_seen_simply)           /* set while enemies_look_again works: then nobody is ENEMY_IN_VIEW */
DATA(800b45ac, int32_t g_enemy_radius)                  /* 16: how big one is, to see whether he is in the picture */
DATA(800b45b4, REF(struct enemy) g_enemy_at_edge)       /* the last one who was; nobody asks */
DATA(800b45bc, int16_t g_enemies_must_look)             /* enemies_look_again is to be done with the next picture */
DATA(800b45be, int16_t g_enemies_must_fill)             /* and as many as there is room for come out, seen or not */
DATA(800b45c0, int16_t g_enemies_keep_unseen)           /* and whom Jax does not see may stay while there is room */
DATA(800b45c4, int32_t g_enemies_seen)                  /* how many are not ENEMY_UNSEEN */
DATA(800b45c8, int32_t g_enemies_no_margin)             /* 0; else only those partly inside would be at the edge */

/* What enemy_seen takes for the borders of the picture. 65536 is as far to the side as in front of the camera, by g_view. They
 * are half as far out again as the true ones, so that nobody is seen who comes out at the edge: outside of them by no more than
 * the margin, or partly inside. */
DATA(800b45cc, int32_t g_edge_margin)
DATA(800b45d0, int32_t g_edge_bottom)
DATA(800b45d4, int32_t g_edge_top)
DATA(800b45d8, int32_t g_edge_right)
DATA(800b45dc, int32_t g_edge_left)
DATA(800b45e0, int32_t g_edge_inner_bottom)             /* the same again, for ENEMY_IN_VIEW: he has to be inside as a whole */
DATA(800b45e4, int32_t g_edge_inner_top)
DATA(800b45e8, int32_t g_edge_inner_right)
DATA(800b45ec, int32_t g_edge_inner_left)

/* 80026010 */ void enemies_process(void);              /* lets the nearest one come out who is on Jax's storey and at the edge */
/* 80025b80 */ void enemy_note_seen(struct enemy *enemy);       /* works out his `distance`, `in_view` and `seen` */
/* 800264bc */ int32_t enemy_seen(struct enemy *enemy, int32_t radius);  /* from `in_view` and `distance`; leaves marks in `seen` */
/* 80025e2c */ void enemy_come_out(struct enemy *enemy);        /* NULL: only sees to those who are to leave */
/* 80026128 */ void enemies_start_over(void);           /* the level begins again: nobody has come from any post yet */

/* After a cut to another camera nobody has to come in from the edge. */
/* 800261c0 */ void enemies_must_look(int32_t keep_unseen);
/* 800261d4 */ void enemies_must_fill(void);
/* 800261e4 */ void enemies_look_again(void);           /* called as soon as the new camera is known */

/* What one who is not there did about his orders. Nothing calls these any more, or they are empty. */
/* 800258f0 */ void enemy_wait(struct enemy *enemy);    /* counts `count` down; then he has no orders */
/* 80025b48 */ void enemy_go(struct enemy *enemy);      /* counts it down; then he is at his goal */
/* 80025910 */ void enemy_arrive(struct enemy *enemy);  /* unless his goal is in the picture: then he takes 100 frames more */
/* 80025ae0 */ int32_t enemy_is_at_goal(struct enemy *enemy);   /* and if so, puts him exactly there */
/* 80025e1c */ void enemy_act(struct enemy *enemy);     /* empty */

#endif
