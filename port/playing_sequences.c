/* What the game asks the sound driver for: to play a sequence, and to change, hold or stop what plays.
 *
 * Whatever goes through the sequences that play does so with the driver locked, since the interrupt works on them too.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "playing_sequences.h"

#include "chip_voices.h"
#include "sequence_tracks.h"
#include "sound_banks.h"
#include "sound_driver.h"

static struct sound_state *the_sounds(void) { return AT(struct sound_state, g_sound_state); }

/* ---- going through what plays ---------------------------------------------------------------------------------------- */

enum meant { ALL_THAT_PLAY, WITH_NUMBER, IN_GROUP };

/* The sequences that are meant, one after the other, or all of their tracks */
struct playing_walk {
    enum meant meant;
    int32_t which;                                      /* the number, or the group */
    struct playing_sequence *next, *now;
    int32_t places;
    uint8_t left;
    struct track_walk tracks;
};

static struct playing_walk walk_through(enum meant meant, int32_t which) {
    return (struct playing_walk){
        .meant = meant, .which = which,
        .next = AT(struct playing_sequence, the_sounds()->sequence_list), .places = g_most_sequences,
        .left = the_sounds()->sequences,
    };
}

static struct playing_sequence *next_sequence(struct playing_walk *walk) {
    while (walk->left && walk->places-- > 0) {
        struct playing_sequence *it = walk->next++;
        if (!(it->flags & PLAYING_SEQUENCE_USED)) continue;
        walk->left--;
        if (walk->meant == ALL_THAT_PLAY || walk->which == (walk->meant == IN_GROUP ? it->group : it->sequence)) return it;
    }
    return NULL;
}

static struct playing_track *next_track(struct playing_walk *walk) {
    struct playing_track *track;
    while (!(track = track_walk_next(&walk->tracks))) {
        walk->now = next_sequence(walk);
        if (!walk->now) return NULL;
        walk->tracks = track_walk_begin(walk->now, the_sounds()->track_list, the_sounds()->most_tracks);
    }
    return track;
}

/* ---- to begin -------------------------------------------------------------------------------------------------------- */

static const struct sequence_row *row_of(int32_t sequence) {
    return AT(const struct sequence_row, AT(const struct instrument_file_head, the_sounds()->file)->sequences) + sequence;
}

int32_t sequence_play(int32_t sequence, int32_t group) { return sequence_begin(row_of(sequence), sequence, group, 0, NULL); }

int32_t sequence_play_as(int32_t sequence, int32_t group, const struct sound_how *how) {
    return sequence_begin(row_of(sequence), sequence, group, 0, how);
}

int32_t sequence_play_alone(int32_t sequence) { return sequence_play(sequence, 0); }

int32_t sequence_play_alone_as(int32_t sequence, const struct sound_how *how) {
    return sequence_begin(row_of(sequence), sequence, 0, 0, how);
}

CHECK_WITH(sequence_begin, "g_most_sequences=0")
int32_t sequence_begin(const struct sequence_row *row, int32_t sequence, int32_t group, int32_t kept,
                       const struct sound_how *how) {
    if (!sequence_is_loaded(sequence)) return 0;
    struct sound_state *state = the_sounds();
    driver_lock();
    struct playing_sequence *playing = AT(struct playing_sequence, state->sequence_list);
    uint8_t most = g_most_sequences, place = 0;
    while (place < most && playing[place].flags & PLAYING_SEQUENCE_USED) place++;
    if (place == most) {
        driver_unlock();
        return 0;
    }
    playing += place;

    /* If there are not enough free tracks, it does without the last of its own. */
    uint8_t *list = AT(uint8_t, playing->track_list), begun = 0;
    const uint16_t tracks = row->tracks;
    for (uint8_t number = 0; number < (uint8_t)g_most_tracks; number++) {
        struct playing_track *track = AT(struct playing_track, state->track_list) + number;
        if (track->flags & PLAYING_TRACK_USED) continue;
        const struct loaded_track *loaded = AT(const struct loaded_track, row->loaded) + begun;
        track->sequence = place;
        track_prepare(track, loaded, how);
        track_to_start(track, loaded);
        if (kept) {
            track->flags |= PLAYING_TRACK_KEPT | PLAYING_TRACK_STILL;
        } else {
            track->flags &= ~(PLAYING_TRACK_KEPT | PLAYING_TRACK_STILL);
            playing->running_tracks++;
        }
        playing->tracks++;
        state->tracks++;
        list[begun++] = number;
        if (begun == tracks) break;
    }
    if (begun) {
        playing->sequence = sequence;
        playing->group = group;
        playing->runs = !kept;
        playing->flags = (playing->flags & ~PLAYING_SEQUENCE_KEPT) | PLAYING_SEQUENCE_USED | (kept ? PLAYING_SEQUENCE_KEPT : 0);
        playing->unread[0] = 128;
        playing->unread[1] = 64;
        state->sequences++;
    }
    driver_unlock();
    return begun ? place + 1 : 0;
}

/* 1 if a track is one of those that are not to be heard */
static int is_muted(const struct playing_track *track, const struct sound_how *how) {
    return track->mutes >> (how->mute & 31) & 1;
}

CHECK_WITH(track_prepare, "loaded->head->mutes=255", "how->what|=16")
void track_prepare(struct playing_track *track, const struct loaded_track *loaded, const struct sound_how *how) {
    const struct track_head *head = AT(const struct track_head, loaded->head);
    uint32_t what = how ? how->what : 0;
    track->flags &= PLAYING_TRACK_KEPT | PLAYING_TRACK_STILL;
    track->flags |= PLAYING_TRACK_USED | PLAYING_TRACK_PEDAL_UP;
    track->kind = head->kind;
    track->output = OUTPUT_CHIP;
    track->voices = 0;
    track->beat = head->beat;
    track->next_call = track->calls;
    track->fraction = track->waited = track->steps = 0;
    track->label_count = head->label_count;
    track->bytes = head->bytes;
    track->mutes = head->mutes;
    track->volume = what & SOUND_VOLUME ? how->volume : head->volume;
    track->pan = what & SOUND_PAN ? how->pan : head->pan;
    track->instrument = what & SOUND_INSTRUMENT ? how->instrument : head->instrument;
    track->pitch = what & SOUND_PITCH ? how->pitch : head->pitch;
    if (what & SOUND_MUTE && is_muted(track, how)) track->flags |= PLAYING_TRACK_HELD;
    track_set_tempo(track, what & SOUND_TEMPO ? how->tempo : head->tempo);
    if (what & SOUND_LENGTH) {
        track->last_step = how->steps;
        track->flags |= PLAYING_TRACK_ENDS;
    }
    if (what & SOUND_REPEATS) track->flags |= PLAYING_TRACK_REPEATS;
    track->reverb = what & SOUND_REVERB ? how->reverb : head->reverb;
}

void track_to_start(struct playing_track *track, const struct loaded_track *loaded) {
    const struct track_head *head = AT(const struct track_head, loaded->head);
    track->bytes_again = head->bytes;
    track->label_count_again = head->label_count;
    track->start = loaded->data;
    track->at = steps_read(track->start, &track->wait);
    track->labels = loaded->labels;
}

/* ---- to change ------------------------------------------------------------------------------------------------------- */

/* Lets the output of a track do a command that is not in its data. */
static void track_do(struct playing_track *track, uint8_t command, int32_t value) {
    struct port_room room = port_room_begin();
    uint8_t *made_up = port_room_for(&room, 4);
    made_up[0] = command;
    made_up[1] = value;
    made_up[2] = value >> 8;
    ref at = track->at;
    track->at = ADDRESS(made_up);
    track_output_tell(track, command);
    track->at = at;
    port_room_end(&room);
}

CHECK_WITH(track_change, "track->mutes=255", "how->what|=16")
void track_change(struct playing_track *track, const struct sound_how *how) {
    uint32_t what = how ? how->what : 0;
    if (what & SOUND_VOLUME) track_do(track, SOUND_COMMAND_VOLUME, how->volume);
    if (what & SOUND_PAN) track_do(track, SOUND_COMMAND_PAN, how->pan);
    if (what & SOUND_INSTRUMENT) track->instrument = how->instrument;
    if (what & SOUND_PITCH) track_do(track, SOUND_COMMAND_PITCH, how->pitch);
    if (what & SOUND_MUTE) {
        if (is_muted(track, how)) track->flags |= PLAYING_TRACK_HELD;
        else track->flags &= ~PLAYING_TRACK_HELD;
    }
    if (what & SOUND_TEMPO) track_set_tempo(track, how->tempo);
    if (what & SOUND_LENGTH) {
        track->last_step = track->steps + how->steps;
        track->flags |= PLAYING_TRACK_ENDS;
    }
    if (what & SOUND_REPEATS) track->flags |= PLAYING_TRACK_REPEATS;
}

void sound_group_change(int32_t group, const struct sound_how *how) {
    if (!instruments_are_loaded()) return;
    driver_lock();
    struct playing_walk walk = walk_through(IN_GROUP, group);
    for (struct playing_track *track; (track = next_track(&walk));) track_change(track, how);
    driver_unlock();
}

uint8_t effects_volume(void) { return instruments_are_loaded() ? g_volume_of_effects : 0; }
uint8_t music_volume(void) { return instruments_are_loaded() ? g_volume_of_music : 0; }

/* Tells the chip how loud all tracks of a kind are now. Their output only does that if a volume is another one than before. */
static void tracks_sound_anew(int kind) {
    driver_lock();
    struct playing_walk walk = walk_through(ALL_THAT_PLAY, 0);
    for (struct playing_track *track; (track = next_track(&walk));) {
        if (track->kind != kind) continue;
        uint8_t volume = track->volume;
        track->volume = 0;
        track_do(track, SOUND_COMMAND_VOLUME, volume);
    }
    driver_unlock();
}

void effects_volume_set(uint8_t volume) {
    if (!instruments_are_loaded()) return;
    g_volume_of_effects = volume;
    tracks_sound_anew(TRACK_OF_EFFECT);
}

void music_volume_set(uint8_t volume) {
    if (!instruments_are_loaded()) return;
    g_volume_of_music = volume;
    tracks_sound_anew(TRACK_OF_MUSIC);
}

/* ---- to hold, and let go on ------------------------------------------------------------------------------------------ */

void track_hold(struct playing_track *track, struct playing_sequence *sequence) {
    if (track->flags & PLAYING_TRACK_STILL) return;
    track->flags |= PLAYING_TRACK_HELD | PLAYING_TRACK_STILL;
    if (--sequence->running_tracks == 0) sequence->runs = 0;
}

void track_go_on(struct playing_track *track, struct playing_sequence *sequence) {
    if (!(track->flags & PLAYING_TRACK_STILL)) return;
    track->flags &= ~(PLAYING_TRACK_HELD | PLAYING_TRACK_STILL);
    if (++sequence->running_tracks) sequence->runs = 1;
}

CHECK_WITH(sequence_hold, "hush=1")
void sequence_hold(int32_t sequence, int32_t hush) {
    if (!sequence_is_loaded(sequence)) return;
    driver_lock();
    struct playing_walk walk = walk_through(WITH_NUMBER, sequence);
    for (struct playing_track *track; (track = next_track(&walk));) {
        track_hold(track, walk.now);
        if (hush == 1) track_output_tell(track, TELL_TRACK_HUSHES);
    }
    driver_unlock();
}

void sequence_go_on(int32_t sequence) {
    if (!sequence_is_loaded(sequence)) return;
    driver_lock();
    struct playing_walk walk = walk_through(WITH_NUMBER, sequence);
    for (struct playing_track *track; (track = next_track(&walk));) track_go_on(track, walk.now);
    driver_unlock();
}

void sequences_hold(int32_t hush, uint32_t kinds) {
    if (!instruments_are_loaded()) return;
    driver_lock();
    if (hush == 1) cut_off_voices_note(kinds);
    struct playing_walk walk = walk_through(ALL_THAT_PLAY, 0);
    for (struct playing_track *track; (track = next_track(&walk));) {
        if (hush == 1) track_output_tell(track, TELL_TRACK_HUSHES);
        track_hold(track, walk.now);
    }
    if (hush == 1) cut_off_voices_note_no_more();
    driver_unlock();
}

void sequences_go_on(int32_t with_voices) {
    if (!instruments_are_loaded()) return;
    driver_lock();
    struct playing_walk walk = walk_through(ALL_THAT_PLAY, 0);
    for (struct playing_track *track; (track = next_track(&walk));) {
        track_go_on(track, walk.now);
        if (with_voices) cut_off_voices_sound(walk.now->sequence, track - walk.tracks.tracks, track);
    }
    driver_unlock();
}

/* ---- to stop --------------------------------------------------------------------------------------------------------- */

static void stop_in(enum meant meant, int32_t which, int32_t slowly, int32_t time) {
    driver_lock();
    if (the_sounds()->sequences) {
        int32_t before = chip_release_time();
        if (slowly) chip_set_release_time(time);
        struct playing_walk walk = walk_through(meant, which);
        for (struct playing_track *track; (track = next_track(&walk));) track_output_tell(track, TELL_TRACK_STOPS);
        if (slowly) chip_set_release_time(before);
    }
    driver_unlock();
}

void sequence_stop_in(int32_t sequence, int32_t slowly, int32_t time) {
    if (sequence_is_loaded(sequence)) stop_in(WITH_NUMBER, sequence, slowly, time);
}

void sequence_stop(int32_t sequence) { sequence_stop_in(sequence, 0, 0); }
void sequence_fade_out(int32_t sequence, int32_t time) { sequence_stop_in(sequence, 1, time); }

void sound_group_stop_in(int32_t group, int32_t slowly, int32_t time) {
    if (instruments_are_loaded()) stop_in(IN_GROUP, group, slowly, time);
}

void sound_group_stop(int32_t group) { sound_group_stop_in(group, 0, 0); }
void sound_group_fade_out(int32_t group, int32_t time) { sound_group_stop_in(group, 1, time); }

void sequences_stop_in(int32_t slowly, int32_t time) {
    if (instruments_are_loaded()) stop_in(ALL_THAT_PLAY, 0, slowly, time);
}

void sequences_stop(void) { sequences_stop_in(0, 0); }
void sequences_fade_out(int32_t time) { sequences_stop_in(1, time); }

/* ---- to ask ---------------------------------------------------------------------------------------------------------- */

static int32_t state_of(enum meant meant, int32_t which) {
    int32_t state = SEQUENCE_SILENT;
    driver_lock();
    struct playing_walk walk = walk_through(meant, which);
    for (struct playing_sequence *it; (it = next_sequence(&walk));) {
        if (it->runs == 0) state = SEQUENCE_HELD;
        if (it->runs == 1) state = SEQUENCE_PLAYS;
    }
    driver_unlock();
    return state;
}

int32_t sequence_state(int32_t sequence) {
    return sequence_is_loaded(sequence) ? state_of(WITH_NUMBER, sequence) : SEQUENCE_NOT_LOADED;
}

int32_t sound_group_state(int32_t group) { return instruments_are_loaded() ? state_of(IN_GROUP, group) : SEQUENCE_SILENT; }
