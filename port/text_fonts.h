/* Letters: the fonts, and writing texts with them.
 *
 * Whoever writes a text sets the place, the color and what else he wants to have different, and calls the function of a font.
 * All that is set here stays set. A text of the game goes on in the next line at a line feed, and has signs of its own for the
 * buttons of the controller.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKSF_TEXT_FONTS_H
#define MKSF_TEXT_FONTS_H

#include "game.h"
#include "library.h"

/* ---- how the next text is written --------------------------------------------------------------------------------------------------- */

DATA(800b53b6, int16_t g_text_x)                        /* where the next letter goes. The screen has 512 by 240 points. */
DATA(800b53bc, int16_t g_text_y)
DATA(800b53c2, int16_t g_text_left)                     /* where the next line begins */
DATA(800b53bf, uint8_t g_text_line_height)              /* counts only for the letters of one width: all others have 14 */
DATA(800b53a8, uint8_t g_text_space_width)
DATA(800b53a0, uint8_t g_text_red)                      /* 128 of all three leaves the letters as they are */
DATA(800b539d, uint8_t g_text_green)
DATA(800b539c, uint8_t g_text_blue)
DATA(800b496c, uint16_t g_text_flags)
enum { TEXT_TRANSLUCENT = 1 };                          /* what is behind the letters shows through them */
DATA(800b496e, int16_t g_text_depth)                    /* the entry of the ordering table, but only for the thin and the small letters */
DATA(800b53d4, int32_t g_last_letter)                   /* its number in the font; nobody reads it */

/* These are only for the letters of one width. */
DATA(800b4968, int16_t g_text_cell_width)               /* how large a letter is in their texture and on the screen: 8 by 8 or 11 by 11 */
DATA(800b496a, int16_t g_text_cell_height)
DATA(800b53be, uint8_t g_text_letter_width)             /* from one letter to the next */
DATA(800b53ce, uint16_t g_text_texture)                 /* all letters are in this one. The first two of "invparts" are such textures. */
DATA(800b53cc, uint16_t g_text_palette)

DATA(801183b0, char g_text_line[512])                   /* where nearly all put their texts together */

/* 80067eb8 */ void text_style_reset(void);             /* white, and letters of one width, 8 by 8. Place, flags and depth stay. */

static inline void text_at(int32_t x, int32_t y) {
    g_text_x = g_text_left = x;
    g_text_y = y;
}

static inline void text_color(uint8_t red, uint8_t green, uint8_t blue) {
    g_text_red = red;
    g_text_green = green;
    g_text_blue = blue;
}

static inline void text_gray(uint8_t brightness) { text_color(brightness, brightness, brightness); }

/* ---- signs ------------------------------------------------------------------------------------------------------------------------------ */

/* The small letters have all of these, the thin ones the first four and LETTER_MEMORY_CARD, "mkfont" and "redfont" the first four,
 * and the letters of one width none. Their textures are from "fxmaps". Messages (experience.h) use the first six in another way. */
enum {
    LETTER_CROSS = 1, LETTER_SQUARE, LETTER_CIRCLE, LETTER_TRIANGLE, LETTER_L1, LETTER_L2, LETTER_R1, LETTER_R2, LETTER_SELECT,
    LETTER_LINE_FEED = 10,
    LETTER_CURSOR = 11,                                 /* a bar under the letter that follows */
    LETTER_MEMORY_CARD = 12                             /* the two words */
};
struct button_letter { uint32_t button; int16_t letter, pad; };
DATA(800ab238, struct button_letter g_button_letters[4])
/* 8006a994 */ int32_t letter_for_button(uint32_t button);                      /* for Cross, Square, Circle and Triangle; 0 for the others */

/* ---- the fonts -------------------------------------------------------------------------------------------------------------------------- */

/* Four are files with a texture for each letter, all with a width of its own: the texture and the palette that come first */
DATA(800b53b4, int16_t g_mk_font_first_texture)         /* "mkfont": capital letters, 10 to 12 high */
DATA(800b53b2, int16_t g_mk_font_first_palette)
DATA(800b53c8, int16_t g_red_font_first_texture)        /* "redfont": small letters as well, 10 high */
DATA(800b53c6, int16_t g_red_font_first_palette)
DATA(800b53da, int16_t g_thin_font_first_texture)       /* "thinfont": capital letters, 11 high and 18 wide */
DATA(800b53d8, int16_t g_thin_font_first_palette)
DATA(800b539a, int16_t g_small_font_first_texture)      /* "sminvfnt": capital letters, 7 high and 11 wide */
DATA(800b5398, int16_t g_small_font_first_palette)

/* 80069318 */ void fonts_find(void);                   /* with a level */

/* Texts. The thin and the small ones may be NULL. A letter says how far down the next line is: that is why a line feed right after
 * a space does not go down at all. */
/* 80068a3c */ void text_draw_fixed(const char *text);  /* the letters of one width */
/* 80069a6c */ void text_draw_mk(const char *text);
/* 800696a4 */ void text_draw_red(const char *text);
/* 80069ff0 */ void text_draw_thin(const char *text);
/* 8006a41c */ void text_draw_small(const char *text);
/* 8006a08c */ void text_draw_thin_centered(const char *text);                  /* in the middle of the screen. That is right for one line only. */
/* 8006a664 */ void text_draw_small_centered(const char *text);
/* 80069c48 */ int32_t text_width_thin(const char *text);
/* 8006a5ec */ int32_t text_width_small(const char *text);

/* One letter, or nothing if the font does not have it. x moves on to the next one. y moves down, which the texts above do not want:
 * they give a copy. Only the first of these uses `width` and `height`. */
/* 80068ad0 */ void letter_draw_fixed(int16_t *x, int16_t *y, int16_t width, int16_t height, int16_t letter, int16_t depth);  // width: 8 to 11, height: 8 to 11, letter: 0 to 255, depth: 0 to 100
/* 80069738 */ void letter_draw_mk(int16_t *x, int16_t *y, int16_t width, int16_t height, int16_t letter, int16_t depth);  // letter: 0 to 255, depth: 0 to 100
/* 800693a0 */ void letter_draw_red(int16_t *x, int16_t *y, int16_t width, int16_t height, int16_t letter, int16_t depth);  // letter: 0 to 255, depth: 0 to 100
/* 80069cc0 */ void letter_draw_thin(int16_t *x, int16_t *y, int16_t width, int16_t height, int16_t letter, int16_t depth);  // letter: 0 to 255, depth: 0 to 100
/* 8006a0d0 */ void letter_draw_small(int16_t *x, int16_t *y, int16_t width, int16_t height, int16_t letter, int16_t depth);  // letter: 0 to 255, depth: 0 to 100
/* 80069b00 */ int32_t letter_width_thin(int16_t letter);                       /* with the gap behind it; 0 if there is none */  // letter: 0 to 255
/* 8006a4b8 */ int32_t letter_width_small(int16_t letter);                      // letter: 0 to 255

#endif
