/* The sound driver: its beginning and its end, its clock, the files it reads, and what all its parts share.
 *
 * It is Midway's own. It plays sequences, which are lists of notes, on the 24 voices of the sound chip. A piece of music is one, and
 * so is every other sound: that has a single note. 120 times a second an interrupt goes on with all that play. The rest of the
 * driver is in
 *
 *     sound_banks.h           which sequences, instruments and samples there are, and loading them
 *     playing_sequences.h     what the game asks for: to play a sequence, to change, hold or stop it
 *     sequence_tracks.h       how a sequence goes on: the interrupt, and all that the data of a track can say
 *     chip_voices.h           how its notes come to be heard: the voices of the chip
 *     chip_volumes.h          the chip as a whole: how loud it is, and its reverb
 *
 * The game uses about half of the driver. `Nobody calls it` is also said of what is only called by such a function.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKSF_SOUND_DRIVER_H
#define MKSF_SOUND_DRIVER_H

#include "game.h"
#include "library.h"

/* ---- what plays ------------------------------------------------------------------------------------------------------------ */

/* A sequence that plays. The same one can play several times at once. */
struct playing_sequence {
    uint8_t flags;                                      /* PLAYING_SEQUENCE_... */
    uint8_t runs;                                       /* 1, or 0 while all of its tracks are still */
    int16_t sequence;                                   /* its number */
    uint8_t tracks, running_tracks;                     /* how many it has yet, and how many of them are not still */
    uint8_t unread[2];                                  /* 128 and 64: perhaps a volume and a pan for all of it */
    int32_t group;                                      /* the number under which the game can change several together */
    REF(uint8_t) track_list;                            /* the numbers of its tracks, NO_TRACK where there is none */
    REF(uint8_t) gates, counters;                       /* for the jumps in its data; it has none of either */
};
enum { PLAYING_SEQUENCE_USED = 1, PLAYING_SEQUENCE_KEPT = 2 };
enum { NO_TRACK = 255 };

/* One of its tracks. Its data is a chain of commands with the time from one to the next, in steps: a beat has `beat` of them. */
struct playing_track {
    uint8_t flags;                                      /* PLAYING_TRACK_... */
    uint8_t number;                                     /* its place among all tracks */
    uint8_t sequence;                                   /* and that of its sequence among those that play */
    uint8_t kind;                                       /* TRACK_OF_EFFECT or TRACK_OF_MUSIC */
    int16_t instrument;
    int16_t pitch;                                      /* 0, up to 8191 higher or 8192 lower: as far as the instrument bends */
    uint32_t wait;                                      /* steps from the last command to the next */
    uint8_t reverb;                                     /* 0: none */
    uint8_t volume;                                     /* up to 127 */
    uint8_t pan;                                        /* 0 left, 64 in the middle, 127 right */
    uint8_t mutes;                                      /* a bit for each number that sound_how.mute can have; no track has any */
    uint8_t output;                                     /* OUTPUT_... */
    uint8_t voices;                                     /* how many of the chip sound for it */
    uint8_t pad[2];
    int16_t beat;                                       /* steps: 120, in music 480 */
    int16_t tempo;                                      /* beats a minute */
    int16_t label_count, label_count_again;
    uint32_t steps_a_tick;                              /* these two have 16 bits behind the point */
    uint32_t fraction;                                  /* of a step that is left */
    uint32_t waited;                                    /* steps since the last command */
    uint32_t steps;                                     /* and since it began */
    uint32_t last_step;                                 /* PLAYING_TRACK_ENDS: it stops then */
    ref start, at;                                      /* its data, and where in it the next command is */
    REF(uint32_t) labels;                               /* where it can jump to, counted from `start` */
    REF(ref) calls, next_call, calls_end;               /* where it goes on after a call: there is room for none */
    uint32_t bytes, bytes_again;                        /* of its data */
};
enum {
    PLAYING_TRACK_USED = 0x01,
    PLAYING_TRACK_HELD = 0x02,                          /* still because the game wants it, not because it is over (but see sound_how.mute) */
    PLAYING_TRACK_KEPT = 0x04,                          /* it is not given back when it is over; no track is */
    PLAYING_TRACK_STILL = 0x08,                         /* it does not go on. If it is not HELD, it only waits until its last voice is silent. */
    PLAYING_TRACK_ENDS = 0x10,                          /* `last_step` counts */
    PLAYING_TRACK_REPEATS = 0x20,                       /* it begins again where it would end, unless it is shorter than 16 steps */
    PLAYING_TRACK_JUMPED = 0x40,                        /* `at` and `wait` have been set by a command: they stay as they are */
    PLAYING_TRACK_PEDAL_UP = 0x80                       /* notes end as their keys are let go */
};
enum { TRACK_OF_EFFECT, TRACK_OF_MUSIC };               /* which of the two volumes that the player sets counts for it */
enum { OUTPUT_NONE, OUTPUT_CHIP };                      /* All tracks have the second. With the first one nothing would be heard. */

/* A voice of the chip: number n is the nth */
struct playing_voice {
    uint8_t flags;                                      /* PLAYING_VOICE_... */
    uint8_t output;                                     /* OUTPUT_CHIP */
    uint8_t number;
    uint8_t track;                                      /* the number of the track that it sounds for */
    uint8_t priority;                                   /* only a note with as much can take it away */
    uint8_t note, velocity;
    uint8_t pedal_holds;                                /* its key was let go while the pedal was down */
    REF(struct instrument_zone) zone;
    REF(struct instrument_sample) sample;
    uint32_t time;                                      /* by g_driver_time: when it began. PLAYING_VOICE_FADES: when it will be silent */
};
enum { PLAYING_VOICE_USED = 1, PLAYING_VOICE_FADES = 2 };

/* Somebody who wants to know when a sequence comes to a mark (track_mark). There is room for none. */
struct sequence_listener { uint8_t used, mark; int16_t value; ref function; };

/* All there is to play with, and how much of it is in use */
struct sound_state {
    REF(uint32_t) time;                                 /* g_driver_time */
    uint8_t sequences, tracks, voices;                  /* how many play */
    uint8_t most_voices;                                /* 24 */
    uint8_t pad;
    uint8_t listeners;
    uint8_t most_tracks;                                /* of one sequence: 16 */
    uint8_t most_calls;                                 /* of one track, one within the other: 0 */
    REF(struct instrument_file_head) file;
    REF(struct sequence_listener) listener_list;
    REF(struct instrument_bank) instruments;
    REF(struct playing_sequence) sequence_list;
    REF(struct playing_track) track_list;
    REF(struct playing_voice) voice_list;
};

DATA(801225d8, struct sound_state g_the_sound_state)
DATA(801225fc, REF(struct sound_state) g_sound_state)   /* 0 until instruments are loaded */

/* How many of all of them there is room for */
DATA(800b4088, int32_t g_most_voices)                   /* 24 */
DATA(800b408c, uint32_t g_most_sequences)               /* 26 */
DATA(800b4090, uint32_t g_most_tracks)                  /* 25: so no more than 25 sounds */
DATA(800b4094, uint32_t g_gates_of_sequence)            /* 0, as are the next two */
DATA(800b4098, uint32_t g_counters_of_sequence)
DATA(800b409c, uint32_t g_most_listeners)
DATA(800b40a0, uint32_t g_most_tracks_of_sequence)      /* 16 */
DATA(800b40a4, uint32_t g_most_calls_of_track)          /* 0 */

/* The driver's functions keep in fixed places what C has in local variables. Nobody looks at these after the function is done. */
DATA(80121f28, uint8_t g_sequence_work[224])            /* those of sequence_tracks.h */
DATA(80122008, uint8_t g_chip_work[264])                /* and of chip_voices.h */

/* ---- beginning and end ---------------------------------------------------------------------------------------------------------- */

/* What the game tells the driver at first */
struct driver_setup {
    ref open, read, seek, size, close;                  /* functions for files, with the arguments of C's fopen and so on */
    ref transfer;                                       /* one that brings samples to the chip: (file, to, bytes) */
    REF(const uint8_t) volume_curve;                    /* 128 numbers each; 0 for a straight line */
    REF(const int16_t) pan_curve;
    int32_t ticks;                                      /* so many times a second comes the interrupt */
    int32_t own_timer;                                  /* the driver is to set the timer itself. The game does that: sound_timer_start. */
    int32_t watches_voices;                             /* the chip is asked in each tick which of its voices are silent */
};

/* The first six of these, as they were given */
struct driver_files { ref open, read, seek, size, close, transfer; };
DATA(80121f08, struct driver_files g_driver_files)
DATA(80013fb8, char g_driver_file_mode[4])              /* rb */

DATA(800b43a8, int32_t g_driver_has_begun)
DATA(800b43ac, int32_t g_instruments_are_loaded)        /* and with them there is a g_sound_state: before that nothing can be played */

/* 80092404 */ void driver_set_up(const struct driver_setup *setup);
/* 80099ba4 */ int32_t driver_begin(void);              /* 1, or 0 if it had begun already */
/* 80099ab0 */ int32_t driver_has_begun(void);
/* 800924d0 */ void driver_end(void);                   /* nobody calls it, nor the next one */
/* 80099c08 */ void driver_finish(int32_t stops_timer); /* 1: calls driver_timer_end even if the driver's own timer does not run */

/* What would be done for another console, or for a game that wants it. The first calls chip_start, the others are empty. */
/* 80092150 */ void driver_output_begin(void);
/* 80092170 */ void driver_output_end(void);
/* 80092178 */ ref driver_memory_ask(int32_t bytes);    /* always 0 */
/* 80092180 */ void driver_memory_return(ref memory);

/* ---- the clock --------------------------------------------------------------------------------------------------------------------- */

DATA(800b40bc, uint16_t g_driver_ticks)                 /* a second: 120 */
DATA(80121f00, uint32_t g_driver_tick_length)           /* in thousandths of a second, with 16 bits behind the point */
DATA(800b40b4, uint32_t g_driver_tick_count)
DATA(800b40b8, uint32_t g_driver_time)                  /* thousandths of a second since the start */
DATA(800b40c4, uint32_t g_driver_time_fraction)
DATA(800b40c0, int32_t g_sequences_run)                 /* 0: the interrupt leaves them alone */
DATA(800b40a8, int32_t g_driver_has_timer)              /* as it was set up: 0 */
DATA(800b40ac, int32_t g_driver_watches_voices)         /* 1 */
DATA(800b40b0, int32_t g_driver_timer_runs)             /* its own one, so 0 */
DATA(800b40cc, int32_t g_driver_timer_event)

/* 80092370 */ int32_t driver_on_timer(void);           /* the interrupt. It gives 0, for nobody. */
/* 80092228 */ void driver_set_ticks(uint16_t ticks);   // ticks: 1 to 1000
/* 80092250 */ uint16_t driver_ticks(void);
/* 80092260 */ void driver_work_out_tick_length(void);
/* 800922bc */ uint32_t driver_tick_length(void);
/* 800922cc */ uint32_t steps_a_tick(int16_t ticks, int16_t beat, int16_t tempo);  /* how fast a track goes: playing_track.steps_a_tick */  // ticks: 1 to 1000
/* 800924f0 */ uint32_t driver_timer_length(uint32_t ticks);                    /* what the timer has to count to */  // ticks: 1 to 1000
/* 80092188 */ void sequences_rest(void);
/* 80092198 */ void sequences_run(void);

/* The driver's own timer. These do nothing with it unless it has one. */
/* 80092520 */ void driver_timer_start(void);
/* 800925cc */ void driver_timer_start_and_run(void);   /* nobody calls it */
/* 800925f8 */ void driver_timer_stop(void);            /* also sets both volumes of the chip to what they are */
/* 80099b64 */ void driver_timer_begin(void);           /* only call them */
/* 80099b84 */ void driver_timer_end(void);

/* While the driver is locked there are no interrupts. It can be locked several times over. */
DATA(800b40c8, int32_t g_driver_locks)
/* 800921ac */ void driver_lock(void);
/* 800921ec */ void driver_unlock(void);

/* They come from the compiler's own library: C has / for that. */
GONE(80092824, "divides numbers of 64 bits")
GONE(80092844, "divides numbers of 64 bits, and gives the rest too")

/* ---- files ----------------------------------------------------------------------------------------------------------------------------- */

/* 8009268c */ int32_t driver_file_open(const char *name);                      /* The driver takes 0 for a failure. The game's function gives -1. */
/* 800926bc */ int32_t driver_file_read(void *to, int32_t bytes, int32_t file); /* gives how many it got */  // bytes: 0 to 20000
/* 800926e8 */ int32_t driver_file_seek(int32_t file, int32_t bytes, int32_t from);  /* 0 if it worked */
/* 80092710 */ int32_t driver_file_size(int32_t file);  /* nobody calls it */
/* 80092738 */ void driver_file_close(int32_t file);

/* The same for a file with all samples, which this game does not have */
/* 80092760 */ int32_t sample_bank_file_open(const char *name);
/* 80092790 */ int32_t sample_bank_file_transfer(int32_t file, uint32_t to, int32_t bytes, int32_t at);  /* to the chip; gives how many it got */
/* 800927fc */ void sample_bank_file_close(int32_t file);

/* Files can be packed, each in one of 255 ways. None is, and there is no function to unpack one. */
DATA(80121f20, ref g_unpacker)                          /* 0 */
/* 80092104 */ void driver_set_unpacker(ref function);  /* nobody calls it */
/* 80092114 */ int32_t driver_unpack(uint8_t way, const char *name, int32_t at, void *to, int32_t bytes);  /* below 0 if it cannot be done. `bytes` is how many there are in the end. */

/* What went wrong with a file: a function can be set for each of the three files that is told so. The game sets none. */
enum { FILE_NOT_OPENED = 1, FILE_NOT_READ = 2, FILE_NOT_THAT_LONG = 3 };

/* A function for printing (a guess): it gets whatever driver_print is called with. Nobody sets one, and nobody prints. */
DATA(80121f04, ref g_driver_printer)
/* 800920c8 */ void driver_set_printer(ref function);
/* 800920d8 */ void driver_print(uint32_t a, uint32_t b, uint32_t c, uint32_t d);

DATA(800b43b0, int32_t g_driver_unread)
/* 80099b40 */ void driver_set_unread(void);            /* 1; nobody calls it */

#endif
