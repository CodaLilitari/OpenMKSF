/* How a sequence goes on: the interrupt's work, and all that the data of a track can say.
 *
 * The data begins with a number of steps, then comes a command, then the steps until the next one, and so on. Steps are written with
 * 7 bits in a byte, the upper ones first, and the top bit set in all bytes but the last. A command is a number, and these are what
 * may follow it. The upper half of a value of two bytes comes last. The game's sequences have only those with a star.
 *
 *      7 * instrument (2 bytes)       12 * volume              17 * note, velocity
 *      9 * pitch (2)                  13 * pan                 18 * note, which is let go
 *                                     14   pedal: 0 or not     8, 10, 11, 16: nothing (1 byte)
 *                                     15   reverb
 *     19   mark, value (2)            tells whoever listens
 *     20   gate, value, label (2)     jumps unless the gate is 0. One that was reset gets the value first.
 *     21   counter, times, label (2)  jumps, and counts down, until the counter is 0. One that was reset gets `times` first.
 *     22   gate, or 255 for all       resets it
 *     23   counter, or 255 for all    resets it
 *     24   counter, value
 *     25   tempo (2)                  these five are for all tracks of the sequence at once:
 *     26   label (2)                  goes on there, and comes back with 28
 *     27   label (2)                  goes on there
 *     28                              goes back
 *     29                              is over. So it is with any number that is not here.
 *     30   tempo (2)                  and these for the one that says it
 *     31   label (2)
 *     32 * label (2)
 *     33
 *     34 *
 *     35 *                            nothing
 *
 * Whoever plays a track (playing_track.output) has a table of functions for the first of these. They get the track, whose `at` leads
 * to the command. The functions for 19 and up are the same for all.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKSF_SEQUENCE_TRACKS_H
#define MKSF_SEQUENCE_TRACKS_H

#include "sound_banks.h"
#include "sound_driver.h"

/* The places in these tables. The first few are no commands, but what else the output of a track is told. */
enum {
    TELL_BEGIN = 0,                                     /* instruments are loaded: gets the sound_state */
    TELL_END = 1,                                       /* and are dropped */
    TELL_TICK = 2,                                      /* all tracks have gone on. Only the output of the first one is told. */
    TELL_TRACK_STOPS = 5,                               /* gets the track, as all that follow */
    TELL_TRACK_HUSHES = 6,                              /* its voices are to fade */
    SOUND_COMMAND_INSTRUMENT = 7, SOUND_COMMAND_PITCH = 9, SOUND_COMMAND_VOLUME = 12, SOUND_COMMAND_PAN = 13,
    SOUND_COMMAND_PEDAL = 14, SOUND_COMMAND_REVERB = 15, SOUND_COMMAND_NOTE_ON = 17, SOUND_COMMAND_NOTE_OFF = 18,
    SOUND_COMMAND_MARK = 19, SOUND_COMMAND_GATE = 20, SOUND_COMMAND_COUNTER = 21, SOUND_COMMAND_GATE_RESET = 22,
    SOUND_COMMAND_COUNTER_RESET = 23, SOUND_COMMAND_COUNTER_SET = 24, SOUND_COMMAND_ALL_TEMPO = 25, SOUND_COMMAND_ALL_CALL = 26,
    SOUND_COMMAND_ALL_JUMP = 27, SOUND_COMMAND_ALL_RETURN = 28, SOUND_COMMAND_ALL_STOP = 29, SOUND_COMMAND_TEMPO = 30,
    SOUND_COMMAND_CALL = 31, SOUND_COMMAND_JUMP = 32, SOUND_COMMAND_RETURN = 33, SOUND_COMMAND_STOP = 34, SOUND_COMMAND_NOTHING = 35,
    SOUND_COMMANDS = 36
};
enum { COUNT_IS_RESET = 255 };                          /* a gate or a counter */

DATA(800b4060, REF(ref) g_outputs[10])                  /* the tables by OUTPUT_...; those from 2 on are the first one again */
DATA(800b40d0, ref g_quiet_functions[36])               /* the first: nothing is heard */
DATA(800b41bc, ref g_chip_functions[19])                /* the second: chip_voices.h */
DATA(800b4174, uint8_t g_sound_command_bytes[36])       /* how long each command is */
DATA(800b4198, uint8_t g_sound_commands_unread[36])     /* each number from 0 to 35 once, in no order that we know of */

/* What follows the command that is next: a byte, or two of them with the upper one last */
static inline uint8_t command_byte(const struct playing_track *track, int place) { return AT(const uint8_t, track->at)[place]; }
static inline int16_t command_value(const struct playing_track *track, int place) {
    return command_byte(track, place) | command_byte(track, place + 1) << 8;
}

/* Tells the output of a track something: the command that is next, or one of TELL_... */
static inline void track_output_tell(const struct playing_track *track, int what) {
    CALL(AT(const ref, g_outputs[track->output])[what], ADDRESS(track));
}

static inline void track_set_tempo(struct playing_track *track, int16_t tempo) {
    track->tempo = tempo;
    track->steps_a_tick = steps_a_tick(driver_ticks(), track->beat, tempo);
}

/* Goes through the tracks that a sequence still has. They stand anywhere among the first so many places of its list.
 *
 *     struct track_walk walk = track_walk_begin(sequence, state->track_list, state->most_tracks);
 *     for (struct playing_track *track; (track = track_walk_next(&walk));) ...
 */
struct track_walk { const uint8_t *next; struct playing_track *tracks; int32_t places; uint8_t left; };
static inline struct track_walk track_walk_begin(const struct playing_sequence *sequence, REF(struct playing_track) tracks, int32_t places) {
    return (struct track_walk){AT(const uint8_t, sequence->track_list), AT(struct playing_track, tracks), places, sequence->tracks};
}
static inline struct playing_track *track_walk_next(struct track_walk *walk) {
    while (walk->places-- > 0) {
        uint8_t number = *walk->next++;
        if (number == NO_TRACK) continue;
        if (--walk->left == 0) walk->places = 0;
        return walk->tracks + number;
    }
    return NULL;
}

/* These were taken from the sound_state as the instruments were loaded. */
DATA(800b4170, REF(struct sound_state) g_tracks_state)
DATA(800b416c, REF(struct playing_sequence) g_tracks_sequences)
DATA(800b4168, REF(struct playing_track) g_tracks)
DATA(800b4164, uint8_t g_tracks_to_look_at)             /* 25 */

/* 8009431c */ void tracks_tick(void);                  /* for each tick: every track does all commands whose time has come */

/* 80092e54 */ ref steps_read(ref at, uint32_t *steps); /* gives what is behind them */
/* 80092ecc */ uint8_t *steps_write(uint8_t *to, uint32_t steps);               /* nobody calls these two */
/* 80092f2c */ int32_t steps_length(uint32_t steps);    /* in bytes */

/* ---- an output that is not heard --------------------------------------------------------------------------------------------------- */

/* It only takes over the numbers. All tracks have the other one, which calls track_give_back too. */
/* 80092f98 */ void quiet_begin(REF(struct sound_state) state);
/* 80092fd0 */ void quiet_end(REF(struct sound_state) state);
/* 80092fd8 */ void quiet_tick(REF(struct playing_track) tracks);
/* 80092fe0 */ void quiet_nothing_3(void);              /* nobody calls the third and the fourth, in both tables */
/* 80092fe8 */ void quiet_nothing_4(void);
/* 80092ff0 */ void track_give_back(struct playing_track *track);               /* TELL_TRACK_STOPS. The sequence goes with its last track. */
/* 8009319c */ void quiet_hush(struct playing_track *track);
/* 800931a4 */ void quiet_instrument(struct playing_track *track);              /* only its lower byte */
/* 800931c0 */ void quiet_nothing_8(struct playing_track *track);
/* 800931c8 */ void quiet_pitch(struct playing_track *track);
/* 800931f0 */ void quiet_nothing_10(struct playing_track *track);
/* 800931f8 */ void quiet_nothing_11(struct playing_track *track);
/* 80093200 */ void quiet_volume(struct playing_track *track);
/* 8009321c */ void quiet_pan(struct playing_track *track);
/* 80093238 */ void quiet_pedal(struct playing_track *track);                   /* does nothing, as the rest */
/* 80093240 */ void quiet_reverb(struct playing_track *track);
/* 80093248 */ void quiet_nothing_16(struct playing_track *track);
/* 80093250 */ void quiet_note_on(struct playing_track *track);
/* 80093258 */ void quiet_note_off(struct playing_track *track);

/* ---- commands for all outputs ------------------------------------------------------------------------------------------------------------- */

/* 80093260 */ void track_mark(struct playing_track *track);
/* 8009337c */ void track_gate(struct playing_track *track);
/* 80093468 */ void track_counter(struct playing_track *track);
/* 8009355c */ void track_gate_reset(struct playing_track *track);
/* 80093650 */ void track_counter_reset(struct playing_track *track);
/* 80093744 */ void track_counter_set(struct playing_track *track);
/* for all tracks of the sequence */
/* 80093788 */ void all_tracks_tempo(struct playing_track *track);
/* 80093904 */ void all_tracks_call(struct playing_track *track);
/* 80093adc */ void all_tracks_jump(struct playing_track *track);
/* 80093c7c */ void all_tracks_return(struct playing_track *track);
/* 80093dc0 */ void all_tracks_stop(struct playing_track *track);
/* for the one that says it */
/* 80094058 */ void track_tempo(struct playing_track *track);
/* 800940b4 */ void track_call(struct playing_track *track);
/* 80094150 */ void track_jump(struct playing_track *track);
/* 800941c0 */ void track_return(struct playing_track *track);
/* 80094218 */ void track_stop(struct playing_track *track);                    /* unless it begins again: PLAYING_TRACK_REPEATS */
/* 80094314 */ void track_nothing(struct playing_track *track);

#endif
