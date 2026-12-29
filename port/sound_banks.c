/* What the sound driver can play, and with what: it reads the table of all sequences and the instruments, notes where in memory a
 * sequence is, and lays out the lists of all that can play at once.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "sound_banks.h"

#include "playing_sequences.h"
#include "sequence_tracks.h"

/* `to` is a power of 2. */
static uint32_t round_up(uint32_t number, uint32_t to) { return (number + to - 1) & ~(to - 1); }

/* ---- the table of sequences ------------------------------------------------------------------------------------------ */

CHECK_WITH(sequence_table_fault, "g_sequence_table_on_fault=instrument_file_set_on_fault")
void sequence_table_fault(int32_t fault) {
    if (g_sequence_table_on_fault) CALL(g_sequence_table_on_fault, g_sequence_table_fault_argument, fault);
}

void sequence_table_set_on_fault(ref function, uint32_t argument) {
    g_sequence_table_on_fault = function;
    g_sequence_table_fault_argument = argument;
}

CHECK_WITH(sequence_table_file_open, "g_driver_files.open=sound_file_seek")
int32_t sequence_table_file_open(void) {
    if (!g_sequence_table_file_users) {
        g_sequence_table_file_open = driver_file_open(AT(const char, g_sequence_table_name));
        if (!g_sequence_table_file_open) {
            sequence_table_fault(FILE_NOT_OPENED);
            return 0;
        }
    }
    g_sequence_table_file_users++;
    return 1;
}

void sequence_table_file_close(void) {
    if (g_sequence_table_file_users == 1) driver_file_close(g_sequence_table_file_open);
    if (g_sequence_table_file_users > 0) g_sequence_table_file_users--;
}

/* Opens the file and reads its head. */
static int read_table_head(REF(struct sound_state) state, REF(const char) name) {
    enum { FROM_THE_BEGINNING = 0 };
    const int32_t bytes = sizeof g_sequence_table_head;
    g_sequence_table_name = name;
    g_sequence_table_state = state;
    if (!state) return 0;
    if (!sequence_table_file_open()) {
        sequence_table_fault(FILE_NOT_OPENED);
    } else if (driver_file_seek(g_sequence_table_file_open, 0, FROM_THE_BEGINNING)) {
        sequence_table_fault(FILE_NOT_THAT_LONG);
    } else if (driver_file_read(&g_sequence_table_head, bytes, g_sequence_table_file_open) != bytes) {
        sequence_table_fault(FILE_NOT_READ);
    } else {
        return 1;
    }
    return 0;
}

CHECK_WITH(sequence_table_bytes, "g_driver_files.seek=sound_file_size")
uint32_t sequence_table_bytes(REF(struct sound_state) state, REF(const char) name) {
    if (!read_table_head(state, name)) return 0;
    uint32_t bytes = g_sequence_table_head.bytes;
    sequence_table_file_close();
    return bytes;
}

CHECK_WITH(sequence_table_load, "g_driver_files.read=sound_file_seek")
CHECK_WITH(sequence_table_load, "g_driver_files.open=driver_has_begun", "g_driver_files.read=sound_file_size",
           "g_sound_file_bytes=32", "g_sequence_table_head.packed=1", "g_unpacker=sound_file_seek")
uint32_t sequence_table_load(REF(struct sound_state) state, REF(const char) name, int32_t leaves_open, ref memory) {
    const struct sound_file_head *head = &g_sequence_table_head;
    g_sequence_table_is_loaded = 0;
    if (!read_table_head(state, name)) return 0;
    uint32_t bytes = head->bytes, bytes_in_file = head->packed ? head->packed_bytes : bytes;
    AT(struct instrument_file_head, AT(const struct sound_state, state)->file)->sequences = memory;
    g_sequence_count = head->sequences;
    if (head->packed) {
        if (driver_unpack(head->packed, AT(const char, name), sizeof *head, AT(void, memory), bytes) < 0) return 0;
    } else if ((uint32_t)driver_file_read(AT(void, memory), bytes, g_sequence_table_file_open) != bytes) {
        sequence_table_fault(FILE_NOT_READ);
        return 0;
    }
    g_sequences_at = sizeof *head + bytes_in_file;
    if (leaves_open != 1) sequence_table_file_close();
    g_sequence_table_is_loaded = 1;
    return bytes;
}

void sequence_table_drop(void) {
    sequence_table_file_close();
    g_sequence_table_is_loaded = 0;
}

/* ---- sequences ------------------------------------------------------------------------------------------------------- */

int32_t sequence_count(void) { return g_sequence_count; }
int32_t sequence_exists(int32_t sequence) { return sequence >= 0 && sequence < g_sequence_count; }

static struct sequence_row *row_in(REF(struct sound_state) state, int32_t sequence) {
    ref rows = AT(const struct instrument_file_head, AT(const struct sound_state, state)->file)->sequences;
    return AT(struct sequence_row, rows) + sequence;
}

/* NULL if there is no such sequence */
static struct sequence_row *row_of(int32_t sequence) {
    return g_sequence_table_is_loaded && sequence_exists(sequence) ? row_in(g_sequence_table_state, sequence) : NULL;
}

/* The same, also if it has more tracks than can play */
static struct sequence_row *row_to_play(int32_t sequence) {
    struct sequence_row *row = row_of(sequence);
    return row && row->tracks <= g_most_tracks_of_sequence ? row : NULL;
}

uint32_t sequence_table_of_tracks_bytes(int32_t sequence) {
    const struct sequence_row *row = row_to_play(sequence);
    return row ? round_up(row->tracks * sizeof(struct loaded_track), 8) : 0;
}

uint32_t sequence_use(int32_t sequence, REF(struct loaded_track) table, ref tracks) {
    struct sequence_row *row = row_to_play(sequence);
    if (!row) return 0;
    uint32_t bytes = row->bytes;
    int32_t count = row->tracks;
    row->loaded = table;
    for (int32_t i = 0; i < count; i++) {
        struct loaded_track *track = AT(struct loaded_track, table) + i;
        const struct track_head *head = AT(const struct track_head, tracks);
        track->head = tracks;
        track->labels = tracks + sizeof *head;
        track->data = track->labels + head->label_count * sizeof(uint32_t);
        tracks = track->data + head->bytes;
    }
    return bytes;
}

int32_t sequence_is_loaded(int32_t sequence) { return sequence_exists(sequence) && row_in(g_sound_state, sequence)->loaded; }

int32_t sequence_is_there(int32_t sequence) {
    const struct sequence_row *row = row_of(sequence);
    return row && row->loaded;
}

int32_t sequence_drop(int32_t sequence) {
    struct sequence_row *row = row_of(sequence);
    if (!row || !row->loaded) return 0;
    row->loaded = 0;
    return 1;
}

int32_t sequences_drop(int32_t first, int32_t count) {
    if (!g_sequence_table_is_loaded || !count) return 0;
    for (int32_t i = 0; i < count; i++) sequence_drop(first + i);
    return 1;
}

/* ---- the driver's memory --------------------------------------------------------------------------------------------- */

REF(struct sound_state) driver_state(void) { return g_sound_state; }
ref driver_memory(void) { return g_driver_memory; }
ref driver_memory_end(void) { return g_driver_memory_end; }

void driver_memory_clear(void *memory, int32_t bytes) { memset(memory, 0, bytes); }

CHECK_WITH(driver_memory_done, "g_driver_memory_is_own=1", "g_driver_memory=0x80150000")
void driver_memory_done(void) {
    if (!g_driver_memory_is_own) return;
    if (g_driver_memory) driver_memory_return(g_driver_memory);
    g_driver_memory = 0;
    g_driver_memory_is_own = 0;
}

/* Behind the samples come the lists of what can play, and what each sequence and each track has besides. This gives where all of
 * that ends. If it only measures, the state gets where each list begins, but nothing is written there. */
static ref lay_out_lists(struct sound_state *state, ref at, int measures) {
    state->sequence_list = at;
    state->track_list = state->sequence_list + g_most_sequences * sizeof(struct playing_sequence);
    state->voice_list = state->track_list + g_most_tracks * sizeof(struct playing_track);
    state->listener_list = state->voice_list + state->most_voices * sizeof(struct playing_voice);
    state->most_tracks = g_most_tracks_of_sequence;
    state->most_calls = g_most_calls_of_track;
    at = state->listener_list + g_most_listeners * sizeof(struct sequence_listener);
    for (uint32_t i = 0; i < g_most_sequences; i++) {
        ref gates = at, counters = round_up(gates + g_gates_of_sequence, 4);
        ref tracks = round_up(counters + g_counters_of_sequence, 4);
        at = round_up(tracks + state->most_tracks, 4);
        if (measures) continue;
        struct playing_sequence *sequence = AT(struct playing_sequence, state->sequence_list) + i;
        sequence->gates = gates;
        sequence->counters = counters;
        sequence->track_list = tracks;
        memset(AT(uint8_t, tracks), NO_TRACK, state->most_tracks);
    }
    for (uint32_t i = 0; i < g_most_tracks; i++) {
        ref calls = at;
        at = calls + state->most_calls * sizeof(ref);
        if (measures) continue;
        struct playing_track *track = AT(struct playing_track, state->track_list) + i;
        track->number = i;
        track->calls = calls;
        track->calls_end = at;
    }
    for (int i = 0; i < state->most_voices && !measures; i++) {
        struct playing_voice *voice = AT(struct playing_voice, state->voice_list) + i;
        voice->output = OUTPUT_CHIP;
        voice->number = i;
    }
    return round_up(at, 4);
}

/* ---- instruments ----------------------------------------------------------------------------------------------------- */

CHECK_WITH(instrument_file_fault, "g_instrument_file_on_fault=sequence_table_set_on_fault")
void instrument_file_fault(int32_t fault) {
    if (g_instrument_file_on_fault) CALL(g_instrument_file_on_fault, g_instrument_file_fault_argument, fault);
}

void instrument_file_set_on_fault(ref function, uint32_t argument) {
    g_instrument_file_on_fault = function;
    g_instrument_file_fault_argument = argument;
}

int32_t instruments_are_loaded(void) { return g_instruments_are_loaded != 0; }

static const struct instrument_bank *bank(void) {
    return g_sound_state ? AT(const struct instrument_bank, AT(const struct sound_state, g_sound_state)->instruments) : NULL;
}
int32_t instrument_count(void) { return bank() ? bank()->instruments : 0; }
int32_t instrument_zone_count(void) { return bank() ? bank()->zones : 0; }
int32_t instrument_sample_count(void) { return bank() ? bank()->samples : 0; }

static int read_piece(void *to, int32_t bytes) {
    if (driver_file_read(to, bytes, g_instrument_file_open) == bytes) return 1;
    instrument_file_fault(FILE_NOT_READ);
    return 0;
}

enum { BYTES_OF_BANK = offsetof(struct instrument_bank, memory) };              /* as much as the file has */

/* Opens the file and reads what comes before the instruments. 0 if it is not the right one. */
static int read_instrument_heads(const char *name) {
    const struct sound_file_head *head = &g_instrument_file_head.head;
    g_instrument_file_open = driver_file_open(name);
    if (!g_instrument_file_open) {
        instrument_file_fault(FILE_NOT_OPENED);
        return 0;
    }
    g_sound_state = ADDRESS(&g_the_sound_state);
    g_the_sound_state.time = ADDRESS(&g_driver_time);
    g_the_sound_state.file = ADDRESS(&g_instrument_file_head);
    g_the_sound_state.instruments = ADDRESS(&g_instrument_bank);
    g_the_sound_state.most_voices = g_most_voices;
    return read_piece(&g_instrument_file_head, sizeof *head) && head->mark == INSTRUMENT_FILE_MARK && head->version == 2 &&
           read_piece(&g_instrument_bank, BYTES_OF_BANK);
}

CHECK_WITH(instruments_bytes, "g_driver_files.read=sound_file_seek")
int32_t instruments_bytes(const char *name) {
    enum { ANYWHERE = 8 };                              /* So there is room to begin at a multiple of 8. */
    if (!name || !read_instrument_heads(name)) return 0;
    driver_file_close(g_instrument_file_open);
    g_instrument_bank.memory = ANYWHERE;
    return lay_out_lists(&g_the_sound_state, ANYWHERE + g_instrument_file_head.head.bytes, 1);
}

/* Tells both outputs that there are instruments now, or that they go. */
static void outputs_tell(int what) {
    for (int output = OUTPUT_NONE; output <= OUTPUT_CHIP; output++) CALL(AT(const ref, g_outputs[output])[what], g_sound_state);
}

static int read_instruments(const char *name) {
    const struct sound_file_head *head = &g_instrument_file_head.head;
    if (!name || !read_instrument_heads(name)) return 0;
    g_instrument_bank.memory = round_up(g_driver_memory, 8);
    void *to = AT(void, g_instrument_bank.memory);
    if (!head->packed) {
        if (!read_piece(to, head->bytes)) return 0;
        driver_file_close(g_instrument_file_open);
        return 1;
    }
    driver_file_close(g_instrument_file_open);
    return driver_unpack(head->packed, name, sizeof *head + BYTES_OF_BANK, to, head->bytes) >= 0;
}

CHECK_WITH(instruments_load, "g_driver_files.open=sound_file_seek")
CHECK_WITH(instruments_load, "g_driver_files.read=sound_file_seek")
int32_t instruments_load(const char *name, ref memory, int32_t bytes) {
    if (g_instruments_are_loaded) instruments_drop();
    g_driver_memory_is_own = !memory;
    g_driver_memory = memory ? memory : driver_memory_ask(bytes);
    if (!g_driver_memory) return 0;
    g_driver_memory_bytes = bytes;
    driver_memory_clear(AT(void, g_driver_memory), bytes);
    if (!driver_has_begun() || !read_instruments(name)) {
        driver_memory_done();
        return 0;
    }
    g_driver_memory_end = lay_out_lists(&g_the_sound_state, g_instrument_bank.memory + g_instrument_file_head.head.bytes, 0);
    outputs_tell(TELL_BEGIN);
    g_instruments_are_loaded = 1;
    sequences_run();
    return 1;
}

void instruments_drop(void) {
    if (!g_instruments_are_loaded) return;
    sequences_stop();
    sequences_rest();
    outputs_tell(TELL_END);
    driver_memory_done();
    g_instruments_are_loaded = 0;
}
