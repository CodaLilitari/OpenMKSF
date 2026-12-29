/* What the sound driver plays from: its timer, its files and the memory of the sound chip.
 *
 * Both sorts of files begin with 2 KB that say how many samples or sequences there are, and which. The samples themselves go
 * through two buffers into the chip's memory; the sequences stay where they were read to.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "sound_files.h"

#include "chip_voices.h"
#include "chip_volumes.h"
#include "disc_files.h"
#include "heap.h"
#include "library.h"
#include "playing_sequences.h"
#include "process.h"
#include "sound_banks.h"
#include "sound_driver.h"

/* ---- starting -------------------------------------------------------------------------------------------------------- */

#define SOUND_TIMER 0xF2000002u                         /* the console's third counter, as the BIOS calls it */

/* The timer counts to this, once for every tick. Whoever wrote it took a step of the timer to be 240 nanoseconds. It is 236, so
 * there are 122 ticks in a second for 120 that are asked for. */
uint32_t sound_timer_length(uint32_t ticks) { return 100000000 / (24 * ticks); }

void sound_timer_start(uint32_t ticks) {
    enum { AT_ITS_END = 2, CALLS_FUNCTION = 0x1000, INTERRUPTS = 0x1000 };
    EnterCriticalSection();
    g_sound_timer_event = OpenEvent(SOUND_TIMER, AT_ITS_END, CALLS_FUNCTION, FUNCTION(driver_on_timer));
    EnableEvent(g_sound_timer_event);
    SetRCnt(SOUND_TIMER, sound_timer_length(ticks), INTERRUPTS);
    StartRCnt(SOUND_TIMER);
    ExitCriticalSection();
}

void sound_timer_stop(void) {
    EnterCriticalSection();
    StopRCnt(SOUND_TIMER);
    DisableEvent(g_sound_timer_event);
    CloseEvent(g_sound_timer_event);
    ExitCriticalSection();
}

void sound_start(void) {
    const struct driver_setup setup = {
        .open = FUNCTION(sound_file_open),
        .read = FUNCTION(sound_file_read),
        .seek = FUNCTION(sound_file_seek),
        .size = FUNCTION(sound_file_size),
        .close = FUNCTION(sound_file_close),
        .transfer = FUNCTION(sample_transfer),
        .volume_curve = ADDRESS(g_volume_curve),
        .pan_curve = ADDRESS(g_pan_curve),
        .ticks = SOUND_TICKS,
        .own_timer = 0,
        .watches_voices = 1,
    };
    driver_set_up(&setup);
    sound_timer_start(SOUND_TICKS);
}

/* What is there in every level: the instruments, the table of sequences and the first set of samples */
void sound_files_load(void) {
    enum { FIRST_SAMPLE_AT = 0x1010 };                  /* the chip uses the first 4 KB of its memory itself */
    g_instrument_file = ADDRESS(g_instrument_file_name);
    g_sequence_table_file = ADDRESS(g_sequence_table_file_name);
    int32_t bytes = instruments_bytes(g_instrument_file_name);
    instruments_load(g_instrument_file_name, ADDRESS(g_instrument_memory), bytes);
    sequence_table_bytes(driver_state(), g_sequence_table_file);
    sequence_table_load(driver_state(), g_sequence_table_file, 0, ADDRESS(g_sequence_table_memory));
    g_level_samples_at = FIRST_SAMPLE_AT;
    g_level_samples_at += sample_set_load("permsfx.lcd", 0, FIRST_SAMPLE_AT);
    music_volume_set(g_music_volume);
    effects_volume_set(g_effects_volume);
}

void sound_end(void) {
    sound_timer_stop();
    driver_end();
}

/* ---- samples --------------------------------------------------------------------------------------------------------- */

enum { HEAD_BYTES = 2048 };                             /* how many there are in the file, then their numbers, 16 bits each */

uint32_t sample_file_load(const char *file, uint32_t at, uint16_t *count, uint16_t numbers[128], uint16_t places[128],
                          int32_t most, int32_t again) {
    uint16_t *head = heap_allocate(HEAD_BYTES);
    int32_t open = sound_file_open(file, 0);
    sound_file_read(head, 1, HEAD_BYTES, open);
    uint32_t to = at;
    int32_t loaded = 0;
    for (int32_t i = 0; i < head[0] && loaded < most; i++) {
        uint16_t sample = head[1 + i];
        uint32_t bytes = chip_sample_bytes(sample);
        if (chip_sample_place(sample) && !again) {
            sound_file_skip(open, bytes, 1);
            continue;
        }
        numbers[loaded] = sample;
        places[loaded] = to >> 3;
        loaded++;
        sample_transfer(open, to, bytes);
        chip_sample_put(sample, to);
        to += bytes;
    }
    heap_free(head);
    sound_file_close(open);
    *count = loaded;
    return to - at;
}

uint32_t sample_set_load(const char *file, int32_t set, uint32_t at) {
    struct sample_set *it = &g_sample_sets[set];
    return sample_file_load(file, at, &it->count, it->numbers, it->places, MOST_IN_A_SET, 1);
}

/* The sample that has just been taken off the end of a set: if another set has it too, it is played from there now. */
int32_t sample_also_in(const struct sample_set *set, const struct sample_set *other) {
    if (set == other) return 0;
    for (int32_t i = other->count - 1; i >= 0; i--) {
        if (other->numbers[i] != set->numbers[set->count]) continue;
        chip_sample_put(other->numbers[i], other->places[i] << 3);
        return 1;
    }
    return 0;
}

/* In the end the driver forgets each sample, even one that another set still has. The game never gets here. */
void sample_set_drop(int32_t set) {
    enum { SETS_TO_LOOK_THROUGH = 6 };                  /* there are only four */
    struct sample_set *it = &g_sample_sets[set];
    while (it->count) {
        it->count--;
        for (int i = 0; i < SETS_TO_LOOK_THROUGH; i++) sample_also_in(it, g_sample_sets + i);
        chip_sample_put(it->numbers[it->count], 0);
    }
}

void sample_sets_drop(void) { instruments_drop_samples(0, 1024); }

void sample_transfer_begin(void) { g_transfer_begins = 1; }

/* Reads the next piece of the file into one buffer while the chip still takes what is in the other. Then it is its turn. */
void sample_transfer_piece(int32_t file, int32_t bytes, uint32_t to) {
    int buffer = !g_transfer_begins && g_transfer_buffer;
    uint8_t *piece = g_transfer_buffers[buffer];
    sound_file_read(piece, bytes, 1, file);
    if (!g_transfer_begins) SpuIsTransferCompleted(1);
    SpuSetTransferStartAddr(to);
    SpuWrite(ADDRESS(piece), bytes);
    g_transfer_buffer = !buffer;
    g_transfer_begins = 0;
}

int32_t sample_transfer(int32_t file, uint32_t to, int32_t bytes) {
    enum { PIECE = sizeof g_transfer_buffers[0] };
    int32_t left = bytes;
    g_transfer_begins = 1;
    for (; left >= PIECE; left -= PIECE, to += PIECE) sample_transfer_piece(file, PIECE, to);
    if (left) sample_transfer_piece(file, left, to);
    SpuIsTransferCompleted(1);
    return bytes;
}

/* ---- sequences ------------------------------------------------------------------------------------------------------- */

int32_t sequence_file_load(const char *file, void *to, uint16_t *count, uint16_t numbers[128], ref tables[128], ref tracks[128],
                           int32_t most) {
    enum { MOST_IN_A_FILE = 121 };
    void *in_archive = level_archive_find(file), *data = in_archive ? in_archive : to;
    int32_t open = NO_SOUND_FILE, bytes = 0;
    if (!in_archive) {
        open = sound_file_open(file, 0);
        bytes = sound_file_size(open);
        sound_file_read(data, 1, bytes, open);
    }
    /* The driver makes its tables of the tracks where the numbers are, so these have to go somewhere else meanwhile. */
    uint16_t *head = heap_allocate(HEAD_BYTES);
    memcpy(head, data, HEAD_BYTES);
    ref table = ADDRESS(data), track = table + HEAD_BYTES;
    int32_t loaded = 0;
    for (int32_t i = 0; i < head[0] && loaded < most; i++) {
        uint16_t sequence = head[1 + i];
        numbers[loaded] = sequence;
        tables[loaded] = table;
        tracks[loaded] = track;
        uint32_t table_bytes = sequence_table_of_tracks_bytes(sequence);
        track += sequence_use(sequence, table, track);
        table += table_bytes;
        if (loaded >= MOST_IN_A_FILE) fault(0xDEAD);
        loaded++;
    }
    *count = loaded;
    heap_free(head);
    if (!in_archive) sound_file_close(open);
    return bytes;
}

int32_t sequence_set_load(const char *file, int32_t set, void *to) {
    struct sequence_set *it = &g_sequence_sets[set];
    return sequence_file_load(file, to, &it->count, it->numbers, it->tables, it->tracks, MOST_IN_A_SET);
}

/* The same as sample_also_in, for sequences. Nobody calls it. */
int32_t sequence_also_in(const struct sequence_set_before *set, const struct sequence_set_before *other) {
    if (set == other) return 0;
    for (int32_t i = other->set.count - 1; i >= 0; i--) {
        if (other->set.numbers[i] != set->set.numbers[set->set.count]) continue;
        sequence_use(other->set.numbers[i], other->set.tables[i], other->set.tracks[i]);
        return 1;
    }
    return 0;
}

void sequence_sets_drop(void) { sequences_drop(0, 1024); }
void sequence_sets_drop_all(void) { sequence_sets_drop(); }

/* ---- files as the driver wants them ---------------------------------------------------------------------------------- */

/* All of the file is read at once. There can be only one. */
int32_t sound_file_open(const char *name, ref mode) {
    (void)mode;
    archive_open("sf.cdf");
    g_sound_file_bytes = archive_file_bytes_too(name);
    g_sound_file = ADDRESS(heap_allocate(in_whole_sectors(g_sound_file_bytes)));
    g_sound_file_at = 0;
    archive_read(name, AT(void, g_sound_file));
    g_sound_file_unread = 0;
    return THE_SOUND_FILE;
}

int32_t sound_file_read(void *to, int32_t bytes, int32_t times, int32_t file) {
    if (file == NO_SOUND_FILE) return 0;
    int32_t all = bytes * times;
    uint8_t *out = to;
    for (int32_t i = 0; i < all; i++) out[i] = *AT(const uint8_t, g_sound_file + g_sound_file_at++);
    return all;
}

/* Nobody needs these two: files are only read from the beginning to the end. */
int32_t sound_file_seek(int32_t file, int32_t bytes, int32_t from) {
    (void)file, (void)bytes, (void)from;
    return 0;
}

int32_t sound_file_skip(int32_t file, int32_t bytes, int32_t from) {
    if (!file) return -1;
    sound_file_seek(file, bytes, from);
    return 0;
}

int32_t sound_file_size(int32_t file) {
    (void)file;
    return g_sound_file_bytes;
}

int32_t sound_file_close(int32_t file) {
    if (file == NO_SOUND_FILE) return 0;
    heap_free(AT(void, g_sound_file));
    return 1;
}

/* ---- the driver, called by number ------------------------------------------------------------------------------------ */

void game_reverb(int32_t mode, int16_t left, int16_t right, int32_t delay, int32_t feedback) {
    chip_set_reverb(mode, left, right, delay, feedback);
}

void game_reverb_depth(int16_t left, int16_t right) { chip_set_reverb_depth(left, right); }

void game_sequence_play(int32_t sequence) { sequence_play_alone(sequence); }

void game_sequence_play_at(int32_t sequence, int32_t volume, int32_t pan) {
    struct sound_how how = {{{0}}};
    how.what = SOUND_VOLUME | SOUND_PAN;
    how.volume = volume;
    how.pan = pan;
    sequence_play_alone_as(sequence, &how);
}

void game_sequence_play_echoing(int32_t sequence, int32_t volume, int32_t pan) {
    struct sound_how how = {{{0}}};
    how.what = SOUND_VOLUME | SOUND_PAN | SOUND_REVERB;
    how.volume = volume;
    how.pan = pan;
    how.reverb = 127;
    sequence_play_alone_as(sequence, &how);
}

void game_sequence_silence(int32_t sequence) { sequence_stop(sequence); }
void game_sequences_silence(void) { sequences_stop(); }
void game_sequence_hold(int32_t sequence) { sequence_hold(sequence, 1); }
void game_sequence_go_on(int32_t sequence) { sequence_go_on(sequence); }

/* Music and effects fade at once. Afterwards the notes that were cut off sound again. */
void game_sequences_hold(void) { sequences_hold(1, 3); }
void game_sequences_go_on(void) { sequences_go_on(1); }
