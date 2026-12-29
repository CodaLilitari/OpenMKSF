/* How notes come to be heard: the 24 voices of the sound chip, each of which plays a sample for a note of a track.
 *
 * A note takes a free voice for each zone of its instrument that has it. If there is none, it takes one away whose priority is not
 * higher than its own: rather one with a low priority, one that fades already, or the one that will be silent first. A voice whose
 * key is let go is kept until it has faded.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKSF_CHIP_VOICES_H
#define MKSF_CHIP_VOICES_H

#include "sequence_tracks.h"
#include "sound_banks.h"
#include "sound_driver.h"

/* These were taken from the sound_state as the instruments were loaded. */
DATA(80122110, REF(struct sound_state) g_chip_state)
DATA(80122114, REF(struct playing_sequence) g_chip_sequences)
DATA(80122118, REF(struct playing_track) g_chip_tracks)
DATA(8012211c, REF(struct playing_voice) g_chip_voices)
DATA(80122120, int32_t g_chip_voice_count)              /* 24 */
DATA(80122124, REF(struct instrument_bank) g_chip_instrument_bank)
DATA(80122128, REF(uint32_t) g_chip_time)               /* g_driver_time */
DATA(8012212c, REF(struct instrument) g_chip_instruments)
DATA(80122130, REF(struct instrument_zone) g_chip_zones)
DATA(80122134, REF(struct instrument_sample) g_chip_samples)
DATA(80122138, ref g_chip_samples_end)

DATA(8012213c, struct spu_voice g_voice_change)         /* what the library is given for each change. All that is not set stays from the one before. */
DATA(80122038, char g_voice_states[24])                 /* as SpuGetAllKeysStatus gives them in each tick: 0 for a voice that is silent */
DATA(801222fc, uint8_t g_voice_has_reverb[24])          /* 127 or 0 */
DATA(800b421c, uint32_t g_voice_keys_to_let_go)         /* a bit for each voice: they go to the chip together, once in a tick */

/* ---- the output of all tracks -------------------------------------------------------------------------------------------------------- */

/* g_chip_functions, as sequence_tracks.h has them. Those for commands work on the voices that play for the track. */
/* 800950c4 */ void chip_begin(REF(struct sound_state) state);
/* 800951ec */ void chip_end(REF(struct sound_state) state);
/* 80095260 */ void chip_tick(REF(struct playing_track) tracks);                /* gives back all voices that are silent, and lets the keys go */
/* 80095464 */ void chip_nothing_3(void);
/* 8009546c */ void chip_nothing_4(void);
/* 80095474 */ void chip_track_stop(struct playing_track *track);               /* the track is given back with its last voice */
/* 80095520 */ void chip_track_hush(struct playing_track *track);
/* 8009568c */ void chip_track_instrument(struct playing_track *track);
/* 800956b4 */ void chip_nothing_8(struct playing_track *track);
/* 800956bc */ void chip_track_pitch(struct playing_track *track);
/* 80095924 */ void chip_nothing_10(struct playing_track *track);
/* 8009592c */ void chip_nothing_11(struct playing_track *track);
/* 80095934 */ void chip_track_volume(struct playing_track *track);
/* 80095e8c */ void chip_track_pan(struct playing_track *track);
/* 80096368 */ void chip_track_pedal(struct playing_track *track);
/* 800964b8 */ void chip_track_reverb(struct playing_track *track);             /* for the next notes */
/* 800964e8 */ void chip_nothing_16(struct playing_track *track);
/* 800969ec */ void chip_track_note_on(struct playing_track *track);
/* 80096b60 */ void chip_track_note_off(struct playing_track *track);

/* ---- voices ---------------------------------------------------------------------------------------------------------------------------- */

/* 800967bc */ void chip_note(struct playing_track *track, REF(struct instrument_zone) zone, REF(struct instrument_sample) sample, uint8_t note, uint8_t velocity);  /* on whichever voice it gets, or on none */
/* 800964f0 */ void voice_take(struct playing_voice *voice, struct playing_track *track, REF(struct instrument_zone) zone, REF(struct instrument_sample) sample, uint8_t note, uint8_t velocity);
/* 80094988 */ void voice_sound(const struct playing_voice *voice);             /* gives the chip all it has to know, and presses the key */
/* 8009658c */ void voice_give_back(struct playing_voice *voice);               /* and its track, if that only waited for this */
/* Both let the key go. A hushed one fades in chip_release_time, the other one as its instrument says. */
/* 80096654 */ void voice_hush(struct playing_voice *voice);
/* 80096710 */ void voice_let_go(struct playing_voice *voice);
/* 8009520c */ void voice_keys_let_go(uint32_t voices); /* a bit for each. They are noted for voice_keys_let_go_now. */
/* 8009522c */ void voice_keys_let_go_now(void);

DATA(800b420b, uint8_t g_release_rate)                  /* as the chip has it: 0 to 31. From one to the next it takes twice as long. */
DATA(800b420c, int32_t g_release_time)                  /* 250 */
/* 80094920 */ void chip_set_release_time(int32_t time);                        /* in thousandths of a second. The rate takes no longer than that. */
/* 80094978 */ int32_t chip_release_time(void);

/* ---- how loud, and where from ------------------------------------------------------------------------------------------------------------ */

/* A voice is as loud as its velocity, its zone, its track and the volume that the player has set, all multiplied. Each goes through a
 * curve first, and pan has one too. The game's are g_volume_curve and g_pan_curve (sound_files.h). */
DATA(8012217c, uint8_t g_chip_volume_curve[128])
DATA(801221fc, int16_t g_chip_pan_curve[128])           /* how loud the right side is; for the left side it is read from its end */
DATA(800b4210, int32_t g_chip_has_volume_curve)
DATA(800b4214, int32_t g_chip_has_pan_curve)
/* 80094654 */ void chip_set_volume_curve(const uint8_t curve[128]);
/* 8009468c */ void chip_set_pan_curve(const int16_t curve[128]);

enum { SPEAKERS_MONO = 0, SPEAKERS_STEREO = 1, SPEAKERS_SWAPPED = 2 };
DATA(800b420a, uint8_t g_speakers)                      /* 1 */
/* 80091254 */ uint8_t speakers(void);                  /* nobody calls these two */
/* 80091264 */ void speakers_set(uint8_t how);

/* ---- voices that a pause has cut off ------------------------------------------------------------------------------------------------------ */

/* sequences_hold notes them here if it is asked to, and sequences_go_on lets them sound again, from their beginning. */
struct cut_off_voice {
    int16_t sequence, track;                            /* the number of the sequence, and that of the track in the list of all */
    uint8_t note, velocity, pad[2];
    REF(struct instrument_zone) zone;                   /* 0 once it sounds again */
    REF(struct instrument_sample) sample;
};
struct cut_off_voices {
    int32_t count;                                      // 0 to 32
    uint32_t kinds;                                     /* bit 0: of music, bit 1: of effects */
    struct cut_off_voice list[32];
};
DATA(80122314, struct cut_off_voices g_cut_off_voices)
DATA(800b4218, REF(struct cut_off_voices) g_cut_off_voices_now)                 /* 0 while none is to be noted */

/* 800946c8 */ void cut_off_voices_note(uint32_t kinds);                        /* from now on */
/* 800946f4 */ void cut_off_voices_note_no_more(void);
/* 80094808 */ void cut_off_voice_note(const struct playing_track *track, int16_t sequence, int16_t number, uint8_t note, uint8_t velocity, REF(struct instrument_zone) zone, REF(struct instrument_sample) sample);
/* 80094704 */ void cut_off_voices_sound(int16_t sequence, uint8_t number, struct playing_track *track);  /* those of one track */

/* ---- samples in the chip's memory ------------------------------------------------------------------------------------------------------------ */

/* 8009505c */ uint32_t chip_sample_bytes(int32_t sample);                      // sample: 0 to 377
/* 800950a0 */ uint32_t chip_sample_place(int32_t sample);                      /* 0 if it is not there */  // sample: 0 to 377
/* 80095080 */ void chip_sample_put(int32_t sample, uint32_t place);            /* only notes where it is */  // sample: 0 to 377
/* 80095038 */ uint32_t chip_sample_at(int32_t sample); /* instrument_sample.at; nobody calls it */  // sample: 0 to 377

#endif
