/* The game's sounds and its music. game_sounds.h says how they go together; the driver behind them plays sequences by number.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "game_sounds.h"

#include "chip_volumes.h"
#include "disc_files.h"
#include "heap.h"
#include "library.h"
#include "lists.h"
#include "picture_buffers.h"
#include "playing_sequences.h"
#include "process.h"
#include "sound_files.h"
#include "vector_math.h"

/* ---- how loud, and from where ---------------------------------------------------------------------------------------- */

static int32_t distance_to_player(const struct point *place) {
    const struct point *player = &object_of(the_player())->place;
    int32_t x = place->x - player->x, y = place->y - player->y, z = place->z - player->z;
    return SquareRoot12(x * x + y * y + z * z) >> 6;    /* the root has 6 bits behind the point here */
}

/* Where a place lies between left and right, as the camera sees it. What is `breadth` to the side comes from one side only. */
static uint8_t pan_of(const struct point *place, int32_t breadth) {
    enum { MIDDLE = 64 };
    struct point seen;
    matrix_transform(&g_view, place, &seen);
    int32_t edge = (1 << breadth) - 1, side = seen.x > edge ? edge : seen.x < -edge ? -edge : seen.x;
    return (side >> (breadth - 6)) + MIDDLE;
}

int32_t sound_from(const struct point *place, int32_t loudest, struct sound_how *how, int32_t reach, int32_t breadth,
                   int32_t quietest) {
    int32_t farthest = 1 << reach, distance = distance_to_player(place);
    if (distance > farthest) distance = farthest;
    int32_t volume = (((farthest - distance) >> (reach - 7)) * loudest) >> 7;
    how->volume = volume < 0 ? 0 : volume;
    how->pan = pan_of(place, breadth);
    return how->volume >= quietest;
}

/* ---- sounds by number ------------------------------------------------------------------------------------------------ */

/* The ways to play one get what its row in g_sounds has. */
void play_sound(int32_t sound, const struct point *place) {
    const struct game_sound *it = &g_sounds[sound];
    if (it->way <= PLAY_NOTHING) return;
    CALL_AS(play_varied, g_sound_ways[it->way], it->sequence, it->group, place, it->a, it->b, it->c, it->d);
}

void stop_sound(int32_t sound) { sequence_stop(g_sounds[sound].sequence); }

CHECK_WITH(sequence_of_level, "sequence=145", "g_level_number=18")
int32_t sequence_of_level(int32_t sequence) {
    int32_t number = sequence - FIRST_OF_THE_MEN, first = g_level_men[g_level_number];
    if (number < 0 || number >= SEQUENCES_OF_THE_MEN || first == -1) return sequence;
    return first + number;
}

enum { WITH_REVERB = 1 };                               /* in `flags` */

/* What counts of a sound: `what`, and with a place also how loud it is and from where it comes */
static struct sound_how sound_with(uint32_t what, const struct point *place, int32_t flags) {
    struct sound_how how = {{{0}}};
    how.what = what;
    if (place) how.what |= SOUND_VOLUME | SOUND_PAN;
    if (flags & WITH_REVERB) {
        how.what |= SOUND_REVERB;
        how.reverb = 4;
    }
    return how;
}

/* Gives a sound its volume, which gets less with the distance if it has a place. 0 if it is not to be heard from there. */
static int sound_reaches(struct sound_how *how, const struct point *place, int32_t volume) {
    enum { REACH = 13, BREADTH = 9, QUIETEST = 10 };
    if (place) return sound_from(place, volume, how, REACH, BREADTH, QUIETEST);
    how->volume = volume;
    return 1;
}

void play_plain(int32_t sequence, int32_t group, const struct point *place, int32_t unused_1, int32_t unused_2, int32_t unused_3,
                int32_t flags) {
    struct sound_how how = sound_with(0, place, flags);
    (void)unused_1, (void)unused_2, (void)unused_3;
    if (sound_reaches(&how, place, 80)) sequence_play_as(sequence_of_level(sequence), group, &how);
}

void play_set(int32_t sequence, int32_t group, const struct point *place, int32_t volume, int32_t pitch, int32_t unused,
              int32_t flags) {
    struct sound_how how = sound_with(SOUND_VOLUME | SOUND_PITCH, place, flags);
    (void)unused;
    if (!sound_reaches(&how, place, volume)) return;
    how.pitch = pitch;
    sequence_play_as(sequence_of_level(sequence), group, &how);
}

void play_varied(int32_t sequence, int32_t group, const struct point *place, int32_t volume_more, int32_t volume,
                 int32_t pitch_more, int32_t pitch_and_flags) {
    struct sound_how how = sound_with(SOUND_VOLUME | SOUND_PITCH, place, pitch_and_flags);
    if (!sound_reaches(&how, place, volume + random_below(volume_more))) return;
    how.pitch = (pitch_and_flags & ~WITH_REVERB) + random_both_ways(pitch_more);
    sequence_play_as(sequence_of_level(sequence), group, &how);
}

/* With a place it never has reverb, and the flag for that makes the pitch a little higher. */
void play_volume_varied(int32_t sequence, int32_t group, const struct point *place, int32_t volume_more, int32_t volume,
                        int32_t pitch_more, int32_t pitch_and_flags) {
    if (!place) {
        play_varied(sequence, group, place, volume_more, volume, pitch_more, pitch_and_flags);
        return;
    }
    struct sound_how how = sound_with(SOUND_VOLUME | SOUND_PITCH, place, 0);
    if (!sound_reaches(&how, place, volume + random_below(volume_more))) return;
    how.pitch = pitch_and_flags;
    sequence_play_as(sequence_of_level(sequence), group, &how);
}

void play_one_of_two(int32_t unused_1, int32_t unused_2, const struct point *place, int32_t sound_1, int32_t sound_2) {
    (void)unused_1, (void)unused_2;
    play_sound(random_below(2) ? sound_1 : sound_2, place);
}

void play_one_of_three(int32_t unused_1, int32_t unused_2, const struct point *place, int32_t sound_1, int32_t sound_2,
                       int32_t sound_3) {
    (void)unused_1, (void)unused_2;
    int32_t which = random_below(3);
    play_sound(which == 0 ? sound_1 : which == 1 ? sound_2 : sound_3, place);
}

/* How loud all is that plays in a group. The original wants a reverb of 3 as well, but does not say that it counts. */
void sound_group_volume(int32_t group, int32_t unused, int32_t volume) {
    struct sound_how how = {{{0}}};
    (void)unused;
    how.what = SOUND_VOLUME;
    how.volume = volume;
    sound_group_change(group, &how);
}

/* ---- voices and steps ------------------------------------------------------------------------------------------------ */

void play_voice(int32_t utterance, int32_t voice, const struct point *place) {
    play_sound(g_voice_sounds[utterance][voice], place);
}

void play_voice_of_mute(int32_t utterance, int32_t voice, const struct point *place) {
    (void)voice;
    play_sound(g_mute_sounds[utterance], place);
}

void play_step(int32_t step, int32_t floor_kind, const struct point *place) {
    play_sound(g_step_sounds[step][floor_kind], place);
}

void play_sound_of_mute(int32_t sound, const struct point *place) {
    if (sound >= 125 && sound <= 145) return;
    if ((sound >= 34 && sound <= 36) || sound == 114 || (sound >= 247 && sound <= 250)) sound = 34;
    else if (sound >= 37 && sound <= 43) sound = 42;
    play_sound(sound, place);
}

/* ---- music ----------------------------------------------------------------------------------------------------------- */

static void change_music(int32_t sequence, const struct sound_how *how) {
    enum { FADES_FOR = 400 };                           /* thousandths of a second */
    if (!g_music_allowed || g_music == sequence) return;
    if (g_music) sound_group_fade_out(GROUP_MUSIC, FADES_FOR);
    if (sequence) sequence_play_as(sequence, GROUP_MUSIC, how);
    g_music = sequence;
}

void music_play(int32_t sequence) {
    g_music_how.what = SOUND_VOLUME | SOUND_REVERB;
    g_music_how.reverb = g_level_number == LEVEL_WAREHOUSE || g_level_number == LEVEL_SEWER_3 ? 3 : 4;
    g_music_how.volume = 82;
    change_music(sequence, &g_music_how);
}

void music_play_loud(int32_t sequence) {
    struct sound_how how = {{{0}}};
    how.what = SOUND_VOLUME | SOUND_REVERB;
    how.reverb = 4;
    how.volume = 100;
    change_music(sequence, &how);
}

void music_stop(void) { music_play(0); }

/* ---- sounds that go on ----------------------------------------------------------------------------------------------- */

CHECK_WITH(sound_source_runs, "g_sound_sources=&g_enemy_notes[28]", "g_sound_sources->next=0", "g_sound_sources->mask=100")
int32_t sound_source_runs(int32_t kind) {
    const struct sound_source_kind *it = &g_sound_source_kinds[kind];
    for (ref at = g_sound_sources; at; at = AT(const struct sound_source, at)->next) {
        const struct sound_source *source = AT(const struct sound_source, at);
        if (source->sequence == it->sequence && source->mask == it->mask) return 1;
    }
    return 0;
}

void sound_source_place(int32_t kind, const struct point *place) { g_sound_source_kinds[kind].place = *place; }

struct sound_source *sound_source_start(int32_t kind) {
    const struct sound_source_kind *it = &g_sound_source_kinds[kind];
    struct sound_source *source = sound_source_new();
    if (!source) return NULL;
    source->tick = g_sound_source_ways[it->way];
    source->sequence = it->sequence;
    source->group = it->group;
    source->mask = it->mask;
    source->wait = -1;
    source->place = it->place;
    source->every = it->every;
    source->reach = it->reach;
    source->breadth = it->breadth;
    source->quietest = it->quietest;
    sound_source_add(source);
    return source;
}

CHECK_WITH(sound_source_stop, "g_sound_sources=&g_enemy_notes[28]", "g_sound_sources->next=0", "g_sound_sources->mask=100",
           "g_sound_sources->plays=1")
int32_t sound_source_stop(int32_t kind) {
    int32_t any = 0;
    for (ref at = g_sound_sources, next; at; at = next) {
        struct sound_source *source = AT(struct sound_source, at);
        next = source->next;
        if (source->mask != g_sound_source_kinds[kind].mask) continue;
        if (source->plays) sound_group_stop(source->group);
        sound_source_free(source);
        any = 1;
    }
    return any;
}

CHECK_WITH(sound_sources_tick, "g_sound_sources=&g_enemy_notes[28]", "g_sound_sources->next=0", "g_sound_sources->mask=100",
           "g_sound_sources->tick=sound_source_plays_once", "g_sound_sources->wait=1")
void sound_sources_tick(void) {
    for (ref at = g_sound_sources, next; at; at = next) {
        struct sound_source *source = AT(struct sound_source, at);
        next = source->next;
        if (!(source->mask & g_sound_source_mask)) continue;
        if (source->wait > 0) source->wait--;
        if (source->wait <= 0) CALL(source->tick, at);
    }
}

/* It begins to play as the player comes near, gets louder and quieter with him, and stops when he is too far away. */
void sound_source_goes_on(struct sound_source *source) {
    if (source->wait < 0) source->plays = 0;
    int32_t farthest = (1 << source->reach) - 1, distance = distance_to_player(&source->place);
    if (distance > farthest) distance = farthest;
    uint8_t volume = (farthest - distance) >> (source->reach - 7);
    if (source->quietest) {
        if (!source->plays && volume < source->quietest) return;
        if (!volume) {
            sound_group_stop(source->group);
            source->plays = 0;
            return;
        }
    }
    struct sound_how how = {{{0}}};
    how.what = SOUND_VOLUME | SOUND_PAN | SOUND_REVERB;
    how.volume = volume;
    how.pan = pan_of(&source->place, source->breadth);
    how.reverb = 3;
    if (source->plays) {
        sound_group_change(source->group, &how);
    } else {
        sequence_play_as(source->sequence, source->group, &how);
        source->plays = 1;
    }
    source->wait = source->every;
}

void sound_source_plays_once(struct sound_source *source) {
    enum { LONG = 100000 };
    if (source->wait < 0) sequence_play(source->sequence, source->group);
    source->wait = LONG;
}

struct sound_source *sound_source_new(void) {
    struct sound_source *source = heap_allocate(sizeof *source);
    if (!source) return NULL;
    source->next = source->previous = source->tick = 0;
    source->sequence = source->group = source->wait = 0;
    source->mask = 0;
    source->place = (struct point){0, 0, 0};
    source->every = source->reach = source->breadth = 0;
    g_sound_source_count++;
    return source;
}

void sound_source_add(struct sound_source *source) { list_insert(source, &g_sound_sources); }

void sound_source_free(struct sound_source *source) {
    g_sound_source_count--;
    list_remove(source);
    heap_free(source);
}

/* ---- the sounds of a level ------------------------------------------------------------------------------------------- */

void game_sounds_start(void) {
    g_level_sounds = 0;
    sample_transfer_begin();
    sound_files_load();
    g_music_allowed = 1;
    g_music = 0;
    g_sequence_memory = 0;
    g_before_sound_sources = g_sound_sources = 0;
    g_sound_source_count = 0;
    g_sound_source_mask = -1;
}

void game_sounds_hush(void) {
    g_music_allowed = 0;
    sequences_stop();
}

static void sequence_memory_free(void) {
    if (g_sequence_memory) heap_free(AT(void, g_sequence_memory));
}

CHECK_WITH(game_sounds_free, "g_sound_sources=&g_enemy_notes[28]", "g_sound_sources->next=0")
void game_sounds_free(void) {
    g_music_allowed = 0;
    for (ref at = g_sound_sources, next; at; at = next) {
        next = AT(struct sound_source, at)->next;
        sound_source_free(AT(struct sound_source, at));
    }
    sequence_sets_drop_all();
    sequence_memory_free();
    g_sequence_memory = 0;
    g_music = 0;
}

static struct level_sounds *sounds_of_level(void) { return &AT(struct level, AT(struct level_file, g_level)->level)->sounds; }

static const char *name_at(REF(ref) names, int32_t number) { return AT(const char, AT(const ref, names)[number]); }

void level_samples_load(void) {
    samples_of(sounds_of_level());
    level_reverb(3, 0x2FFF, 0x2FFF, 0, 0);
}

void level_sequences_load(void) { sequences_of(ADDRESS(sounds_of_level())); }

void samples_of(const struct level_sounds *sounds) {
    if (ADDRESS(sounds) != g_level_sounds) sample_set_load(name_at(sounds->samples, 0), 0, g_level_samples_at);
}

/* How much memory the sequences of a file need. Those in the level's archive stay where they are. */
static int32_t sequence_file_needs(const char *file) { return level_archive_find(file) ? 0 : archive_file_bytes_too(file); }

/* 0 if there is not so much */
static int sequence_memory_take(int32_t bytes) {
    if (!bytes) {
        g_sequence_memory = 0;
        return 1;
    }
    g_from_the_top = 1;
    g_sequence_memory = ADDRESS(heap_allocate(bytes));
    g_from_the_top = 0;
    if (!g_sequence_memory) fault(38);
    return g_sequence_memory != 0;
}

void sequences_of(REF(struct level_sounds) sounds) {
    enum { FILES = 2 };
    REF(ref) names = AT(const struct level_sounds, sounds)->sequences;
    int32_t bytes = 0;
    sequence_sets_drop_all();
    sequence_memory_free();
    for (int32_t i = 0; i < FILES; i++) bytes += sequence_file_needs(name_at(names, i));
    if (!sequence_memory_take(bytes)) return;
    ref to = g_sequence_memory;
    for (int32_t i = 0; i < FILES; i++) to += sequence_set_load(name_at(names, i), i, AT(void, to));
    g_level_sounds = sounds;
}

void permanent_sequences_load(void) {
    const char *file = "permsfx.lsd";
    sequence_sets_drop_all();
    sequence_memory_free();
    if (!sequence_memory_take(sequence_file_needs(file))) return;
    sequence_set_load(file, 0, AT(void, g_sequence_memory));
    g_level_sounds = 0;
}

void level_samples_change(void) {
    const struct level_sounds *sounds = sounds_of_level();
    int32_t in = sounds->samples_in - 1;
    sample_set_drop(sounds->samples_out - 1);
    sample_set_load(name_at(sounds->samples, in), in, g_other_samples_at);
}

/* It is quiet while the chip changes its reverb: what is in its memory for that would be heard. */
void level_reverb(int32_t mode, int16_t left, int16_t right, int32_t delay, int32_t feedback) {
    enum { ALL_OF_THEM = 31, PICTURES_TO_WAIT = 20 };
    const struct spu_reverb how = {ALL_OF_THEM, mode, left, right, delay, feedback};
    int32_t volume = main_volume();
    main_volume_set(0);
    SpuSetReverbModeParam(&how);
    SpuSetReverbDepth(&how);
    SpuSetReverb(mode != 0);
    for (int i = 0; i < PICTURES_TO_WAIT; i++) VSync(0);
    main_volume_set(volume);
}
