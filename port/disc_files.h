/* Files from the disc: all but the movies are in one archive, SF.CDF.
 *
 * An archive begins with a table. Its first row has the archive's own name, the number of its files and its size, and then
 * there is a row for each file: its name, where in the archive it begins, and its size (docs/disc-notes.md). Files of an
 * archive can be archives themselves. The one with the things of a level is read whole as the level begins and stays in
 * memory, so whoever wants a file looks there first.
 *
 * A name is asked for with sf.cdf open. A name that is not there is no error: nothing is read then.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKSF_DISC_FILES_H
#define MKSF_DISC_FILES_H

#include "game.h"

enum { NAME_LENGTH = 12, SECTOR_BYTES = 2048, SECTOR_WORDS = 515 };             /* the words include where it is */

struct archive_entry {
    char name[12];                                      /* no 0 at the end if it takes all 12 */
    int32_t at;                                         /* in the first row: how many files there are */
    int32_t bytes;                                      /* and the size of the archive */
};

/* What the drive reads for so many bytes */
static inline int32_t in_whole_sectors(int32_t bytes) { return (bytes + SECTOR_BYTES - 1) & ~(SECTOR_BYTES - 1); }

/* A sector as the drive gives it, with where on the disc it is in front */
struct disc_sector { struct cd_position position; uint32_t kind[2], data[512]; };

/* ---- the drive -------------------------------------------------------------------------------------------------------- */

enum {                                                  /* commands */
    DRIVE_GOES_TO = 2, DRIVE_READS = 6, DRIVE_PAUSES = 9, DRIVE_FILTERS = 13, DRIVE_SETS_MODE = 14, DRIVE_TELLS_PLACE = 17,
    DRIVE_SEEKS = 21,
    DRIVE_STREAMS = 27                                  /* reads on whatever happens: for sound and movies */
};
enum {                                                  /* modes */
    DRIVE_ONE_CHANNEL = 0x08,                           /* only the sound that DRIVE_FILTERS has asked for */
    DRIVE_WHOLE_SECTORS = 0x20,                         /* with the place in front */
    DRIVE_PLAYS_SOUND = 0x40,                           /* that of sectors with sound */
    DRIVE_FAST = 0x80                                   /* twice as fast as music */
};
enum { DRIVE_HAS_DATA = 1, DRIVE_DONE = 2, DRIVE_ERROR = 5 };                   /* what CdReady and CdSync answer */

/* ---- the archive on the disc ----------------------------------------------------------------------------------------- */

DATA(8010f108, struct cd_file g_archive_file)           /* where it is on the disc */
DATA(8010f120, struct disc_sector g_sector)             /* the last one read */
DATA(8010f930, struct archive_entry g_archive[512])     /* its table */
DATA(80113a00, char g_archive_path[256])                /* its name as the disc has it: \SF.CDF;1 */
DATA(800b4f30, REF(int32_t) g_archive_count)            /* into the table's first row */
DATA(800b4f3c, REF(struct archive_entry) g_archive_files)                       /* the second */
DATA(800b4530, int32_t g_files_read)                    /* counted, but nobody reads it */
DATA(800b4f38, int32_t g_sector_wanted)
DATA(800b4f28, int32_t g_sector_read)

/* 80021974 */ int32_t names_differ(const char *a, const char *b);  /* 0 if they are the same but for capitals */
/* 800219e4 */ int32_t path_ends_differently(const char *path, const char *name);  /* the same for what is behind the last \ */
/* 80021f04 */ void archive_open(const char *name);
/* 80021a34 */ void archive_forget(void);  /* so that the next archive_open reads the table again. Nobody calls it. */
/* 80021e6c */ int32_t archive_file_bytes(const char *name);  /* -1 if it is not there */
/* 8002217c */ int32_t archive_file_bytes_too(const char *name);  /* the same */
/* 80021c34 */ void archive_read(const char *name, void *to);  /* whole sectors */
/* 80021d4c */ void archive_read_and_rest(const char *name, void *to);
/* 80021ae8 */ void disc_read(const struct cd_position *from, int32_t sectors, void *to);  // sectors: 0 to 256
/* 80021a5c */ void disc_recover(const struct cd_position *at);  /* after 20 sectors that were not the ones it wanted */
/* 80021fd0 */ void disc_rest(void);  /* stops reading */

/* ---- code and data with a place of their own ------------------------------------------------------------------------------------------ */

DATA(80011870, ref g_movie_region)                      /* for movilib.ovr, the movie player, or mot_base.ovr, motions */
DATA(80011878, ref g_level_region)                      /* for the program of a level */

/* 8002203c */ void movie_region_load(const char *name);
/* 800220bc */ void level_program_load(const char *name);

/* ---- the level's archive, in memory ------------------------------------------------------------------------------------------------------ */

DATA(800b4f2c, REF(struct archive_entry) g_level_archive)                       /* 0 if there is none */
DATA(800b4f24, int32_t g_level_archive_bytes)           /* in whole sectors; nobody reads it */
DATA(800b453c, REF(int32_t) g_level_archive_count)      /* all three into the first rows of its table */
DATA(800b4540, REF(int32_t) g_level_archive_size)
DATA(800b4544, REF(struct archive_entry) g_level_archive_files)

/* 800222ac */ void level_archive_load(const char *name);  /* NULL: this level has none */
/* 80022480 */ void level_archive_free(void);
/* 80022348 */ void *level_archive_find(const char *name);  /* the file, or NULL */
/* 800223e4 */ int32_t level_archive_file_bytes(const char *name);  /* 0 if it is not there */
/* 800224b0 */ int32_t level_archive_has(const void *file);  /* is it in there, so that it must not be freed? */

#endif
