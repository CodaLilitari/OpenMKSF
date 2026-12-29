/* Files from the disc: all but the movies are in one archive, SF.CDF. disc_files.h says what that looks like.
 *
 * The library could read whole files by itself, but here the sectors are taken one by one, and each has to be the one that is
 * next: a drive that is told to read may first give what it had before.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "disc_files.h"

#include "disc_streams.h"
#include "game_loop.h"
#include "heap.h"
#include "library.h"
#include "model_files.h"

/* ---- names ----------------------------------------------------------------------------------------------------------- */

static char capital(char c) { return c >= 'a' && c <= 'z' ? c - 'a' + 'A' : c; }

int32_t names_differ(const char *a, const char *b) {
    for (int i = 0; i < NAME_LENGTH; i++) {
        if (capital(a[i]) != capital(b[i])) return 1;
        if (!a[i]) return 0;
    }
    return 0;
}

int32_t path_ends_differently(const char *path, const char *name) {
    const char *last = strrchr(path, '\\');
    return names_differ(last ? last + 1 : path, name);
}

static const struct archive_entry *find(const struct archive_entry *files, int32_t count, const char *name) {
    for (int32_t i = 0; i < count; i++)
        if (!names_differ(name, files[i].name)) return &files[i];
    return NULL;
}

/* ---- the drive ------------------------------------------------------------------------------------------------------- */

/* Tells the drive something until it has understood, and gives it a little time. */
static void tell_drive(uint8_t command, const uint8_t *parameter) {
    while (!CdControlB(command, parameter, NULL)) {}
    VSync(3);
}

static void set_drive_mode(uint8_t mode) {
    const uint8_t parameter[3] = {mode};
    tell_drive(DRIVE_SETS_MODE, parameter);
}

void disc_rest(void) {
    speech_stop();
    set_drive_mode(DRIVE_FAST);
    tell_drive(DRIVE_PAUSES, NULL);
}

void disc_recover(const struct cd_position *at) {
    set_drive_mode(DRIVE_FAST | DRIVE_WHOLE_SECTORS);
    tell_drive(DRIVE_SEEKS, (const uint8_t *)at);
    tell_drive(DRIVE_PAUSES, NULL);
}

enum { ALL_READ, DRIVE_FAILED, WRONG_SECTOR };

/* Takes sectors as they come, from g_sector_wanted on, until one of them is not the next one. */
static int read_on(int32_t sectors, uint32_t *to) {
    for (int32_t sector = 0; sector < sectors; sector++) {
        int32_t answer = CdReady(0, NULL);
        if (answer == DRIVE_ERROR) return DRIVE_FAILED;
        if (answer != DRIVE_HAS_DATA) continue;         /* This counts as a sector too. It should not come to that. */
        CdGetSector(ADDRESS(&g_sector), SECTOR_WORDS);
        CdDataSync(0);
        g_sector_read = CdPosToInt(&g_sector.position);
        if (g_sector_read != g_sector_wanted) return WRONG_SECTOR;
        g_sector_wanted++;
        for (int i = 0; i < SECTOR_BYTES / 4; i++) *to++ = g_sector.data[i];
    }
    return ALL_READ;
}

/* If a sector is a wrong one it starts all over, and after too many of them it sets the drive right first. */
void disc_read(const struct cd_position *from, int32_t sectors, void *to) {
    enum { TOO_MANY = 21 };
    int wrong = 0;
    for (;;) {
        g_sector_wanted = CdPosToInt(from);
        VSync(3);
        while (!CdControl(DRIVE_READS, (const uint8_t *)from, NULL)) {}
        int end = read_on(sectors, to);
        if (end == ALL_READ) return;
        if (end == WRONG_SECTOR && ++wrong == TOO_MANY) {
            disc_recover(from);
            wrong = 0;
        }
    }
}

/* ---- the archive on the disc ----------------------------------------------------------------------------------------- */

/* Reads the archive's table, unless it is the one that is there already. */
void archive_open(const char *name) {
    speech_stop();
    if (!path_ends_differently(name, g_archive[0].name)) return;
    disc_path(name, g_archive_path);
    CdSearchFile(&g_archive_file, g_archive_path);
    uint8_t answer[8];
    do {
        const uint8_t mode[3] = {DRIVE_FAST};
        do CdControlB(DRIVE_SETS_MODE, mode, NULL);
        while (CdSync(0, answer) == DRIVE_ERROR);
        CdReadFile(g_archive_path, ADDRESS(g_archive), sizeof g_archive);
    } while (CdReadSync(0, answer) == -1);
    g_archive_count = ADDRESS(&g_archive[0].at);
    g_archive_files = ADDRESS(&g_archive[1]);
}

void archive_forget(void) { memset(g_archive[0].name, 0, sizeof g_archive[0].name); }

static const struct archive_entry *file_on_disc(const char *name) {
    return find(AT(const struct archive_entry, g_archive_files), *AT(const int32_t, g_archive_count), name);
}

int32_t archive_file_bytes(const char *name) {
    const struct archive_entry *file = file_on_disc(name);
    return file ? file->bytes : -1;
}

int32_t archive_file_bytes_too(const char *name) { return archive_file_bytes(name); }

/* 1 if there is such a file */
static int read_file(const char *name, void *to) {
    speech_stop();
    g_files_read++;
    const struct archive_entry *file = file_on_disc(name);
    if (!file) return 0;
    struct cd_position begin;
    CdIntToPos(CdPosToInt(&g_archive_file.position) + file->at / SECTOR_BYTES, &begin);
    disc_read(&begin, in_whole_sectors(file->bytes) / SECTOR_BYTES, to);
    return 1;
}

void archive_read(const char *name, void *to) { read_file(name, to); }

void archive_read_and_rest(const char *name, void *to) {
    if (read_file(name, to)) disc_rest();
}

/* ---- code and data with a place of their own ------------------------------------------------------------------------- */

/* The picture may still need what is there, and the console may remember instructions from there. */
static void clear_the_way(void) {
    speech_stop();
    if (g_title_shown) DrawSync(0);
    EnterCriticalSection();
    FlushCache();
    ExitCriticalSection();
}

void movie_region_load(const char *name) {
    clear_the_way();
    archive_open("sf.cdf");
    archive_read(name, AT(void, g_movie_region));
    port_overlay_loaded(name);
}

/* Whole sectors would be too long for its place, so it is read to somewhere else first. */
void level_program_load(const char *name) {
    clear_the_way();
    archive_open("sf.cdf");
    int32_t bytes = archive_file_bytes(name);
    void *program = heap_allocate(in_whole_sectors(bytes));
    archive_read(name, program);
    memcpy(AT(void, g_level_region), program, bytes);
    heap_free(program);
    port_overlay_loaded(name);
}

/* ---- the level's archive, in memory ---------------------------------------------------------------------------------- */

void level_archive_load(const char *name) {
    if (!name) {
        g_level_archive = g_level_archive_count = g_level_archive_size = 0;
        return;
    }
    speech_stop();
    archive_open("sf.cdf");
    g_level_archive_bytes = in_whole_sectors(archive_file_bytes(name));
    g_level_archive = ADDRESS(heap_allocate(g_level_archive_bytes));
    archive_read(name, AT(void, g_level_archive));
    g_level_archive_count = g_level_archive + offsetof(struct archive_entry, at);
    g_level_archive_size = g_level_archive + offsetof(struct archive_entry, bytes);
    g_level_archive_files = g_level_archive + sizeof(struct archive_entry);
}

void level_archive_free(void) {
    if (g_level_archive) heap_free(AT(void, g_level_archive));
    g_level_archive = g_level_archive_count = g_level_archive_files = 0;
}

static const struct archive_entry *file_in_memory(const char *name) {
    if (!g_level_archive_count) return NULL;
    return find(AT(const struct archive_entry, g_level_archive_files), *AT(const int32_t, g_level_archive_count), name);
}

void *level_archive_find(const char *name) {
    const struct archive_entry *file = file_in_memory(name);
    return file ? AT(void, g_level_archive + file->at) : NULL;
}

int32_t level_archive_file_bytes(const char *name) {
    const struct archive_entry *file = file_in_memory(name);
    return file ? file->bytes : 0;
}

int32_t level_archive_has(const void *file) {
    if (!g_level_archive_count || !g_level_archive) return 0;
    int32_t at = ADDRESS(file), begin = g_level_archive, bytes = *AT(const int32_t, g_level_archive_size);
    return at >= begin && at < begin + bytes;
}
