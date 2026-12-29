/* What is played while the disc turns: movies, and what Jax says in a fight.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKSF_DISC_STREAMS_H
#define MKSF_DISC_STREAMS_H

#include "game.h"

DATA(80114940, char g_stream_path[128])                 /* the file on the disc that is played, as the library wants it */
DATA(800b5218, uint8_t g_disc_volumes[4])               /* for CdMix: left to left, to right, right to right, to left */

/* ---- movies ------------------------------------------------------------------------------------------------------------ */

struct movie {
    int32_t true_color;                                 /* 24 bits for a dot instead of 15 */
    int32_t one;                                        /* always 1; nothing reads it */
    uint32_t frames;                                    /* it is over with this one */
    int32_t x, y, width, height;                        /* what is shown of the video memory; nothing reads x and y */
};

/* A frame comes from the disc into a ring, and is unpacked into codes that the MDEC takes. The MDEC gives the texture in
 * upright strips of 16 dots, and those go into the video memory. Of everything there are two, for taking turns. */
struct movie_decoder {
    REF(uint32_t) codes[2];
    int32_t codes_now;                                  /* 0 or 1: the one of the newest frame */
    ref strips[2];
    int32_t strip_now;                                  /* the one the MDEC is filling */
    struct rect frames[2];                              /* where they are in the video memory: 3 wide for 2 dots in true color */
    int32_t frame_now;                                  /* the one that is being filled */
    struct rect strip;                                  /* where the next strip goes */
    int32_t frame_done;                                 /* set when its last strip is there */
};

DATA(80114a00, struct movie g_movie)
DATA(801149c0, struct movie_decoder g_movie_decoder)
DATA(801149f8, int32_t g_movie_serves_disc)             /* with each strip, the library may first take what the disc has given */
DATA(80119b04, uint32_t g_disc_sector_waits)            /* the library's: a sector came while it could not take it */
DATA(800b51e4, ref g_movie_ring)                        /* 32 sectors */
DATA(800b51e8, REF(uint32_t) g_movie_codes[2])
DATA(800b51f0, ref g_movie_strips[2])
DATA(800b51f8, ref g_movie_strip_middle)                /* halfway through the second one; nothing reads it */
DATA(800b47a4, int32_t g_movie_width)                   /* as the frames themselves say */
DATA(800b47a8, int32_t g_movie_height)
DATA(800b47ac, int32_t g_movie_over)                    /* the last frame has come */
DATA(800b5228, int16_t g_movie_stops)                   /* 0, or why it ends early: as soon as the sound has faded out */
enum { MOVIE_SKIPPED = 1, MOVIE_WITHOUT_FRAME, MOVIE_WITHOUT_DATA };

/* `frames` is how many it has. Cross or start ends it if can_skip is set. All callers want true color and serve_disc. */
/* 800382e8 */ void movie_play(const char *file, int32_t frames, int32_t serve_disc, int32_t can_skip);
/* 80038884 */ void movie_decoder_reset(struct movie_decoder *decoder, int32_t x, int32_t y, int32_t other_x, int32_t other_y);
/* 800388f4 */ void movie_begin(const struct cd_position *where, ref on_strip);
/* 80038cd4 */ void movie_begin_reading(const struct cd_position *where);
/* 80038960 */ void movie_strip_ready(void);            /* the MDEC's callback: shows the strip and asks for the next one */
/* 80038aa0 */ void movie_unpack_next(struct movie_decoder *decoder);
/* 80038b34 */ ref movie_next_frame(struct movie_decoder *decoder);     /* its place in the ring, 0 if none came */
/* 80038c40 */ void movie_wait_for_frame(struct movie_decoder *decoder);

/* The library in movilib.ovr, which is loaded only for movies. Those that reach the MDEC are native. */
/* movilib:801276c4 */ void DecDCTReset(int32_t mode);
/* movilib:80127828 */ void DecDCTin(REF(uint32_t) codes, int32_t mode);    /* 1 for true color, 2 for the transparency bit */
/* movilib:801278a4 */ void DecDCTout(ref strip, int32_t words);
/* movilib:80127960 */ void DecDCToutCallback(ref function);
/* movilib:80127ed4 */ void DecDCTvlc(ref frame, REF(uint32_t) codes);     /* unpacks a frame into codes for DecDCTin */

/* ---- speech ------------------------------------------------------------------------------------------------------------ */

/* The game goes on meanwhile, but nothing else can be read: disc_files.h ends it first. A file has several channels, each with
 * something else to say. */

DATA(800b51d4, int32_t g_speech_first)                  /* its sectors */
DATA(800b51d8, int32_t g_speech_end)
DATA(800b51dc, int32_t g_speech_first_again)            /* nothing reads these two */
DATA(800b51e0, int32_t g_speech_zero)
DATA(800b521c, uint8_t g_speaking)                      /* how many processes speak: 0 or 1 */
DATA(800b5234, int32_t g_speech_now)                    /* the sector that is played */
DATA(800b5238, uint8_t g_speech_answer[8])              /* the drive's when asked for that: the place is in the third and after */
DATA(800a0c1c, uint8_t g_jax_sayings[8])                /* channels, for 1 to 6 */

/* 80037fe0 */ void speech_play(const char *file, uint8_t channel);     /* for a process: comes back when it is over */
/* 80037f60 */ void speech_begin(int32_t first, int32_t end, int32_t in_a_hurry);   /* waits without letting others run if in_a_hurry is set */
/* 80037f14 */ void speech_send(uint8_t command);       /* a command to the drive with g_speech_first */
/* 80038174 */ void speech_stop(void);
/* 80038194 */ void jax_speaks_process(uint8_t channel);        /* More often than not he keeps quiet. Levels with an odd number have another file. */
/* 80038238 */ void jax_says(struct object *object, int32_t channel);   /* a cue as well, so it has an object */
/* 80038288 */ void jax_says_something(void);

#endif
