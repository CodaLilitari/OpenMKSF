/* The game's sounds and its music.
 *
 * The game knows 256 sounds by number (g_sounds). Each says which sequence to play and how: as it is, with a volume and a
 * pitch that differ a little every time, or as one of two or three other sounds by chance. With a place in the world a
 * sound gets quieter with the distance to the player and comes from the left or from the right.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKSF_GAME_SOUNDS_H
#define MKSF_GAME_SOUNDS_H

#include "game.h"

/* How the driver is to play a sequence: `what` has a bit for everything that counts. (The driver takes over more.) */
struct sound_how {
    union {
        SIZE(24)
        FIELD(0x00, uint32_t what)
        FIELD(0x04, uint8_t volume)                     /* up to 127 */
        FIELD(0x05, uint8_t pan)                        /* 0 left, 64 in the middle, 127 right */
        FIELD(0x08, int16_t pitch)                      /* 0 as it is, up to 8191 higher or 8192 lower */
        FIELD(0x0B, uint8_t reverb)                     /* 0: none */
    };
};
enum { SOUND_VOLUME = 0x01, SOUND_PAN = 0x02, SOUND_PITCH = 0x08, SOUND_REVERB = 0x100 };

/* Sequences that play belong to a group, so that they can be changed or stopped together. */
enum { GROUP_MUSIC = 1, GROUP_PEOPLE = 2, GROUP_THINGS = 3, GROUP_MENUS = 4, GROUP_MACHINES = 5, GROUP_SOURCES = 100 };

/* ---- sounds by number ------------------------------------------------------------------------------------------------------------ */

struct game_sound {
    int16_t unread;                                     /* 40 */
    int16_t way;                                        /* PLAY_... */
    int32_t sequence, group;
    int32_t a, b, c, d;                                 /* as `way` has them: see the functions that play */
};
enum { PLAY_NOTHING = -1, PLAY_PLAIN, PLAY_VARIED, PLAY_SET, PLAY_ONE_OF_TWO, PLAY_ONE_OF_THREE, PLAY_VOLUME_VARIED };
enum { SOUND_MENU_MOVES = 61, SOUND_MENU_CHOSEN = 63 };

DATA(8009b948, struct game_sound g_sounds[256])
DATA(8009d6cc, ref g_sound_ways[6])                     /* the functions below, by PLAY_... */
DATA(800b4747, uint8_t g_sounds_broken_off)             /* a menu was open: sounds that go on for long have to start again */

/* A place of NULL is for sounds that come from nowhere, as in menus. */
/* 80022f64 */ void play_sound(int32_t sound, const struct point *place);  // sound: 0 to 255
/* 8002311c */ void stop_sound(int32_t sound);  /* all that play its sequence */  // sound: 0 to 255

/* The ways to play one. If `flags` has bit 0 there is reverb. */
/* 80022a98 */ void play_plain(int32_t sequence, int32_t group, const struct point *place, int32_t unused_1, int32_t unused_2, int32_t unused_3, int32_t flags);
/* 80022b4c */ void play_varied(int32_t sequence, int32_t group, const struct point *place, int32_t volume_more, int32_t volume, int32_t pitch_more, int32_t pitch_and_flags);
/* 80022ca0 */ void play_volume_varied(int32_t sequence, int32_t group, const struct point *place, int32_t volume_more, int32_t volume, int32_t pitch_more, int32_t pitch_and_flags);  /* the pitch varies only without a place */
/* 80022db8 */ void play_set(int32_t sequence, int32_t group, const struct point *place, int32_t volume, int32_t pitch, int32_t unused, int32_t flags);
/* 80022eb4 */ void play_one_of_two(int32_t unused_1, int32_t unused_2, const struct point *place, int32_t sound_1, int32_t sound_2);  // sound_1: 0 to 255, sound_2: 0 to 255
/* 80022efc */ void play_one_of_three(int32_t unused_1, int32_t unused_2, const struct point *place, int32_t sound_1, int32_t sound_2, int32_t sound_3);  // sound_1: 0 to 255, sound_2: 0 to 255, sound_3: 0 to 255

/* 8002320c */ int32_t sound_from(const struct point *place, int32_t loudest, struct sound_how *how, int32_t reach, int32_t breadth, int32_t quietest);  /* volume and pan of something at a place. `reach` and `breadth` are powers of 2. 0 if it is too quiet to play. */  // reach: 13 to 13, breadth: 9 to 9
/* 800230dc */ void sound_group_volume(int32_t group, int32_t unused, int32_t volume);

/* The men a level is full of sound different in each: 12 sequences from this number on stand in for others. */
enum { FIRST_OF_THE_MEN = 142, SEQUENCES_OF_THE_MEN = 12 };
DATA(8009d6a4, int16_t g_level_men[20])                 /* the first of the 12 for each level, -1 if there are none */
/* 80022a4c */ int32_t sequence_of_level(int32_t sequence);

/* ---- voices and steps ---------------------------------------------------------------------------------------------------------------- */

DATA(8009d548, int32_t g_step_sounds[5][3])             /* by the sort of step and object.floor_kind; the last are landings */
DATA(8009d584, int32_t g_voice_sounds[18][3])           /* by what is uttered and object.voice */
DATA(8009d65c, int32_t g_mute_sounds[18])               /* the same for those who have no voice */

/* Characters 6 to 8, three women in the first level of the offices, have none. One sound, perhaps that of a blow, stands in
 * for nearly all that others cry out, and the voices of men (sounds 125 to 145) are left out. */
/* 80022fe8 */ void play_sound_of_mute(int32_t sound, const struct point *place);  // sound: 0 to 255
/* 80023158 */ void play_voice(int32_t utterance, int32_t voice, const struct point *place);  // utterance: 0 to 17, voice: 0 to 2
/* 80023198 */ void play_voice_of_mute(int32_t utterance, int32_t voice, const struct point *place);  // utterance: 0 to 17, voice: 0 to 2
/* 800231cc */ void play_step(int32_t step, int32_t floor_kind, const struct point *place);  // step: 0 to 4, floor_kind: 0 to 2

/* ---- music --------------------------------------------------------------------------------------------------------------------------------- */

DATA(800b4f50, int16_t g_music)                         /* the sequence that plays, 0 for none */
DATA(800b4f60, int32_t g_music_allowed)                 /* not while a level is loaded */
DATA(80112130, struct sound_how g_music_how)

/* 8002292c */ void music_play(int32_t sequence);  /* fades the old one out. 0: nothing after it */
/* 800229d4 */ void music_play_loud(int32_t sequence);  /* only for fight_music_process, which nothing starts */
/* 8002290c */ void music_stop(void);  /* nobody calls it */

/* ---- sounds that go on ----------------------------------------------------------------------------------------------------------------------- */

/* A sound that stays at a place and is looked after every few frames. There are two kinds, for a crate that is pushed. */
struct sound_source {
    REF(struct sound_source) next, previous;
    ref tick;                                           /* the function that looks after it */
    int32_t sequence, group;
    uint32_t mask;                                      /* only those with a bit of g_sound_source_mask are looked after */
    int32_t wait;                                       /* frames until the next time, -1 at first */
    struct point place;
    int32_t plays;
    int32_t every;
    int32_t reach, breadth;                             /* as for sound_from */
    int32_t quietest;                                   /* it begins only if it is as loud as this */
};
struct sound_source_kind {
    int16_t unread, way;                                /* `way`: which of g_sound_source_ways */
    uint32_t mask;
    int32_t sequence, group;
    struct point place;
    int32_t every, reach, breadth, quietest;
};

DATA(80112148, REF(struct sound_source) g_sound_sources)                        /* the first; the next word belongs to it as well */
DATA(8011214c, ref g_before_sound_sources)              /* 0 */
DATA(800b4f40, int32_t g_sound_source_count)
DATA(800b4f48, uint32_t g_sound_source_mask)            /* -1: all */
DATA(8009d6e4, struct sound_source_kind g_sound_source_kinds[2])
DATA(8009d73c, ref g_sound_source_ways[2])

/* 80023650 */ int32_t sound_source_runs(int32_t kind);  // kind: 0 to 1
/* 800236c4 */ struct sound_source *sound_source_start(int32_t kind);  // kind: 0 to 1
/* 800237bc */ int32_t sound_source_stop(int32_t kind);  /* 1 if there was one. It goes by the mask, which is the same for both kinds, so it stops them all. */  // kind: 0 to 1
/* 80023610 */ void sound_source_place(int32_t kind, const struct point *place);  /* for the next one that is started */  // kind: 0 to 1
/* 8002359c */ void sound_sources_tick(void);
/* 80023374 */ void sound_source_plays_once(struct sound_source *source);  /* neither kind does */
/* 800233c0 */ void sound_source_goes_on(struct sound_source *source);
/* 80023864 */ struct sound_source *sound_source_new(void);
/* 800238d0 */ void sound_source_add(struct sound_source *source);
/* 800238f4 */ void sound_source_free(struct sound_source *source);

/* ---- the sounds of a level --------------------------------------------------------------------------------------------------------------------- */

struct level_sound_files { ref samples, sequences[2]; };                        /* names */
DATA(8009b86c, struct level_sound_files g_level_sound_files[18])                /* what struct level_sounds leads to */
DATA(800b4f4c, REF(struct level_sounds) g_level_sounds) /* those whose sequences are loaded, 0 for only the permanent ones */
DATA(800b4f54, ref g_sequence_memory)                   /* what they were read into; 0 if the level's archive has them */
DATA(800b4f5c, uint32_t g_other_samples_at)             /* for level_samples_change; never set */

/* 80022504 */ void game_sounds_start(void);
/* 80022558 */ void game_sounds_hush(void);
/* 8002257c */ void game_sounds_free(void);
/* 800225ec */ void level_samples_load(void);
/* 80022630 */ void level_sequences_load(void);
/* 8002265c */ void samples_of(const struct level_sounds *sounds);
/* 80022780 */ void sequences_of(REF(struct level_sounds) sounds);
/* 800226c4 */ void permanent_sequences_load(void);  /* between two levels */
/* 800228a0 */ void level_samples_change(void);  /* nobody calls it */
/* 8002392c */ void level_reverb(int32_t mode, int16_t left, int16_t right, int32_t delay, int32_t feedback);

#endif
