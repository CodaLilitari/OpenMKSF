/* Textures and palettes: how a level's file of them gets into video memory, and those that move there.
 *
 * Video memory has 512 lines of 1024 words, of 16 bits each. The two pictures are in its left half, textures in the right one.
 * Palettes are in lines of 256 colors: 32 of these are below the pictures, 32 more at the top of the right half.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "texture_files.h"

#include "disc_files.h"
#include "heap.h"
#include "process.h"

enum { NONE = 0xFFFF };

static ref to_whole_words(ref at) { return (at + 3) & ~3u; }
static int32_t to_whole_sectors(int32_t bytes) { return (bytes + SECTOR_BYTES - 1) & -SECTOR_BYTES; }

/* ---- all of them ------------------------------------------------------------------------------------------------- */

void textures_reset(void) {
    for (int i = 0; i < 512; i++) g_textures[i].loaded = 0;
    for (int i = 0; i < 512; i++) g_palettes[i].id = NONE;
    /* The game means to clear 576 palettes, but there are only 512. The other 64 are the first 32 textures. */
    for (int i = 0; i < 32; i++) {
        g_textures[i].uv = NONE;
        g_textures[i].height = -1;
    }
    memset(g_palette_lines, 0, sizeof g_palette_lines);
    for (int page = 0; page < 12; page++)
        for (int y = 0; y < 8; y++)
            for (int x = 0; x < 8; x++) g_texture_cells[page][y][x] = page == 5 || page == 11 ? 0 : 2;
}

CHECK_CAPTURED(textures_load, "a file that the archive does not have leaves whatever lay in the memory before")
void textures_load(const char *file, int32_t bytes) {
    void *memory = heap_allocate(to_whole_sectors(bytes));
    archive_open("sf.cdf");
    archive_file_bytes(file);
    archive_read(file, memory);
    textures_unpack(memory);
    heap_free(memory);
}

/* The beginning of a name is enough. */
static int name_begins_with(const char name[16], const char *with) {
    for (int i = 0; i < 16 && with[i]; i++)
        if (name[i] != with[i]) return 0;
    return 1;
}

void texture_find(const char *name, int16_t *texture, int16_t *palette) {
    for (int32_t i = 0; i < g_texture_name_count; i++) {
        if (!name_begins_with(g_texture_names[i].name, name)) continue;
        *texture = g_texture_names[i].texture;
        *palette = g_texture_names[i].palette;
        return;
    }
    fault(1);
}

/* ---- one texture ------------------------------------------------------------------------------------------------- */

/* Notes where a texture is, and gives that place. `u` counts two points for a word, whatever the texture has. Those of 16 colors
 * have four, so for them the right half of a page is a page of its own. */
static struct rect texture_note(struct texture *texture, int32_t kind, int32_t widths, int32_t height, int32_t u, int32_t v,
                                int32_t page) {
    enum { PAGE_WORDS = 128, PAGE_LINES = 256, RIGHT_HALF = 128 };
    int32_t left = (page >> 1) * PAGE_WORDS, top = (page & 1) * PAGE_LINES;
    texture->x = left + (u >> 1);
    texture->y = top + v;
    texture->widths = widths;
    texture->height = height;
    if (kind == TEXTURE_16_COLORS) {
        if (u >= RIGHT_HALF) {
            left += PAGE_WORDS / 2;
            u -= RIGHT_HALF;
        }
        u *= 2;
    }
    texture->texture_page = GetTPage(kind == TEXTURE_256_COLORS, g_texture_blending, left, top);
    texture->uv = v << 8 | u;
    return (struct rect){texture->x, texture->y, texture->words, height};
}

/* What a texture notes of the widths that the file has: that of what is stored counts words then, not points. */
static int32_t widths_in_words(int32_t widths, int32_t points_in_a_word) {
    int32_t stored = widths & 0xFF ? widths & 0xFF : 256;
    return stored / points_in_a_word | (widths & 0xFF00);
}

void texture_load_256(ref points, int32_t widths, int32_t height, int16_t number, int32_t u, int32_t v, int32_t page) {
    struct texture *texture = &g_textures[number];
    struct rect where = texture_note(texture, TEXTURE_256_COLORS, widths_in_words(widths, 2), height, u, v, page);
    texture->kind = TEXTURE_256_COLORS;
    texture->loaded = 1;
    LoadImage(&where, points);
}

void texture_load_16(ref points, int32_t widths, int32_t height, int16_t number, int32_t u, int32_t v, int32_t page) {
    struct texture *texture = &g_textures[number];
    struct rect where = texture_note(texture, TEXTURE_16_COLORS, widths_in_words(widths, 4), height, u, v, page);
    LoadImage(&where, points);
    texture->kind = TEXTURE_16_COLORS;
    texture->loaded = 1;
}

/* A piece of another texture is in video memory already. */
void texture_piece_256(int16_t width, int32_t height, int16_t number, int32_t u, int32_t v, int32_t page) {
    texture_note(&g_textures[number], TEXTURE_256_COLORS, width >> 1, height, u, v, page);
    g_textures[number].kind = TEXTURE_256_COLORS;
}

void texture_piece_16(int16_t width, int32_t height, int16_t number, int32_t u, int32_t v, int32_t page) {
    texture_note(&g_textures[number], TEXTURE_16_COLORS, width >> 2, height, u, v, page);
    g_textures[number].kind = TEXTURE_16_COLORS;
}

/* ---- one palette ------------------------------------------------------------------------------------------------- */

/* A palette gets the first line that has room for it. It takes a sixteenth of a line, or, with more than 16 colors, several. */
void palette_load(ref colors, int16_t count, int16_t number) {
    enum { SHARE = 16, SHARES_USED = 0x1F, KIND = 0xF00 };      /* in g_palette_lines */
    struct palette *palette = &g_palettes[number];
    int32_t shares = ((count > 256 ? 256 : count) + SHARE - 1) >> 4;
    palette->kind = PALETTE_KIND;
    for (int32_t line = 0; line < PALETTE_LINES; line++) {
        uint16_t used = g_palette_lines[line];
        if (used && ((used & KIND) != PALETTE_KIND || PALETTES_IN_A_LINE - (used & SHARES_USED) < shares)) continue;
        struct rect where = {(used & 15) * SHARE, 0, shares * SHARE, 1};
        if (line < 32) {
            where.y = (line >> 4) * 256 + 240 + (line & 15);    /* 16 below each picture */
        } else {
            where.x += 512;
            where.y = line - 32;
        }
        palette->line = line;
        palette->id = GetClut(where.x, where.y);
        if (!used) {
            g_palette_lines[line] = PALETTE_KIND + shares;
            LoadImage(&where, colors);
        } else {
            LoadImage(&where, colors);
            DrawSync(0);
            g_palette_lines[line] += shares;
        }
        return;
    }
    palette->id = GetClut(0, 240);
    fault(0xDEAD);
}

void palettes_full(const char *name) {
    for (;;) {
        FntPrint("Out of Palette Space!", 0, 0, 0);
        FntPrint("\n%s", ADDRESS(name), 0, 0);
        FntFlush(-1);
        VSync(0);
    }
}

/* ---- a file ------------------------------------------------------------------------------------------------------ */

/* The parts of a file follow each other. Each of these is given where its part begins, and gives where the next one does. */

static int32_t stored_bytes(const struct texture_record *record) {
    int32_t width = record->stored_width ? record->stored_width : 256;
    return (record->place & TEXTURE_RECORD_16_COLORS ? width / 2 : width) * record->height;
}

static ref unpack_textures(const struct texture_file *file, ref at) {
    enum { FIRST_OF_LEVEL = 512, LAST_OF_LEVEL = 699 };
    for (int32_t i = 0; i < file->textures; i++) {
        struct texture_record *record = AT(struct texture_record, at);
        ref points = at + sizeof *record;
        record->number = i;
        if (i >= FIRST_OF_LEVEL && i <= LAST_OF_LEVEL) g_last_texture = i;
        if (record->same_as >= 0) {
            g_textures[record->number] = g_textures[record->same_as];
            at = points;
            continue;
        }
        int32_t u = record->place & 0x3FF, v = record->place >> 10 & 0x3FF, page = record->place >> 20 & 0xFF;
        int32_t widths = record->stored_width | record->width << 8;
        if (record->place & TEXTURE_RECORD_16_COLORS) texture_load_16(points, widths, record->height, record->number, u, v, page);
        else texture_load_256(points, widths, record->height, record->number, u, v, page);
        at = to_whole_words(points + stored_bytes(record));
    }
    return at;
}

/* Fifteen more versions of a palette, each a step closer to the color of the tint */
static void tints_load(const uint16_t *colors, int16_t count, int16_t first) {
    enum { STEPS = 15 };
    struct port_room room = port_room_begin();
    uint16_t *tinted = port_room_for(&room, 16 * sizeof *tinted);
    for (int32_t step = 1; step <= STEPS; step++) {
        for (int i = 0; i < 16; i++) {
            tinted[i] = colors[i] & 0x8000;
            for (int part = 0; part < 3; part++) {              /* blue, green, red */
                int32_t shift = 10 - 5 * part, was = colors[i] >> shift & 31;
                tinted[i] |= ((g_tint[part] * step / STEPS + was * (STEPS - step) / STEPS) & 31) << shift;
            }
        }
        palette_load(ADDRESS(tinted), count, first + step - 1);
    }
    port_room_end(&room);
}

static ref unpack_palettes(const struct texture_file *file, ref at, int16_t first_tinted, int16_t behind_tinted) {
    int32_t next_tint = 256;
    for (int32_t i = 0; i < file->palettes; i++) {
        struct palette_record *record = AT(struct palette_record, at);
        ref colors = at + sizeof *record;
        record->number = i;
        if (record->same_as < 0) {
            palette_load(colors, record->colors, i);
        } else {
            g_palettes[i].kind = PALETTE_KIND;
            g_palettes[i].id = g_palettes[record->same_as].id;
            g_palettes[i].line = g_palettes[record->same_as].line;
        }
        if (g_tints_palettes && i >= first_tinted && i < behind_tinted) {
            tints_load(AT(uint16_t, colors), record->colors, next_tint);
            next_tint += 15;
        }
        at = colors + 2 * record->colors;
    }
    return at;
}

static void unpack_pieces(ref at) {
    const int32_t *count = AT(int32_t, at);
    const struct texture_piece *piece = (const struct texture_piece *)(count + 1);
    for (int32_t i = 0; i < *count; i++, piece++) {
        if (piece->has_16_colors) texture_piece_16(piece->width, piece->height, piece->number, piece->u, piece->v, piece->page);
        else texture_piece_256(piece->width, piece->height, piece->number, piece->u, piece->v, piece->page);
    }
}

void textures_unpack(struct texture_file *file) {
    const struct texture_name *names = (const struct texture_name *)(file + 1);
    int16_t texture, first_tinted = 0, behind_tinted = 0;
    g_last_texture = 0;
    g_tint_unused = 0;
    g_texture_name_count = file->names;
    for (int32_t i = 0; i < file->names; i++) g_texture_names[i] = names[i];
    if (g_tints_palettes) {
        texture_find(AT(const char, g_tint_name), &texture, &first_tinted);
        texture_find("jaxsk", &texture, &behind_tinted);
    }
    ref at = unpack_textures(file, ADDRESS(names + file->names));
    at = unpack_palettes(file, at, first_tinted, behind_tinted);
    unpack_pieces(at);
    DrawSync(0);
}

/* ---- textures that move ------------------------------------------------------------------------------------------ */

void texture_films_start(const char *file) {
    int16_t texture, palette;
    g_film_frames = 2;
    archive_open("sf.cdf");
    struct texture_films *films = heap_allocate_kept(to_whole_sectors(archive_file_bytes(file)));
    archive_read(file, films);
    texture_find(films->name, &texture, &palette);
    process_start_with(TEXTURE_FILMS_PROCESS, FUNCTION(texture_films_process), 124, ADDRESS(films), texture, palette, 0);
}

void texture_films_process(const struct texture_films *file, int32_t first) {
    enum { MOST_FILMS = 8 };
    struct { uint16_t pictures, bytes; ref now, first, last; } films[MOST_FILMS] = {0}, *film;
    int32_t count = (int16_t)file->films;
    if (count > MOST_FILMS) {
        fault(2);
        return;
    }

    const int32_t *pictures = (const int32_t *)(file + 1);
    ref at = ADDRESS(pictures + count);
    for (film = films; film < films + count; film++) {
        const struct film_picture *picture = AT(struct film_picture, at);
        film->pictures = *pictures++;
        film->bytes = picture->width * picture->height;
        if (picture->has_16_colors) film->bytes /= 2;
        film->bytes = to_whole_words(sizeof *picture + film->bytes);
        film->now = film->first = at;
        for (int i = 0; i < film->pictures; i++, at += film->bytes) film->last = at;
    }

    for (;;) {
        for (film = films; film < films + count; film++) {
            film->now += film->bytes;                           /* so the first one comes last */
            if (film->now > film->last) film->now = film->first;
            const struct film_picture *picture = AT(struct film_picture, film->now);
            const struct texture *texture = &g_textures[first + picture->number];
            const struct rect where = {texture->x, texture->y, texture->words, texture->height};
            LoadImage(&where, film->now + sizeof *picture);
        }
        process_sleep(g_film_frames);
    }
}
