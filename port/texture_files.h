/* Textures and palettes: a level's file of them (.txd) goes into video memory, and those that move (.tsq) are changed there.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKSF_TEXTURE_FILES_H
#define MKSF_TEXTURE_FILES_H

#include "library.h"

/* ---- what is in video memory ------------------------------------------------------------------------------------------------------ */

/* A texture goes by its number, which is its place in the file. */
struct texture {
    union {
        SIZE(0x10)
        FIELD(0x00, uint16_t texture_page)              /* as a packet wants it */
        FIELD(0x02, uint16_t uv)                        /* its corner in that page, also as a packet wants it, */
        FIELD(0x002, uint8_t u)                         /* or one by one. (FIELD needs another spelling to have a place twice.) */
        FIELD(0x03, uint8_t v)
        FIELD(0x04, int16_t x)                          /* the same corner in video memory, */
        FIELD(0x06, int16_t y)
        FIELD(0x08, uint8_t words)                      /* its width there in words of 16 bits, */
        FIELD(0x09, uint8_t width)                      /* and in points. 0 is 256, or not known: only some with 16 colors have it. */
        FIELD(0x008, uint16_t widths)                   /* both in one */
        FIELD(0x0A, int16_t height)
        FIELD(0x0C, int16_t kind)
        FIELD(0x0E, int16_t loaded)                     /* 1. Nobody reads it. */
    };
};
enum { TEXTURE_16_COLORS = 1, TEXTURE_256_COLORS = 2 }; /* struct texture.kind */

struct palette {
    int16_t line;                                       /* which of the lines in g_palette_lines it is in */
    uint16_t id;                                        /* what a packet has as its palette */
    int16_t kind;                                       /* PALETTE_KIND, of which there is only one */
    int16_t pad;
};
enum { PALETTE_KIND = 0x200, PALETTE_LINES = 64, PALETTES_IN_A_LINE = 16 };

/* Textures have names in the file, often one for a whole row of them. This is the first. */
struct texture_name {
    char name[16];
    int16_t texture;                                    // 0 to 1023
    int16_t palette;                                    // 0 to 511
};

DATA(800ff478, struct texture g_textures[1024])         /* perhaps 1280: there is room for 1287. The Warehouse has 972. */
DATA(800fe478, struct palette g_palettes[512])
DATA(800fdc78, uint16_t g_palette_lines[64])            /* how many of 16 palettes are in each line, and their kind */
DATA(800fdcf8, struct texture_name g_texture_names[96])
DATA(800b4bf8, int32_t g_texture_name_count)
DATA(800b4bfc, int32_t g_last_texture)                  /* perhaps of the level's own: the highest number from 512 to 699. Nobody reads it. */
DATA(800fd678, int16_t g_texture_cells[12][8][8])       /* 2 everywhere, but 0 in pages 5 and 11. Nobody reads it. */
DATA(800b43fc, int32_t g_texture_blending)              /* 1: a texture that lets through what is behind it adds to that */

/* Several versions of a character's palettes, closer and closer to a color. The switch for it is only ever 0. */
DATA(800b4400, int32_t g_tints_palettes)
DATA(800b4bf1, uint8_t g_tint[3])                       /* the color: blue, green, red, up to 31 each */
DATA(800b4bf4, int32_t g_tint_unused)                   /* only ever set to 0 */
DATA(800b4c00, ref g_tint_name)                         /* the texture whose palettes come first of those. The last ones are before "jaxsk". */

/* 80015330 */ void texture_find(const char *name, int16_t *texture, int16_t *palette);     /* A name that is not there is a fault. */
/* 80015dd0 */ void textures_reset(void);
/* 80015ed4 */ void textures_load(const char *file, int32_t bytes);

/* ---- a file of textures ------------------------------------------------------------------------------------------------------------- */

/* After the head come the names, then the textures (texture_record and its points, then on to the next multiple of 4 bytes),
 * the palettes (palette_record and its colors), and last the number of pieces and those (texture_piece). */
struct texture_file { int32_t textures, palettes, names; };
struct texture_record {
    uint32_t place;                                     /* u and v in 10 bits each, the page in 8, and TEXTURE_RECORD_16_COLORS */
    uint8_t stored_width, width;                        /* of what is in the file, and of what shows; 0 is 256 */
    int16_t height;
    int16_t number;                                     /* The game puts it there. */
    int16_t same_as;                                    /* the number of the texture that this one shares everything with, or -1 */
};
#define TEXTURE_RECORD_16_COLORS 0x80000000u            /* else it has 256 */
struct palette_record { int16_t colors, number; int32_t same_as; };
struct texture_piece { int16_t number, width, height, u, v, page, has_16_colors; }; /* a part of another texture. No file has any. */

/* 800153f4 */ void textures_unpack(struct texture_file *file);
/* Pages are 128 words wide and 256 high, two rows of eight. In one there is room for two pages of 16 colors: from u 128 on it is
 * the second. `widths` is stored_width with `width` above it. */
/* 80014e68 */ void texture_load_256(ref points, int32_t widths, int32_t height, int16_t number, int32_t u, int32_t v, int32_t page);
/* 8001508c */ void texture_load_16(ref points, int32_t widths, int32_t height, int16_t number, int32_t u, int32_t v, int32_t page);
/* 80014f94 */ void texture_piece_256(int16_t width, int32_t height, int16_t number, int32_t u, int32_t v, int32_t page);
/* 800151f4 */ void texture_piece_16(int16_t width, int32_t height, int16_t number, int32_t u, int32_t v, int32_t page);
/* 80015ae8 */ void palette_load(ref colors, int16_t count, int16_t number);        /* wherever there is room */
/* 80015d84 */ void palettes_full(const char *name);    /* Nothing calls it: writes "Out of Palette Space!" for ever */

/* ---- textures that move ---------------------------------------------------------------------------------------------------------------- */

/* A file has up to 8 films. The head is followed by the number of pictures of each, 4 bytes each, and then by the pictures
 * (film_picture and its points, up to a multiple of 4 bytes). They go over a texture of the level in turn. */
struct texture_films { char name[16]; int32_t pictures, films; };               /* all pictures of all films together */
struct film_picture { int32_t has_16_colors; uint16_t width, height, number, pad; }; /* numbers count from the texture with the file's name */

DATA(800b4418, int16_t g_film_frames)                   /* for how many frames each picture stays */

/* 80016428 */ void texture_films_start(const char *file);
/* 800161e4 */ void texture_films_process(const struct texture_films *file, int32_t first);        /* a process */

#endif
