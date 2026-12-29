/* What the sound driver can play, and with what: the table of all sequences, the instruments, and the samples in the chip's memory.
 *
 * Both tables are read at the start and stay. Which sequences and which samples are there changes with the level: the game loads
 * them itself, from files of its own (sound_files.h), and tells the driver where they are with sequence_use and chip_sample_put.
 * The driver could also do that, from the file behind the table and from one with all samples, but no game function asks it to.
 *
 *     mkmsf.wsd     a sound_file_head, a sequence_row for each sequence, and then all sequences
 *     mkmsf.wmd     a sound_file_head, the first 24 bytes of an instrument_bank, the instruments, their zones, the samples
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKSF_SOUND_BANKS_H
#define MKSF_SOUND_BANKS_H

#include "sound_driver.h"

/* ---- the files ------------------------------------------------------------------------------------------------------------- */

struct sound_file_head {
    uint32_t mark;                                      /* SPSX, and SSEQ in the file of sequences, where nobody looks */
    int32_t version;                                    /* 2 */
    uint8_t unread[6];
    uint16_t sequences;                                 /* 272. In the file of instruments nobody reads it. */
    uint8_t packed;                                     /* in which way what follows is packed, 0 for not at all */
    uint8_t pad[3];
    uint32_t packed_bytes;                              /* and how long it is then */
    uint32_t bytes;                                     /* of what follows: the rows, or instruments, zones and samples */
    uint32_t unread_too;
};
struct instrument_file_head { struct sound_file_head head; REF(struct sequence_row) sequences; }; /* the second is of the other file */

DATA(80122598, struct instrument_file_head g_instrument_file_head)
DATA(80122550, struct sound_file_head g_sequence_table_head)
enum { INSTRUMENT_FILE_MARK = 0x58535053 };             /* SPSX */

/* A sequence as the table has it */
struct sequence_row {
    uint16_t tracks;                                    /* 1 in all but nine */
    uint8_t packed, pad;                                /* as above */
    uint32_t bytes;                                     /* of all its tracks */
    uint32_t at;                                        /* where in the file they are, counted from behind the table */
    REF(struct loaded_track) loaded;                    /* 0 while it is not in memory */
};
/* and in memory: a table of its tracks, and these one after the other. Each has its head, its labels and its data. */
struct loaded_track { REF(struct track_head) head; REF(uint32_t) labels; ref data; };
struct track_head {                                     /* what a playing_track begins with */
    uint8_t kind, reverb;
    int16_t instrument, pitch;
    uint8_t volume, pan;
    uint8_t unread, mutes;
    int16_t beat, tempo;
    int16_t label_count;
    uint32_t bytes;                                     /* of its data */
};

/* An instrument is a number of zones: which sample is played for which notes, and how. Some notes have several at once. */
struct instrument { uint8_t zones, pad; int16_t first_zone; };
struct instrument_zone {
    uint8_t priority;                                   /* 100 for all effects, 0 for music but for twelve instruments with 101 */
    uint8_t unread;                                     /* 128 for music, else 0 */
    uint8_t volume;
    int8_t pan;                                         /* 64: where the track is */
    uint8_t root_note, root_fine;                       /* the note at which the sample is as it was recorded, and 128ths of a half tone */
    uint8_t lowest_note, highest_note;
    int8_t bends_down, bends_up;                        /* as far as the pitch of a track can go, in half tones */
    int16_t sample;
    uint16_t envelope_1, envelope_2;                    /* attack, decay, sustain and release, as the chip wants them */
};
struct instrument_sample {
    uint32_t at;                                        /* in the file with all samples, which is not on the disc */
    uint32_t bytes;
    uint32_t place;                                     /* in the chip's memory; 0 while it is not there */
};
struct instrument_bank {
    int32_t unread;                                     /* 31 */
    int16_t instruments, instrument_bytes;              /* 348 of 4 bytes */
    int16_t zones, zone_bytes;                          /* 383 of 16 */
    int16_t samples, sample_bytes;                      /* 378 of 12 */
    uint8_t unread_too[8];                              /* 0 */
    ref memory;                                         /* where they are, one after the other, each from a multiple of 8 on */
};
DATA(801225bc, struct instrument_bank g_instrument_bank)

/* ---- instruments ------------------------------------------------------------------------------------------------------------- */

/* With them come the lists of all that can play: they are in the same memory, behind the samples. */
DATA(800b43a4, int32_t g_instrument_file_open)          /* what the function that opens files gave for it, as the next two of the kind */
DATA(800b43b8, ref g_driver_memory)
DATA(800b43bc, ref g_driver_memory_end)                 /* as far as it was needed */
DATA(800b43c0, int32_t g_driver_memory_bytes)           /* as much as there was; nobody reads it */
DATA(800b43b4, int32_t g_driver_memory_is_own)          /* it did not come from the game */

/* 80099d88 */ int32_t instruments_bytes(const char *name);                     /* how much memory instruments_load will need; 0 if the file is not right */
/* 8009a030 */ int32_t instruments_load(const char *name, ref memory, int32_t bytes);  /* 1 if it worked */  // bytes: 0 to 20000
/* 80099d04 */ void instruments_drop(void);             /* everything stops, and nothing can be played any more */
/* 80099ac0 */ int32_t instruments_are_loaded(void);
/* 80099a10 */ REF(struct sound_state) driver_state(void);                      /* g_sound_state */
/* 800999cc */ void driver_memory_clear(void *memory, int32_t bytes);           // bytes: 0 to 20000
/* 80099cb4 */ void driver_memory_done(void);           /* gives it back if it is the driver's own */
/* 80099c94 */ ref driver_memory(void);                 /* nobody calls these five */
/* 80099ca4 */ ref driver_memory_end(void);
/* 80099a20 */ int32_t instrument_count(void);
/* 80099a50 */ int32_t instrument_zone_count(void);
/* 80099a80 */ int32_t instrument_sample_count(void);

DATA(800b43c4, ref g_instrument_file_on_fault)          // 0 to 0: a function, (argument, FILE_...), but nobody sets it, as for the other files
DATA(800b43c8, uint32_t g_instrument_file_fault_argument)
/* 80099994 */ void instrument_file_fault(int32_t fault);                       // fault: 1 to 3
/* 800999f8 */ void instrument_file_set_on_fault(ref function, uint32_t argument);  /* nobody calls it */

/* ---- sequences ----------------------------------------------------------------------------------------------------------------- */

DATA(80122570, REF(struct sound_state) g_sequence_table_state)
DATA(80122574, REF(const char) g_sequence_table_name)
DATA(80122578, int32_t g_sequence_count)                /* 272 */
DATA(8012258c, uint32_t g_sequences_at)                 /* where in the file the first one is, for the functions below that are gone */
DATA(80122590, int32_t g_sequence_table_is_loaded)
DATA(80122588, int32_t g_sequence_table_file_open)
DATA(8012257c, int32_t g_sequence_table_file_users)     /* it is closed when nobody needs it any more */

/* 800989cc */ uint32_t sequence_table_bytes(REF(struct sound_state) state, REF(const char) name);  /* how much memory it will need; 0 if the file is not right */
/* 80098a7c */ uint32_t sequence_table_load(REF(struct sound_state) state, REF(const char) name, int32_t leaves_open, ref memory);  /* the same */
/* 80098c18 */ void sequence_table_drop(void);          /* nobody calls it */
/* 800986bc */ int32_t sequence_count(void);
/* 800986cc */ int32_t sequence_exists(int32_t sequence);
/* 800986f8 */ int32_t sequence_table_file_open(void);  /* 1 if it is open. It has to be closed as many times as it was opened. */
/* 80098764 */ void sequence_table_file_close(void);

/* A sequence that is in memory already: where the table of its tracks is to go, and where these are. Gives how many bytes the tracks
 * have. sequence_table_of_tracks_bytes says how many the table takes. */
/* 80098f34 */ uint32_t sequence_use(int32_t sequence, REF(struct loaded_track) table, ref tracks);
/* 80098e98 */ uint32_t sequence_table_of_tracks_bytes(int32_t sequence);
/* 80099ad0 */ int32_t sequence_is_loaded(int32_t sequence);
/* 80098d94 */ int32_t sequence_drop(int32_t sequence); /* 1 if it was there */
/* 8009919c */ int32_t sequences_drop(int32_t first, int32_t count);            /* 1 if there was one to look at */  // count: 0 to 1024

/* 80098e1c */ int32_t sequence_is_there(int32_t sequence);                     /* the same as sequence_is_loaded; nobody calls it */

GONE(80098c40, "nothing calls it; it would say how much memory a sequence needs that sequence_load is to read")
GONE(8009905c, "nothing calls it; it would say the same for several")
GONE(80098cf8, "nothing calls it; it would load a sequence from the file of all, if it is not there yet")
GONE(800990e8, "nothing calls it; it would load several")
GONE(800987b8, "nothing calls it; it would read a sequence, with the tracks where sequence_use has them")

DATA(80122580, ref g_sequence_table_on_fault)           // 0 to 0: nobody sets it
DATA(80122584, uint32_t g_sequence_table_fault_argument)
/* 8009866c */ void sequence_table_fault(int32_t fault);                        // fault: 1 to 3
/* 800986a4 */ void sequence_table_set_on_fault(ref function, uint32_t argument);  /* nobody calls it */

/* ---- samples from a file with all of them ---------------------------------------------------------------------------------------- */

/* The game does not have such a file. */
GONE(80099504, "nothing calls it; it would open the file, for the instruments of a sound_state")
GONE(800995f4, "nothing calls it; it would close the file")
GONE(80099444, "nothing calls it; it would open the file for one more who needs it")
GONE(800994b0, "nothing calls it; it would close the file behind the last one")
GONE(80099228, "nothing calls it; it would say how much the samples of several instruments take in the chip's memory")
GONE(8009961c, "nothing calls it; the same for one, but of several samples only the last one counts")
GONE(800992b4, "nothing calls it; it would bring the samples of several instruments to the chip")
GONE(8009974c, "nothing calls it; the same for one, but it puts all its samples at one place")
GONE(80099368, "nothing calls it; it would forget the samples of several instruments")
GONE(800998e8, "nothing calls it; the same for one")
GONE(800993f4, "nothing calls it; it would tell a function of the game what is wrong with the file")
GONE(8009942c, "nothing calls it; it would set that function")

#endif
