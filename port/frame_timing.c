/* What the makers of the game looked at: how long the parts of a frame take, lists of what there is, and where the player is.
 *
 * Everything is still measured. But the functions that wrote it out are empty, and nothing asks for the lists or for the place.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "frame_timing.h"

#include <stdio.h>

#include "flat_drawing.h"
#include "floor_plans.h"
#include "heap.h"
#include "objects.h"
#include "picture_buffers.h"
#include "process.h"
#include "text_fonts.h"

/* ---- times ------------------------------------------------------------------------------------------------------- */

enum { SECOND = 30, PAGES = 6 };                                /* a second in frames */

void timing_reset(void) {
    for (int i = 0; i < SECOND; i++) g_pictures_then[i] = g_pictures_drawn - (SECOND - 1) + i;
    g_pictures_then_next = 0;
    g_timing_page = 0;
    g_timing_has_page_1 = 0;
    memset(g_timing_unused_2, 0, sizeof g_timing_unused_2);
    g_processes_run = 0;
    g_timing_unused = 1;
}

/* From when it began to how long it has taken. An interrupt may set it while VSync looks at the clock, so that comes first. */
static void time_stop(int32_t *time) {
    int32_t now = VSync(1);
    *time = (now - *time) & 0x7FFF;
}

void timing_processes_begin(void) {
    g_processes_run = 1;
    g_time_of_processes = VSync(1);
}

void timing_processes_end(void) {
    g_processes_run = 0;
    time_stop(&g_time_of_processes);
}

void timing_animations_begin(void) { g_time_of_animations = VSync(1); }
void timing_animations_end(void) { time_stop(&g_time_of_animations); }
void timing_sounds_begin(void) { g_time_of_sounds = VSync(1); }
void timing_sounds_end(void) { time_stop(&g_time_of_sounds); }
void timing_drawing_begin(void) { g_time_of_drawing = VSync(1); }

void timing_drawing_end(void) {
    time_stop(&g_time_of_drawing);
    const struct picture *picture = AT(struct picture, g_picture);
    g_packets_made = (picture->next_packet - ADDRESS(picture->packets)) / PACKET_BYTES;
}

void timing_gpu_begin(void) { g_gpu_began = VSync(1); }

void timing_gpu_end(void) {
    int32_t now = VSync(1);
    g_time_of_gpu = (now - g_gpu_began) & 0x7FFF;
}

void timing_count_pictures(void) {
    int32_t *a_second_ago = &g_pictures_then[g_pictures_then_next];
    g_pictures_a_second = g_pictures_drawn - *a_second_ago;
    *a_second_ago = g_pictures_drawn;
    g_pictures_then_next++;
    if (g_pictures_then_next >= SECOND) g_pictures_then_next = 0;
}

void timing_page_next(void) {
    g_timing_page++;
    if (g_timing_page >= PAGES) g_timing_page = 0;
    if (g_timing_page == 1 && !g_timing_has_page_1) g_timing_page = 2;
}

void timing_show(void) {}

/* ---- lists ------------------------------------------------------------------------------------------------------- */

void processes_print(void) {
    for (ref at = g_processes; at; at = AT(struct process, at)->next) process_print(AT(struct process, at));
}

void objects_print(void) {
    for (ref at = g_objects; at; at = AT(struct object, at)->next) object_print(AT(struct object, at));
}

void object_print_with_parts(const struct object *object) {
    object_print(object);
    for (ref at = object->parts; at; at = AT(struct part, at)->next) part_print_with_parts(AT(struct part, at), 1);
}

void part_print_with_parts(const struct part *part, int32_t depth) {
    part_print(part, 8 - depth);
    for (ref at = part->parts; at; at = AT(struct part, at)->next) part_print_with_parts(AT(struct part, at), depth + 1);
}

static uint32_t block_size(const struct block_note *note) { return AT(uint32_t, note->block)[-1]; }

/* A line for all blocks of the same size that were asked for at the same place */
void blocks_print(void) {
    int32_t groups = 0;
    for (int32_t i = 0; i < MOST_BLOCKS; i++) {
        if (!g_blocks[i].block) continue;
        int known = 0;
        for (int32_t k = 0; k < groups; k++) {
            const struct block_note *first = &g_blocks[g_block_groups[k].first];
            if (block_size(first) != block_size(&g_blocks[i]) || first->asked_from != g_blocks[i].asked_from) continue;
            g_block_groups[k].count++;
            known = 1;
        }
        if (!known) g_block_groups[groups++] = (struct block_group){i, 1};
    }
    for (int32_t k = 0; k < groups; k++) block_group_print(g_block_groups[k].first, g_block_groups[k].count);
}

void process_print(const struct process *process) { (void)process; }
void object_print(const struct object *object) { (void)object; }
void part_print(const struct part *part, int32_t room) { (void)part, (void)room; }
void block_group_print(int32_t first, int32_t count) { (void)first, (void)count; }
void debug_empty_1(void) {}
void debug_empty_2(void) {}
void debug_empty_3(void) {}
void debug_empty_4(void) {}
void debug_empty_5(void) {}
void debug_empty_6(void) {}

/* ---- where the player is ----------------------------------------------------------------------------------------- */

void position_text_add(void) {
    struct object *object = object_new(128);
    if (!object) return;
    object->id = POSITION_TEXT_OBJECT;
    object->draw = object->draws_as = FUNCTION(position_text_draw);
    object_add(object);
}

void hexadecimal_text(char *text, int32_t number) {
    if (number < 0) sprintf(text, " -0x%02x", (unsigned)-number);
    else sprintf(text, " 0x%02x", (unsigned)number);
}

static void line_draw(int32_t y, const char *text) {
    g_text_x = g_text_left = 50;
    g_text_y = y;
    text_draw_fixed(text);
}

static void place_draw(int32_t y, int32_t scale, const struct point *place) {
    char line[96], numbers[3][24];
    hexadecimal_text(numbers[0], place->x >> scale);
    hexadecimal_text(numbers[1], place->y >> scale);
    hexadecimal_text(numbers[2], place->z >> scale);
    sprintf(line, "SCALE=%d POS %s, %s, %s", (int)scale, numbers[0], numbers[1], numbers[2]);
    line_draw(y, line);
}

/* As a number, in 256ths and 128ths of it, and on the level's plan */
void position_text_draw(struct object *object) {
    (void)object;
    const struct point *place = &AT(struct object, AT(struct character, g_player)->object)->place;
    char line[80];
    g_text_cell_width = g_text_cell_height = 8;
    g_text_letter_width = 9;
    g_text_line_height = 10;
    g_text_space_width = 4;
    g_text_red = g_text_green = g_text_blue = 255;
    g_text_texture = g_first_texture + 1;
    g_text_palette = g_first_palette + 1;

    sprintf(line, "MY POS %d, %d, %d\n", (int)place->x, (int)place->y, (int)place->z);
    line_draw(40, line);
    place_draw(50, 8, place);
    place_draw(60, 7, place);
    struct plan_cell cell;
    cell_of_place(place, &cell, storey_at(place));
    sprintf(line, "MAPX: %d MAPY: %d ", cell.column, cell.row);
    line_draw(70, line);
}
