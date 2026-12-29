/* Poses: how a motion has the limbs of a character at a moment, alone or on the way to another motion.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "motion_poses.h"

#include "footing.h"
#include "lengths_and_blends.h"
#include "process.h"
#include "walls_and_floors.h"

/* ---- quaternions ------------------------------------------------------------------------------------------------------ */

void quaternion_from_matrix(const struct matrix *matrix, struct quaternion *result) {
    const int16_t (*m)[3] = matrix->m;
    int32_t trace = m[0][0] + m[1][1] + m[2][2];
    if (trace > 0) {
        int32_t root = SquareRoot12(trace + 4096);      /* twice w */
        result->w = root >> 1;
        result->x = ((m[2][1] - m[1][2]) << 11) / root;
        result->y = ((m[0][2] - m[2][0]) << 11) / root;
        result->z = ((m[1][0] - m[0][1]) << 11) / root;
        return;
    }
    /* w is too small to divide by: begin with the largest of the others */
    int32_t i = m[0][0] < m[1][1];
    if (m[i][i] < m[2][2]) i = 2;
    int32_t j = g_next_axis[i], k = g_next_axis[j];
    int32_t root = SquareRoot12(m[i][i] - (m[j][j] + m[k][k]) + 4096);
    int16_t *axis = &result->x;                         /* x, y and z by number */
    axis[i] = root >> 1;
    if (root == 0) root = 1;
    axis[j] = ((m[i][j] + m[j][i]) << 11) / root;
    axis[k] = ((m[i][k] + m[k][i]) << 11) / root;
    result->w = ((m[k][j] - m[j][k]) << 11) / root;
}

/* ---- the keys of a motion --------------------------------------------------------------------------------------------- */

static int16_t signed_13(uint32_t bits) { return (int16_t)(((bits & 0x1FFF) ^ 0x1000) - 0x1000); }
static int16_t key_x(const struct motion_key *key) { return signed_13(key->low); }
static int16_t key_y(const struct motion_key *key) { return signed_13(key->low >> 13 | key->middle << 3); }
static int16_t key_z(const struct motion_key *key) { return signed_13(key->middle >> 10 | (key->high & 0x7F) << 6); }

/* The length of a quaternion is always 1, so that its w needs only a sign. */
void motion_key_turn(const struct motion_key *key, struct quaternion *result) {
    int32_t x = key_x(key), y = key_y(key), z = key_z(key);
    int32_t w = SquareRoot12(((1 << 24) - (x * x + y * y + z * z)) >> 12);
    *result = (struct quaternion){x, y, z, key->high & 0x80 ? -w : w};
}

void motion_key_place(const struct motion_key *key, int16_t result[3]) {
    result[0] = key_x(key);
    result[1] = key_y(key);
    result[2] = key_z(key);
}

/* Where a frame lies among the keys. After the last one the motion goes on to its first one again. */
struct between_keys {
    const struct motion_key *before, *after;            /* `before` is NULL if there is one for this very frame */
    int32_t part;                                       /* how far it is from one to the other, of 4096 */
    int32_t over_the_end;
};

static struct between_keys keys_around(const struct motion_key *keys, int32_t frame, int32_t frames) {
    const struct motion_key *key = keys;
    int32_t at = 0, before = 0;
    while (at < frame) {
        before = at;
        at += key++->frames << 4;
    }
    if (at == frame) return (struct between_keys){NULL, key, 0, 0};
    int32_t over = at >= frames << 4, part = (frame - before) * g_part_of[(at - before) >> 4] >> 4;
    return (struct between_keys){key - 1, over ? keys : key, part, over};
}

void motion_turn_at(const struct motion_key *keys, int32_t frame, int32_t frames, struct quaternion *result, int32_t scaled,
                    int32_t scale) {
    if (scaled) {
        int32_t last = (frames - 1) << 4;
        frame = frame * scale >> 8;
        if (frame > last) frame = last;
    }
    struct between_keys where = keys_around(keys, frame, frames);
    if (!where.before) {
        motion_key_turn(where.after, result);
        return;
    }
    struct quaternion from, to;
    motion_key_turn(where.after, &to);
    motion_key_turn(where.before, &from);
    /* From key to key the recorded sign is the right one, but not from the last to the first. */
    if (where.over_the_end) quaternion_between(&from, &to, where.part, result);
    else quaternion_between_as_given(&from, &to, where.part, result);
}

void motion_turn_at_mirrored(const struct motion_key *keys, int32_t frame, int32_t frames, struct quaternion *result, int32_t scaled,
                             int32_t scale) {
    motion_turn_at(keys, frame, frames, result, scaled, scale);
    result->x = -result->x;
    result->w = -result->w;
}

void motion_place_between(const int16_t from[3], const int16_t to[3], int32_t weight, int16_t result[3]) {
    for (int i = 0; i < 3; i++) result[i] = from[i] + ((to[i] - from[i]) * weight >> 12);
}

void motion_place_at(const struct motion_key *keys, int32_t frame, int32_t frames, int16_t result[3]) {
    struct between_keys where = keys_around(keys, frame, frames);
    if (!where.before) {
        motion_key_place(where.after, result);
        return;
    }
    int16_t from[3], to[3];
    motion_key_place(where.after, to);
    motion_key_place(where.before, from);
    motion_place_between(from, to, where.part, result);
}

void motion_place_at_mirrored(const struct motion_key *keys, int32_t frame, int32_t frames, int16_t result[3]) {
    motion_place_at(keys, frame, frames, result);
    result[0] = -result[0];
}

/* ---- the limbs of an object ------------------------------------------------------------------------------------------- */

/* A moment of a motion, for all that a track moves */
struct moment { const struct motion *motion; int32_t frame, mirrored, scaled; };

static void limb_at(const struct moment *moment, int32_t limb, int32_t scale, struct quaternion *turn) {
    const struct motion *motion = moment->motion;
    if (moment->mirrored) limb = g_mirrored_limbs[limb - 1] + 1;
    const struct motion_key *keys = AT(struct motion_key, motion->keys[limb]);
    if (moment->mirrored) motion_turn_at_mirrored(keys, moment->frame, motion->frames, turn, moment->scaled, scale);
    else motion_turn_at(keys, moment->frame, motion->frames, turn, moment->scaled, scale);
}

static void hips_at(const struct moment *moment, int16_t place[3]) {
    const struct motion *motion = moment->motion;
    const struct motion_key *keys = AT(struct motion_key, motion->keys[LIMB_ROOT]);
    if (moment->mirrored) motion_place_at_mirrored(keys, moment->frame, motion->frames, place);
    else motion_place_at(keys, moment->frame, motion->frames, place);
}

static struct part *root_of(const struct object *object) { return AT(struct part, object->limbs[LIMB_ROOT]); }

/* If the object has turned since the motion began, the way that it has gone so far is turned with it: the motion began somewhere
 * else now. */
static void travel_turn(struct object *object) {
    if (object->travel_angle == object->angles[1]) return;
    struct point way = {
        object->place.x - object->travel_place.x, object->place.y - object->travel_place.y, object->place.z - object->travel_place.z
    };
    vector_turn(-object->travel_angle, &way);
    vector_turn(object->angles[1], &way);
    object->travel_place.x = object->place.x - way.x;
    object->travel_place.y = object->place.y - way.y;
    object->travel_place.z = object->place.z - way.z;
    object->travel_angle = object->angles[1];
}

/* Over the floor, as far as no wall is in the way. One that is moves the place where the motion began. */
static void travel_flat(struct object *object, const struct short_vector *way) {
    enum { FLOOR_BELOW = 180, FLOOR_ABOVE = -180 };
    travel_turn(object);
    struct point there = {object->travel_place.x + way->x, object->place.y, object->travel_place.z + way->z};
    if (wall_meets(&there, &object->place, object->radius)) {
        object->travel_place.x += object->place.x - there.x;
        object->travel_place.z += object->place.z - there.z;
        return;
    }
    int32_t height;
    if (floor_near(&there, &object->place, FLOOR_BELOW, FLOOR_ABOVE, 55, object->radius, &height)) object->place.y = height;
    object->place.x = there.x;
    object->place.z = there.z;
    object_place_to_fixed(object);
}

/* The hips of the motion go away from where they were as it began, and take the object along. */
static void object_travels(struct object *object, struct short_vector *hips, int32_t flat) {
    hips->x -= object->travel_start[0];
    if (!flat) hips->y -= object->travel_start[1];
    hips->z -= object->travel_start[2];
    CALL(object->find_matrix, ADDRESS(object), ADDRESS(&g_no_turn), ADDRESS(&g_object_matrix));
    ApplyMatrixSV(&g_object_matrix, hips, hips);
    if (flat) {
        travel_flat(object, hips);
        return;
    }
    object->place.x = object->travel_place.x + hips->x;
    object->place.y = object->travel_place.y + hips->y;
    object->place.z = object->travel_place.z + hips->z;
    object_place_to_fixed(object);
}

void pose_from_motion(struct object *object, const struct motion *motion, int32_t frame, int32_t track, int32_t mirrored,
                      int32_t travels, int32_t scaled) {
    enum { LIMBS_OF_GORO = 22 };
    const struct moment moment = {motion, frame, mirrored, scaled};
    int32_t limbs = character_of(object)->who == WHO_GORO ? LIMBS_OF_GORO : motion->limbs;
    for (int32_t limb = LIMB_PELVIS; limb <= limbs; limb++) {
        struct part *part = AT(struct part, object->limbs[limb]);
        if (part && object->limb_tracks[limb] == track) limb_at(&moment, part->limb, object->limb_scales[limb], &part->turn);
    }
    if (track != TRACK_BODY) return;

    if (travels) {
        int16_t place[3];
        hips_at(&moment, place);
        struct short_vector hips = {place[0], place[1], place[2], 0};
        if (mirrored || !(travels & TRACK_HEIGHT_ONLY)) {
            object_travels(object, &hips, travels & TRACK_TRAVELS_FLAT);
            if (!(travels & TRACK_TRAVELS_FLAT)) return;
        }
        root_of(object)->place[1] = hips.y;
    } else {
        hips_at(&moment, root_of(object)->place);
    }
    root_of(object)->place[1] += object->lowered;
}

void pose_between_motions(struct object *object, const struct motion *from, int32_t from_frame, const struct motion *to,
                          int32_t to_frame, int32_t weight, int32_t track, int32_t from_mirrored, int32_t to_mirrored,
                          int32_t travels, int32_t from_scaled, int32_t to_scaled) {
    const struct moment before = {from, from_frame, from_mirrored, from_scaled}, after = {to, to_frame, to_mirrored, to_scaled};
    if (!to) fault(41);                                 /* there is no such motion */
    int32_t limb = LIMB_PELVIS;
    do {
        struct part *part = AT(struct part, object->limbs[limb]);
        if (!part || object->limb_tracks[limb] != track) continue;
        struct quaternion turn_before, turn_after;
        if (limb == LIMB_PELVIS && object->tracks[track].flags & TRACK_TURNED) turn_before = object->tracks[track].hips;
        else limb_at(&before, limb, object->limb_scales[limb], &turn_before);
        if (limb == LIMB_PELVIS && !to) fault(41);
        limb_at(&after, limb, object->limb_scales[limb], &turn_after);
        quaternion_between(&turn_before, &turn_after, weight, &part->turn);
    } while (++limb <= from->limbs);
    if (track != TRACK_BODY) return;

    struct part *root = root_of(object);
    int16_t hips_before[3], hips_after[3], hips[3];
    hips_at(&before, hips_before);
    hips_at(&after, hips_after);
    motion_place_between(hips_before, hips_after, weight, hips);
    if (travels & (TRACK_BLENDS_HEIGHT | TRACK_HEIGHT_ONLY)) {
        root->place[1] = hips[1];
    } else {
        /* If the object is going to travel, its hips are where the motion begins at once. */
        for (int i = 0; i < 3; i++) root->place[i] = travels ? hips_after[i] : hips[i];
    }
    root->place[1] += object->lowered;
}
