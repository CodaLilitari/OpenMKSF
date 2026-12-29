/* What the sound driver plays from: its timer, its files and the memory of the sound chip.
 *
 * Midway's driver plays sequences. A sequence is a list of notes, for a piece of music as well as for a footstep, and a
 * note is played with a sample. The game loads
 *
 *     mkmsf.wmd   which instruments there are                                        at the start
 *     mkmsf.wsd   the table of all sequences
 *     *.lcd       samples, for the memory of the sound chip: 2 KB with their number and numbers, then the samples
 *     *.lsd       sequences, put together the same way
 *
 * permsfx.lcd and permsfx.lsd are always there; each level has one of each besides.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKSF_SOUND_FILES_H
#define MKSF_SOUND_FILES_H

#include "game.h"

/* ---- starting ------------------------------------------------------------------------------------------------------------------- */

enum { SOUND_TICKS = 120 };                             /* a second */

DATA(800b4528, uint8_t g_effects_volume)                /* 0 to 127, as the player set them */
DATA(800b4529, uint8_t g_music_volume)                  /* movies are softer, speech more so */
DATA(800b452c, int32_t g_sound_timer_event)
DATA(8009b6ec, uint8_t g_volume_curve[128])             /* for the driver: how loud each volume is */
DATA(8009b76c, int16_t g_pan_curve[128])                /* and each place between left and right: a quarter of a sine */
DATA(801075b0, uint8_t g_instrument_memory[15808])      /* what the driver keeps of mkmsf.wmd */
DATA(8010b370, uint8_t g_sequence_table_memory[4400])   /* and of mkmsf.wsd */
DATA(80010dc0, char g_instrument_file_name[12])         /* mkmsf.wmd */
DATA(80010dcc, char g_sequence_table_file_name[12])     /* mkmsf.wsd */
DATA(800b4f00, REF(const char) g_instrument_file)       /* where these names are */
DATA(800b4f04, REF(const char) g_sequence_table_file)

/* 80020d04 */ void sound_start(void);
/* 80020da0 */ void sound_files_load(void);
/* 80020c0c */ uint32_t sound_timer_length(uint32_t ticks);  /* of one of so many ticks a second */  // ticks: 1 to 1000
/* 80020c3c */ void sound_timer_start(uint32_t ticks);  // ticks: 1 to 1000
/* 80020cb8 */ void sound_timer_stop(void);  /* nobody calls it */
GONE(80020eec, "nothing calls it; it would stop the timer and the driver")

/* ---- samples ---------------------------------------------------------------------------------------------------------------------- */

/* The samples of a file, each with its place in the sound chip's memory, in units of 8 bytes */
struct sample_set { uint16_t count, numbers[128], places[128]; };
enum { MOST_IN_A_SET = 128 };

DATA(8010c4a0, struct sample_set g_sample_sets[4])      /* sample_set_drop looks through six: the last two are not there */
DATA(800b4f44, uint32_t g_level_samples_at)             /* where in the chip's memory the permanent ones end */

/* 800210c0 */ uint32_t sample_file_load(const char *file, uint32_t at, uint16_t *count, uint16_t numbers[128], uint16_t places[128], int32_t most, int32_t again);  /* gives how many bytes they took. Those that are there already are left out, unless `again` is set. */  // most: 0 to 128
/* 80021254 */ uint32_t sample_set_load(const char *file, int32_t set, uint32_t at);  // set: 0 to 3
/* 80021334 */ void sample_set_drop(int32_t set);  /* only for level_samples_change, which nobody calls */  // set: 0 to 3
/* 800212b0 */ int32_t sample_also_in(const struct sample_set *set, const struct sample_set *other);  /* the last sample of a set is to be taken from another one, if it is there too */
GONE(800213e8, "nothing calls it; it would have the driver forget all samples")

/* Two buffers take turns: one is filled from the file while the other goes to the sound chip. */
DATA(8010e108, uint8_t g_transfer_buffers[2][2048])
DATA(800b4f08, int32_t g_transfer_buffer)               /* the one that is next */
DATA(800b4f0c, int32_t g_transfer_begins)               /* there is nothing to wait for yet */

/* 8002179c */ void sample_transfer_begin(void);
/* 800217dc */ void sample_transfer_piece(int32_t file, int32_t bytes, uint32_t to);  // bytes: 0 to 2048
/* 800218e0 */ int32_t sample_transfer(int32_t file, uint32_t to, int32_t bytes);  /* the driver calls it as well */  // bytes: 0 to 100000

/* ---- sequences ------------------------------------------------------------------------------------------------------------------------ */

/* The sequences of a file, each with the place of the table of its tracks and of the tracks themselves */
struct sequence_set { uint16_t count, numbers[128], pad; ref tables[128], tracks[128]; };
struct sequence_set_before { uint32_t unknown; struct sequence_set set; };      /* as sequence_also_in knows it, which nobody calls */

DATA(8010cca8, struct sequence_set g_sequence_sets[4])

/* 8002140c */ int32_t sequence_file_load(const char *file, void *to, uint16_t *count, uint16_t numbers[128], ref tables[128], ref tracks[128], int32_t most);  /* gives how many bytes of `to` they took: none if the file is in the level's archive, where they stay */  // most: 0 to 128
/* 8002165c */ int32_t sequence_set_load(const char *file, int32_t set, void *to);  // set: 0 to 3
/* 800216c8 */ int32_t sequence_also_in(const struct sequence_set_before *set, const struct sequence_set_before *other);
/* 80021758 */ void sequence_sets_drop(void);
/* 8002177c */ void sequence_sets_drop_all(void);  /* the same */

/* ---- files as the driver wants them --------------------------------------------------------------------------------------------------- */

/* One file of the archive can be open at a time. All of it is in memory then. */
enum { NO_SOUND_FILE = -1, THE_SOUND_FILE = 2 };
DATA(800b4f14, int32_t g_sound_file_bytes)
DATA(800b4f18, REF(uint8_t) g_sound_file)
DATA(800b4f1c, int32_t g_sound_file_at)                 /* how far it is read */
DATA(800b4f20, int32_t g_sound_file_unread)             /* set to 0, but nobody reads it */

/* 8002219c */ int32_t sound_file_open(const char *name, ref mode);
/* 80022200 */ int32_t sound_file_read(void *to, int32_t bytes, int32_t times, int32_t file);  // bytes: 0 to 2048, times: 0 to 2048, file: -1 to 2
/* 800222a4 */ int32_t sound_file_seek(int32_t file, int32_t bytes, int32_t from);  /* does nothing */
/* 800217ac */ int32_t sound_file_skip(int32_t file, int32_t bytes, int32_t from);  /* nor does this */
/* 80022294 */ int32_t sound_file_size(int32_t file);
/* 8002225c */ int32_t sound_file_close(int32_t file);

/* ---- the driver, called by number ---------------------------------------------------------------------------------------------------------- */

/* The rest of the game goes through game_sounds.h. Of these only those for all sequences are used, by the pause. */
GONE(80020f14, "nothing calls it; it would give the chip another reverb, as level_reverb does")
/* 80020f48 */ void game_reverb_depth(int16_t left, int16_t right);
/* 80020f74 */ void game_sequence_play(int32_t sequence);
/* 80020f94 */ void game_sequence_play_at(int32_t sequence, int32_t volume, int32_t pan);
/* 80020fc4 */ void game_sequence_play_echoing(int32_t sequence, int32_t volume, int32_t pan);
/* 80020ffc */ void game_sequence_silence(int32_t sequence);
/* 8002103c */ void game_sequence_hold(int32_t sequence);
/* 8002105c */ void game_sequence_go_on(int32_t sequence);
/* 8002101c */ void game_sequences_silence(void);
/* 8002107c */ void game_sequences_hold(void);
/* 800210a0 */ void game_sequences_go_on(void);

#endif
