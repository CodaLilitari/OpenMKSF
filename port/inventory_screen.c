/* How the inventory looks, and the display over the game: health, energy and lives.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "inventory_screen.h"

#include <stdio.h>

#include "controllers.h"
#include "draw_meshes.h"
#include "experience.h"
#include "flat_drawing.h"
#include "game_loop.h"
#include "gte_matrices.h"
#include "items_taken_and_used.h"
#include "objects.h"
#include "packets.h"
#include "pause_menus.h"
#include "process.h"
#include "screen_drawing.h"
#include "screen_messages.h"
#include "text_fonts.h"
#include "texture_files.h"

enum { SCREEN_WIDTH = 514, SCREEN_HEIGHT = 240 };       /* as far as anything is drawn */
enum { DIM = 64, BRIGHT = 128 };                        /* letters: those that are chosen are bright */

/* ---- helpers ----------------------------------------------------------------------------------------------------- */

static void text_at(int32_t x, int32_t y) {
    g_text_x = g_text_left = x;
    g_text_y = y;
}

static void text_color(uint8_t red, uint8_t green, uint8_t blue) {
    g_text_red = red;
    g_text_green = green;
    g_text_blue = blue;
}

static void text_gray(uint8_t brightness) { text_color(brightness, brightness, brightness); }

/* Which buttons do what: at the foot of each page. These letters are signs for the buttons (text_fonts.h). */
#define SIGN_CROSS "\001"
#define SIGN_TRIANGLE "\004"
#define SIGN_SELECT "\t"

static void write_help(int32_t x, int32_t y, const char *help) {
    text_gray(BRIGHT);
    g_text_flags &= ~TEXT_TRANSLUCENT;
    text_at(x, y);
    text_draw_small(help);
}

/* x and y move on to the far corner of the texture. */
static void draw(int32_t texture, int32_t palette, int32_t *x, int32_t *y, uint8_t brightness, int32_t depth) {
    flat_texture_draw(ADDRESS(packet_new()), texture, palette, x, y, brightness, brightness, brightness, order_entry(depth));
}

/* The green shade behind what is written */
static void shade(int32_t x, int32_t y, int32_t width, int32_t height) {
    flat_tile_draw_translucent(&x, &y, width, height, 0, 48, 0, 300);
}

/* From which set the textures come */
struct texture_set { uint16_t first_texture, first_palette; };

static struct texture_set use_textures(uint16_t first_texture, uint16_t first_palette) {
    const struct texture_set before = {g_first_texture, g_first_palette};
    g_first_texture = first_texture;
    g_first_palette = first_palette;
    return before;
}

static struct texture_set use_textures_of_inventory(void) {
    return use_textures(g_inventory_first_texture, g_inventory_first_palette);
}

static void use_textures_again(struct texture_set before) { use_textures(before.first_texture, before.first_palette); }

void inventory_find_textures(void) {
    texture_find("invparts", (int16_t *)&g_first_texture, (int16_t *)&g_first_palette);
    texture_find("newinv", (int16_t *)&g_inventory_first_texture, (int16_t *)&g_inventory_first_palette);
}

/* ---- the objects that draw all this ------------------------------------------------------------------------------ */

static struct object *display_new(ref draw_function, int32_t number_of_fault) {
    struct object *object = object_new(sizeof(struct backdrop));
    if (!object) {
        fault(number_of_fault);
        return NULL;
    }
    struct backdrop *display = (struct backdrop *)object;
    object->draw = object->draws_as = draw_function;
    display->texture = display->palette = display->depth = 0;
    display->x = display->y = 0;
    for (int i = 0; i < 3; i++) display->color[i] = 0;
    return object;
}

struct object *inventory_object_new(void) { return display_new(FUNCTION(inventory_draw), 27); }

void inventory_object_add(void) {
    struct object *object = inventory_object_new();
    if (!object) return;
    object->id = STATUS_OBJECT;
    object_add(object);
}

void status_object_add(void) {
    struct object *object = display_new(FUNCTION(status_draw), 28);
    if (!object) return;
    struct backdrop *display = (struct backdrop *)object;
    display->health = display->shown_health = the_player()->health;
    object->id = STATUS_OBJECT;
    object_add(object);
}

void status_begin(void) {
    g_status_zero = 0;
    inventory_find_textures();
    status_object_add();
}

/* ---- the menu as a whole ----------------------------------------------------------------------------------------- */

void inventory_draw(struct object *object) {
    (void)object;
    SetGeomScreen(g_inventory_eye >> 2);
    text_style_reset();
    if (the_player()->weapon != WEAPON_NONE) inventory_draw_weapon();
    if (g_inventory_page == PAGE_ITEMS || g_inventory_state == INVENTORY_ITEMS) inventory_draw_chosen_item();
    inventory_draw_items_sign();
    inventory_draw_kombos_sign();
    inventory_draw_messages_sign();
    inventory_draw_kombos_page();
    inventory_draw_items_page();
    inventory_draw_messages_page();
    inventory_draw_backdrop();
    SetGeomOffset(256, 120);                            /* as the game has it */
    SetGeomScreen(106);
}

enum { PATTERN_HEIGHT = 64 };

/* A pattern of two textures side by side. Every other row begins half a pattern farther left. */
void inventory_draw_pattern(uint8_t brightness) {
    enum { WIDTH = 74, RIGHT = 585, FARTHEST = 4095 };
    const struct texture_set before = use_textures_of_inventory();
    int odd = 0;
    for (int32_t top = g_backdrop_y - PATTERN_HEIGHT; top < SCREEN_HEIGHT; top += PATTERN_HEIGHT, odd = !odd)
        for (int32_t left = odd ? 0 : -WIDTH / 2; left < RIGHT; left += WIDTH) {
            int32_t x = left, y = top;
            draw(INVENTORY_BACKDROP_LEFT, 0, &x, &y, brightness, FARTHEST);
            y = top;
            draw(INVENTORY_BACKDROP_RIGHT, 0, &x, &y, brightness, FARTHEST);
        }
    use_textures_again(before);
}

/* The pattern moves down. */
void inventory_draw_backdrop(void) {
    const struct texture_set before = use_textures_of_inventory();
    inventory_draw_pattern(16);
    inventory_draw_glow();
    g_backdrop_y++;
    if (g_backdrop_y > 0) g_backdrop_y -= 2 * PATTERN_HEIGHT;
    use_textures_again(before);
}

/* 64 in the middle of the screen, less all around */
static uint8_t glow_at(int32_t x, int32_t y) {
    int32_t across = x - 256, down = 2 * (y - 112), brightness = 64 - (SquareRoot0(across * across + down * down) >> 2);
    return brightness < 0 ? 0 : brightness;
}

void inventory_draw_glow(void) {
    enum { SIZE_OF_TILE = 32, WIDTH = 512 };
    for (int32_t y = 0; y < SCREEN_HEIGHT; y += SIZE_OF_TILE)
        for (int32_t x = 0; x < WIDTH; x += SIZE_OF_TILE) {
            int32_t right = x + SIZE_OF_TILE, bottom = y + SIZE_OF_TILE;
            uint8_t top_left = glow_at(x, y), top_right = glow_at(right - 1, y);
            uint8_t bottom_left = glow_at(x, bottom - 1), bottom_right = glow_at(right - 1, bottom - 1);
            struct poly_g4 *packet = packet_new();
            PACKET_BEGIN(packet, POLY_G4 | TRANSLUCENT);
            PACKET_RECTANGLE(packet, x, y, right, bottom);
            packet->r0 = packet->g0 = top_left / 2, packet->b0 = top_left;
            packet->r1 = packet->g1 = top_right / 2, packet->b1 = top_right;
            packet->r2 = packet->g2 = bottom_left / 2, packet->b2 = bottom_left;
            packet->r3 = packet->g3 = bottom_right / 2, packet->b3 = bottom_right;
            packet_hang(packet, order_entry(4094));
        }
}

/* ---- the signs, and the pipes to the pages ----------------------------------------------------------------------- */

enum { SIGN_PALETTE = 1, SIGN_BRIGHTNESS = 112, SIGN_DEPTH = 256, PIPE_DEPTH = 257 };

static void draw_sign_piece(int32_t texture, int32_t *x, int32_t *y) {
    draw(texture, SIGN_PALETTE, x, y, SIGN_BRIGHTNESS, SIGN_DEPTH);
}

/* A sign is made of its left end, which may stand higher, eleven pieces and its right end. x and y move on to its far corner. */
static void draw_sign(int32_t left_end, int32_t right_end, int32_t *x, int32_t *y, int32_t left_end_higher) {
    int32_t top = *y;
    *y = top - left_end_higher;
    draw_sign_piece(left_end, x, y);
    for (int i = 0; i < 11; i++) {
        *y = top;
        draw_sign_piece(INVENTORY_SIGN_MIDDLE, x, y);
    }
    *y = top;
    draw_sign_piece(right_end, x, y);
}

static void draw_pipe_across(int32_t x, int32_t y, int32_t end) {
    for (int32_t left = x; left < end && left < SCREEN_WIDTH; left += flat_texture_width(INVENTORY_PIPE_ACROSS)) {
        int32_t top = y;
        draw(INVENTORY_PIPE_ACROSS, SIGN_PALETTE, &x, &top, SIGN_BRIGHTNESS, PIPE_DEPTH);
    }
}

static void draw_pipe_upright(int32_t x, int32_t y, int32_t end) {
    for (int32_t top = y; top < end && top < SCREEN_HEIGHT; top += flat_texture_height(INVENTORY_PIPE_UPRIGHT)) {
        int32_t left = x;
        draw(INVENTORY_PIPE_UPRIGHT, SIGN_PALETTE, &left, &y, SIGN_BRIGHTNESS, PIPE_DEPTH);
    }
}

static void write_sign(int32_t page, int32_t x, int32_t y, const char *text) {
    text_gray(g_inventory_page == page ? BRIGHT : DIM);
    text_at(x, y);
    text_draw_thin(text);
}

void inventory_draw_items_sign(void) {
    g_items_sign_x = g_inventory_x + 12;
    g_items_sign_y = g_inventory_y + 36;
    const struct texture_set before = use_textures_of_inventory();
    shade(g_items_sign_x + 28, g_items_sign_y + 4, 400, 40);
    int32_t x = g_items_sign_x + 14, y = g_items_sign_y;
    draw_pipe_upright(x, y - 54, y);
    draw_sign(INVENTORY_ITEMS_LEFT, INVENTORY_ITEMS_RIGHT, &x, &y, 16);
    write_sign(PAGE_ITEMS, g_items_sign_x + 112, g_items_sign_y + 18, "items / weapons");
    use_textures_again(before);
}

void inventory_draw_kombos_sign(void) {
    g_kombos_sign_x = g_inventory_x + 12;
    g_kombos_sign_y = g_inventory_y + 96;
    const struct texture_set before = use_textures_of_inventory();
    int32_t x = g_kombos_sign_x, y = g_kombos_sign_y;
    /* The original also wants something to be below 10 here that nobody has set. In the game it always is. */
    draw_pipe_across(x - 64, y + 20, x);
    shade(x + 28, y + 4, 400, 40);
    draw_sign(INVENTORY_KOMBOS_LEFT, INVENTORY_KOMBOS_RIGHT, &x, &y, 0);
    draw_pipe_across(x, g_kombos_sign_y + 20, SCREEN_WIDTH);
    write_sign(PAGE_KOMBOS, g_kombos_sign_x + 64, g_kombos_sign_y + 18, "kombos / experience");
    text_gray(BRIGHT);
    text_at(g_kombos_sign_x + 100, g_kombos_sign_y + 120);
    text_draw_small(SIGN_CROSS " - MENU    " SIGN_SELECT " button - EXIT");
    use_textures_again(before);
    if (g_kombos_sign_x > 532) g_kombos_sign_x = -532;  /* Nobody sees that: it is set anew for each picture. */
}

void inventory_draw_messages_sign(void) {
    g_messages_sign_x = g_inventory_x + 12;
    g_messages_sign_y = g_inventory_y + 160;
    const struct texture_set before = use_textures_of_inventory();
    shade(g_messages_sign_x + 28, g_messages_sign_y + 4, 400, 40);
    int32_t x = g_messages_sign_x + 14, y = g_messages_sign_y;
    draw_sign(INVENTORY_MESSAGES_LEFT, INVENTORY_MESSAGES_RIGHT, &x, &y, 0);
    draw_pipe_upright(x - 16, y, g_inventory_y + 256);
    write_sign(PAGE_MESSAGES, g_messages_sign_x + 144, g_messages_sign_y + 18, "messages");
    use_textures_again(before);
}

/* ---- the pages --------------------------------------------------------------------------------------------------- */

static void draw_layout(const struct texture_layout *layout, int32_t x, int32_t y) {
    const struct texture_set before = use_textures_of_inventory();
    texture_layout_draw(layout, g_first_texture, g_first_palette, x, y);
    use_textures_again(before);
}

CHECK_WITH(inventory_draw_items_page, "g_inventory_state=0", "g_told_text=&g_no_items", "g_told_text_top=&g_no_items")
void inventory_draw_items_page(void) {
    inventory_write_items();
    draw_layout(&g_items_page, g_inventory_x - 16, g_inventory_y - 240);
    shade(g_inventory_x + 32, g_inventory_y - 204, 192, 108);
    shade(g_inventory_x + 252, g_inventory_y - 204, 192, 108);
    shade(g_inventory_x + 32, g_inventory_y - 76, 400, 40);
}

void inventory_draw_kombos_page(void) {
    inventory_write_kombos();
    draw_layout(&g_kombos_page, g_inventory_x - 512, g_inventory_y);
    shade(g_inventory_x - 464, g_inventory_y + 36, 400, 108);
    shade(g_inventory_x - 464, g_inventory_y + 164, 400, 40);
}

void inventory_draw_messages_page(void) {
    inventory_write_messages();
    draw_layout(&g_messages_page, g_inventory_x - 16, g_inventory_y + 240);
    shade(g_inventory_x + 32, g_inventory_y + 284, 190, 70);
    shade(g_inventory_x + 261, g_inventory_y + 284, 180, 70);
    shade(g_inventory_x + 32, g_inventory_y + 368, 400, 76);
}

void inventory_draw_arrow(int32_t down, int32_t x, int32_t y) {
    const struct texture_set before = use_textures_of_inventory();
    draw(down ? INVENTORY_ARROW_DOWN : INVENTORY_ARROW_UP, 3, &x, &y, 128, 12);
    use_textures_again(before);
}

/* ---- the page of items ------------------------------------------------------------------------------------------- */

/* A model in the menu: `far` away, with its middle at x, y */
static void set_place(const struct item_kind *kind) {
    SetGeomOffset(kind->x + g_inventory_x, kind->y + g_inventory_y - 240);
}

static void look_from(uint16_t far) {
    matrix_stretch(6554, far, 4096, far, &g_inventory_matrix);
    gte_load_matrix(&g_inventory_matrix);
}

enum { MODEL_DEPTH = 64, MODEL_ENTRIES = 512 };

void inventory_draw_weapon(void) {
    const struct character *player = the_player();
    const struct item_kind *weapon = &g_item_kinds[ITEM_MACHINE_GUN + player->weapon - WEAPON_MACHINE_GUN];
    set_place(weapon);
    const struct short_vector straight = {0, 0, 0, 0};
    RotMatrix(&straight, &g_inventory_matrix);
    look_from(weapon->far_in_hand >> 2);
    model_draw(weapon->model, order_entry(MODEL_DEPTH), MODEL_ENTRIES);

    int kind = g_weapon_kinds[player->weapon].ammunition;
    if (kind == -1) return;
    g_text_cell_width = g_text_cell_height = 11;
    g_text_letter_width = 13;
    g_text_line_height = 10;
    g_text_space_width = 4;
    g_text_texture = g_first_texture;
    g_text_palette = g_first_palette;
    text_color(0, 128, 0);
    text_at(g_inventory_x + 458, g_inventory_y - 222);
    char count[16];
    sprintf(count, "%03d", g_ammunition[kind]);
    text_draw_mk(g_ammunition[kind] == -1 ? "999" : count);
    const struct item_kind *ammunition = &g_item_kinds[ITEM_9MM_CLIP + kind];
    set_place(ammunition);
    look_from(ammunition->far_in_hand);
    model_draw(ammunition->model, order_entry(MODEL_DEPTH), MODEL_ENTRIES);
}

/* It turns. What is done before the first look_from has no effect but for the GTE, if there is nothing to be shown. */
void inventory_draw_chosen_item(void) {
    enum { NEAREST = 160 };
    SetGeomOffset(g_inventory_x + 350, g_inventory_y - 150);
    g_shown_item_roll += 16;
    const struct short_vector rolled = {0, 0, g_shown_item_roll, 0};
    RotMatrix(&rolled, &g_inventory_matrix);
    look_from(12000);
    if (g_carried_count == 0) return;
    const struct item_kind *kind = &g_item_kinds[g_carried[g_chosen_item].item];
    g_shown_item_angles.y -= 32;
    g_inventory_matrix.t[2] -= 48;                      /* It comes nearer. */
    if (g_inventory_matrix.t[2] < NEAREST) g_inventory_matrix.t[2] = NEAREST;
    RotMatrix(&g_shown_item_angles, &g_inventory_matrix);
    look_from(kind->far);
    model_draw_by_depth(kind->model, order_entry(MODEL_DEPTH), MODEL_ENTRIES);
}

/* A list with arrows if there is more of it above and below */
static void draw_arrows(int32_t x, int32_t up_y, int32_t down_y, int more_above, int more_below) {
    if (more_above) inventory_draw_arrow(0, x, up_y);
    if (more_below) inventory_draw_arrow(1, x, down_y);
}

static void write_carried(void) {
    if (g_carried_count <= 0) return;
    int32_t y = g_inventory_y - 192;
    for (int32_t i = g_first_shown_item; i < g_carried_count && i < g_first_shown_item + LINES_OF_ITEMS; i++, y += 10) {
        text_gray(i == g_chosen_item ? BRIGHT : DIM);
        text_at(g_inventory_x + 41, y);
        text_draw_small(AT(const char, g_item_kinds[g_carried[i].item].name));
    }
    draw_arrows(g_inventory_x + 206, g_inventory_y - 197, g_inventory_y - 105, g_first_shown_item > 0,
                g_carried_count - g_first_shown_item > LINES_OF_ITEMS);
    int32_t amount = carried_item_amount(g_chosen_item);
    text_color(64, 255, 64);
    text_at(g_inventory_x + 300, g_inventory_y - 110);
    if (amount != -1) sprintf(g_text_line, "COUNT - %d", amount);
    text_draw_small(amount != -1 ? g_text_line : "COUNT - 1");
}

CHECK_WITH(inventory_write_items, "g_inventory_state=0", "g_told_text=&g_no_items", "g_told_text_top=&g_no_items",
           "g_carried_count=12", "g_carried[0].item=13", "g_chosen_item=0")
void inventory_write_items(void) {
    if (g_inventory_state == INVENTORY_ITEMS) told_text_draw(g_inventory_x + 64, g_inventory_y - 70);
    if (g_inventory_state == INVENTORY_ITEMS || g_inventory_page == PAGE_ITEMS) write_carried();
    write_help(g_inventory_x + 84, g_inventory_y - 24,
               SIGN_CROSS " - USE     " SIGN_SELECT " button - EXIT     " SIGN_TRIANGLE " - BACK");
}

/* ---- the page of kombos ------------------------------------------------------------------------------------------ */

#define HELP_WITHOUT_USE SIGN_SELECT " button - EXIT     " SIGN_TRIANGLE " - BACK"

/* What the player has got to, line by line */
static void write_experience(const struct experience_level *level, int32_t x, int32_t y) {
    text_gray(BRIGHT);
    text_at(x, y);
    sprintf(g_text_line, "Level %d", g_experience_level + 1);
    text_draw_small(g_text_line);
    text_at(x, y + 10);
    sprintf(g_text_line, "Max Health %d", level->health);
    text_draw_small(g_text_line);
    text_at(x, y + 20);
    sprintf(g_text_line, "Kombo Level %d", level->last_kombo + 1);
    text_draw_small(g_text_line);
    text_at(x, y + 40);
    text_draw_small("Experience");
    text_at(x, y + 50);
    sprintf(g_text_line, "%d", (int32_t)g_experience);
    text_draw_small(g_text_line);
    text_at(x, y + 60);
    text_draw_small("Next Level");
    text_at(x, y + 70);
    if (g_experience_level != LAST_EXPERIENCE_LEVEL) {
        sprintf(g_text_line, "%d", level->next);
        text_draw_small(g_text_line);
    } else {
        text_draw_small("NONE");
    }
}

/* The sign for a button of a kombo, as the player has set them; `before` if it is none of the four. */
static int16_t letter_for_press(int16_t press, int16_t before) {
    switch (press) {
    case BUTTON_CROSS: return letter_for_button(g_button_low_punch);
    case BUTTON_SQUARE: return letter_for_button(g_button_high_punch);
    case BUTTON_CIRCLE: return letter_for_button(g_button_low_kick);
    case BUTTON_TRIANGLE: return letter_for_button(g_button_high_kick);
    default: return before;
    }
}

static void write_presses(const struct kombo *kombo, int32_t x, int32_t y) {
    int16_t letter = 0;
    for (const int16_t *press = kombo->presses; *press; press++, x += 25) {
        text_at(x, y);
        letter = letter_for_press(*press, letter);
        text_draw_red((const char[]){letter, 0});
    }
}

void inventory_write_kombos_at(int32_t x, int32_t y) {
    const struct experience_level *level = &g_experience_levels[g_experience_level];
    write_experience(level, x + 270, y + 50);
    text_at(x + 63, y + 50);
    if (level->last_kombo < 0) {
        text_draw_small("No Known Kombos");
        return;
    }
    draw_arrows(x + 220, y + 43, y + 135, g_first_shown_kombo > 0, level->last_kombo - g_first_shown_kombo >= LINES_OF_KOMBOS);
    int32_t line = 0;
    for (int32_t i = g_first_shown_kombo; i <= level->last_kombo && line < LINES_OF_KOMBOS; i++, line++) {
        text_at(x + 63, y + 50 + 10 * line);
        text_gray(i == g_chosen_kombo ? BRIGHT : DIM);
        text_draw_small(AT(const char, g_kombos[i].name));
    }
    text_gray(BRIGHT);
    write_presses(&g_kombos[g_chosen_kombo], x + 67, y + 182);
    text_style_reset();
}

void inventory_write_kombos(void) {
    if (g_inventory_state != INVENTORY_KOMBOS && g_inventory_page != PAGE_KOMBOS) return;
    inventory_write_kombos_at(g_inventory_x - 512, g_inventory_y);
    write_help(g_inventory_x - 384, g_inventory_y + 216, HELP_WITHOUT_USE);
}

/* ---- the page of messages ---------------------------------------------------------------------------------------- */

enum { LINES_OF_TEXT = 5 };                             /* so many of a message are shown at a time */

/* One more letter in each picture. When five lines are full, Cross goes on to the next ones. */
static void show_more_of_message(void) {
    if (!g_message_shown_to) return;                    /* None has been opened since the program began. */
    if (*AT(const char, g_message_shown_to) && g_message_lines < LINES_OF_TEXT) g_message_shown_to++;
    if (*AT(const char, g_message_shown_to) != '\n') return;
    if (g_message_lines < 100) g_message_lines++;
    if (g_message_lines < LINES_OF_TEXT) return;
    text_at(g_inventory_x + 403, g_inventory_y + 428);
    text_draw_small(SIGN_CROSS);
    if (g_buttons & BUTTON_CROSS) {
        g_message_lines = 0;
        g_message_shown_to++;
        g_message_shown_from = g_message_shown_to;
    }
}

static char letter_for_shoulder_button(uint32_t button) {
    switch (button) {
    case BUTTON_L1: return LETTER_L1;
    case BUTTON_L2: return LETTER_L2;
    case BUTTON_R1: return LETTER_R1;
    default: return LETTER_R2;
    }
}

/* In a message, 1 to 6 stand for what a button does, and are replaced by the sign of the button that does it. */
static char letter_in_message(char letter) {
    switch (letter) {
    case 1: return letter_for_button(g_button_low_punch);
    case 2: return letter_for_button(g_button_high_punch);
    case 3: return letter_for_button(g_button_low_kick);
    case 4: return letter_for_button(g_button_high_kick);
    case 5: return letter_for_shoulder_button(g_button_look);
    case 6: return letter_for_shoulder_button(g_button_weapon);
    default: return letter;
    }
}

static void write_shown_message(void) {
    int32_t length = 0;
    for (ref at = g_message_shown_from; at != g_message_shown_to; at++)
        g_text_line[length++] = letter_in_message(*AT(const char, at));
    g_text_line[length] = 0;
    text_gray(BRIGHT);
    text_at(g_inventory_x + 44, g_inventory_y + 373);
    text_draw_small(g_text_line);
}

CHECK_WITH(inventory_write_messages, "g_inventory_page=2", "g_message_count=2", "g_messages[0]=&g_weapon_messages[4]",
           "g_messages[1]=&g_level_up_message", "g_message_shown_from=g_weapon_messages[4].text",
           "g_message_shown_to=g_weapon_messages[4].text")
void inventory_write_messages(void) {
    if (g_inventory_page != PAGE_MESSAGES) return;
    write_help(g_inventory_x + 120, g_inventory_y + 456, HELP_WITHOUT_USE);
    int32_t y = g_inventory_y + 288;
    for (int32_t i = g_first_shown_message; i < g_message_count && i < g_first_shown_message + LINES_OF_MESSAGES; i++, y += 10) {
        if (i == g_chosen_message) {
            show_more_of_message();
            write_shown_message();
        } else {
            text_gray(DIM);
        }
        text_at(g_inventory_x + 43, y);
        text_draw_small(AT(const char, AT(struct message, g_messages[i])->title));
    }
    draw_arrows(g_inventory_x + 206, g_inventory_y + 286, g_inventory_y + 341, g_first_shown_message > 0,
                g_message_count - g_first_shown_message > LINES_OF_MESSAGES);
}

/* ---- health, energy and lives ------------------------------------------------------------------------------------ */

enum { FULL_BAR = 163, FULL_HEALTH_BAR = 166, BAR_LEFT = 23, ENERGY_TOP = 25, HEALTH_TOP = 18 };

/* A bar is some lines, one below the other. The first and the last are a little shorter, so that it looks round. */
static void draw_bar(int32_t top, int32_t length, const struct color *colors, int lines) {
    for (int i = 0; i < lines; i++) {
        int shorter = i == 0 || i == lines - 1;
        struct line_g2 *line = packet_new();
        SetLineG2(line);
        line->r0 = line->r1 = colors[i].r;
        line->g0 = line->g1 = colors[i].g;
        line->b0 = line->b1 = colors[i].b;
        line->x0 = BAR_LEFT + shorter;
        line->x1 = BAR_LEFT + length - shorter;
        line->y0 = line->y1 = top + i;
        packet_hang(line, order_entry(0));
    }
}

static void draw_lives(void) {
    int32_t left = g_lives - 1;
    text_at(236, 18);
    int32_t x = 218, y = 17;
    draw(STATUS_LIVES, 44, &x, &y, 128, 1);
    g_text_space_width = 4;
    text_gray(96);
    if (left > 0) sprintf(g_text_line, "   x%d", left);
    text_draw_thin(left > 0 ? g_text_line : "   x0");
}

/* The energy's color goes up and down. As long as there are free frames, the bar stays full. */
static void change_energy(void) {
    enum { STEP = 8, MOST = 64, FREE_ENERGY = 180 };
    if (g_energy_free_frames != 0) {
        g_energy_free_frames--;
        g_energy = FREE_ENERGY;
        g_flash_color[1] += g_flash_step;
        g_flash_color[2] += g_flash_step;
        if (g_flash_color[1] < 10 || g_flash_color[1] > 120) g_flash_step = -g_flash_step;
    }
    if (g_energy_glow_direction > 0) {
        g_energy_glow += STEP;
        if (g_energy_glow >= MOST) {
            g_energy_glow = MOST;
            g_energy_glow_direction = -1;
        }
    } else {
        g_energy_glow -= STEP;
        if (g_energy_glow <= -MOST) {
            g_energy_glow = -MOST;
            g_energy_glow_direction = 1;
        }
    }
}

static void draw_energy(void) {
    enum { STEP = 2 };
    if (g_energy > FULL_BAR) g_energy = FULL_BAR;
    int32_t missing = g_energy - g_shown_energy;
    if (missing > STEP) g_shown_energy += STEP;
    else if (missing < -STEP) g_shown_energy -= STEP;
    else g_shown_energy = g_energy;
    const struct color blue[4] = {
        {.b = 177 + g_energy_glow}, {.b = 145 + g_energy_glow}, {.b = 72 + g_energy_glow}, {.b = 72 + g_energy_glow}
    };
    draw_bar(ENERGY_TOP, g_shown_energy, blue, 4);
}

static void draw_health(struct character *player) {
    static const struct color silver[6] = {
        {162, 162, 162, 0}, {226, 226, 226, 0}, {255, 255, 255, 0}, {186, 186, 186, 0}, {156, 156, 156, 0}, {128, 128, 128, 0}
    };
    int32_t most = g_character_kinds[player->who].health;
    if (player->health > most) player->health = most;
    if (player->health > g_shown_health) g_shown_health += (player->health - g_shown_health) >> 2;
    else g_shown_health -= (g_shown_health - player->health) >> 2;
    draw_bar(HEALTH_TOP, g_shown_health * FULL_HEALTH_BAR / most, silver, 6);
}

void status_draw(struct object *object) {
    (void)object;
    if (g_game_state == GAME_MENU && g_inventory_state != INVENTORY_ITEMS) return;
    int32_t x = 20, y = 17;
    draw(STATUS_BAR, 41, &x, &y, 128, 1);
    draw_lives();
    if (g_pause == PAUSE_NOT) change_energy();
    draw_energy();
    struct character *player = the_player();
    if (player->health > 0) draw_health(player);
}

/* ---- an earlier inventory ---------------------------------------------------------------------------------------- */

void old_inventory_draw(void) {
    enum { DEPTH = 2048 };
    texture_layout_draw(&g_old_inventory_layouts[0], g_first_texture, g_first_palette, 0, 0);
    if (g_inventory_state == INVENTORY_ITEMS) {
        const struct placed_texture *texture = g_old_inventory_textures;
        for (int32_t i = 0; i < g_old_inventory_layouts[3].count; i++) placed_texture_draw(texture++, DEPTH);
        for (int32_t i = 0; i < g_old_inventory_layouts[4].count; i++) placed_texture_draw(texture++, DEPTH);
    }
    texture_layout_draw(&g_old_inventory_layouts[5], g_first_texture, g_first_palette, 0, 0);
}

void old_inventory_draw_boxes(void) {
    screen_box_draw(23, 43, 180, 102, 0, 32, 0, 0);
    screen_box_draw(23, 160, 200, 50, 0, 32, 0, 0);
    screen_box_draw(240, 160, 250, 50, 0, 32, 0, 0);
}

void old_inventory_draw_lines(void) {
    for (int32_t i = 0; i < 6; i++) {
        int32_t x = 25, y = 60 + 14 * i;
        flat_line_draw(&x, &y, 172, 0, 128, 0, 0, 0);
    }
}
