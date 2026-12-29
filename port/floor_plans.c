/* Floor plans, and how enemies find their ways on them.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "floor_plans.h"

#include "bearings.h"
#include "disc_files.h"
#include "distances_and_directions.h"
#include "enemy_posts.h"
#include "heap.h"
#include "particles.h"
#include "process.h"

static struct floor_plan *plan_of(uint32_t storey) {
    return AT(struct floor_plan, g_floor_plans + storey * sizeof(struct floor_plan));
}

enum { NARROW = 128, WIDE = 256 };                      /* cells */
static int32_t cell_width(const struct floor_plan *plan) { return plan->shift == 7 ? NARROW : WIDE; }

static uint8_t *cell_at(const struct floor_plan *plan, uint32_t column, uint32_t row) {
    return AT(uint8_t, plan->cells + column + row * plan->columns);
}
static uint16_t cell_number(const struct floor_plan *plan, uint32_t column, uint32_t row) { return column + row * plan->columns; }

/* ---- the plans ----------------------------------------------------------------------------------------------------- */

void *block_drop(void *block) {
    if (block) heap_free(block);
    return NULL;
}
static ref dropped(ref block) { return ADDRESS(block_drop(AT(void, block))); }

void bytes_copy(uint8_t *to, const uint8_t *from, int32_t count) {
    for (int32_t i = 0; i < count; i++) to[i] = from[i];
}

/* Gives a block with the file, which is only needed for a moment. So it comes from the other end of the free memory. */
static uint8_t *plan_file_get(const char *name) {
    enum { SECTOR = 2048 };
    int32_t bytes = archive_file_bytes(name) + SECTOR;
    const void *in_memory = level_archive_find(name);
    if (in_memory) bytes = level_archive_file_bytes(name);
    g_from_the_top = 1;
    uint8_t *file = heap_allocate(bytes);
    g_from_the_top = 0;
    if (!file) return NULL;
    if (in_memory) {
        memcpy(file, in_memory, bytes);
        disc_rest();
    } else {
        archive_read_and_rest(name, file);
    }
    return file;
}

/* A file begins with how many plans there are. Each of them has its six numbers and then its cells. */
int32_t floor_plans_load(uint16_t area) {
    enum { NUMBERS = sizeof(struct floor_plan) - offsetof(struct floor_plan, columns) };
    const struct level *level = AT(struct level, AT(struct level_file, g_level)->level);
    if (!level->floor_plans) return 0;
    archive_open("sf.cdf");
    const char *name = AT(char, AT(struct floor_plan_file, level->floor_plans)[area].name);
    g_floor_plans_area = area;
    uint8_t *file = plan_file_get(name);
    if (!file) return 0;

    const uint8_t *at = file + sizeof g_floor_plan_count;
    memcpy(&g_floor_plan_count, file, sizeof g_floor_plan_count);
    g_floor_plans = ADDRESS(heap_allocate(g_floor_plan_count * (int32_t)sizeof(struct floor_plan)));
    struct floor_plan *plans = AT(struct floor_plan, g_floor_plans);
    int32_t any = 0;
    for (int32_t i = 0; plans && i < g_floor_plan_count; i++) {
        struct floor_plan *plan = &plans[i];
        memcpy(&plan->columns, at, NUMBERS);
        at += NUMBERS;
        const int32_t cells = plan->columns * plan->rows;
        if (!cells) continue;
        plan->cells = ADDRESS(heap_allocate(cells));
        if (plan->cells) {
            bytes_copy(AT(uint8_t, plan->cells), at, cells);
            any = 1;
        }
        at += cells;
    }
    block_drop(file);
    return any;
}

void floor_plans_free(void) {
    for (int32_t i = 0; i < g_floor_plan_count; i++) plan_of(i)->cells = dropped(plan_of(i)->cells);
    g_floor_plans = dropped(g_floor_plans);
    g_floor_plan_count = 0;
}

void floor_plans_exchange(uint16_t area) {
    floor_plans_free();
    floor_plans_load(area);
}

void floor_plans_nothing(void) {}

/* ---- places and cells ---------------------------------------------------------------------------------------------- */

int32_t storey_at(const struct point *place) {
    const int32_t y = place->y >> 8;
    switch (g_level_number) {
    case LEVEL_WAREHOUSE: case LEVEL_WAREHOUSE_BOSS: return y >= 3;
    case LEVEL_SEWERS: return y >= 3 ? 2 : y < -1;
    case LEVEL_SEWER_2: case LEVEL_OFFICE_2: case LEVEL_OFFICE_BOSS: case LEVEL_TUNNELS: return y < 0;
    case LEVEL_SEWER_3: return y >= -2;
    case LEVEL_OUTWORLD:                                /* Between the two it depends on where one is. */
        if (y < 2 || (y < 4 && place->z > 9000)) return 0;
        return y != 2 || place->z <= 1000 || place->z >= 3000;
    default: return 0;
    }
}

void cell_of_place(const struct point *place, struct plan_cell *cell, uint8_t storey) {
    const struct floor_plan *plan = plan_of(storey);
    uint16_t column = (place->z >> plan->shift) - plan->first_column, row = (place->x >> plan->shift) - plan->first_row;
    if (column >= plan->columns || row >= plan->rows) column = row = 0;
    cell->column = column;
    cell->row = row;
}

void place_of_cell(const struct plan_cell *cell, struct point *place, uint8_t storey) {
    const struct floor_plan *plan = plan_of(storey);
    place->x = (cell->row + plan->first_row) << plan->shift;
    place->z = (cell->column + plan->first_column) << plan->shift;
}

void place_of_cell_number(uint16_t cell, struct point *place, uint8_t storey) {
    const uint16_t columns = plan_of(storey)->columns;
    if (columns) place_of_cell(&(struct plan_cell){.column = cell % columns, .row = cell / columns}, place, storey);
}

void place_to_middle(struct point *place, uint16_t storey) {
    /* Cells of any other width than 64, 128 and 256 would get a whole one here, not half of it. There are none. */
    const uint16_t shift = plan_of(storey)->shift, half = shift >= 6 && shift <= 8 ? 1u << shift >> 1 : 2u << ((shift - 1) & 31);
    place->x += half;
    place->z += half;
}

int32_t cell_is_free(uint16_t storey, uint16_t column, uint16_t row) {
    return !(*cell_at(plan_of(storey), column, row) & CELL_BLOCKED);
}

int32_t place_is_blocked_on(const struct point *place, uint8_t storey) {
    struct plan_cell cell;                              /* Outside of the plan it is the first one, which is a wall. */
    cell_of_place(place, &cell, storey);
    return !cell_is_free(storey, cell.column, cell.row);
}

int32_t place_is_blocked(const struct point *place) { return place_is_blocked_on(place, storey_at(place)); }

void cell_opens(const struct point *place) {
    const uint8_t storey = storey_at(place);
    struct plan_cell cell;
    cell_of_place(place, &cell, storey);
    *cell_at(plan_of(storey), cell.column, cell.row) &= ~CELL_BLOCKED;
}

/* The cell that is so many columns and rows from another one, or NULL outside of the plan */
static uint8_t *cell_beside(const struct floor_plan *plan, const struct plan_cell *cell, const int8_t steps[2]) {
    const uint16_t column = cell->column + steps[0], row = cell->row + steps[1];
    return column < plan->columns && row < plan->rows ? cell_at(plan, column, row) : NULL;
}

static int is_door(const uint8_t *cell) { return (*cell & CELL_KIND) == CELL_DOOR; }

void door_opens(const struct point *place) {
    const uint8_t storey = storey_at(place);
    struct plan_cell middle;
    cell_of_place(place, &middle, storey);
    for (int i = 0; i < 5; i++) {
        uint8_t *cell = cell_beside(plan_of(storey), &middle, g_cells_of_door[i]);
        if (cell && is_door(cell)) *cell &= ~CELL_BLOCKED;
    }
}

/* Is there a door that is blocked, or, if that is what is asked for, one that is not? */
static int32_t door_is(const struct point *place, int blocked) {
    const uint8_t storey = storey_at(place);
    struct plan_cell middle;
    cell_of_place(place, &middle, storey);
    for (int i = 0; i < 5; i++) {
        const uint8_t *cell = cell_beside(plan_of(storey), &middle, g_cells_of_door[i]);
        if (!cell) return 0;
        if (is_door(cell) && !(*cell & CELL_BLOCKED) == !blocked) return 1;
    }
    return 0;
}

int32_t door_is_shut(const struct point *place) { return door_is(place, 1); }
int32_t door_is_open(const struct point *place) { return door_is(place, 0); }

int32_t place_has_room(const struct point *place) {
    const uint8_t storey = storey_at(place);
    struct plan_cell middle;
    cell_of_place(place, &middle, storey);
    for (int i = 0; i < 25; i++) {
        const uint8_t *cell = cell_beside(plan_of(storey), &middle, g_cells_of_throw[i]);
        if (!cell || *cell & CELL_BLOCKED) return 0;
    }
    return 1;
}

/* ---- lines --------------------------------------------------------------------------------------------------------- */

/* Somebody who goes along a line, on the plan of the storey where it begins */
struct walk {
    uint8_t storey;
    uint16_t first, last;                               /* the numbers of the cells at both ends */
    int32_t stride;
    struct point at, step;
    struct plan_cell cell;                              /* that at `at` */
};

/* 0 if there is nowhere to go: both ends are in the same cell. A stride is a quarter of a cell, or, for those who look `closely`,
 * an eighth of a narrow one. */
static int walk_begin(struct walk *walk, const struct point *from, const struct point *to, int closely) {
    *walk = (struct walk){.storey = storey_at(from), .at = *from};
    const struct floor_plan *plan = plan_of(walk->storey);
    struct plan_cell end;
    cell_of_place(from, &walk->cell, walk->storey);
    cell_of_place(to, &end, walk->storey);
    if (walk->cell.column == end.column && walk->cell.row == end.row) return 0;
    walk->first = cell_number(plan, walk->cell.column, walk->cell.row);
    walk->last = cell_number(plan, end.column, end.row);

    walk->stride = cell_width(plan) / (closely && cell_width(plan) == NARROW ? 8 : 4);
    const int32_t x = to->x - from->x, z = to->z - from->z, x_way = x < 0 ? -x : x, z_way = z < 0 ? -z : z;
    if (z_way >= x_way) {
        walk->step.x = x * walk->stride / z_way;
        walk->step.z = z < 0 ? -walk->stride : walk->stride;
    } else {
        walk->step.x = x < 0 ? -walk->stride : walk->stride;
        walk->step.z = z * walk->stride / x_way;
    }
    return 1;
}

static void walk_on(struct walk *walk) {
    walk->at.x += walk->step.x;
    walk->at.z += walk->step.z;
    cell_of_place(&walk->at, &walk->cell, walk->storey);
}

static int walk_is_blocked(const struct walk *walk) { return !cell_is_free(walk->storey, walk->cell.column, walk->cell.row); }

/* The end has been reached or passed, by the numbers of the cells. But who goes up by rows and back by columns, or the other way
 * round, is taken to be past it as soon as he comes into its row. So nobody looks at the rest of that row: a mistake. */
static int walk_is_over(const struct walk *walk) {
    const uint16_t now = cell_number(plan_of(walk->storey), walk->cell.column, walk->cell.row);
    return walk->first < walk->last ? now >= walk->last : now <= walk->last;
}

int32_t line_is_blocked(const struct point *from, const struct point *to) {
    struct walk walk;
    if (!walk_begin(&walk, from, to, 1)) return 0;
    const uint16_t near = cell_width(plan_of(walk.storey));
    for (;;) {
        walk_on(&walk);
        if (walk_is_blocked(&walk)) return 1;
        if (walk_is_over(&walk) || (uint16_t)distance_roughly(&walk.at, to) < near) return 0;
    }
}

enum { BEGINNING = 256 };                               /* so much of a line is looked at by the other two */

int32_t line_begins_blocked(const struct point *from, const struct point *to) {
    struct walk walk;
    if (!walk_begin(&walk, from, to, 1)) return 0;
    for (int32_t left = BEGINNING / walk.stride;; left--) {
        int is_blocked = 0, is_over = 1;
        if (left) {
            walk_on(&walk);
            is_blocked = walk_is_blocked(&walk);
            is_over = walk_is_over(&walk) || (uint16_t)distance_roughly(&walk.at, to) < g_line_ends_before;
        }
        if (g_show_lines && (is_blocked || g_show_free_lines)) flash_put(&walk.at, PARTICLE_FLASH);
        if (is_blocked || is_over) return is_blocked;
    }
}

int32_t line_begins_blocked_too(const struct point *from, const struct point *to) {
    struct walk walk;
    if (!walk_begin(&walk, from, to, 0)) return 0;
    for (int32_t left = BEGINNING / walk.stride; left; left--) {
        walk_on(&walk);
        if (walk_is_blocked(&walk)) return 1;
        if (walk_is_over(&walk)) return 0;
    }
    return 0;
}

int32_t step_is_free(const struct point *place, int32_t direction, int32_t heading) {
    enum { FAR = 512 };
    static const int16_t turned[] = {[STEP_AHEAD] = 0, [STEP_BACK] = 2048, [STEP_LEFT] = 3072, [STEP_RIGHT] = 1024};
    int32_t angle = heading + turned[direction];
    if (angle > 4096) angle -= 4096;
    else if (angle < 0) angle += 4096;
    const struct point to = {place->x + (rsin(angle) * FAR >> 12), place->y, place->z + (rcos(angle) * FAR >> 12)};
    return !line_begins_blocked_too(place, &to);
}

/* ---- minds --------------------------------------------------------------------------------------------------------- */

static struct mind *mind_of(const struct character *character) { return AT(struct mind, character->mind); }
static struct plan_cell *cell_of_mind(struct mind *mind) { return (struct plan_cell *)mind; }

/* The mark that he is there */
static void cell_take(const struct mind *mind) { *cell_at(plan_of(mind->storey), mind->column, mind->row) |= CELL_TAKEN; }
static void cell_leave(const struct mind *mind) { *cell_at(plan_of(mind->storey), mind->column, mind->row) &= ~CELL_TAKEN; }

static void way_forget(struct mind *mind) { mind->way_length = mind->spot_distance = 0; }

void mind_reset(struct mind *mind) {
    mind->column = mind->unused_2 = mind->row = 0;
    mind->lost_frames = 0;
    mind->direction = 0;
    mind->goal = NO_CELL;
    memset(mind->way, 0, sizeof mind->way);
    way_forget(mind);
    mind->way_at = 0;
    mind->way_goal = mind->wanted_goal = 0;
    mind->wanted_storey = mind->storey = 0;
    mind->process = 0;
    if (!mind->memory) fault(545);
}

void mind_begin(struct character *character, int32_t x, int32_t z, uint8_t storey) {
    struct mind *mind = mind_of(character);
    cell_of_place(&(struct point){x, 0, z}, cell_of_mind(mind), storey);
    mind->way_goal = mind->wanted_goal = cell_number(plan_of(storey), mind->column, mind->row);
    mind->direction = bios_rand() % 8;
    way_forget(mind);
    mind->goal = NO_CELL;
    mind->wanted_storey = mind->storey = storey;
    mind->lost_frames = 0;
    /* But he has none yet. The original writes all the same: to the first bytes of the console's memory. */
    struct enemy *enemy = AT(struct enemy, character->enemy);
    if (enemy) enemy->order = enemy->count = 0;
}

void mind_send(struct character *character, uint16_t column, uint16_t row, uint8_t storey) {
    if (!character) return;
    struct mind *mind = mind_of(character);
    struct plan_cell here;
    cell_of_place(&object_of(character)->place, &here, mind->storey);
    if (!cell_is_free(storey, column, row)) {
        mind->lost_frames = g_way_wait;
        return;
    }
    cell_leave(mind);
    mind->column = here.column;
    mind->row = here.row;
    cell_take(mind);
    mind->wanted_storey = storey;
    mind->wanted_goal = cell_number(plan_of(storey), column, row);
    mind->goal = storey == mind->storey ? mind->wanted_goal : cell_number(plan_of(mind->storey), mind->column, mind->row);
}

void mind_forget_way(struct character *character) {
    struct mind *mind = mind_of(character);
    if (!mind) return;
    mind->way_length = 0;
    mind->goal = NO_CELL;
    if (!mind->process) return;
    process_free(AT(struct process, mind->process));
    mind->process = 0;
}

int32_t mind_is_idle(const struct character *character) {
    const struct mind *mind = mind_of(character);
    return mind && !mind->way_length && mind->goal == NO_CELL && !mind->process;
}

int32_t mind_has_arrived(const struct mind *mind, const struct point *place, const struct point *goal) {
    const uint16_t distance = distance_roughly(place, goal);
    return !mind->way_length && distance < cell_width(plan_of(mind->storey)) * 3 / 2;
}

/* ---- his way ------------------------------------------------------------------------------------------------------- */

void mind_step_to(struct mind *mind, int32_t column, int32_t row) {
    int16_t direction = 0;
    while (direction < 8 && !(g_cell_steps[direction].column == column - mind->column &&
                              g_cell_steps[direction].row == row - mind->row)) direction++;
    if (direction == 8) {
        way_forget(mind);
        return;
    }
    mind->direction = direction;
    mind->column = column;
    mind->row = row;
}

void mind_step(struct mind *mind) {
    if (!mind->way_length) return;
    const struct floor_plan *plan = plan_of(mind->storey);
    const uint16_t next = mind->way[mind->way_at];
    cell_leave(mind);
    *cell_at(plan, mind->way_length == 1 ? mind->way[0] : next, 0) |= CELL_TAKEN;
    mind_step_to(mind, next % plan->columns, next / plan->columns);
    mind->way_at++;
    if (mind->way_at < mind->way_length) return;
    mind->way_length = 0;
    mind->goal = mind->wanted_goal;
}

void mind_go_on(struct mind *mind) {
    if (mind->process) return;
    if (mind->goal != NO_CELL) way_search(mind);
    if (mind->way_length) mind_step(mind);
    else cell_take(mind);
}

int32_t mind_reaches_spot(struct mind *mind, const struct point *spot, const struct point *place) {
    const uint16_t distance = distance_roughly(spot, place);
    g_spot_distance_before = mind->spot_distance;
    if (mind->spot_distance < distance) return 1;
    mind->spot_distance = distance;
    return distance < cell_width(plan_of(mind->storey)) * 3 / 4;
}

int32_t spot_is_taken(const struct character *character, const struct point *spot) {
    enum { NEAR = 1000 };                               /* squared */
    int32_t is_taken = 0;
    for (ref at = g_characters; at; at = AT(struct character, at)->next) {
        const struct character *other = AT(struct character, at);
        const struct enemy *enemy = AT(struct enemy, other->enemy);             /* NULL for the player */
        if (!enemy || !enemy->character || other == character || other->health <= 0) continue;
        const struct point *place = &object_of(other)->place;
        if ((int32_t)flat_distance_squared(spot->x, spot->z, place->x, place->z) < NEAR) is_taken = 1;
    }
    return is_taken;
}

/* The middle of the cell he is in or steps into */
static void middle_of_cell(struct mind *mind, struct point *middle) {
    place_of_cell(cell_of_mind(mind), middle, mind->storey);
    place_to_middle(middle, mind->storey);
}

void mind_next_spot(struct character *character, struct point *spot) {
    if (!character) return;
    struct mind *mind = mind_of(character);
    const struct point *place = &object_of(character)->place;
    if (mind->lost_frames) mind->lost_frames--;
    if (mind->way_length) {
        struct point middle = {0, place->y, 0};
        middle_of_cell(mind, &middle);
        if (spot_is_taken(character, &middle)) {
            *spot = *place;
            return;
        }
        if (!mind_reaches_spot(mind, &middle, place)) {
            *spot = middle;
            return;
        }
        character->tries = 1;
    }
    mind_go_on(mind);
    middle_of_cell(mind, spot);
    spot->y = place->y;
    mind->spot_distance = distance_roughly(place, spot) + 32;
}

int32_t mind_goal_place(const struct character *character, struct point *place) {
    *place = character->goal;
    return 1;
}

void mind_stay_on_storey(const struct character *character, const struct point *spot, struct point *result) {
    const struct mind *mind = mind_of(character);
    *result = mind->storey == mind->wanted_storey ? *spot : object_of(character)->place;
}

/* ---- the search for a way ------------------------------------------------------------------------------------------ */

void way_search(struct mind *mind) {
    enum { STACK = 500 };
    const struct floor_plan *plan = plan_of(mind->storey);
    if (!plan->columns || mind->lost_frames) return;
    const uint16_t column = mind->goal % plan->columns, row = mind->goal / plan->columns;
    if (mind->way_length) way_forget(mind);
    mind->goal = NO_CELL;
    if (mind->storey == mind->wanted_storey && column == mind->column && row == mind->row) {
        mind->way_goal = mind->wanted_goal = cell_number(plan, mind->column, mind->row);
    } else if (!mind->process) {
        struct process *process = process_start_with(WAY_SEARCH_PROCESS, FUNCTION(way_search_process), STACK, ADDRESS(mind),
                                                     column, row, 0);
        mind->process = ADDRESS(process);
    }
}

int32_t cells_between(int32_t columns, int32_t rows) {
    const uint16_t a = columns < 0 ? -columns : columns, b = rows < 0 ? -rows : rows;
    return (uint16_t)(a > b ? a + b / 2 : b + a / 2);
}

struct search {
    struct mind *mind;
    uint16_t columns;                                   /* of the plan */
    uint16_t goal_column, goal_row;
    REF(struct way_node) open;                          /* the cells to go on from, the most promising first */
    REF(struct way_node) done;                          /* those that it has gone on from, the last one first */
    uint16_t node_count;
};

static struct way_node *node_at(REF(struct way_node) node) { return AT(struct way_node, node); }

/* How long a way through this cell would be: the less, the better */
static int32_t way_through(const struct way_node *node) { return node->cost + node->distance; }

static void open_node(struct search *search, struct way_node *node) {
    REF(struct way_node) *at = &search->open;
    while (*at && way_through(node_at(*at)) < way_through(node)) at = &node_at(*at)->next;
    node->next = *at;
    *at = ADDRESS(node);
}

/* A cell that has a node already needs no new one, which is given back. But if the new way to it is shorter, the old node gets
 * that, and has to be opened again. Gives the node to open, or NULL. */
static struct way_node *node_to_open(struct search *search, struct way_node *node) {
    struct way_node *before = NULL;
    int is_known = 0;
    for (ref at = search->open; at; at = node_at(at)->next) {
        struct way_node *other = node_at(at);
        if (other->cell == node->cell) {
            search->node_count--;
            if (node->cost < other->cost) {
                other->from = node->from;
                other->cost = node->cost;
                other->steps = node->steps;
                if (before) before->next = other->next;
                else search->open = 0;                  /* a mistake: all others are lost if it is the first */
                return other;
            }
            is_known = 1;
        }
        before = other;
    }
    if (is_known) return NULL;
    for (ref at = search->done; at; at = node_at(at)->next) {
        if (node_at(at)->cell != node->cell) continue;
        search->node_count--;
        return NULL;
    }
    return node;
}

static void go_on_from(struct search *search, struct way_node *from) {
    enum { MOST_NODES = 16384 };                        /* There is room for 1024, but it gives up before that. */
    const uint16_t column = from->cell % search->columns, row = from->cell / search->columns;
    for (int i = 0; i < 8; i++) {
        const uint16_t next_column = column + g_cell_steps[i].column, next_row = row + g_cell_steps[i].row;
        const uint16_t cell = next_column + next_row * search->columns;
        if (*cell_at(plan_of(search->mind->storey), cell, 0) & (CELL_BLOCKED | CELL_TAKEN)) continue;

        struct way_node *node = AT(struct way_node, search->mind->memory) + search->node_count;
        node->cost = from->cost + g_cell_step_costs[i];
        node->from = ADDRESS(from);
        node->cell = cell;
        node->steps = from->steps + 1;
        node->distance = cells_between(next_column - search->goal_column, next_row - search->goal_row);
        if (++search->node_count >= MOST_NODES) fault(43);
        node = node_to_open(search, node);
        if (node) open_node(search, node);
    }
}

static void search_ends(struct mind *mind) {
    mind->process = 0;
    process_end();
}

/* It has taken too long. Perhaps he was to go as far as it got. But that is noted backwards, not from the beginning on, and a way
 * without a length is none. */
static void search_gives_up(struct mind *mind, const struct way_node *node) {
    const uint16_t steps = node ? node->steps : 0;
    mind->lost_frames = g_way_wait;
    for (uint16_t i = 8; node; node = node_at(node->from), i++) {
        if (i >= MOST_WAY_CELLS || i >= steps) continue;
        mind->way[i] = node->cell;
        mind->way_at = i;
    }
    search_ends(mind);
}

/* The way leads back from the node of the goal. Of a longer one than there is room for only the beginning is there. */
static void way_found(const struct search *search, const struct way_node *node, uint16_t work) {
    struct mind *mind = search->mind;
    const uint16_t length = node->steps + 1;
    for (uint16_t i = node->steps; node; node = node_at(node->from), i--)
        if (i < MOST_WAY_CELLS) mind->way[i] = node->cell;
    if (search->node_count > g_most_way_nodes) g_most_way_nodes = search->node_count;
    if (work > g_most_way_work) g_most_way_work = work;
    if (length) {
        mind->way_length = length;
        mind->spot_distance = 0;
        mind->way_at = 1;
        mind->way_goal = search->goal_column + search->goal_row * search->columns;
    }
    search_ends(mind);
}

void way_search_process(struct mind *mind, uint16_t column, uint16_t row) {
    enum { MOST_WORK = 1024 };
    const uint16_t columns = plan_of(mind->storey)->columns, goal = column + row * columns;
    struct way_node *first = AT(struct way_node, mind->memory);
    struct search search = {.mind = mind, .columns = columns, .goal_column = column, .goal_row = row, .open = ADDRESS(first),
                            .node_count = 1};
    first->from = 0;
    first->cost = first->steps = 0;
    first->cell = mind->column + mind->row * columns;
    first->distance = cells_between(mind->column - column, mind->row - row);
    first->next = 0;

    for (uint16_t work = 0;; work += 8) {
        if (!search.open) {                             /* There is no way. */
            mind->way_at = 0;
            mind->lost_frames = g_way_wait;
            search_ends(mind);
        }
        if (work >= MOST_WORK) search_gives_up(mind, node_at(search.done));
        struct way_node *node = node_at(search.open);
        search.open = node->next;
        node->next = search.done;
        search.done = ADDRESS(node);
        if (node->cell == goal) way_found(&search, node, work + 8);
        go_on_from(&search, node);
        process_sleep(1);
    }
}
