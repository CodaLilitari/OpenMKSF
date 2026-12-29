/* What one sees of a fight for a moment: the streak behind a fist or a foot, a burst of blood, the glint of a flying blade.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "fight_streaks.h"

#include "blood_and_debris.h"
#include "blows.h"
#include "extras.h"
#include "gte_matrices.h"
#include "limb_places.h"
#include "objects.h"
#include "packets.h"
#include "process.h"
#include "vector_math.h"

/* ---- what all of them do --------------------------------------------------------------------------------------------- */

static void *effect_new(ref draw) {
    struct object *effect = object_new(FIGHT_EFFECT_BYTES);
    if (!effect) process_end();
    effect->id = EFFECT_OBJECT;
    effect->draw = effect->draws_as = draw;
    return effect;
}

static void color_set(uint8_t color[3], uint8_t red, uint8_t green, uint8_t blue) {
    color[0] = red;
    color[1] = green;
    color[2] = blue;
}

static void place_set(struct short_vector *to, const struct point *place) {
    to->x = place->x;
    to->y = place->y;
    to->z = place->z;
}

/* ---- the streak behind a blow ---------------------------------------------------------------------------------------- */

void swing_streak_start(struct object *object, int32_t limb, int32_t other_limb, int32_t color, int32_t frames, int32_t unused) {
    process_start_with(FIGHT_EFFECT_PROCESS, FUNCTION(swing_streak_process), 500, ADDRESS(object), limb + (other_limb << 16),
                       color, frames + (unused << 16));
}

static void streak_color(struct swing_streak *streak, int32_t color, uint8_t red_in_kombo) {
    if (the_player()->kombo_ends) color_set(streak->color, red_in_kombo, 0, 0);
    else if (color == STREAK_REDDISH) color_set(streak->color, 35, 27, 22);
    else if (color == STREAK_BLUISH) color_set(streak->color, 12, 22, 35);
    else color_set(streak->color, 32, 32, 32);
}

void streak_show(struct object *object, uint32_t limbs, int32_t color, uint32_t frames, uint8_t red_in_kombo) {
    enum { REMEMBERED = 8 };
    struct point outer[REMEMBERED], inner[REMEMBERED];
    int32_t limb = limbs & 0xFFFF, other_limb = limbs >> 16, count = frames & 0xFFFF;
    struct swing_streak *streak = effect_new(FUNCTION(swing_streak_draw));
    streak_color(streak, color, red_in_kombo);
    object_add((struct object *)streak);
    for (int32_t frame = 0; frame < count; frame++) {
        limbs_locate(object, 1, limb, other_limb);
        outer[frame % REMEMBERED] = *limb_spot(object, limb);
        inner[frame % REMEMBERED] = *limb_spot(object, other_limb);
        for (int32_t age = 0; age < STREAK_PLACES; age++) {
            int32_t then = frame > age ? (frame - age) % REMEMBERED : 0;
            place_set(&streak->outer[age], &outer[then]);
            place_set(&streak->inner[age], &inner[then]);
        }
        process_sleep(1);
    }
    object_free((struct object *)streak);
}

void swing_streak_process(struct object *object, uint32_t limbs, int32_t color, uint32_t frames) {
    streak_show(object, limbs, color, frames, 32);
}

static uint8_t darker(uint8_t color, int32_t by) { return color > by ? color - by : 0; }

/* A band of four pieces, which get darker towards the oldest one. It is added to what is behind it. */
void swing_streak_draw(struct swing_streak *streak) {
    enum { ADD = 1, STEP = 8 };
    uint32_t outer[STREAK_PLACES], inner[STREAK_PLACES];        /* on the screen: x and y */
    int32_t depth = 0, unused_1, unused_2;
    gte_load_matrix(&g_view);
    for (int i = 0; i < STREAK_PLACES; i++) {
        RotTransPers(&streak->outer[i], &outer[i], &unused_1, &unused_2);
        depth = RotTransPers(&streak->inner[i], &inner[i], &unused_1, &unused_2);
    }
    for (int i = 0; i < STREAK_PLACES - 1; i++) {
        const uint8_t *color = streak->color;
        struct poly_g4 *piece = packet_new();
        memcpy(&piece->x0, &outer[i], sizeof outer[i]);
        memcpy(&piece->x1, &inner[i], sizeof inner[i]);
        memcpy(&piece->x2, &outer[i + 1], sizeof outer[i]);
        memcpy(&piece->x3, &inner[i + 1], sizeof inner[i]);
        SetPolyG4(piece);
        piece->r0 = piece->r1 = darker(color[0], STEP * i);
        piece->g0 = piece->g1 = darker(color[1], STEP * i);
        piece->b0 = piece->b1 = darker(color[2], STEP * i);
        piece->r2 = piece->r3 = darker(color[0], STEP * (i + 1));
        piece->g2 = piece->g3 = darker(color[1], STEP * (i + 1));
        piece->b2 = piece->b3 = darker(color[2], STEP * (i + 1));
        SetSemiTrans((struct poly_f3 *)piece, 1);
        packet_hang(piece, order_entry(depth * 4));
        struct draw_mode *mode = packet_new();
        SetDrawTPage(mode, 1, 1, GetTPage(0, ADD, 0, 0));
        packet_hang(mode, order_entry(depth * 4));
    }
}

/* ---- a burst of blood ------------------------------------------------------------------------------------------------ */

void blood_burst_start(struct object *object, int32_t limb, int32_t other_limb, int32_t color, int32_t frames, int32_t unused) {
    process_start_with(FIGHT_EFFECT_PROCESS, FUNCTION(blood_burst_process), 500, ADDRESS(object), limb + (other_limb << 16),
                       color, frames + (unused << 16));
}

void blood_burst_process(struct object *object, uint32_t limbs) {
    int32_t limb = limbs & 0xFFFF;
    extra_bleeds(object, limb);
    struct blood_burst *burst = effect_new(FUNCTION(blood_burst_draw));
    burst->time = 0;
    burst->size = random_up_to(24) + 192;
    color_set(burst->color, 0, 0, 0);
    int32_t frames = random_up_to(14) + 16;
    color_set(burst->color, 0, 32, 32);                 /* this is taken away, and red is left */
    object_add((struct object *)burst);
    limbs_locate(object, 1, limb, -1);
    place_set(&burst->place, limb_spot(object, limb));
    for (int32_t frame = 0; frame < frames; frame++) {
        burst->time = frame;
        process_sleep(1);
    }
    object_free((struct object *)burst);
}

/* ---- the glint of a blade -------------------------------------------------------------------------------------------- */

void blade_glint_start(REF(struct point) place, int32_t angle, int32_t length, int32_t frames) {
    process_start_with(FIGHT_EFFECT_PROCESS, FUNCTION(blade_glint_process), 500, place, angle, length, frames);
}

static void corner_set(struct short_vector *corner, int32_t x, int32_t z) {
    corner->x = x;
    corner->y = 0;
    corner->z = z;
}

void blade_glint_process(const struct point *place, int32_t angle, int32_t length, int32_t frames) {
    enum { HALF_WIDTH = 9 };
    struct blade_glint *glint = effect_new(FUNCTION(blade_glint_draw));
    glint->time = 0;
    glint->length = length;
    glint->place = *place;
    glint->angle = angle;
    corner_set(&glint->corners[0], -HALF_WIDTH, -length);
    corner_set(&glint->corners[1], HALF_WIDTH, -length);
    corner_set(&glint->corners[2], HALF_WIDTH, length);
    corner_set(&glint->corners[3], -HALF_WIDTH, length);
    color_set(glint->color, 0, 0, 0);
    object_add((struct object *)glint);
    int32_t brightness = 32 << 8, step = brightness / frames;
    for (int32_t frame = 0; frame < frames; frame++, brightness -= step) {
        color_set(glint->color, brightness >> 8, brightness >> 8, brightness >> 8);
        process_sleep(1);
    }
    object_free((struct object *)glint);
}

/* Where it is as the camera sees it. The GTE gets that. */
static void glint_see(const struct blade_glint *glint) {
    struct vector place = {glint->place.x, glint->place.y, glint->place.z, 0};
    struct short_vector angles = {0, glint->angle, 0, 0};
    struct matrix seen;
    RotMatrix(&angles, &seen);
    gte_load_rotation(GTE_RT11_12, &g_view);
    gte_turn_columns(&seen, &seen);
    ApplyMatrixLV(&g_view, &place, (struct vector *)seen.t);
    for (int i = 0; i < 3; i++) seen.t[i] += g_view.t[i];
    gte_load_matrix(&seen);
}

/* The corners go round, but a packet of four wants them in rows. So this is not quite a bar: a wedge is missing on one side, and
 * the one on the other side is drawn twice. */
void blade_glint_draw(struct blade_glint *glint) {
    int32_t unused_1, unused_2;
    glint_see(glint);
    struct poly_f4 *bar = packet_new();
    PACKET_BEGIN(bar, POLY_F4);
    bar->r = glint->color[0], bar->g = glint->color[1], bar->b = glint->color[2];
    int32_t depth = RotTransPers(&glint->corners[0], (uint32_t *)&bar->x0, &unused_1, &unused_2);
    RotTransPers(&glint->corners[1], (uint32_t *)&bar->x1, &unused_1, &unused_2);
    RotTransPers(&glint->corners[2], (uint32_t *)&bar->x2, &unused_1, &unused_2);
    RotTransPers(&glint->corners[3], (uint32_t *)&bar->x3, &unused_1, &unused_2);
    bar->code |= TRANSLUCENT;
    packet_hang(bar, order_entry(depth * 4));
}

/* ---- in the scripts -------------------------------------------------------------------------------------------------- */

static int is_jax(const struct object *object) { return character_of(object)->who == WHO_JAX; }

static void fist_streak(struct object *object, int32_t fist, int32_t forearm, int32_t frames) {
    swing_streak_start(object, fist, forearm, is_jax(object) ? STREAK_BLUISH : STREAK_REDDISH, frames, 3);
}

void cue_streak_right_fist(struct object *object, int16_t frames, int32_t track) {
    fist_streak(object, LIMB_RIGHT_FIST, LIMB_RIGHT_FOREARM, frames);
}

void cue_streak_left_fist(struct object *object, int16_t frames, int32_t track) {
    fist_streak(object, LIMB_LEFT_FIST, LIMB_LEFT_FOREARM, frames);
}

void cue_streak_right_foot(struct object *object, int16_t frames, int32_t track) {
    swing_streak_start(object, LIMB_RIGHT_FOOT, LIMB_RIGHT_CALF, STREAK_GRAY, frames, 3);
}

void cue_streak_left_foot(struct object *object, int16_t frames, int32_t track) {
    swing_streak_start(object, LIMB_LEFT_FOOT, LIMB_LEFT_CALF, STREAK_GRAY, frames, 3);
}

void cue_blood_right_fist(struct object *object, int16_t frames, int32_t track) {
    if (is_jax(object)) blood_burst_start(object, LIMB_RIGHT_FIST, LIMB_RIGHT_FOREARM, 2, frames, 3);
}

void cue_blood_left_fist(struct object *object, int16_t frames, int32_t track) {
    if (is_jax(object)) blood_burst_start(object, LIMB_LEFT_FIST, LIMB_LEFT_FOREARM, 2, frames, 3);
}

void nothing_as_blow_begins(void) {}
