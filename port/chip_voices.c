/* How notes come to be heard: the 24 voices of the sound chip, each of which plays a sample for a note of a track.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "chip_voices.h"

#include "chip_volumes.h"
#include "library.h"
#include "playing_sequences.h"
#include "sequence_tracks.h"
#include "sound_banks.h"
#include "sound_driver.h"

enum {                                                  /* the parts of g_voice_change that count */
    VOLUME_COUNTS = 0x00003, NOTE_COUNTS = 0x00020, ROOT_NOTE_COUNTS = 0x00040, SAMPLE_COUNTS = 0x00080,
    RELEASE_COUNTS = 0x04400, ENVELOPE_COUNTS = 0x60000
};

static struct sound_state *the_sounds(void) { return AT(struct sound_state, g_chip_state); }
static uint32_t the_time(void) { return *AT(const uint32_t, g_chip_time); }
static uint32_t bit_of(const struct playing_voice *voice) { return 1u << (voice->number & 31); }
static const struct instrument_zone *zone_of(const struct playing_voice *voice) {
    return AT(const struct instrument_zone, voice->zone);
}

static struct playing_sequence *sequence_of(const struct playing_track *track) {
    return AT(struct playing_sequence, g_chip_sequences) + track->sequence;
}

/* The voices that sound for a track, one after the other */
struct voice_walk { struct playing_voice *next; const struct playing_track *track; int32_t places; uint8_t left; };

static struct voice_walk voices_of(const struct playing_track *track) {
    return (struct voice_walk){AT(struct playing_voice, g_chip_voices), track, g_chip_voice_count, track->voices};
}

static struct playing_voice *next_voice(struct voice_walk *walk) {
    while (walk->left && walk->places-- > 0) {
        struct playing_voice *voice = walk->next++;
        if (!(voice->flags & PLAYING_VOICE_USED) || voice->track != walk->track->number) continue;
        walk->left--;
        return voice;
    }
    return NULL;
}

/* ---- beginning, end and tick ----------------------------------------------------------------------------------------- */

/* The tables of the instruments lie one behind the other, each from a multiple of 8 on. */
static ref behind(ref table, uint32_t bytes) { return (table + bytes + 7) & ~7u; }

void chip_begin(REF(struct sound_state) state) {
    g_chip_state = state;
    g_chip_time = the_sounds()->time;
    g_chip_sequences = the_sounds()->sequence_list;
    g_chip_tracks = the_sounds()->track_list;
    g_chip_voices = the_sounds()->voice_list;
    g_chip_voice_count = g_most_voices;
    g_chip_instrument_bank = the_sounds()->instruments;
    const struct instrument_bank *bank = AT(const struct instrument_bank, g_chip_instrument_bank);
    g_chip_instruments = bank->memory;
    g_chip_zones = behind(g_chip_instruments, bank->instruments * sizeof(struct instrument));
    g_chip_samples = behind(g_chip_zones, bank->zones * sizeof(struct instrument_zone));
    g_chip_samples_end = behind(g_chip_samples, bank->samples * sizeof(struct instrument_sample));
    chip_start();
    memset(g_voice_has_reverb, 0, sizeof g_voice_has_reverb);
}

void chip_end(REF(struct sound_state) state) {
    (void)state;
    SpuQuit();
}

void chip_tick(REF(struct playing_track) tracks) {
    (void)tracks;
    struct playing_voice *voices = AT(struct playing_voice, g_chip_voices);
    /* Those that must have faded by now, */
    int left = the_sounds()->voices;
    for (int32_t i = 0; left && i < g_chip_voice_count; i++) {
        if (!(voices[i].flags & PLAYING_VOICE_USED) || !(voices[i].flags & PLAYING_VOICE_FADES)) continue;
        if (voices[i].time >= the_time()) continue;
        voice_give_back(&voices[i]);
        left--;
    }
    /* and those that are silent, as after a sample that ends by itself */
    if (g_driver_watches_voices) {
        SpuGetAllKeysStatus(g_voice_states);
        for (unsigned i = 0; i < sizeof g_voice_states; i++)
            if (voices[i].flags & PLAYING_VOICE_USED && !g_voice_states[i]) voice_give_back(&voices[i]);
    }
    voice_keys_let_go_now();
}

void chip_nothing_3(void) {}
void chip_nothing_4(void) {}

/* ---- how loud, and where from ---------------------------------------------------------------------------------------- */

void chip_set_volume_curve(const uint8_t curve[128]) {
    memcpy(g_chip_volume_curve, curve, sizeof g_chip_volume_curve);
    g_chip_has_volume_curve = 1;
}

void chip_set_pan_curve(const int16_t curve[128]) {
    memcpy(g_chip_pan_curve, curve, sizeof g_chip_pan_curve);
    g_chip_has_pan_curve = 1;
}

uint8_t speakers(void) { return g_speakers; }
void speakers_set(uint8_t how) { g_speakers = how; }

static int32_t volume_on_curve(uint8_t volume) { return g_chip_has_volume_curve ? g_chip_volume_curve[volume] : volume; }

/* How loud it is on one side, for something that is so near to that side: 0 to 127 */
static int32_t volume_on_side(int32_t volume, int32_t nearness) {
    return g_chip_has_pan_curve ? g_chip_pan_curve[nearness] * (volume + 1) >> 7 : (volume << 7) * (nearness + 1) >> 7;
}

/* Puts into g_voice_change how loud a voice is to be. */
static void put_volume(const struct playing_voice *voice, const struct playing_track *track) {
    enum { MIDDLE = 64 };
    const struct instrument_zone *zone = zone_of(voice);
    int32_t volume = volume_on_curve(voice->velocity) * volume_on_curve(zone->volume) * volume_on_curve(track->volume);
    volume *= volume_on_curve(track->kind == TRACK_OF_EFFECT ? g_volume_of_effects : g_volume_of_music);
    volume >>= 21;                                      /* Each of the four has 7 bits, and so has this again. */
    if (!volume) {
        g_voice_change.volume_left = g_voice_change.volume_right = 0;
    } else if (g_speakers == SPEAKERS_MONO) {
        int32_t both = g_chip_has_pan_curve ? volume_on_side(volume, MIDDLE) : volume << 6;
        g_voice_change.volume_left = g_voice_change.volume_right = both;
    } else {
        int32_t pan = track->pan + zone->pan - MIDDLE;
        pan = pan < 0 ? 0 : pan > 127 ? 127 : pan;
        int32_t left = volume_on_side(volume, 127 - pan), right = volume_on_side(volume, pan);
        g_voice_change.volume_left = g_speakers == SPEAKERS_STEREO ? left : right;
        g_voice_change.volume_right = g_speakers == SPEAKERS_STEREO ? right : left;
    }
}

static void voices_change_volume(const struct playing_track *track) {
    struct voice_walk walk = voices_of(track);
    for (const struct playing_voice *voice; (voice = next_voice(&walk));) {
        put_volume(voice, track);
        g_voice_change.what = VOLUME_COUNTS;
        g_voice_change.voices = bit_of(voice);
        SpuSetVoiceAttr(&g_voice_change);
    }
}

void chip_track_volume(struct playing_track *track) {
    uint8_t volume = command_byte(track, 1);
    if (volume == track->volume) return;
    track->volume = volume;
    voices_change_volume(track);
}

void chip_track_pan(struct playing_track *track) {
    uint8_t pan = command_byte(track, 1);
    if (pan == track->pan) return;
    track->pan = pan;
    if (g_speakers != SPEAKERS_MONO) voices_change_volume(track);
}

/* ---- how high -------------------------------------------------------------------------------------------------------- */

/* The note of a voice with the pitch of its track, as the library wants it: 128ths of a half tone in the lower byte. At a pitch
 * of 8192 it is as many half tones away as the zone says. */
static uint16_t note_with_pitch(const struct playing_voice *voice, int16_t pitch) {
    const struct instrument_zone *zone = zone_of(voice);
    int32_t bend = pitch > 0 ? (pitch * zone->bends_up + 32) >> 6 : -((32 - pitch * zone->bends_down) >> 6);
    int32_t note = voice->note * 128 + bend;
    return (note >> 7) << 8 | (note & 127);
}

void chip_track_pitch(struct playing_track *track) {
    int16_t pitch = command_value(track, 1);
    if (pitch == track->pitch) return;
    track->pitch = pitch;
    struct voice_walk walk = voices_of(track);
    for (const struct playing_voice *voice; (voice = next_voice(&walk));) {
        g_voice_change.what = NOTE_COUNTS;
        g_voice_change.voices = bit_of(voice);
        g_voice_change.note = note_with_pitch(voice, pitch);
        SpuSetVoiceAttr(&g_voice_change);
    }
}

/* ---- the other commands ---------------------------------------------------------------------------------------------- */

void chip_track_instrument(struct playing_track *track) { track->instrument = command_value(track, 1); }
void chip_track_reverb(struct playing_track *track) { track->reverb = command_byte(track, 1); }
void chip_nothing_8(struct playing_track *track) { (void)track; }
void chip_nothing_10(struct playing_track *track) { (void)track; }
void chip_nothing_11(struct playing_track *track) { (void)track; }
void chip_nothing_16(struct playing_track *track) { (void)track; }

void chip_track_note_on(struct playing_track *track) {
    const struct instrument *instrument = AT(const struct instrument, g_chip_instruments) + track->instrument;
    uint8_t note = command_byte(track, 1), velocity = command_byte(track, 2);
    for (int i = 0, zones = instrument->zones; i < zones; i++) {
        const struct instrument_zone *zone = AT(const struct instrument_zone, g_chip_zones) + instrument->first_zone + i;
        const struct instrument_sample *sample = AT(const struct instrument_sample, g_chip_samples) + zone->sample;
        if (sample->place && note >= zone->lowest_note && note <= zone->highest_note)
            chip_note(track, ADDRESS(zone), ADDRESS(sample), note, velocity);
    }
}

static int key_is_down(const struct playing_voice *voice, const struct playing_track *track) {
    return (voice->flags & (PLAYING_VOICE_USED | PLAYING_VOICE_FADES)) == PLAYING_VOICE_USED && voice->track == track->number;
}

/* While the pedal is down the voice goes on. */
void chip_track_note_off(struct playing_track *track) {
    struct playing_voice *voice = AT(struct playing_voice, g_chip_voices);
    for (int32_t places = g_chip_voice_count; places > 0; places--, voice++) {
        if (!key_is_down(voice, track) || voice->note != command_byte(track, 1)) continue;
        if (track->flags & PLAYING_TRACK_PEDAL_UP) voice_let_go(voice);
        else voice->pedal_holds = 1;
    }
}

void chip_track_pedal(struct playing_track *track) {
    if (command_byte(track, 1)) {
        track->flags &= ~PLAYING_TRACK_PEDAL_UP;
        return;
    }
    track->flags |= PLAYING_TRACK_PEDAL_UP;
    struct playing_voice *voice = AT(struct playing_voice, g_chip_voices);
    uint8_t left = track->voices;
    for (uint8_t places = g_chip_voice_count; left && places; places--, voice++) {
        if (!key_is_down(voice, track) || !voice->pedal_holds) continue;
        voice->pedal_holds = 0;
        voice_let_go(voice);
        left--;
    }
}

void chip_track_hush(struct playing_track *track) {
    struct voice_walk walk = voices_of(track);
    for (struct playing_voice *voice; (voice = next_voice(&walk));) {
        if (g_cut_off_voices_now && !(voice->flags & PLAYING_VOICE_FADES) && track->kind == TRACK_OF_MUSIC)
            cut_off_voice_note(track, sequence_of(track)->sequence, voice->track, voice->note, voice->velocity, voice->zone,
                               voice->sample);
        voice_hush(voice);
    }
}

/* A track that is stopped once more while its voices fade is counted twice. But nobody looks at that count. */
void chip_track_stop(struct playing_track *track) {
    struct playing_sequence *sequence = sequence_of(track);
    chip_track_hush(track);
    if (!track->voices) {
        track_give_back(track);
        return;
    }
    track->flags |= PLAYING_TRACK_STILL;
    if (--sequence->running_tracks == 0) sequence->runs = 0;
}

/* ---- voices ---------------------------------------------------------------------------------------------------------- */

/* Whether a note should rather take the one voice away than the other */
static int is_better_to_take(const struct playing_voice *voice, const struct playing_voice *other) {
    if (!other || voice->priority < other->priority) return 1;
    int fades = voice->flags & PLAYING_VOICE_FADES, other_fades = other->flags & PLAYING_VOICE_FADES;
    return fades != other_fades ? fades : voice->time < other->time;
}

void chip_note(struct playing_track *track, REF(struct instrument_zone) zone, REF(struct instrument_sample) sample, uint8_t note,
               uint8_t velocity) {
    struct playing_voice *voice = AT(struct playing_voice, g_chip_voices), *taken = NULL;
    for (int32_t places = g_chip_voice_count; places > 0; places--, voice++) {
        if (!(voice->flags & PLAYING_VOICE_USED)) {
            voice_take(voice, track, zone, sample, note, velocity);
            return;
        }
        if (voice->priority <= AT(const struct instrument_zone, zone)->priority && is_better_to_take(voice, taken)) taken = voice;
    }
    if (!taken) return;
    voice_give_back(taken);
    voice_take(taken, track, zone, sample, note, velocity);
}

void voice_take(struct playing_voice *voice, struct playing_track *track, REF(struct instrument_zone) zone,
                REF(struct instrument_sample) sample, uint8_t note, uint8_t velocity) {
    voice->flags = (voice->flags | PLAYING_VOICE_USED) & ~PLAYING_VOICE_FADES;
    voice->track = track->number;
    voice->priority = AT(const struct instrument_zone, zone)->priority;
    voice->note = note;
    voice->velocity = velocity;
    voice->pedal_holds = 0;
    voice->zone = zone;
    voice->sample = sample;
    voice->time = the_time();
    track->voices++;
    the_sounds()->voices++;
    voice_sound(voice);
}

void voice_sound(const struct playing_voice *voice) {
    const struct playing_track *track = AT(const struct playing_track, g_chip_tracks) + voice->track;
    uint8_t *has_reverb = &g_voice_has_reverb[voice->number];
    g_voice_change.what = VOLUME_COUNTS | NOTE_COUNTS | ROOT_NOTE_COUNTS | SAMPLE_COUNTS | ENVELOPE_COUNTS;
    g_voice_change.voices = bit_of(voice);
    if (!track->reverb != !*has_reverb) {
        SpuSetReverbVoice(track->reverb != 0, bit_of(voice));
        *has_reverb = track->reverb ? 127 : 0;
    }
    const struct instrument_zone *zone = zone_of(voice);
    put_volume(voice, track);
    g_voice_change.note = note_with_pitch(voice, track->pitch);
    g_voice_change.root_note = zone->root_note << 8 | zone->root_fine;
    g_voice_change.start = AT(const struct instrument_sample, voice->sample)->place;
    g_voice_change.adsr1 = zone->envelope_1;
    g_voice_change.adsr2 = zone->envelope_2;
    SpuSetKeyOnWithAttr(&g_voice_change);
}

void voice_give_back(struct playing_voice *voice) {
    struct playing_track *track = AT(struct playing_track, g_chip_tracks) + voice->track;
    the_sounds()->voices--;
    if (--track->voices == 0 && (track->flags & (PLAYING_TRACK_HELD | PLAYING_TRACK_STILL)) == PLAYING_TRACK_STILL)
        track_give_back(track);
    voice->flags &= ~(PLAYING_VOICE_USED | PLAYING_VOICE_FADES);
}

/* ---- letting the keys go --------------------------------------------------------------------------------------------- */

/* How long a voice takes to fall silent at the chip's slowest rate, in thousandths of a second: one that falls ever more slowly,
 * and one that falls evenly. At each rate below it takes half as long. */
enum { SLOWEST_RATE = 31, SLOWEST_RELEASE = 0x10000000, SLOWEST_EVEN_RELEASE = 0x5DC0000 };

static void voice_fades_for(struct playing_voice *voice, int32_t time) {
    voice->flags |= PLAYING_VOICE_FADES;
    voice->time = the_time() + time;
}

void voice_hush(struct playing_voice *voice) {
    enum { EVER_MORE_SLOWLY = 7 };
    const uint32_t bit = bit_of(voice);
    g_voice_change.what = RELEASE_COUNTS;
    g_voice_change.release_mode = EVER_MORE_SLOWLY;
    g_voice_change.voices = bit;
    g_voice_change.release = g_release_rate;
    SpuSetVoiceAttr(&g_voice_change);
    voice_keys_let_go(bit);
    voice_fades_for(voice, SLOWEST_RELEASE >> ((SLOWEST_RATE - g_release_rate) & 31));
}

void voice_let_go(struct playing_voice *voice) {
    enum { RATE = 0x1F, FALLS_EVER_MORE_SLOWLY = 0x20 };
    uint16_t envelope = zone_of(voice)->envelope_2;
    int32_t slowest = envelope & FALLS_EVER_MORE_SLOWLY ? SLOWEST_RELEASE : SLOWEST_EVEN_RELEASE;
    voice_keys_let_go(bit_of(voice));
    voice_fades_for(voice, slowest >> (SLOWEST_RATE - (envelope & RATE)));
}

void voice_keys_let_go(uint32_t voices) { g_voice_keys_to_let_go |= voices; }

void voice_keys_let_go_now(void) {
    if (!g_voice_keys_to_let_go) return;
    SpuSetKey(0, g_voice_keys_to_let_go);
    g_voice_keys_to_let_go = 0;
}

void chip_set_release_time(int32_t time) {
    g_release_time = time;
    g_release_rate = SLOWEST_RATE;
    for (int32_t takes = SLOWEST_RELEASE; time < takes && g_release_rate; takes >>= 1) g_release_rate--;
}

int32_t chip_release_time(void) { return g_release_time; }

/* ---- voices that a pause has cut off --------------------------------------------------------------------------------- */

void cut_off_voices_note(uint32_t kinds) {
    g_cut_off_voices_now = ADDRESS(&g_cut_off_voices);
    g_cut_off_voices.count = 0;
    g_cut_off_voices.kinds = kinds;
}

void cut_off_voices_note_no_more(void) { g_cut_off_voices_now = 0; }

void cut_off_voice_note(const struct playing_track *track, int16_t sequence, int16_t number, uint8_t note, uint8_t velocity,
                        REF(struct instrument_zone) zone, REF(struct instrument_sample) sample) {
    enum { OF_MUSIC = 1, OF_EFFECTS = 2 };
    struct cut_off_voices *cut_off = AT(struct cut_off_voices, g_cut_off_voices_now);
    if (!cut_off) return;
    if (track->kind > TRACK_OF_MUSIC || !(cut_off->kinds & (track->kind == TRACK_OF_MUSIC ? OF_MUSIC : OF_EFFECTS))) return;
    if (cut_off->count >= (int32_t)(sizeof cut_off->list / sizeof cut_off->list[0])) return;
    struct cut_off_voice *voice = &cut_off->list[cut_off->count++];
    voice->sequence = sequence;
    voice->track = number;
    voice->note = note;
    voice->velocity = velocity;
    voice->zone = zone;
    voice->sample = sample;
}

void cut_off_voices_sound(int16_t sequence, uint8_t number, struct playing_track *track) {
    for (int32_t i = 0; i < g_cut_off_voices.count; i++) {
        struct cut_off_voice *voice = &g_cut_off_voices.list[i];
        if (voice->track != number || voice->sequence != sequence || !voice->zone) continue;
        chip_note(track, voice->zone, voice->sample, voice->note, voice->velocity);
        voice->zone = 0;
    }
}

/* ---- samples in the chip's memory ------------------------------------------------------------------------------------ */

static struct instrument_sample *the_sample(int32_t sample) { return AT(struct instrument_sample, g_chip_samples) + sample; }

uint32_t chip_sample_at(int32_t sample) { return the_sample(sample)->at; }
uint32_t chip_sample_bytes(int32_t sample) { return the_sample(sample)->bytes; }
uint32_t chip_sample_place(int32_t sample) { return the_sample(sample)->place; }
void chip_sample_put(int32_t sample, uint32_t place) { the_sample(sample)->place = place; }

/* ---- for the check: states that no recorded run gets into ------------------------------------------------------------ */

CHECK_WITH(voice_sound, "g_speakers=0")
CHECK_WITH(voice_sound, "g_speakers=0", "g_chip_has_pan_curve=0")
CHECK_WITH(voice_sound, "g_chip_has_volume_curve=0")
CHECK_WITH(chip_track_volume, "g_speakers=0", "g_chip_has_pan_curve=0", "g_chip_has_volume_curve=0")
CHECK_WITH(chip_track_volume, "g_speakers=2", "g_chip_has_pan_curve=0", "g_chip_has_volume_curve=0")
CHECK_WITH(chip_track_pan, "g_speakers=1", "g_chip_has_pan_curve=0", "g_chip_has_volume_curve=0")
CHECK_WITH(chip_track_pan, "g_speakers=2", "g_chip_has_pan_curve=0", "track->kind=1")
CHECK_WITH(chip_note, "g_chip_voice_count=1", "g_chip_voices->flags=1", "g_chip_voices->priority=0")
CHECK_WITH(chip_track_note_off, "track->flags&=0x7F")
CHECK_WITH(chip_track_hush, "g_cut_off_voices_now=&g_cut_off_voices", "g_cut_off_voices.kinds=1", "track->kind=1")
CHECK_WITH(cut_off_voice_note, "g_cut_off_voices_now=&g_cut_off_voices", "g_cut_off_voices.kinds=3")
CHECK_WITH(cut_off_voices_sound, "g_cut_off_voices.count=1", "g_cut_off_voices.list[0].sequence=sequence",
           "g_cut_off_voices.list[0].track=number", "g_cut_off_voices.list[0].zone=g_chip_zones",
           "g_cut_off_voices.list[0].sample=g_chip_samples")
