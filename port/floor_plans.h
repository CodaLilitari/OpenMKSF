/* Floor plans, and how enemies find their ways on them.
 *
 * For each storey of a level there is a plan: a grid of cells, 128 or 256 wide, that says where one can walk. It comes from a .map
 * file, one for each area of the level. Rows go along x and columns along z, and a cell's number is its column + its row times
 * how many columns there are. Doors are walls until they are opened. Each enemy marks the cell he is in, so that two do not get in
 * each other's way.
 *
 * A character's mind (game.h) has the cell he is in, the one he wants to get to, and his way there. The way is found by a process
 * that goes on by one cell in every frame, always from the one that looks nearest to the goal. If he sees the player there is no
 * need for all that: the functions about lines say whether he can go straight to him.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKSF_FLOOR_PLANS_H
#define MKSF_FLOOR_PLANS_H

#include "game.h"
#include "library.h"

/* ---- the plans --------------------------------------------------------------------------------------------------------- */

struct floor_plan {
    REF(uint8_t) cells;                                 /* CELL_...; 0 if there was no memory for them */
    uint16_t columns, rows;
    uint16_t shift;                                     /* cells are 1 << shift wide: 7 or 8 */
    int16_t first_row;                                  /* what x >> shift is in row 0 */
    int16_t height;                                     /* of the storey, in cells; nobody reads it */
    int16_t first_column;                               /* and z >> shift in column 0 */
};
enum {
    CELL_BLOCKED = 0x80,                                /* a wall is 81h, a door that is shut 8Fh, and all else 0 */
    CELL_TAKEN = 0x20,                                  /* an enemy is there */
    CELL_KIND = 0x1F,                                   /* 1 wall, 15 door */
    CELL_DOOR = 15
};
enum { NO_CELL = 0xFFFF };                              /* as the number of a cell */

/* A place on a plan. Outside of it all is column 0, row 0. A mind begins with one. */
struct plan_cell { uint16_t column, pad, row; };

/* In the level's data: the .map file for each area, and how many bytes it has, which nobody reads */
struct floor_plan_file { REF(const char) name; int32_t bytes; };

DATA(800abd5c, uint16_t g_floor_plan_count)
DATA(800abd60, REF(struct floor_plan) g_floor_plans)    /* by storey */
DATA(800b4abc, int16_t g_floor_plans_area)              /* nobody reads it */

/* 80072468 */ int32_t floor_plans_load(uint16_t area); /* 1 if there is one now */  // area: 0 to 3
/* 800726fc */ void floor_plans_exchange(uint16_t area);                        /* for those of another area */  // area: 0 to 3
/* 80072758 */ void floor_plans_free(void);
/* 8007272c */ void bytes_copy(uint8_t *to, const uint8_t *from, int32_t count);
/* 800723f8 */ void *block_drop(void *block);           /* frees it, if it is not NULL, and gives back NULL to be put where its address was */

/* ---- places and cells -------------------------------------------------------------------------------------------------- */

/* 80072304 */ int32_t storey_at(const struct point *place);                    /* from its height, for each level in a way of its own; 0 where there is only one */
/* 80073680 */ void cell_of_place(const struct point *place, struct plan_cell *cell, uint8_t storey);  // storey: 0 to 2
/* 800736f8 */ void place_of_cell(const struct plan_cell *cell, struct point *place, uint8_t storey);  /* its corner; y stays as it was */  // storey: 0 to 2
/* 80073750 */ void place_of_cell_number(uint16_t cell, struct point *place, uint8_t storey);  /* the same */  // storey: 0 to 2
/* 80073398 */ void place_to_middle(struct point *place, uint16_t storey);      /* from a corner to the middle of the cell */  // storey: 0 to 2

/* 80073b9c */ int32_t place_is_blocked(const struct point *place);             /* 1 also outside of the plan */
/* 80073c50 */ int32_t place_is_blocked_on(const struct point *place, uint8_t storey);  /* nobody calls it */  // storey: 0 to 2
/* 800739d8 */ int32_t cell_is_free(uint16_t storey, uint16_t column, uint16_t row);  /* somebody can be in it all the same */  // storey: 0 to 2
/* 80075110 */ int32_t place_has_room(const struct point *place);               /* nothing is blocked for two cells to each side: enough for a throw */

/* Doors. Each takes a place and looks for doors in the cell there and in the four next to it. If one of these is outside of the
 * plan the answer to the two questions is 0. */
DATA(800abd68, int8_t g_cells_of_door[5][2])            /* columns and rows from there */
DATA(800abd74, int8_t g_cells_of_throw[25][2])
/* 800737d0 */ void door_opens(const struct point *place);
/* 80073a20 */ int32_t door_is_shut(const struct point *place);
/* 800738d8 */ int32_t door_is_open(const struct point *place);                 /* nobody calls this one and the next two */
/* 80073b20 */ void cell_opens(const struct point *place);                      /* only the one there, whatever it is */
/* 800738cc */ void floor_plans_nothing(void);

/* ---- lines ------------------------------------------------------------------------------------------------------------- */

/* Whether something is in the way between two places. They go along the line, on the plan of the first place, and answer 1 at the
 * first cell that is blocked, or at the edge of the plan. */
/* 8007456c */ int32_t line_is_blocked(const struct point *from, const struct point *to);  /* up to one cell before the end */
/* 80074124 */ int32_t line_begins_blocked(const struct point *from, const struct point *to);  /* only the first 256 of it */
/* 80074abc */ int32_t line_begins_blocked_too(const struct point *from, const struct point *to);  /* the same in greater steps */
/* 80073cf8 */ int32_t line_begins_with(const struct point *from, const struct point *to, uint8_t marks);  /* looks for these bits of a cell, not in the first one. Nobody calls it. */

/* Is there room for a step in that direction, as seen by somebody who looks towards `heading`? */
enum { STEP_AHEAD, STEP_BACK, STEP_LEFT, STEP_RIGHT };
/* 80074ec0 */ int32_t step_is_free(const struct point *place, int32_t direction, int32_t heading);  // direction: 0 to 3, heading: -4096 to 4096

DATA(800b4ace, int16_t g_show_lines)                    /* 0: else line_begins_blocked marks what it finds with sparks, */
DATA(800b4ad2, int16_t g_show_free_lines)               /* 1: and all that it goes through */
DATA(800b4ad4, int16_t g_line_ends_before)              /* 128: so near is near enough */

/* ---- minds ------------------------------------------------------------------------------------------------------------- */

enum { MOST_WAY_CELLS = 40 };

/* The steps to the eight cells around one, and what each counts. Those across a corner count so much that ways go straight. */
struct cell_step { int8_t column, zero, row; };
DATA(800abd10, struct cell_step g_cell_steps[16])       /* the last eight are the same again */
DATA(800abd48, uint8_t g_cell_step_costs[8])            /* 1 and 8 */

/* What the search notes of each cell it has come to, in the mind's memory */
struct way_node {
    uint16_t cost;                                      /* from the beginning */
    uint16_t cell;
    uint16_t distance;                                  /* to the goal, about */
    uint16_t steps;
    REF(struct way_node) from;
    REF(struct way_node) next;                          /* on the list of those to go on from, the best first, or of those that are done */
};
DATA(800b4ac8, uint16_t g_most_way_nodes)               /* that ever were needed */
DATA(800b4aca, uint16_t g_most_way_work)                /* eight for each cell that it went on from. At 1024 it gives up. */
DATA(800b4acc, uint16_t g_way_wait)                     /* 100: frames until somebody who found no way looks again */

/* 80072288 */ void mind_reset(struct mind *mind);
/* 80072e24 */ void mind_begin(struct character *character, int32_t x, int32_t z, uint8_t storey);  /* he is there now; clears the orders in character.enemy, though nobody has one yet */  // storey: 0 to 2
/* 80072f0c */ void mind_send(struct character *character, uint16_t column, uint16_t row, uint8_t storey);  /* he is to go to that cell. If it is blocked he only waits. */  // storey: 0 to 2
/* 800750a4 */ void mind_forget_way(struct character *character);
/* 8007505c */ int32_t mind_is_idle(const struct character *character);         /* he goes nowhere, and looks for no way */
/* 80074984 */ int32_t mind_has_arrived(const struct mind *mind, const struct point *place, const struct point *goal);  /* his way is over and he is near */
/* 80073470 */ void mind_next_spot(struct character *character, struct point *spot);  /* where he is to go now: the middle of the next cell, or he stays where he is while somebody else is there */

/* 800732ec */ void mind_go_on(struct mind *mind);      /* the next step of his way, or the search for one */
/* 80073174 */ void mind_step(struct mind *mind);
/* 800730dc */ void mind_step_to(struct mind *mind, int32_t column, int32_t row);  /* has to be next to his cell, else the way is forgotten */
/* 80074a10 */ int32_t mind_reaches_spot(struct mind *mind, const struct point *spot, const struct point *place);  /* he is near it, or goes away from it again */
/* 80074fb4 */ int32_t spot_is_taken(const struct character *character, const struct point *spot);  /* by somebody else who is alive */
/* 800727fc */ void way_search(struct mind *mind);      /* for a way to mind.goal, if he need not wait and is not there already */
/* 80072930 */ void way_search_process(struct mind *mind, uint16_t column, uint16_t row);
/* 8007241c */ int32_t cells_between(int32_t columns, int32_t rows);            /* a distance: the longer one and half of the other */
DATA(800b54a8, int32_t g_spot_distance_before)          /* nobody reads it */

/* Two that nobody calls */
/* 80073444 */ int32_t mind_goal_place(const struct character *character, struct point *place);  /* gives 1 */
/* 80073604 */ void mind_stay_on_storey(const struct character *character, const struct point *spot, struct point *result);  /* where he is, if his goal is on another storey, else `spot` */

#endif
