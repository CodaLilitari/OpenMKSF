/* What the game asks the sound driver for: to play a sequence, and to change, hold or stop what plays.
 *
 * A sequence is meant by its number, which means all that play of it, or by the group it was started with. (game_sounds.h has the
 * game's own numbers for its sounds, its groups, and most of the callers.)
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKSF_PLAYING_SEQUENCES_H
#define MKSF_PLAYING_SEQUENCES_H

#include "sound_banks.h"
#include "sound_driver.h"

/* How to play something, or what to change: `what` has a bit for everything that counts. For the rest a new sequence begins as its
 * tracks say. The game itself only uses volume, pan, pitch and reverb. */
struct sound_how {
    union {
        SIZE(24)
        FIELD(0x00, uint32_t what)                      /* SOUND_... */
        FIELD(0x04, uint8_t volume)                     /* up to 127 */
        FIELD(0x05, uint8_t pan)                        /* 0 left, 64 in the middle, 127 right */
        FIELD(0x06, int16_t instrument)
        FIELD(0x08, int16_t pitch)                      /* 0 as it is, up to 8191 higher or 8192 lower */
        FIELD(0x0A, uint8_t mute)                       /* 0 to 7: tracks with this bit in `mutes` get PLAYING_TRACK_HELD, the others lose it */
        FIELD(0x0B, uint8_t reverb)                     /* 0: none */
        FIELD(0x0C, int16_t tempo)                      /* beats a minute */
        FIELD(0x10, uint32_t steps)                     /* so long it plays */
    };
};
enum {
    SOUND_VOLUME = 0x01, SOUND_PAN = 0x02, SOUND_INSTRUMENT = 0x04, SOUND_PITCH = 0x08, SOUND_MUTE = 0x10, SOUND_TEMPO = 0x20,
    SOUND_LENGTH = 0x40, SOUND_REPEATS = 0x80,          /* this has nothing in the structure: once set, it stays */
    SOUND_REVERB = 0x100                                /* counts only for a new one */
};

/* ---- to begin ---------------------------------------------------------------------------------------------------------------- */

/* All of these give a number for what plays now, from 1 on, or 0 if there was no room or the sequence is not loaded. `how` may be
 * NULL. */
/* 80091984 */ int32_t sequence_play_as(int32_t sequence, int32_t group, const struct sound_how *how);
/* 8009193c */ int32_t sequence_play(int32_t sequence, int32_t group);
/* 8009abe4 */ int32_t sequence_play_alone_as(int32_t sequence, const struct sound_how *how);  /* in group 0 */
/* 8009abc4 */ int32_t sequence_play_alone(int32_t sequence);

/* What they do. With `kept` its tracks are all still at first and are not given back when they are over: nobody asks for that. */
/* 8009a8c4 */ int32_t sequence_begin(const struct sequence_row *row, int32_t sequence, int32_t group, int32_t kept, const struct sound_how *how);
/* 8009a58c */ void track_prepare(struct playing_track *track, const struct loaded_track *loaded, const struct sound_how *how);
/* 8009a850 */ void track_to_start(struct playing_track *track, const struct loaded_track *loaded);

/* ---- to change ---------------------------------------------------------------------------------------------------------------- */

/* 80091c18 */ void sound_group_change(int32_t group, const struct sound_how *how);
/* 800919d0 */ void track_change(struct playing_track *track, const struct sound_how *how);

/* The volumes for all effects and for all music. They are heard at once. */
DATA(800b4208, uint8_t g_volume_of_effects)
DATA(800b4209, uint8_t g_volume_of_music)
/* 80090ebc */ void effects_volume_set(uint8_t volume); // volume: 0 to 127
/* 80091088 */ void music_volume_set(uint8_t volume);   // volume: 0 to 127
/* 80090e4c */ uint8_t effects_volume(void);            /* nobody calls these two */
/* 80090e8c */ uint8_t music_volume(void);

/* ---- to hold, and let go on ----------------------------------------------------------------------------------------------------- */

/* If `hush` is 1 its voices fade as when it is stopped, else they sound for as long as they would. */
/* 80091300 */ void sequence_hold(int32_t sequence, int32_t hush);
/* 800914a8 */ void sequence_go_on(int32_t sequence);
/* All of them. The voices that are cut off can be noted, to sound again later: of music with bit 0 of `kinds`, of effects with
 * bit 1. But those of effects never are. */
/* 8009160c */ void sequences_hold(int32_t hush, uint32_t kinds);
/* 800917cc */ void sequences_go_on(int32_t with_voices);
/* 800912c0 */ void track_hold(struct playing_track *track, struct playing_sequence *sequence);
/* 80091274 */ void track_go_on(struct playing_track *track, struct playing_sequence *sequence);

/* ---- to stop ------------------------------------------------------------------------------------------------------------------------- */

/* `slowly`: the voices fade out in `time`, in thousandths of a second. Else they take what chip_release_time says, a quarter of one. */
/* 8009ad28 */ void sequence_stop_in(int32_t sequence, int32_t slowly, int32_t time);
/* 8009af08 */ void sequence_stop(int32_t sequence);
/* 8009af2c */ void sequence_fade_out(int32_t sequence, int32_t time);          /* nobody calls it */
/* 80091e98 */ void sound_group_stop_in(int32_t group, int32_t slowly, int32_t time);
/* 80092080 */ void sound_group_stop(int32_t group);
/* 800920a4 */ void sound_group_fade_out(int32_t group, int32_t time);
/* 8009af50 */ void sequences_stop_in(int32_t slowly, int32_t time);
/* 8009b120 */ void sequences_stop(void);
/* 8009b144 */ void sequences_fade_out(int32_t time);   /* nobody calls it */

/* ---- to ask ---------------------------------------------------------------------------------------------------------------------------- */

/* If several play, it is what the last one does. Nobody calls these. */
enum { SEQUENCE_NOT_LOADED, SEQUENCE_SILENT, SEQUENCE_HELD, SEQUENCE_PLAYS };
/* 8009ac2c */ int32_t sequence_state(int32_t sequence);
/* 80091d9c */ int32_t sound_group_state(int32_t group);                        /* never SEQUENCE_NOT_LOADED */

#endif
