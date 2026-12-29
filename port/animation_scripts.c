/* Animations: what characters do with their limbs, and the scripts that say so.
 *
 * Each tick, every track of an object does what its state says: it shows the next frame of a motion or of a blend, waits, or
 * reads commands from its script until one of them gives it something to do. animation_scripts.h has the commands.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "animation_scripts.h"

#include "disc_files.h"
#include "fight_moves.h"
#include "game_sounds.h"
#include "heap.h"
#include "lengths_and_blends.h"
#include "limb_places.h"
#include "model_objects.h"
#include "motion_poses.h"
#include "objects.h"
#include "process.h"

/* What a command returns: the next one is read at once, or not before the next tick. */
enum { RESTS, GOES_ON };

static struct part *limb_of(const struct object *object, int limb) { return AT(struct part, object->limbs[limb]); }

/* ---- motions --------------------------------------------------------------------------------------------------------- */

void motions_reset(void) {
    memset(g_motions, 0, sizeof g_motions);
    memset(g_motion_banks, 0, sizeof g_motion_banks);
}

/* The number of a bank's motions, and behind it where each begins */
static const uint32_t *table_of(const struct motion_bank *bank) {
    return (const uint32_t *)((const uint8_t *)bank + bank->table);
}

/* The motions that every level needs come with mot_base.ovr, to a place of their own. */
static struct motion_bank *base_motions(void) {
    if (g_motion_banks[BASE_MOTIONS] && !g_base_motions_new) return NULL;
    g_base_motions_new = 0;
    return &g_base_motions;
}

static struct motion_bank *bank_from_file(const char *name) {
    struct motion_bank *bank = level_archive_find(name);
    if (bank) return bank;
    int32_t bytes = archive_file_bytes(name);
    g_from_the_top = 1;
    bank = heap_allocate(bytes + SECTOR_BYTES);
    g_from_the_top = 0;
    if (!bank) return NULL;
    archive_open("sf.cdf");
    archive_read(name, bank);
    return bank;
}

/* Makes the motions of a bank known by their numbers. The file says of their keys how far into it they are: that becomes an
 * address. */
void motion_bank_load(int32_t number) {
    const struct motion_bank_file *file = &g_motion_bank_files[number];
    struct motion_bank *bank = number == BASE_MOTIONS ? base_motions() : bank_from_file(AT(const char, file->name));
    if (!bank) return;
    g_motion_banks[number] = ADDRESS(bank);
    const uint32_t *table = table_of(bank);
    uint32_t count = table[0];
    for (uint32_t i = 0; i < count; i++) {
        struct motion *motion = (struct motion *)((uint8_t *)bank + table[1 + i]);
        if (file->first + i >= MOST_MOTIONS) fault(3);
        g_motions[file->first + i] = ADDRESS(motion);
        for (int32_t limb = 0; limb <= motion->limbs; limb++) motion->keys[limb] += ADDRESS(bank);
    }
}

void motion_banks_free(void) {
    for (int32_t number = 0; number < MOST_MOTION_BANKS; number++) motion_bank_free(number);
}

/* All but the base motions, which stay */
void motion_bank_free(int32_t number) {
    if (number == BASE_MOTIONS || !g_motion_banks[number]) return;
    int32_t first = g_motion_bank_files[number].first, count = *table_of(AT(const struct motion_bank, g_motion_banks[number]));
    for (int32_t i = 0; i < count; i++) g_motions[first + i] = 0;
    if (!level_archive_has(AT(const void, g_motion_banks[number]))) heap_free(AT(void, g_motion_banks[number]));
    g_motion_banks[number] = 0;
}

/* ---- tracks ---------------------------------------------------------------------------------------------------------- */

/* Has a track of an object follow a script from now on. */
void animation_start(struct object *object, REF(int16_t) script, int32_t track) {
    struct animation_track *it = &object->tracks[track];
    object->animate = FUNCTION(animation_tick);
    it->state = TRACK_READS;
    it->until = 0;
    it->next = 0;
    it->last = -1;
    it->script = it->at = script;
    if (object->previous_animated) return;
    object_animate(object, &g_animated);
    it->flags &= ~(TRACK_MIRRORED | TRACK_FROM_MIRRORED);
}

/* Nobody calls it. */
void animation_resume(struct object *object) {
    if (!object->previous_animated) object_animate(object, &g_animated);
}

/* Moves all tracks of an object on. This is what objects that have limbs do each tick (object.animate). */
void animation_tick(struct object *object) {
    for (int32_t track = 0; track < object->track_count; track++) {
        const struct animation_track *it = &object->tracks[track];
        while (it->script && CALL(g_animation_states[it->state], ADDRESS(object), track)) {}
    }
}

int32_t animation_reads(struct object *object, int32_t track) {
    g_script = object->tracks[track].at;
    int32_t command = script_half(), argument = script_half();
    return CALL(g_animation_commands[command], ADDRESS(object), argument, track);
}

static void show_frame(struct object *object, int32_t track) {
    const struct animation_track *it = &object->tracks[track];
    pose_from_motion(object, AT(const struct motion, it->motion), it->frame, track, it->flags & TRACK_MIRRORED,
                     it->flags & (TRACK_TRAVELS | TRACK_TRAVELS_FLAT | TRACK_HEIGHT_ONLY), it->flags & TRACK_SCALED);
}

static void play(struct object *object, int32_t track) {
    struct animation_track *it = &object->tracks[track];
    it->frame = it->next;
    show_frame(object, track);
    it->next = it->frame + it->speed;
}

int32_t animation_goes_forward(struct object *object, int32_t track) {
    struct animation_track *it = &object->tracks[track];
    play(object, track);
    if (it->next > it->until) it->state = TRACK_READS;
    return 0;
}

int32_t animation_goes_backward(struct object *object, int32_t track) {
    struct animation_track *it = &object->tracks[track];
    play(object, track);
    if (it->next < it->until) it->state = TRACK_READS;
    return 0;
}

enum { BLENDED = 4096 };                                /* animation_track.next when a blend is done */

/* In a blend `next` says how much of it is done, and `until` is what comes to that each tick. */
int32_t animation_blends(struct object *object, int32_t track) {
    struct animation_track *it = &object->tracks[track];
    pose_between_motions(object, AT(const struct motion, it->from), it->from_frame, AT(const struct motion, it->motion),
                         it->frame, it->next, track, it->flags & TRACK_FROM_MIRRORED, it->flags & TRACK_MIRRORED,
                         it->flags & (TRACK_TRAVELS | TRACK_TRAVELS_FLAT | TRACK_BLENDS_HEIGHT | TRACK_HEIGHT_ONLY),
                         it->flags & TRACK_SCALED, it->flags & TRACK_TO_SCALED);
    it->next += it->until;
    if (it->next >= BLENDED) {
        it->state = TRACK_READS;
        it->next = it->frame;
    }
    return 0;
}

static int plays(const struct animation_track *track) {
    return track->state == TRACK_GOES_FORWARD || track->state == TRACK_GOES_BACKWARD;
}

int32_t animation_waits(struct object *object, int32_t track) {
    struct animation_track *it = &object->tracks[track];
    if (it->until) it->until--;
    if (!it->until) it->state = TRACK_READS;
    return 0;
}

/* The motion goes as far as the object has climbed, up or down. Behind its last frame comes the first. */
int32_t animation_climbs(struct object *object, int32_t track) {
    struct animation_track *it = &object->tracks[track];
    int32_t frame = it->frame + object->climbed, frames = AT(const struct motion, it->motion)->frames * MOTION_FRAME;
    if (frame >= frames) frame -= frames;
    else if (frame < 0) frame += frames;
    it->frame = frame;
    show_frame(object, track);
    return 0;
}

/* ---- whose limbs they are -------------------------------------------------------------------------------------------- */

int32_t animation_track_below(const struct object *object, int32_t track) { return track >= 2 && object->tracks[1].script; }

void animation_limbs_give(struct object *object, int32_t from, int32_t to) {
    for (int limb = 0; limb < MOST_LIMBS; limb++)
        if (object->limb_tracks[limb] == from) object->limb_tracks[limb] = to;
}

/* `limbs` ends with a 0. A track does not get those that a higher one has. */
void animation_limbs_take(struct object *object, const int16_t *limbs, int32_t track) {
    for (; *limbs > 0; limbs++)
        if (object->limb_tracks[*limbs] < track) object->limb_tracks[*limbs] = track;
}

/* ---- commands: playing ----------------------------------------------------------------------------------------------- */

/* Every command ends with this. */
static int32_t go_on(struct animation_track *track) {
    track->at = g_script;
    return GOES_ON;
}

/* So many sixteenths before the end of the motion. The last frame begins one frame before it. */
static int32_t before_end(const struct animation_track *track, int32_t sixteenths) {
    return AT(const struct motion, track->motion)->frames * MOTION_FRAME - sixteenths;
}

static int32_t play_to(struct animation_track *track, int32_t frame) {
    track->until = frame;
    track->state = track->speed < 0 ? TRACK_GOES_BACKWARD : TRACK_GOES_FORWARD;
    return go_on(track);
}

int32_t animate_further(struct object *object, int16_t frames, int32_t track) {
    struct animation_track *it = &object->tracks[track];
    return play_to(it, it->next + frames);
}

int32_t animate_to(struct object *object, int16_t frame, int32_t track) { return play_to(&object->tracks[track], frame); }

/* Nobody calls it. */
int32_t animate_to_twin(struct object *object, int16_t frame, int32_t track) { return play_to(&object->tracks[track], frame); }

/* Backwards the end is the first frame. */
int32_t animate_to_end(struct object *object, int16_t unused, int32_t track) {
    struct animation_track *it = &object->tracks[track];
    (void)unused;
    return play_to(it, it->speed < 0 ? 0 : before_end(it, MOTION_FRAME));
}

int32_t animate_past_end(struct object *object, int16_t unused, int32_t track) {
    struct animation_track *it = &object->tracks[track];
    (void)unused;
    return play_to(it, it->speed < 0 ? 0 : before_end(it, 1));
}

int32_t animate_wait(struct object *object, int16_t ticks, int32_t track) {
    struct animation_track *it = &object->tracks[track];
    it->state = TRACK_WAITS;
    it->until = ticks;
    return go_on(it);
}

int32_t animate_speed(struct object *object, int16_t speed, int32_t track) {
    struct animation_track *it = &object->tracks[track];
    it->speed = speed;
    it->next = it->frame + speed;
    return go_on(it);
}

int32_t animate_speed_by_who(struct object *object, int16_t speed, int32_t track) {
    script_half();                                      /* a number that nobody uses */
    int16_t speed_of_others = script_half();
    int is_jax = AT(const struct character, object->character)->who == WHO_JAX;
    return animate_speed(object, is_jax ? speed : speed_of_others, track);
}

int32_t animate_last(struct object *object, int16_t frame, int32_t track) {
    struct animation_track *it = &object->tracks[track];
    it->last = frame;
    return go_on(it);
}

int32_t animate_last_is_end(struct object *object, int16_t unused, int32_t track) {
    struct animation_track *it = &object->tracks[track];
    (void)unused;
    it->last = before_end(it, MOTION_FRAME);
    return go_on(it);
}

/* ---- commands: another frame, script or motion ----------------------------------------------------------------------- */

/* Shows this frame next. */
static void go_to(struct animation_track *track, int32_t frame) {
    track->frame = track->next = frame;
    track->last = -1;
}

/* The same if there is one, that is if it is not below 0. */
static void go_to_given(struct animation_track *track, int32_t frame) {
    if (frame >= 0) go_to(track, frame);
    track->last = -1;
}

int32_t animate_frame(struct object *object, int16_t frame, int32_t track) {
    struct animation_track *it = &object->tracks[track];
    go_to(it, frame);
    return go_on(it);
}

int32_t animate_frame_end(struct object *object, int16_t unused, int32_t track) {
    struct animation_track *it = &object->tracks[track];
    (void)unused;
    go_to(it, before_end(it, MOTION_FRAME));
    return go_on(it);
}

int32_t animate_frame_before_end(struct object *object, int16_t before, int32_t track) {
    struct animation_track *it = &object->tracks[track];
    go_to(it, before_end(it, before + 1));
    return go_on(it);
}

int32_t animate_repeat(struct object *object, int16_t frame, int32_t track) {
    struct animation_track *it = &object->tracks[track];
    it->next = frame;
    it->at = it->script;
    return GOES_ON;
}

static int32_t jump(struct animation_track *track) {
    track->script = track->at = script_word();
    return GOES_ON;
}

int32_t animate_jump(struct object *object, int16_t frame, int32_t track) {
    struct animation_track *it = &object->tracks[track];
    go_to_given(it, frame);
    return jump(it);
}

int32_t animate_jump_end(struct object *object, int16_t unused, int32_t track) {
    struct animation_track *it = &object->tracks[track];
    (void)unused;
    go_to(it, before_end(it, MOTION_FRAME));
    return jump(it);
}

int32_t animate_jump_before_end(struct object *object, int16_t before, int32_t track) {
    struct animation_track *it = &object->tracks[track];
    go_to(it, before_end(it, before + 1));
    return jump(it);
}

/* The track does nothing more until something starts a script on it. Its limbs go with the track below. */
int32_t animate_finish(struct object *object, int16_t unused, int32_t track) {
    struct animation_track *it = &object->tracks[track];
    (void)unused;
    animation_limbs_give(object, track, animation_track_below(object, track));
    it->script = it->at = 0;
    return RESTS;
}

int32_t animate_default(struct object *object, int16_t unused, int32_t track) {
    (void)unused;
    character_animate(AT(struct character, object->character), track, 0);
    return RESTS;
}

static void take_motion(struct animation_track *track) { track->motion = g_motions[script_word()]; }

int32_t animate_motion(struct object *object, int16_t frame, int32_t track) {
    struct animation_track *it = &object->tracks[track];
    take_motion(it);
    it->flags &= TRACK_KEPT;
    go_to_given(it, frame);
    return go_on(it);
}

int32_t animate_motion_end(struct object *object, int16_t unused, int32_t track) {
    struct animation_track *it = &object->tracks[track];
    (void)unused;
    take_motion(it);
    it->flags &= TRACK_KEPT;
    go_to(it, before_end(it, MOTION_FRAME));
    return go_on(it);
}

int32_t animate_motion_before_end(struct object *object, int16_t before, int32_t track) {
    struct animation_track *it = &object->tracks[track];
    take_motion(it);
    it->flags &= TRACK_KEPT;
    go_to(it, before_end(it, before + 1));
    return go_on(it);
}

int32_t animate_motion_height(struct object *object, int16_t frame, int32_t track) {
    animate_motion(object, frame, track);
    object->tracks[track].flags |= TRACK_HEIGHT_ONLY;
    return GOES_ON;
}

int32_t animate_climb(struct object *object, int16_t frame, int32_t track) {
    animate_motion(object, frame, track);
    object->tracks[track].state = TRACK_CLIMBS;
    return GOES_ON;
}

/* ---- commands: motions that take the object along --------------------------------------------------------------------- */

/* The object goes to where its body has got to, and the body back to its middle. From there the motion takes it along: as far as
 * the hips are from where they are in this frame, travel_start. */
static void begin_to_travel(struct object *object, int32_t frame, int flat) {
    const struct animation_track *it = &object->tracks[0];
    const struct motion *motion = AT(const struct motion, it->motion);
    const struct motion_key *keys = AT(const struct motion_key, motion->keys[LIMB_ROOT]);
    if (it->flags & TRACK_MIRRORED) motion_place_at_mirrored(keys, frame, motion->frames, object->travel_start);
    else motion_place_at(keys, frame, motion->frames, object->travel_start);

    /* The original leaves way.y unset if it is flat. That would only count for an object that is tipped over. */
    int16_t *body = limb_of(object, LIMB_ROOT)->place;
    const int16_t *middle = object->hips_place;
    struct short_vector way = {body[0] - middle[0], flat ? 0 : body[1] - middle[1], body[2] - middle[2], 0};
    body[0] = middle[0];
    if (!flat) body[1] = middle[1];
    body[2] = middle[2];
    CALL(object->find_matrix, ADDRESS(object), ADDRESS(&g_no_turn), ADDRESS(&g_object_matrix));
    ApplyMatrixSV(&g_object_matrix, &way, &way);
    object->place.x += way.x;
    if (!flat) object->place.y += way.y;
    object->place.z += way.z;
    object_place_to_fixed(object);
    object->travel_place.x = object->place.x;
    object->travel_place.z = object->place.z;
    object->travel_angle = object->angles[1];
}

/* What the commands do once the track has its motion and its frame. Other tracks than the first cannot take the object along. */
static int32_t travel(struct object *object, int32_t frame, int32_t track, int flat) {
    struct animation_track *it = &object->tracks[track];
    it->flags |= flat ? TRACK_TRAVELS | TRACK_TRAVELS_FLAT : TRACK_TRAVELS;
    go_on(it);
    if (track == 0) begin_to_travel(object, frame, flat);
    return GOES_ON;
}

int32_t animate_travel(struct object *object, int16_t frame, int32_t track) {
    struct animation_track *it = &object->tracks[track];
    take_motion(it);
    go_to_given(it, frame);
    travel(object, frame, track, 0);
    if (track == 0) {
        object->travel_place.y = object->place.y;
        object->drawn_place = object->fixed_place;
    }
    return GOES_ON;
}

int32_t animate_travel_flat(struct object *object, int16_t frame, int32_t track) {
    struct animation_track *it = &object->tracks[track];
    take_motion(it);
    go_to_given(it, frame);
    travel(object, frame, track, 1);
    if (track == 0) object->drawn_place = object->fixed_place;
    return GOES_ON;
}

static int32_t travel_end(struct object *object, int32_t track, int flat) {
    struct animation_track *it = &object->tracks[track];
    take_motion(it);
    int32_t frame = before_end(it, MOTION_FRAME);
    go_to(it, frame);
    travel(object, frame, track, flat);
    if (track == 0) object->travel_place.y = object->place.y;
    return GOES_ON;
}

int32_t animate_travel_end(struct object *object, int16_t unused, int32_t track) {
    (void)unused;
    return travel_end(object, track, 0);
}

int32_t animate_travel_flat_end(struct object *object, int16_t unused, int32_t track) {
    (void)unused;
    return travel_end(object, track, 1);
}

/* ---- commands: blending ---------------------------------------------------------------------------------------------- */

/* What the track shows now is what the blend begins with. */
static void blend_from_here(struct animation_track *track) {
    track->from = track->motion;
    track->from_frame = track->frame;
    track->flags &= ~TRACK_FROM_MIRRORED;
    if (track->flags & TRACK_MIRRORED) track->flags |= TRACK_FROM_MIRRORED;
}

static void blend_in(struct animation_track *track, int32_t ticks) {
    track->state = TRACK_BLENDS;
    track->until = track->next = BLENDED / (ticks + 1) + 1;
}

/* What all blends into another motion do once its frame is known */
static int32_t blend(struct object *object, int32_t track) {
    struct animation_track *it = &object->tracks[track];
    it->last = -1;
    blend_in(it, script_half());
    animation_mirror(object, script_half(), track);
    if (it->flags & TRACK_TURNED) {
        struct character *character = AT(struct character, object->character);
        object->angles[1] = it->heading;
        character->angles[1] = it->heading;
        character->turns_to = it->heading;
    }
    return go_on(it);
}

int32_t animate_blend(struct object *object, int16_t frame, int32_t track) {
    struct animation_track *it = &object->tracks[track];
    blend_from_here(it);
    it->flags &= ~(TRACK_SCALED | TRACK_TO_SCALED);
    take_motion(it);
    it->frame = frame;
    return blend(object, track);
}

int32_t animate_blend_height(struct object *object, int16_t frame, int32_t track) {
    object->tracks[track].flags |= TRACK_BLENDS_HEIGHT;
    return animate_blend(object, frame, track);
}

int32_t animate_blend_end(struct object *object, int16_t unused, int32_t track) {
    struct animation_track *it = &object->tracks[track];
    (void)unused;
    blend_from_here(it);
    take_motion(it);
    it->frame = before_end(it, MOTION_FRAME);
    return blend(object, track);
}

int32_t animate_blend_before_end(struct object *object, int16_t before, int32_t track) {
    struct animation_track *it = &object->tracks[track];
    blend_from_here(it);
    take_motion(it);
    it->frame = before_end(it, before + 1);
    return blend(object, track);
}

/* Whether the limbs change sides in the motion that comes. If they do so by turns, a flag says what is due. */
void animation_mirror(struct object *object, int16_t how, int32_t track) {
    static const uint16_t due[] = {[MIRROR_BY_TURNS] = TRACK_OTHER_SIDE_1, [MIRROR_BY_TURNS_2] = TRACK_OTHER_SIDE_2,
                                   [MIRROR_BY_TURNS_3] = TRACK_OTHER_SIDE_3, [MIRROR_BY_TURNS_4] = TRACK_OTHER_SIDE_4,
                                   [MIRROR_BY_TURNS_5] = TRACK_OTHER_SIDE_5};
    struct animation_track *it = &object->tracks[track];
    if (how < MIRROR_NOT || how > MIRROR_BY_TURNS_5 || how == MIRROR_AS_BEFORE) return;
    uint16_t by_turns = due[how];                       /* 0 for what is the same every time */
    int mirrored = how == MIRROR || it->flags & by_turns;
    it->flags &= ~TRACK_MIRRORED;
    if (mirrored) it->flags |= TRACK_MIRRORED;
    it->flags ^= by_turns;
}

/* With this a track ends: by the time the blend is over, it shows what the track below does then. */
int32_t animate_blend_below(struct object *object, int16_t unused, int32_t track) {
    struct animation_track *it = &object->tracks[track];
    const struct animation_track *below = &object->tracks[animation_track_below(object, track)];
    int32_t ticks = script_word(), frame = below->frame;
    (void)unused;
    if (plays(below)) {
        int32_t last = below->last < 0 ? below->until : below->last;
        frame += below->speed * ticks;
        if (below->state == TRACK_GOES_FORWARD ? frame > last : frame < last) frame = last;
    }
    blend_from_here(it);
    it->motion = below->motion;
    it->frame = frame;
    it->flags &= ~TRACK_MIRRORED;
    it->flags |= below->flags & TRACK_MIRRORED;
    blend_in(it, ticks);
    return go_on(it);
}

/* ---- commands: sounds ------------------------------------------------------------------------------------------------ */

static int is_mute(const struct object *object) {
    int32_t who = AT(const struct character, object->character)->who;
    return who >= WHO_FIRST_WOMAN && who <= WHO_LAST_WOMAN;
}

static void make_sound(const struct object *object, int32_t sound) {
    if (is_mute(object)) play_sound_of_mute(sound, &object->place);
    else play_sound(sound, &object->place);
}

int32_t animate_sound(struct object *object, int16_t sound, int32_t track) {
    make_sound(object, sound);
    return go_on(&object->tracks[track]);
}

int32_t animate_sound_perhaps(struct object *object, int16_t sound, int32_t track) {
    int32_t percent = script_word();
    if (random_below(100) < percent) make_sound(object, sound);
    return go_on(&object->tracks[track]);
}

int32_t animate_voice(struct object *object, int16_t voice, int32_t track) {
    play_voice(voice, object->voice, &object->place);
    return go_on(&object->tracks[track]);
}

int32_t animate_voice_perhaps(struct object *object, int16_t voice, int32_t track) {
    int32_t percent = script_word();
    if (random_below(100) < percent) {
        if (is_mute(object)) play_voice_of_mute(voice, object->voice, &object->place);
        else play_voice(voice, object->voice, &object->place);
    }
    return go_on(&object->tracks[track]);
}

int32_t animate_step(struct object *object, int16_t step, int32_t track) {
    play_step(step, object->floor_kind, &object->place);
    return go_on(&object->tracks[track]);
}

/* ---- commands: the rest ---------------------------------------------------------------------------------------------- */

/* The function gets what a command gets. It may have the script go on somewhere else. */
static void call(struct object *object, int32_t argument, int32_t track) {
    ref function = script_word();
    go_on(&object->tracks[track]);
    CALL(function, ADDRESS(object), argument, track);
}

int32_t animate_call_and_rest(struct object *object, int16_t argument, int32_t track) {
    call(object, argument, track);
    return RESTS;
}

int32_t animate_call(struct object *object, int16_t argument, int32_t track) {
    call(object, argument, track);
    return GOES_ON;
}

int32_t animate_priority(struct object *object, int16_t priority, int32_t track) {
    struct animation_track *it = &object->tracks[track];
    it->priority = priority;
    return go_on(it);
}

int32_t animate_vary(struct object *object, int16_t most, int32_t track) {
    enum { AS_RECORDED = 256 };
    struct animation_track *it = &object->tracks[track];
    it->flags |= TRACK_SCALED;
    for (int limb = 0; limb < MOST_LIMBS; limb++) object->limb_scales[limb] = AS_RECORDED;
    for (int limb = LIMB_HEAD; limb <= LIMB_RIGHT_FIST; limb++) object->limb_scales[limb] = AS_RECORDED + random_both_ways(most);
    return go_on(it);
}

/* ---- cues ------------------------------------------------------------------------------------------------------------ */

/* A track that ends has blended into what the one below it was to show by now. If that has gone on to something else meanwhile,
 * the script begins again and blends once more, but no third time. */
void cue_catch_up(struct object *object, int16_t with, int32_t track) {
    enum { NEAR = 6 * MOTION_FRAME };
    struct animation_track *it = &object->tracks[track];
    const struct animation_track *other = &object->tracks[with];
    if (it->flags & TRACK_CAUGHT_UP) return;
    it->flags |= TRACK_CAUGHT_UP;
    int32_t apart = it->frame - other->frame;
    int same = it->motion == other->motion && !((it->flags ^ other->flags) & TRACK_MIRRORED) && apart <= NEAR && apart >= -NEAR;
    if (!same || !plays(other)) animate_repeat(object, 0, track);
}

void cue_catch_up_again(struct object *object, int16_t unused, int32_t track) {
    (void)unused;
    object->tracks[track].flags &= ~TRACK_CAUGHT_UP;
}

/* Prepares a blend of the whole body: `lies` is how its pelvis lies, seen from the object, and `yaw` the way that it points
 * there. The object will turn by that, so the pelvis has to lie the other way round as the blend begins. */
static void turn_with_body(struct object *object, int32_t yaw, int32_t by, const struct matrix *lies) {
    struct animation_track *it = &object->tracks[0];
    struct short_vector back = {.y = -yaw};
    struct matrix turned;
    RotMatrixYXZ_gte(&back, &turned);
    MulMatrix(&turned, lies);
    quaternion_from_matrix(&turned, &it->hips);
    it->heading = (object->angles[1] + yaw + by) & 4095;
}

void cue_turn_to_hips(struct object *object, int16_t by, int32_t track) {
    if (track != 0) return;
    struct part *pelvis = limb_of(object, LIMB_PELVIS);
    struct matrix lies;
    object->tracks[0].flags |= TRACK_TURNED;
    CALL_AS(part_matrix_by_quaternion, pelvis->find_matrix, pelvis, &g_no_turn, &lies);
    turn_with_body(object, ratan2(-lies.m[0][2], -lies.m[2][2]), by, &lies);
}

/* The back points from the head to the pelvis. */
void cue_turn_to_back(struct object *object, int16_t by, int32_t track) {
    if (track != 0) return;
    struct part *pelvis = limb_of(object, LIMB_PELVIS);
    struct matrix lies;
    object->tracks[0].flags |= TRACK_TURNED;
    CALL_AS(part_matrix_by_quaternion, pelvis->find_matrix, pelvis, &g_no_turn, &lies);
    spots_forget(object);
    limb_of(object, LIMB_HEAD)->spot_wanted = SPOT_IN_OBJECT;
    limb_of(object, LIMB_PELVIS)->spot_wanted = SPOT_IN_OBJECT;
    spots_find_as_process(object);
    int32_t yaw = yaw_toward(&limb_of(object, LIMB_HEAD)->spot_found, &limb_of(object, LIMB_PELVIS)->spot_found);
    turn_with_body(object, yaw, by, &lies);
}
