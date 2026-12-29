/* How a sequence goes on: the interrupt's work, and all that the data of a track can say. The header has the list of commands.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "sequence_tracks.h"

#include "sound_banks.h"
#include "sound_driver.h"

/* ---- the tick -------------------------------------------------------------------------------------------------------- */

static void track_time_goes_on(struct playing_track *track) {
    uint32_t steps = track->fraction + track->steps_a_tick;
    track->fraction = steps & 0xFFFF;
    track->steps += steps >> 16;
    track->waited += steps >> 16;
}

/* All commands whose time has come */
static void track_commands(struct playing_track *track) {
    while (track->waited >= track->wait && (track->flags & (PLAYING_TRACK_USED | PLAYING_TRACK_STILL)) == PLAYING_TRACK_USED) {
        track->waited -= track->wait;
        uint8_t command = command_byte(track, 0);
        if (command >= SOUND_COMMAND_INSTRUMENT && command < SOUND_COMMAND_MARK) {
            track_output_tell(track, command);
        } else if (command >= SOUND_COMMAND_MARK && command < SOUND_COMMANDS) {
            CALL(g_quiet_functions[command], ADDRESS(track));
            if ((track->flags & (PLAYING_TRACK_USED | PLAYING_TRACK_JUMPED)) != PLAYING_TRACK_USED) {
                track->flags &= ~PLAYING_TRACK_JUMPED;
                continue;
            }
        } else {
            CALL(g_quiet_functions[SOUND_COMMAND_ALL_STOP], ADDRESS(track));
            continue;
        }
        track->at = steps_read(track->at + g_sound_command_bytes[command], &track->wait);
    }
}

CHECK_WITH(tracks_tick, "g_tracks_state->tracks=1", "g_tracks->flags=0x11", "g_tracks->last_step=0")
CHECK_WITH(tracks_tick, "g_tracks_state->tracks=1", "g_tracks->flags=1", "g_tracks->wait=0",
           "g_tracks->at=g_sound_state->sequence_list->track_list")
void tracks_tick(void) {
    struct playing_track *track = AT(struct playing_track, g_tracks);
    uint8_t left = AT(struct sound_state, g_tracks_state)->tracks;
    for (int places = g_tracks_to_look_at; left && places; places--, track++) {
        if (!(track->flags & PLAYING_TRACK_USED)) continue;
        left--;
        if (track->flags & PLAYING_TRACK_STILL) continue;
        track_time_goes_on(track);
        if (track->flags & PLAYING_TRACK_ENDS && track->steps >= track->last_step) track_output_tell(track, TELL_TRACK_STOPS);
        else track_commands(track);
    }
    track_output_tell(AT(struct playing_track, g_tracks), TELL_TICK);
}

/* ---- steps ----------------------------------------------------------------------------------------------------------- */

ref steps_read(ref at, uint32_t *steps) {
    uint32_t sum = 0;
    uint8_t byte;
    do {
        byte = *AT(const uint8_t, at++);
        sum = sum << 7 | (byte & 0x7F);
    } while (byte & 0x80);
    *steps = sum;
    return at;
}

uint8_t *steps_write(uint8_t *to, uint32_t steps) {
    for (int i = steps_length(steps) - 1; i >= 0; i--) *to++ = (steps >> 7 * i & 0x7F) | (i ? 0x80 : 0);
    return to;
}

int32_t steps_length(uint32_t steps) {
    int32_t bytes = 1;
    while (steps >>= 7) bytes++;
    return bytes;
}

/* ---- an output that is not heard ------------------------------------------------------------------------------------- */

void quiet_begin(REF(struct sound_state) state) {
    g_tracks_state = state;
    g_tracks = AT(struct sound_state, state)->track_list;
    g_tracks_sequences = AT(struct sound_state, state)->sequence_list;
    g_tracks_to_look_at = g_most_tracks;
}

void quiet_end(REF(struct sound_state) state) { (void)state; }
void quiet_tick(REF(struct playing_track) tracks) { (void)tracks; }
void quiet_nothing_3(void) {}
void quiet_nothing_4(void) {}

void track_give_back(struct playing_track *track) {
    struct sound_state *state = AT(struct sound_state, g_tracks_state);
    struct playing_sequence *sequence = AT(struct playing_sequence, state->sequence_list) + track->sequence;
    if (!(track->flags & PLAYING_TRACK_STILL)) {
        track->flags |= PLAYING_TRACK_STILL;
        if (--sequence->running_tracks == 0) sequence->runs = 0;
    }
    if (!(track->flags & PLAYING_TRACK_KEPT)) {
        uint8_t *in_list = memchr(AT(uint8_t, sequence->track_list), track->number, state->most_tracks);
        if (in_list) *in_list = NO_TRACK;
        track->flags &= ~PLAYING_TRACK_USED;
        state->tracks--;
        if (--sequence->tracks == 0) {
            sequence->flags &= ~PLAYING_SEQUENCE_USED;
            state->sequences--;
        }
    }
    track->flags &= ~PLAYING_TRACK_ENDS;
}

void quiet_hush(struct playing_track *track) { (void)track; }
void quiet_instrument(struct playing_track *track) { track->instrument = command_byte(track, 1); }
void quiet_nothing_8(struct playing_track *track) { (void)track; }
void quiet_pitch(struct playing_track *track) { track->pitch = command_value(track, 1); }
void quiet_nothing_10(struct playing_track *track) { (void)track; }
void quiet_nothing_11(struct playing_track *track) { (void)track; }
void quiet_volume(struct playing_track *track) { track->volume = command_byte(track, 1); }
void quiet_pan(struct playing_track *track) { track->pan = command_byte(track, 1); }
void quiet_pedal(struct playing_track *track) { (void)track; }
void quiet_reverb(struct playing_track *track) { (void)track; }
void quiet_nothing_16(struct playing_track *track) { (void)track; }
void quiet_note_on(struct playing_track *track) { (void)track; }
void quiet_note_off(struct playing_track *track) { (void)track; }

/* ---- commands for all outputs ---------------------------------------------------------------------------------------- */

static struct playing_sequence *sequence_of(const struct playing_track *track) {
    return AT(struct playing_sequence, g_tracks_sequences) + track->sequence;
}

/* Goes on at one of the track's labels. */
static void track_go_to(struct playing_track *track, int16_t label) {
    track->at = track->start + AT(const uint32_t, track->labels)[label];
    track->wait = 0;
    track->flags |= PLAYING_TRACK_JUMPED;
}

static int has_label(const struct playing_track *track, int16_t label) { return label >= 0 && label < track->label_count; }

CHECK_WITH(track_mark, "g_tracks_state->listeners=1", "g_most_listeners=1", "g_tracks_state->listener_list=&g_driver_files.seek",
           "track->at=&g_driver_files.seek")                                    /* These two words could be a listener. */
void track_mark(struct playing_track *track) {
    const struct sound_state *state = AT(const struct sound_state, g_tracks_state);
    struct sequence_listener *listener = AT(struct sequence_listener, state->listener_list);
    uint8_t left = state->listeners;
    for (uint8_t places = g_most_listeners; left && places; places--, listener++) {
        if (!listener->used) continue;
        left--;
        if (listener->mark != command_byte(track, 1)) continue;
        listener->value = command_value(track, 2);
        CALL(listener->function, listener->mark, listener->value);
        return;
    }
}

void track_gate(struct playing_track *track) {
    uint8_t *gate = AT(uint8_t, sequence_of(track)->gates) + command_byte(track, 1);
    if (!*gate) return;
    if (*gate == COUNT_IS_RESET) *gate = command_byte(track, 2);
    int16_t label = command_value(track, 3);
    if (has_label(track, label)) track_go_to(track, label);
}

void track_counter(struct playing_track *track) {
    uint8_t *counter = AT(uint8_t, sequence_of(track)->counters) + command_byte(track, 1);
    if (!*counter) return;
    *counter = *counter == COUNT_IS_RESET ? command_byte(track, 2) : *counter - 1;
    int16_t label = command_value(track, 3);
    if (has_label(track, label)) track_go_to(track, label);
}

/* One of a sequence's gates or counters, or all of them */
static void counts_reset(uint8_t *counts, uint8_t how_many, uint8_t which) {
    enum { ALL = 255 };
    if (which == ALL) memset(counts, COUNT_IS_RESET, how_many);
    else counts[which] = COUNT_IS_RESET;
}

CHECK_WITH(track_gate_reset, "g_gates_of_sequence=2", "track->at=g_sound_state->sequence_list->track_list")
void track_gate_reset(struct playing_track *track) {
    counts_reset(AT(uint8_t, sequence_of(track)->gates), g_gates_of_sequence, command_byte(track, 1));
}

CHECK_WITH(track_counter_reset, "g_counters_of_sequence=2", "track->at=g_sound_state->sequence_list->track_list")
void track_counter_reset(struct playing_track *track) {
    counts_reset(AT(uint8_t, sequence_of(track)->counters), g_counters_of_sequence, command_byte(track, 1));
}

void track_counter_set(struct playing_track *track) {
    AT(uint8_t, sequence_of(track)->counters)[command_byte(track, 1)] = command_byte(track, 2);
}

/* ---- for all tracks of the sequence ---------------------------------------------------------------------------------- */

static struct track_walk tracks_with(const struct playing_track *track) {
    const struct playing_sequence *sequence = sequence_of(track);
    const struct sound_state *state = AT(const struct sound_state, g_tracks_state);
    const struct instrument_file_head *file = AT(const struct instrument_file_head, state->file);
    const struct sequence_row *row = AT(const struct sequence_row, file->sequences) + sequence->sequence;
    return track_walk_begin(sequence, g_tracks, row->tracks);
}

/* Where the track goes on after the call */
static void track_remember(struct playing_track *track) {
    *AT(ref, track->next_call) = track->at + g_sound_command_bytes[SOUND_COMMAND_ALL_CALL];
    track->next_call += sizeof(ref);
}

void all_tracks_tempo(struct playing_track *track) {
    struct track_walk walk = tracks_with(track);
    for (struct playing_track *each; (each = track_walk_next(&walk));) track_set_tempo(each, command_value(track, 1));
}

/* Only the track that has this command could come back to the right place, since the others are at commands of their own. */
void all_tracks_call(struct playing_track *track) {
    int16_t label = command_value(track, 1);
    if (!has_label(track, label)) return;
    struct track_walk walk = tracks_with(track);
    for (struct playing_track *each; (each = track_walk_next(&walk));) {
        track_remember(each);
        track_go_to(each, label);
    }
}

void all_tracks_jump(struct playing_track *track) {
    int16_t label = command_value(track, 1);
    if (!has_label(track, label)) return;
    struct track_walk walk = tracks_with(track);
    for (struct playing_track *each; (each = track_walk_next(&walk));) track_go_to(each, label);
}

/* Unlike track_return it does not skip the steps behind the call: they would be taken for a command. No sequence has this one. */
void all_tracks_return(struct playing_track *track) {
    struct track_walk walk = tracks_with(track);
    for (struct playing_track *each; (each = track_walk_next(&walk));) {
        each->next_call -= sizeof(ref);
        each->at = *AT(const ref, each->next_call);
        each->wait = 0;
        each->flags |= PLAYING_TRACK_JUMPED;
    }
}

void all_tracks_stop(struct playing_track *track) {
    int stays = track->flags & PLAYING_TRACK_KEPT;
    const struct sound_state *state = AT(const struct sound_state, g_tracks_state);
    const struct playing_sequence *sequence = AT(const struct playing_sequence, state->sequence_list) + track->sequence;
    struct track_walk walk = track_walk_begin(sequence, g_tracks, state->most_tracks);
    for (struct playing_track *each; (each = track_walk_next(&walk));) track_output_tell(each, TELL_TRACK_STOPS);
    if (stays) track->flags |= PLAYING_TRACK_JUMPED;                            /* It waits at this command. */
}

/* ---- for the track that says it -------------------------------------------------------------------------------------- */

void track_tempo(struct playing_track *track) { track_set_tempo(track, command_value(track, 1)); }

void track_call(struct playing_track *track) {
    int16_t label = command_value(track, 1);
    if (!has_label(track, label)) return;
    track_remember(track);
    track_go_to(track, label);
}

void track_jump(struct playing_track *track) {
    int16_t label = command_value(track, 1);
    if (has_label(track, label)) track_go_to(track, label);
}

CHECK_WITH(track_return, "track->next_call=&track->calls")
void track_return(struct playing_track *track) {
    track->next_call -= sizeof(ref);
    track->at = steps_read(*AT(const ref, track->next_call), &track->wait);
    track->wait = 0;
    track->flags |= PLAYING_TRACK_JUMPED;
}

void track_stop(struct playing_track *track) {
    enum { FEWEST_STEPS_TO_REPEAT = 16 };
    int stays = track->flags & PLAYING_TRACK_KEPT;
    if (track->flags & PLAYING_TRACK_REPEATS && track->steps >= FEWEST_STEPS_TO_REPEAT) {
        track->at = steps_read(track->start, &track->wait);
        track->flags |= PLAYING_TRACK_JUMPED;
        return;
    }
    track_output_tell(track, TELL_TRACK_STOPS);
    if (stays) track->flags |= PLAYING_TRACK_JUMPED;
}

void track_nothing(struct playing_track *track) { (void)track; }
