/* What is played while the disc turns: movies, and what Jax says in a fight.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "disc_streams.h"

#include "controllers.h"
#include "game_loop.h"
#include "heap.h"
#include "model_files.h"
#include "pause_menus.h"
#include "picture_buffers.h"
#include "process.h"
#include "vector_math.h"

enum {                                                  /* what the drive can be told */
    DISC_GOES_TO = 2, DISC_PAUSES = 9, DISC_FILTERS = 13, DISC_SETS_MODE = 14, DISC_TELLS_PLACE = 17, DISC_STREAMS = 27
};

/* How loud what comes from the disc is, 0 to 127 */
static void set_volumes(uint8_t volume) {
    for (int i = 0; i < 4; i++) g_disc_volumes[i] = volume;
    CdMix(g_disc_volumes);
}

/* So much softer than the player has set the music */
static void set_volumes_below_music(uint8_t by) { set_volumes(g_music_volume > by ? g_music_volume - by : 0); }

/* ---- speech ---------------------------------------------------------------------------------------------------------- */

void speech_send(uint8_t command) {
    struct cd_position position;
    CdIntToPos(g_speech_first, &position);
    while (CdControl(command, (const uint8_t *)&position, NULL) != 1) {}
}

void speech_begin(int32_t first, int32_t end, int32_t in_a_hurry) {
    enum { FAST = 0x80, SOUND = 0x40, ONE_CHANNEL = 0x08 };
    const uint8_t mode[4] = {FAST | SOUND | ONE_CHANNEL, 0, 0, 0};
    g_speech_first = first;
    g_speech_first_again = first;
    g_speech_end = end;
    g_speech_zero = 0;
    CdControlF(DISC_SETS_MODE, mode);
    if (in_a_hurry) VSync(3);
    else process_sleep(2);
    speech_send(DISC_STREAMS);
}

/* The next sector to be played. Lets the others run until the drive has answered. */
static int32_t speech_place(void) {
    enum { ANSWERED = 2 };
    while (CdSync(0, g_speech_answer) != ANSWERED) process_sleep(1);
    return CdPosToInt((const struct cd_position *)&g_speech_answer[2]);
}

void speech_play(const char *file, uint8_t channel) {
    enum { SOFTER = 48, LAST_SECTORS = 20 };
    struct cd_file found;
    disc_path(file, g_stream_path);
    set_volumes_below_music(SOFTER);
    while (!CdSearchFile(&found, g_stream_path)) {}
    int32_t first = CdPosToInt(&found.position), end = CdPosToInt(&found.position) + (int32_t)(found.bytes / 2048);
    speech_begin(first, end, 0);
    const uint8_t filter[4] = {1, channel, 0, 0};
    CdControlF(DISC_FILTERS, filter);
    process_sleep(30);
    for (;;) {
        if (CdControlF(DISC_TELLS_PLACE, NULL)) {
            g_speech_now = speech_place();
            if (g_speech_now > g_speech_end - LAST_SECTORS) break;
        }
        process_sleep(1);
    }
    set_volumes(0);
    while (!CdControlF(DISC_PAUSES, NULL)) process_sleep(1);
}

void speech_stop(void) {
    processes_end(SPEECH_PROCESS);
    g_speaking = 0;
}

void jax_speaks_process(uint8_t channel) {
    if (random_up_to(10) < 7) process_end();
    if (g_speaking) process_end();
    g_speaking++;
    speech_play(g_level_number & 1 ? "jaxspch.str" : "jaxspch2.str", channel);
    process_sleep(30);
    g_speaking--;
}

static void begin_speech(uint32_t channel) {
    process_start_with(SPEECH_PROCESS, FUNCTION(jax_speaks_process), 500, channel, 0, 0, 0);
}

void jax_says(struct object *object, int32_t channel) {
    (void)object;
    if (!process_find(SPEECH_PROCESS)) begin_speech(channel);
}

void jax_says_something(void) {
    if (!process_find(SPEECH_PROCESS)) begin_speech(g_jax_sayings[random_up_to(6)]);
}

/* ---- movies: the decoder --------------------------------------------------------------------------------------------- */

/* The head of a frame, as the first of its sectors has it */
struct frame_head {
    union {
        FIELD(0x08, uint32_t number)
        FIELD(0x10, uint16_t width)
        FIELD(0x12, uint16_t height)
    };
};

/* The video memory has 16 bits in a word, so a row in true color takes half as much again. */
static int32_t words_for(int32_t dots) { return g_movie.true_color ? dots * 3 / 2 : dots; }

void movie_decoder_reset(struct movie_decoder *decoder, int32_t x, int32_t y, int32_t other_x, int32_t other_y) {
    for (int i = 0; i < 2; i++) {
        decoder->codes[i] = g_movie_codes[i];
        decoder->strips[i] = g_movie_strips[i];
    }
    decoder->codes_now = 0;
    decoder->strip_now = 0;
    decoder->frames[0].x = x;
    decoder->frames[0].y = y;
    decoder->frames[1].x = other_x;
    decoder->frames[1].y = other_y;
    decoder->frame_now = 0;
    decoder->strip.x = x;
    decoder->strip.y = y;
    decoder->strip.w = words_for(16);
    decoder->frame_done = 0;
}

void movie_begin_reading(const struct cd_position *where) {
    enum { STREAM = 0x100, FAST = 0x80, SOUND = 0x40 };
    do {
        while (!CdControl(DISC_GOES_TO, (const uint8_t *)where, NULL)) {}
    } while (!CdRead2(STREAM | FAST | SOUND));
}

void movie_begin(const struct cd_position *where, ref on_strip) {
    DecDCTReset(0);
    DecDCToutCallback(on_strip);
    StSetRing(g_movie_ring, 32);
    StSetStream(g_movie.true_color, 1, 0xFFFFFFFF, 0, 0);
    movie_begin_reading(where);
}

/* Goes over to the other one of the two places for frames. */
static void next_place(struct movie_decoder *decoder) {
    decoder->frame_done = 1;
    decoder->frame_now = !decoder->frame_now;
    decoder->strip.x = decoder->frames[decoder->frame_now].x;
    decoder->strip.y = decoder->frames[decoder->frame_now].y;
}

static void decode_strip(struct movie_decoder *decoder) {
    DecDCTout(decoder->strips[decoder->strip_now], decoder->strip.w * decoder->strip.h / 2);
}

void movie_strip_ready(void) {
    struct movie_decoder *decoder = &g_movie_decoder;
    if (g_movie_serves_disc && g_disc_sector_waits) {
        StCdInterrupt();
        g_disc_sector_waits = 0;
    }
    const struct rect place = decoder->strip;
    int32_t ready = decoder->strip_now;
    const struct rect *frame = &decoder->frames[decoder->frame_now];
    decoder->strip.x += decoder->strip.w;
    decoder->strip_now = !ready;
    if (decoder->strip.x < frame->x + frame->w) decode_strip(decoder);
    else next_place(decoder);
    LoadImage(&place, decoder->strips[ready]);
}

ref movie_next_frame(struct movie_decoder *decoder) {
    uint32_t frame, head;
    int32_t tries = 0x800000;
    while (StGetNext(&frame, &head)) {
        if (--tries == 0) {
            g_movie_stops = MOVIE_WITHOUT_DATA;
            return 0;
        }
    }
    const struct frame_head *it = AT(struct frame_head, head);
    if (it->number >= g_movie.frames) g_movie_over = 1;
    g_movie_width = it->width;
    g_movie_height = it->height;
    decoder->frames[0].w = decoder->frames[1].w = words_for(g_movie_width);
    decoder->frames[0].h = decoder->frames[1].h = g_movie_height;
    decoder->strip.h = g_movie_height;
    return frame;
}

void movie_unpack_next(struct movie_decoder *decoder) {
    ref frame = movie_next_frame(decoder);
    if (!frame) {
        g_movie_stops = MOVIE_WITHOUT_FRAME;
        return;
    }
    decoder->codes_now = !decoder->codes_now;
    DecDCTvlc(frame, decoder->codes[decoder->codes_now]);
    StFreeRing(frame);
}

/* If that takes too long, it goes on as if the frame were there. */
void movie_wait_for_frame(struct movie_decoder *decoder) {
    for (int32_t patience = 0x800000; !decoder->frame_done;) {
        if (--patience == 0) next_place(decoder);
        else port_wait();
    }
    decoder->frame_done = 0;
}

/* ---- movies: playing one --------------------------------------------------------------------------------------------- */

/* Makes both halves of the video memory black that pictures are in. */
static void clear_both(void) {
    const struct rect upper = {0, 0, 512, 240}, lower = {0, 256, 512, 496};
    ClearImage(&upper, 0, 0, 0);
    DrawSync(0);
    VSync(0);
    ClearImage(&lower, 0, 0, 0);
    DrawSync(0);
    VSync(0);
}

static void show(int32_t y, int32_t words, int32_t height) {
    struct disp_env env;
    SetDefDispEnv(&env, 0, y, words, height);
    if (g_movie.true_color) {
        env.colors_24_bit = g_movie.true_color;
        env.shown.w = env.shown.w * 2 / 3;
    }
    PutDispEnv(&env);
}

static void describe_movie(int32_t frames) {
    g_movie = (struct movie){.true_color = 1, .one = 1, .frames = frames, .x = 0, .y = 0, .width = 320, .height = 240};
}

static void allocate_buffers(void) {
    enum { RING_BYTES = 0x10000, CODE_BYTES = 0x28000, STRIP_BYTES = 23040 };
    g_movie_ring = ADDRESS(heap_allocate(RING_BYTES));
    for (int i = 0; i < 2; i++) g_movie_codes[i] = ADDRESS(heap_allocate(CODE_BYTES));
    for (int i = 0; i < 2; i++) g_movie_strips[i] = ADDRESS(heap_allocate(STRIP_BYTES));
    g_movie_strip_middle = g_movie_strips[1] + STRIP_BYTES / 2;
}

static void free_buffers(void) {
    heap_free(AT(void, g_movie_ring));
    for (int i = 0; i < 2; i++) heap_free(AT(void, g_movie_codes[i]));
    for (int i = 0; i < 2; i++) heap_free(AT(void, g_movie_strips[i]));
}

/* Shows one frame after the other, until the last one or until the sound has faded out after somebody has skipped the rest. */
static void play_frames(struct movie_decoder *decoder, int32_t can_skip) {
    enum { SOFTER_EACH_FRAME = 24 };
    for (;;) {
        DecDCTin(decoder->codes[decoder->codes_now], g_movie.true_color ? 3 : 2);
        decode_strip(decoder);
        movie_unpack_next(decoder);
        movie_wait_for_frame(decoder);
        VSync(0);
        show(decoder->frame_now ? 0 : 256, words_for(g_movie.width), g_movie.height);
        SetDispMask(1);
        if (g_movie_over == 1) return;
        controllers_read();
        if (g_buttons & (BUTTON_CROSS | BUTTON_START) && can_skip) g_movie_stops = MOVIE_SKIPPED;
        if (g_movie_stops) {
            set_volumes(g_disc_volumes[0] > SOFTER_EACH_FRAME ? g_disc_volumes[0] - SOFTER_EACH_FRAME : 0);
            if (g_disc_volumes[0] == 0) return;
        }
    }
}

void movie_play(const char *file, int32_t frames, int32_t serve_disc, int32_t can_skip) {
    enum { SOFTER = 32 };
    g_game_state = GAME_MOVIE;
    DrawSync(0);
    VSync(0);
    clear_both();
    describe_movie(frames);
    show(0, 480, 240);
    VSync(0);
    pictures_of_320();
    set_volumes_below_music(SOFTER);
    struct cd_file found;
    disc_path(file, g_stream_path);
    if (!CdSearchFile(&found, g_stream_path)) return;

    g_movie_stops = 0;
    allocate_buffers();
    describe_movie(frames);
    g_movie_serves_disc = serve_disc;
    movie_decoder_reset(&g_movie_decoder, 0, 0, 0, 256);
    movie_begin(&found.position, FUNCTION(movie_strip_ready));
    movie_unpack_next(&g_movie_decoder);
    g_movie_over = 0;
    play_frames(&g_movie_decoder, can_skip);

    DecDCToutCallback(0);
    StUnSetRing();
    CdControlB(DISC_PAUSES, NULL, NULL);
    VSync(0);
    VSync(0);
    DrawSync(0);
    VSync(0);
    const struct rect upper = {0, 0, 512, 240}, lower = {0, 256, 512, 496};
    ClearImage(&upper, 0, 0, 0);
    ClearImage(&lower, 0, 0, 0);
    DrawSync(0);
    free_buffers();
    VSync(0);
    pictures_of_512();
    VSync(0);
    VSync(0);
}
