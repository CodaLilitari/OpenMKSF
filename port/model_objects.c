/* Objects that are made of models: the parts of a body and what it hangs together by, and where all of it stands.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "model_objects.h"

#include "draw_bodies.h"
#include "draw_meshes.h"
#include "gte_matrices.h"
#include "heap.h"
#include "inventory.h"
#include "limb_places.h"
#include "objects.h"
#include "picture_buffers.h"
#include "process.h"

/* ---- things ---------------------------------------------------------------------------------------------------------- */

static void begin_thing(struct object *object, ref draw) {
    enum { USUAL_SIGHT_RADIUS = 768 };
    object->draw = object->draws_as = draw;
    object->find_matrix = FUNCTION(object_matrix);
    object->speed = (struct point){0, 0, 0};
    for (int i = 0; i < 3; i++) object->angles[i] = object->turning[i] = 0;
    object->sight_radius = USUAL_SIGHT_RADIUS;
}

struct object *thing_object_new(const struct model *model) {
    struct object *thing = object_new(THING_BYTES);
    if (!thing) {
        fault(21);
        return NULL;
    }
    begin_thing(thing, FUNCTION(thing_draw));
    thing->mesh = model->meshes;
    return thing;
}

/* One that has several meshes: an item that lies somewhere. The sky is made just like that. */
static struct object *lying_object_new(const struct model *model, ref draw, int32_t number_of_fault) {
    enum { FRAMES_TO_LIE = 150 };
    struct object *object = object_new(sizeof(struct item_object));
    if (!object) {
        fault(number_of_fault);
        return NULL;
    }
    begin_thing(object, draw);
    struct item_object *item = (struct item_object *)object;
    item->mesh_count = model->mesh_count;
    item->meshes = model->meshes;
    item->item = 0;
    item->marks = 0;
    item->frames_left = FRAMES_TO_LIE;
    item->flags = 0;
    item->frames = 0;
    return object;
}

struct object *sky_object_new(const struct model *model) { return lying_object_new(model, FUNCTION(sky_draw), 22); }
struct object *item_object_new(const struct model *model) { return lying_object_new(model, FUNCTION(item_draw), 23); }

/* ---- bodies ---------------------------------------------------------------------------------------------------------- */

static const struct bone *skeleton_of(int32_t kind) {
    switch (kind) {
    case MODEL_BODY: return g_skeleton_body;
    case MODEL_BODY_2: return g_skeleton_body_2;
    case MODEL_TASIA: return g_skeleton_tasia;
    case MODEL_BODY_WITH_FLAPS: return g_skeleton_with_flaps;
    case MODEL_SHORT_BODY: return g_skeleton_short_body;
    case MODEL_TREMOR: return g_skeleton_tremor;
    case MODEL_SHORT_BODY_2: return g_skeleton_short_body_2;
    case MODEL_GORO: return g_skeleton_goro;
    default: return NULL;                               /* It is no body. */
    }
}

static const struct skin *skin_of(const struct body_model *model) { return AT(struct skin, model->skin); }

static const struct joint *joint_of(const struct body_model *model, int32_t number) {
    return AT(struct joint, skin_of(model)->joints) + number;
}

/* One for each joint. No skin has more of them than a body can have limbs. */
static int32_t parts_needed(const struct body_model *model) {
    int32_t joints = skin_of(model)->joint_count;
    return joints < MOST_LIMBS ? joints : MOST_LIMBS;
}

static void forget_limbs(struct object *body) {
    for (int i = 0; i < MOST_LIMBS; i++) {
        body->limbs[i] = 0;
        body->limb_tracks[i] = 0;
        body->limb_scales[i] = 0;
    }
    body->track_count = 0;
    for (int i = 0; i < 3; i++) body->tracks[i].flags = 0;
}

/* Each joint of the skin gets one of the parts, which hangs on the one that the skeleton says. */
static void put_together(const struct body_model *model, const struct bone *skeleton, struct object *body, const ref parts[]) {
    body->skin = model->skin;
    for (int32_t i = 0; i < parts_needed(model); i++) {
        struct part *part = AT(struct part, parts[i]);
        int limb = skeleton[i].limb, on = skeleton[i].on;
        if (limb >= 0) {
            part->limb = limb;
            body->limbs[limb] = parts[i];
            body->limb_tracks[limb] = 0;
        } else {
            part->limb = -1;
        }
        part->find_matrix = FUNCTION(part_matrix_by_quaternion);
        part->point_count = joint_of(model, i)->point_count;
        part->first_point = joint_of(model, i)->first_point;
        part->turn = (struct quaternion){0, 0, 0, 0};
        for (int axis = 0; axis < 3; axis++)
            part->place[axis] = on < 0 ? 0 : joint_of(model, i)->place[axis] - joint_of(model, on)->place[axis];
        if (on < 0) {
            part_add(part, body);
        } else {
            part_hang(part, AT(struct part, parts[on]));
            part->object = ADDRESS(body);
        }
    }
    body->draw = body->draws_as = FUNCTION(body_draw);
    body->find_matrix = FUNCTION(object_matrix);
    body->shadow = 0;
    body->hips_place[0] = 0;
    body->hips_place[1] = 10;
    body->hips_place[2] = 0;
    spots_forget(body);
}

struct object *body_object_new(const struct body_model *model, const struct bone *skeleton) {
    struct object *body = object_new(CHARACTER_BYTES);
    if (!body) {
        fault(24);
        return NULL;
    }
    forget_limbs(body);
    ref parts[MOST_LIMBS] = {0};
    int32_t count = parts_needed(model), made = 0;
    while (made < count && (parts[made] = ADDRESS(part_new()))) made++;
    if (made < count) {
        fault(25);
        /* The original gives them back in the wrong way, but nobody ever sees that: a fault starts the console again. */
        for (int32_t i = 0; i < made; i++) heap_free(AT(struct part, parts[i]));
        heap_free(body);
        return NULL;
    }
    put_together(model, skeleton, body, parts);
    /* Goro's lower arms do what the upper ones do. */
    for (int32_t i = 0; i < count; i++) {
        struct part *part = AT(struct part, parts[i]);
        if (part->limb >= LIMB_LOWER_LEFT_ARM && part->limb <= LIMB_LOWER_RIGHT_FIST)
            part->limb -= LIMB_LOWER_LEFT_ARM - LIMB_LEFT_ARM;
    }
    return body;
}

/* Nothing calls this. So for the check somebody gets the part of the player that all his others hang on. */
CHECK_WITH(body_build, "model=g_models[1]", "g_models[1]->file->joint_count=1", "skeleton=&g_skeleton_body",
           "body=g_characters->object", "parts=&g_player->object->parts")
void body_build(const struct body_model *model, const struct bone *skeleton, struct object *body, const ref *parts) {
    ref own[MOST_LIMBS];
    forget_limbs(body);
    for (int32_t i = 0; i < parts_needed(model); i++) own[i] = parts[i];
    put_together(model, skeleton, body, own);
}

void body_take_build(const struct model *of, struct object *body) {
    const struct bone *skeleton = skeleton_of(of->kind);
    if (skeleton) body_set_places((const struct body_model *)of, skeleton, body);
}

/* A mistake of the original: joints and bones are looked up by the number of the limb, where it should be that of the joint. */
void body_set_places(const struct body_model *of, const struct bone *skeleton, struct object *body) {
    for (int32_t i = 0; i < skin_of(of)->joint_count; i++) {
        int limb = skeleton[i].limb;
        if (skeleton[i].on < 0) continue;
        int16_t *place = AT(struct part, body->limbs[limb])->place;
        for (int axis = 0; axis < 3; axis++)
            place[axis] = joint_of(of, limb)->place[axis] - joint_of(of, skeleton[limb].on)->place[axis];
    }
}

/* ---- objects of any kind --------------------------------------------------------------------------------------------- */

static void turns_by_angles(struct object *body, int limb) {
    AT(struct part, body->limbs[limb])->find_matrix = FUNCTION(part_matrix_zyx);
}

struct object *model_object_new(const struct model *model) {
    if (model->kind == MODEL_THING) return thing_object_new(model);
    if (model->kind == MODEL_ITEM) return item_object_new(model);
    if (model->kind == MODEL_SKY) return sky_object_new(model);
    const struct bone *skeleton = skeleton_of(model->kind);
    if (!skeleton) return NULL;
    struct object *body = body_object_new((const struct body_model *)model, skeleton);
    if (!body) return NULL;
    /* No motion moves these: somebody swings them. */
    if (model->kind == MODEL_TASIA) {
        turns_by_angles(body, LIMB_BREASTS);
    } else if (model->kind == MODEL_BODY_WITH_FLAPS) {
        turns_by_angles(body, LIMB_FLAP_1);
        turns_by_angles(body, LIMB_FLAP_2);
        turns_by_angles(body, LIMB_FLAP_3);
    }
    return body;
}

struct object *model_object_new_as_process(const struct model *model) {
    stack_big();
    struct object *object = model_object_new(model);
    stack_small();
    return object;
}

/* ---- limbs ----------------------------------------------------------------------------------------------------------- */

void part_is_limb(struct part *part, struct object *body) {
    if (part->limb >= 0 && part->limb < MOST_LIMBS) body->limbs[part->limb] = ADDRESS(part);
}

void body_find_limbs(struct object *body) {
    for (int i = 0; i < MOST_LIMBS; i++) body->limbs[i] = 0;
    object_visit_parts(body, FUNCTION(part_is_limb), ADDRESS(body), 0);
}

void body_find_limbs_as_process(struct object *body) {
    stack_big();
    body_find_limbs(body);
    stack_small();
}

/* ---- tracks ---------------------------------------------------------------------------------------------------------- */

void body_limbs_to_track(struct object *body, const int16_t *limbs, int32_t track) {
    for (; *limbs > 0; limbs++) body->limb_tracks[*limbs] = track;
}

/* `last`, `priority`, `heading` and `hips` stay as they are. */
void animation_track_copy(const struct animation_track *from, struct animation_track *to) {
    to->script = from->script;
    to->at = from->at;
    to->motion = from->motion;
    to->frame = from->frame;
    to->speed = from->speed;
    to->state = from->state;
    to->until = from->until;
    to->next = from->next;
    to->flags = from->flags;
    to->from_frame = from->from_frame;
    to->from = from->from;
}

void body_copy_track(struct object *body, int32_t from, int32_t to) {
    animation_track_copy(&body->tracks[from], &body->tracks[to]);
}

void part_set_matrix(struct part *part, ref find_matrix, int32_t track) {
    const struct object *body = AT(struct object, part->object);
    if (part->limb >= 0 && body->limb_tracks[part->limb] == track) part->find_matrix = find_matrix;
}

static void limbs_turn_by(struct object *body, ref find_matrix, int32_t track) {
    object_visit_parts(body, FUNCTION(part_set_matrix), find_matrix, track);
}

void body_turns_by_quaternions(struct object *body, int32_t track) {
    limbs_turn_by(body, FUNCTION(part_matrix_by_quaternion), track);
}

void body_turns_by_quaternions_as_process(struct object *body, int32_t track) {
    stack_big();
    body_turns_by_quaternions(body, track);
    stack_small();
}

/* The first part, on which all others hang, has its angles in another order. */
void body_turns_by_angles(struct object *body, int32_t track) {
    limbs_turn_by(body, FUNCTION(part_matrix_zyx), track);
    AT(struct part, body->parts)->find_matrix = FUNCTION(part_matrix_xyz);
}

void body_turns_by_angles_as_process(struct object *body, int32_t track) {
    stack_big();
    body_turns_by_angles(body, track);
    stack_small();
}

void body_turns_by_matrices_as_process(struct object *body, int32_t track) {
    stack_big();
    limbs_turn_by(body, FUNCTION(part_matrix_ready), track);
    stack_small();
}

/* ---- where they stand ------------------------------------------------------------------------------------------------ */

/* Turns the three columns of a matrix by the rotation that the GTE has. */
static void turn_columns(const struct matrix *of, struct matrix *result) {
    for (int column = 0; column < 3; column++) {
        for (int row = 0; row < 3; row++) gte_set(GTE_IR1 + row, of->m[row][column]);
        gte_do(GTE_MVMVA(1, 0, 3, 3, 0));
        for (int row = 0; row < 3; row++) result->m[row][column] = gte_get(GTE_IR1 + row);
    }
}

/* The rotation of a times that of b. The result may lie where one of them does. */
static void multiply_rotations(const struct matrix *a, const struct matrix *b, struct matrix *result) {
    gte_load_rotation(GTE_RT11_12, a);
    turn_columns(b, result);
}

/* What led to `on` leads on from there: result = on * result. The GTE has the rotation of `on` already. */
static void lead_on(const struct matrix *on, struct matrix *result) {
    turn_columns(result, result);
    gte_load_translation(on);
    const struct short_vector place = {result->t[0], result->t[1], result->t[2], 0};
    struct point there = gte_transform(&place);
    result->t[0] = there.x;
    result->t[1] = there.y;
    result->t[2] = there.z;
}

static void lead_through(const struct matrix *on, struct matrix *result) {
    gte_load_rotation(GTE_RT11_12, on);
    lead_on(on, result);
}

static const struct short_vector *angles_of(const int16_t angles[3]) { return (const struct short_vector *)angles; }

void object_matrix(const struct object *object, const struct matrix *view, struct matrix *result) {
    RotMatrixYXZ_gte(angles_of(object->angles), result);
    result->t[0] = object->place.x;
    result->t[1] = object->place.y;
    result->t[2] = object->place.z;
    lead_through(view, result);
}

void object_matrix_smooth(const struct object *object, const struct matrix *view, struct matrix *result) {
    RotMatrixYXZ_gte(angles_of(object->angles), result);
    result->t[0] = object->drawn_place.x >> 12;
    result->t[1] = object->drawn_place.y >> 12;
    result->t[2] = object->drawn_place.z >> 12;
    lead_through(view, result);
}

void object_matrix_stretched(const struct object *object, const struct matrix *view, struct matrix *result) {
    const struct item_object *ring = (const struct item_object *)object;
    const struct matrix stretch = {.m = {{ring->stretch[0], 0, 0}, {0, ring->stretch[1], 0}, {0, 0, ring->stretch[2]}}};
    RotMatrixYXZ_gte(angles_of(object->angles), result);
    MulMatrix0(&stretch, result, result);
    result->t[0] = object->place.x;
    result->t[1] = object->place.y;
    result->t[2] = object->place.z;
    lead_through(view, result);
}

static void put_in_place(const struct part *part, struct matrix *result) {
    for (int i = 0; i < 3; i++) result->t[i] = part->place[i];
}

/* The library's functions for angles, in the others, use the GTE themselves. This needs nothing of it. */
void part_matrix_by_quaternion(const struct part *part, const struct matrix *on, struct matrix *result) {
    gte_load_rotation(GTE_RT11_12, on);
    quaternion_to_matrix(&part->turn, result);
    put_in_place(part, result);
    lead_on(on, result);
}

void part_matrix_zyx(const struct part *part, const struct matrix *on, struct matrix *result) {
    RotMatrixZYX_gte(angles_of(part->angles), result);
    put_in_place(part, result);
    lead_through(on, result);
}

void part_matrix_xyz(const struct part *part, const struct matrix *on, struct matrix *result) {
    RotMatrix_gte(angles_of(part->angles), result);
    put_in_place(part, result);
    lead_through(on, result);
}

void part_matrix_yxz(const struct part *part, const struct matrix *on, struct matrix *result) {
    RotMatrixYXZ_gte(angles_of(part->angles), result);
    put_in_place(part, result);
    lead_through(on, result);
}

void part_matrix_ready(const struct part *part, const struct matrix *on, struct matrix *result) {
    (void)on;
    *result = part->matrix;
    lead_through(&g_view, result);
}

/* Only its place depends on what it hangs on. */
static void place_on(const struct matrix *on, struct matrix *result) {
    struct vector *place = (struct vector *)result->t;
    ApplyMatrixLV(on, place, place);
    for (int i = 0; i < 3; i++) result->t[i] += on->t[i];
}

void part_matrix_steady(const struct part *part, const struct matrix *on, struct matrix *result) {
    RotMatrixYXZ_gte(angles_of(part->angles), result);
    put_in_place(part, result);
    multiply_rotations(&g_view, result, result);
    place_on(on, result);
}

void part_matrix_steady_tipped(const struct part *part, const struct matrix *on, struct matrix *result) {
    RotMatrixYXZ_gte(angles_of(part->angles), result);
    put_in_place(part, result);
    multiply_rotations(&g_view, result, result);
    multiply_rotations(result, &g_quarter_turn, result);
    place_on(on, result);
}

void quaternion_to_matrix(const struct quaternion *q, struct matrix *result) {
    enum { ONE = 4096 };
    /* Twice each product. All of them have 12 bits behind the point. */
    int32_t xx = (q->x * q->x) >> 11, yy = (q->y * q->y) >> 11, zz = (q->z * q->z) >> 11;
    int32_t xy = (q->x * q->y) >> 11, xz = (q->x * q->z) >> 11, yz = (q->y * q->z) >> 11;
    int32_t wx = (q->w * q->x) >> 11, wy = (q->w * q->y) >> 11, wz = (q->w * q->z) >> 11;
    result->m[0][0] = ONE - (yy + zz), result->m[0][1] = xy - wz, result->m[0][2] = xz + wy;
    result->m[1][0] = xy + wz, result->m[1][1] = ONE - (xx + zz), result->m[1][2] = yz - wx;
    result->m[2][0] = xz - wy, result->m[2][1] = yz + wx, result->m[2][2] = ONE - (xx + yy);
}
