/* Letters: the fonts, and writing texts with them.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "text_fonts.h"

#include <string.h>

#include "flat_drawing.h"
#include "packets.h"
#include "particles.h"
#include "texture_files.h"

void text_style_reset(void) {
    g_text_cell_width = g_text_cell_height = 8;
    g_text_red = g_text_green = g_text_blue = 255;
    g_text_letter_width = 9;
    g_text_line_height = 10;
    g_text_space_width = 4;
    g_text_texture = g_first_texture + 1;
    g_text_palette = g_first_palette + 1;
}

int32_t letter_for_button(uint32_t button) {
    for (int i = 0; i < 4; i++) if (g_button_letters[i].button == button) return g_button_letters[i].letter;
    return 0;
}

void fonts_find(void) {
    texture_find("mkfont", &g_mk_font_first_texture, &g_mk_font_first_palette);
    texture_find("redfont", &g_red_font_first_texture, &g_red_font_first_palette);
    texture_find("thinfont", &g_thin_font_first_texture, &g_thin_font_first_palette);
    texture_find("sminvfnt", &g_small_font_first_texture, &g_small_font_first_palette);
}

/* ---- one letter ------------------------------------------------------------------------------------------------------ */

static int is_one_of(const char *letters, int16_t letter) { return letter && strchr(letters, letter); }

/* So much of a texture, from u, v in its page on, in the color of the text */
static void draw(const struct texture *texture, int32_t palette, int32_t u, int32_t v, int32_t width, int32_t height, int32_t x,
                 int32_t y, int32_t depth) {
    struct poly_ft4 *packet = packet_new();
    PACKET_BEGIN(packet, g_text_flags & TEXT_TRANSLUCENT ? POLY_FT4 | TRANSLUCENT : POLY_FT4);
    PACKET_RECTANGLE(packet, x, y, x + width, y + height);
    poly_ft4_set_texture(packet, u, v, width, height);
    packet->texture_page = texture->texture_page;
    packet->palette = g_palettes[palette].id;
    packet->r = g_text_red, packet->g = g_text_green, packet->b = g_text_blue;
    packet_hang(packet, order_entry(depth));
}

void letter_draw_fixed(int16_t *x, int16_t *y, int16_t width, int16_t height, int16_t letter, int16_t depth) {
    enum { IN_A_ROW = 13 };                             /* All letters are in one texture, in this order: */
    static const char cells[] = "ABCDEFGHIJKLM" "NOPQRSTUVWXYZ" "0123456789.,'" "\":;?!#$%&*-+=" "/\\[]()><";
    if (letter == ' ') {
        *x += g_text_space_width;
        return;
    }
    int16_t like = letter == '^' ? '>' : letter >= 'a' && letter <= 'z' ? letter - 'a' + 'A' : letter;
    if (!is_one_of(cells, like)) return;
    int32_t cell = strchr(cells, like) - cells;
    const struct texture *texture = &g_textures[g_text_texture];
    draw(texture, g_text_palette, texture->u + cell % IN_A_ROW * width, texture->v + cell / IN_A_ROW * height, width, height, *x,
         *y, depth);
    *x += letter == '-' ? g_text_letter_width - 1 : g_text_letter_width;
    *y += g_text_line_height;
}

/* ---- the fonts with a texture for each letter ------------------------------------------------------------------------ */

struct odd_letter { char letter; int8_t texture, lower; };                      /* lower than the others by so many points */

struct font {
    int8_t capital_a, small_a, zero;                    /* the numbers of these textures. The other letters and digits follow. */
    int8_t palette;
    int8_t signs;                                       /* the last one of LETTER_... that it has, from LETTER_CROSS on */
    int8_t gap;                                         /* behind each letter */
    struct odd_letter others[15];
};

static const struct font mk_font = {
    .capital_a = 17, .small_a = 17, .zero = 7, .palette = 8, .signs = LETTER_TRIANGLE, .gap = 0,
    .others = {{'8', 15, -1}, {'9', 16, -1}, {'!', 46, 0}, {'"', 53, 0}, {',', 45, 7}, {'-', 47, 3}, {'.', 43, 7}, {'/', 52, -1},
               {':', 44, 0}, {';', 56, 0}, {'?', 51, 0}}
};
static const struct font red_font = {
    .capital_a = 0, .small_a = 26, .zero = 52, .signs = LETTER_TRIANGLE, .gap = 1,
    .others = {{'!', 64, 0}, {'"', 67, 0}, {'\'', 67, 0}, {',', 68, 0}, {'-', 79, 0}, {'.', 74, 0}, {'/', 65, -1}, {'?', 63, 0}}
};
static const struct font thin_font = {
    .capital_a = 0, .small_a = 0, .zero = 26, .signs = LETTER_TRIANGLE, .gap = 1,
    .others = {{'!', 38, 0}, {'"', 41, 0}, {'\'', 41, 0}, {'(', 44, 0}, {')', 43, 0}, {',', 42, 0}, {'-', 53, 0}, {'.', 48, 0},
               {'/', 39, -1}, {'<', 44, 0}, {'>', 43, 0}, {'?', 37, 0}, {'[', 44, 0}, {']', 43, 0}}
};
static const struct font small_font = {
    .capital_a = 0, .small_a = 0, .zero = 26, .signs = LETTER_SELECT, .gap = 1,
    .others = {{'!', 38, 0}, {'"', 41, 0}, {'\'', 41, 0}, {',', 42, 0}, {'-', 53, 0}, {'.', 48, 0}, {'/', 39, -1}, {'?', 37, 0},
               {'_', 54, -2}}
};

/* A texture for a letter: its place in a set, and how much lower it is than others */
struct glyph { int16_t first_texture, texture, palette, lower; };

/* The number of its texture in the font, -1 if there is none */
static int16_t find_letter(const struct font *font, int16_t letter, int16_t *lower) {
    *lower = 0;
    for (const struct odd_letter *other = font->others; other->letter; other++) {
        if (other->letter != letter) continue;
        *lower = other->lower;
        return other->texture;
    }
    if (letter >= '0' && letter <= '9') return font->zero + letter - '0';
    if (letter >= 'A' && letter <= 'Z') return font->capital_a + letter - 'A';
    if (letter >= 'a' && letter <= 'z') return font->small_a + letter - 'a';
    /* A mistake: for these the original takes the texture that has the letter's code as its number, so another letter appears. */
    return is_one_of("#$%&()*+:;<=>[]^", letter) ? letter : -1;
}

/* The signs are in the set of the particles. */
enum { SIGN_TEXTURES = 88, SIGN_PALETTES = 15, MEMORY_CARD_TEXTURE = 98, MEMORY_CARD_PALETTE = 25 };

static struct glyph sign(int16_t first_texture, int16_t texture, int16_t palette, int16_t lower) {
    return (struct glyph){g_particle_first_texture + first_texture, texture, g_particle_first_palette + palette, lower};
}

static void draw_glyph(const struct glyph *glyph, int16_t *x, int16_t *y, int32_t gap, int16_t depth) {
    enum { LINE = 14 };
    const struct texture *texture = &g_textures[glyph->first_texture + glyph->texture];
    int32_t width = texture->width;
    g_last_letter = glyph->texture;
    draw(texture, glyph->palette, texture->u, texture->v, width, texture->height, *x, *y + glyph->lower, depth);
    *x += width + gap;
    *y += LINE;
}

static void draw_letter(const struct font *font, int16_t first_texture, int16_t first_palette, int16_t *x, int16_t *y,
                        int16_t letter, int16_t depth) {
    if (letter == ' ') {
        *x += g_text_space_width;
        return;
    }
    struct glyph glyph = {first_texture, 0, first_palette + font->palette, 0};
    if (letter >= LETTER_CROSS && letter <= font->signs) {
        glyph = sign(0, SIGN_TEXTURES + letter, SIGN_PALETTES + letter, 0);
    } else {
        glyph.texture = find_letter(font, letter, &glyph.lower);
        if (glyph.texture < 0) return;
    }
    draw_glyph(&glyph, x, y, font->gap, depth);
}

void letter_draw_mk(int16_t *x, int16_t *y, int16_t width, int16_t height, int16_t letter, int16_t depth) {
    (void)width, (void)height;
    draw_letter(&mk_font, g_mk_font_first_texture, g_mk_font_first_palette, x, y, letter, depth);
}

void letter_draw_red(int16_t *x, int16_t *y, int16_t width, int16_t height, int16_t letter, int16_t depth) {
    (void)width, (void)height;
    draw_letter(&red_font, g_red_font_first_texture, g_red_font_first_palette, x, y, letter, depth);
}

void letter_draw_thin(int16_t *x, int16_t *y, int16_t width, int16_t height, int16_t letter, int16_t depth) {
    (void)width, (void)height;
    if (letter != LETTER_MEMORY_CARD) {
        draw_letter(&thin_font, g_thin_font_first_texture, g_thin_font_first_palette, x, y, letter, depth);
        return;
    }
    const struct glyph words = sign(MEMORY_CARD_TEXTURE, 0, MEMORY_CARD_PALETTE, -1);
    draw_glyph(&words, x, y, thin_font.gap, depth);
}

void letter_draw_small(int16_t *x, int16_t *y, int16_t width, int16_t height, int16_t letter, int16_t depth) {
    (void)width, (void)height;
    if (letter == LETTER_CURSOR) {
        const struct glyph bar = {g_small_font_first_texture, 54, g_small_font_first_palette, 2};
        int16_t under_the_next = *x;
        draw_glyph(&bar, &under_the_next, y, 0, depth);
    } else if (letter == LETTER_MEMORY_CARD) {
        const struct glyph words = sign(0, MEMORY_CARD_TEXTURE, MEMORY_CARD_PALETTE, 0);
        draw_glyph(&words, x, y, small_font.gap, depth);
    } else {
        draw_letter(&small_font, g_small_font_first_texture, g_small_font_first_palette, x, y, letter, depth);
    }
}

/* ---- how wide they are ----------------------------------------------------------------------------------------------- */

static int32_t width_of(int32_t texture) { return g_textures[texture].width + 1; }

/* Only these count. All others, like brackets and the signs from LETTER_L1 on, are drawn but take no room here. */
static int has_width(int16_t letter) {
    return (letter >= '0' && letter <= '9') || (letter >= 'A' && letter <= 'Z') || (letter >= 'a' && letter <= 'z') ||
           is_one_of("!\"',-./?", letter);
}

static int32_t letter_width(const struct font *font, int16_t first_texture, int16_t letter) {
    int16_t lower;
    if (letter == ' ') return g_text_space_width;
    if (letter >= LETTER_CROSS && letter <= LETTER_TRIANGLE) return width_of(g_particle_first_texture + SIGN_TEXTURES + letter);
    return has_width(letter) ? width_of(first_texture + find_letter(font, letter, &lower)) : 0;
}

int32_t letter_width_thin(int16_t letter) {
    if (letter == LETTER_MEMORY_CARD) return width_of(g_particle_first_texture + MEMORY_CARD_TEXTURE);
    return letter_width(&thin_font, g_thin_font_first_texture, letter);
}

int32_t letter_width_small(int16_t letter) { return letter_width(&small_font, g_small_font_first_texture, letter); }

static int32_t text_width(const char *text, int32_t (*width)(int16_t letter)) {
    int32_t all = 0;
    for (; *text; text++) if (*text != LETTER_LINE_FEED) all += width((uint8_t)*text);
    return all;
}

int32_t text_width_thin(const char *text) { return text_width(text, letter_width_thin); }
int32_t text_width_small(const char *text) { return text_width(text, letter_width_small); }

/* ---- texts ----------------------------------------------------------------------------------------------------------- */

typedef void draw_function(int16_t *x, int16_t *y, int16_t width, int16_t height, int16_t letter, int16_t depth);

/* The last letter says where the next line is. A space does not say it, and so a line feed behind one does not go down. Nor does
 * the second of two line feeds. */
static void text_draw(const char *text, draw_function *draw_one, int16_t depth) {
    int16_t next_line = g_text_y + g_text_line_height;
    for (; *text; text++) {
        if (*text == LETTER_LINE_FEED) {
            g_text_x = g_text_left;
            g_text_y = next_line;
        } else {
            next_line = g_text_y;
            draw_one(&g_text_x, &next_line, g_text_cell_width, g_text_cell_height, (uint8_t)*text, depth);
        }
    }
}

void text_draw_fixed(const char *text) { text_draw(text, letter_draw_fixed, 0); }
void text_draw_mk(const char *text) { text_draw(text, letter_draw_mk, 0); }
void text_draw_red(const char *text) { text_draw(text, letter_draw_red, 0); }
void text_draw_thin(const char *text) { if (text) text_draw(text, letter_draw_thin, g_text_depth); }
void text_draw_small(const char *text) { if (text) text_draw(text, letter_draw_small, g_text_depth); }

enum { MIDDLE = 256 };                                  /* of the screen */

void text_draw_thin_centered(const char *text) {
    if (!text) return;
    g_text_x = MIDDLE - (text_width_thin(text) >> 1);
    text_draw_thin(text);
}

void text_draw_small_centered(const char *text) {
    if (!text) return;
    g_text_x = MIDDLE - (text_width_small(text) >> 1);
    text_draw_small(text);
}
