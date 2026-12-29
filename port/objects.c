/* Objects: what is drawn, and the parts it is made of.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "objects.h"

#include "extras.h"
#include "heap.h"
#include "lists.h"
#include "picture_buffers.h"
#include "process.h"

/* ---- lists of objects -------------------------------------------------------------------------------------------- */

void object_add(struct object *object) { list_insert(object, &g_objects); }
void object_add_last(struct object *object) { list_append(object, &g_objects); }
void object_add_elsewhere(struct object *object) { list_insert(object, &g_other_objects); }

struct object *object_find(uint32_t id) {
    for (ref at = g_objects; at; at = AT(struct object, at)->next)
        if (AT(struct object, at)->id == id) return AT(struct object, at);
    return NULL;
}

/* Those that are animated are on a list of their own as well. */
void object_animate(struct object *object, struct object *after) {
    ref next = after->next_animated;
    object->previous_animated = ADDRESS(after);
    object->next_animated = next;
    if (next) AT(struct object, next)->previous_animated = ADDRESS(object);
    after->next_animated = ADDRESS(object);
}

void object_animate_last(struct object *object, struct object *list) {
    while (list->next_animated) list = AT(struct object, list->next_animated);
    object_animate(object, list);
}

void object_stop_animating(struct object *object) {
    ref next = object->next_animated, previous = object->previous_animated;
    object->next_animated = object->previous_animated = 0;
    if (next) AT(struct object, next)->previous_animated = previous;
    if (previous) AT(struct object, previous)->next_animated = next;
}

/* ---- making and freeing them ------------------------------------------------------------------------------------- */

struct object *object_from_pool(REF(struct object) *pool, int32_t bytes) {
    struct object *object = AT(struct object, *pool);
    if (!object) return heap_allocate(bytes);
    *pool = object->next;
    if (object->next) AT(struct object, object->next)->previous = 0;
    return object;
}

void object_to_pool(REF(struct object) *pool, struct object *object) {
    if (*pool) {
        list_insert(object, AT(struct object, *pool));
    } else {
        object->next = object->previous = 0;
        *pool = ADDRESS(object);
    }
}

void object_pools_free(void) {
    REF(struct object) *const pools[] = {&g_free_characters, &g_free_things};
    for (int i = 0; i < 2; i++)
        while (*pools[i]) {
            struct object *object = AT(struct object, *pools[i]);
            ref next = object->next;
            heap_free(object);
            *pools[i] = next;
        }
}

/* Two sizes are needed again and again. */
static REF(struct object) *pool_for(int32_t bytes) {
    return bytes == THING_BYTES ? &g_free_things : bytes == CHARACTER_BYTES ? &g_free_characters : NULL;
}

struct object *object_memory(int32_t bytes) {
    REF(struct object) *pool = pool_for(bytes);
    struct object *object = pool ? object_from_pool(pool, bytes) : heap_allocate(bytes);
    if (object) object->bytes = bytes;
    return object;
}

struct object *object_new(int32_t bytes) {
    if (g_object_count >= MOST_OBJECTS) return NULL;
    struct object *object = object_memory(bytes);
    if (!object) return NULL;
    object->draw = FUNCTION(draw_nothing);
    object->flags = 0;
    object->parts = 0;
    g_object_count++;
    if (g_object_count > g_most_objects) g_most_objects = g_object_count;
    object->previous_animated = object->next_animated = 0;
    object->previous = object->next = 0;
    return object;
}

void object_free(struct object *object) {
    object_free_parts(object);
    list_remove(object);
    object_stop_animating(object);
    REF(struct object) *pool = pool_for(object->bytes);
    if (pool) object_to_pool(pool, object);
    else heap_free(object);
    g_object_count--;
}

/* For a process with a small stack */
void object_free_as_process(struct object *object) {
    stack_big();
    object_free(object);
    stack_small();
}

/* Frees all objects with an id. */
int32_t objects_free(uint32_t id) {
    int32_t any = 0;
    for (ref at = g_objects, next; at; at = next) {
        next = AT(struct object, at)->next;
        if (AT(struct object, at)->id != id) continue;
        object_free(AT(struct object, at));
        any = 1;
    }
    return any;
}

void objects_free_as_process(uint32_t id) {
    stack_big();
    objects_free(id);
    stack_small();
}

void draw_nothing(struct object *object) { (void)object; }

/* Draws them all, or as many as there is room for. */
void objects_draw(void) {
    enum { MOST_BYTES = 117000 };
    extra_draws();
    for (ref at = g_objects, next; at; at = next) {
        struct object *object = AT(struct object, at);
        next = object->next;
        if (object->id & g_drawn_ids) CALL(object->draw, at);
        const struct picture *picture = AT(struct picture, g_picture);
        if (picture->next_packet > ADDRESS(picture->packets) + MOST_BYTES) return;
    }
}

/* ---- parts ------------------------------------------------------------------------------------------------------- */

/* Parts that are freed are kept. When there are none left, a few more are made at once. */
struct part *part_new(void) {
    enum { AT_FIRST = 100, LATER = 40 };
    if (g_part_count >= MOST_PARTS) return NULL;
    struct part *part = AT(struct part, g_free_parts);
    if (part) {
        list_remove(part);
        g_free_part_count--;
    } else {
        for (int i = 1; i < (g_part_count ? LATER : AT_FIRST); i++) {
            part = heap_allocate(sizeof *part);
            if (!part) continue;
            list_insert(part, &g_free_parts);
            g_free_part_count++;
        }
        part = heap_allocate(sizeof *part);
    }
    if (!part) return NULL;
    part->parts = 0;
    g_part_count++;
    if (g_part_count > g_most_parts) g_most_parts = g_part_count;
    return part;
}

void part_free(struct part *part) {
    part_take_off(part);
    part_free_parts(part);
    list_remove(part);
    list_insert(part, &g_free_parts);
    g_free_part_count++;
    g_part_count--;
}

void free_parts_free(void) {
    while (g_free_parts) {
        struct part *part = AT(struct part, g_free_parts);
        list_remove(part);
        heap_free(part);
    }
    g_free_part_count = 0;
}

void object_free_parts(struct object *object) {
    while (object->parts) part_free(AT(struct part, object->parts));
}

void part_free_parts(struct part *part) {
    while (part->parts) part_free(AT(struct part, part->parts));
}

/* Calls a function with a part and two more arguments, for all parts that hang on this one and then for itself. */
void part_visit(struct part *part, ref visit, uint32_t a, uint32_t b) {
    for (ref at = part->parts; at; at = AT(struct part, at)->next) part_visit(AT(struct part, at), visit, a, b);
    CALL(visit, ADDRESS(part), a, b);
}

void object_visit_parts(struct object *object, ref visit, uint32_t a, uint32_t b) {
    for (ref at = object->parts; at; at = AT(struct part, at)->next) part_visit(AT(struct part, at), visit, a, b);
}

void part_belongs_to(struct part *part, ref object) { part->object = object; }
void part_belongs_to_nobody(struct part *part) { part->object = 0; }

static void put_first(struct part *part, REF(struct part) *list) {
    if (*list) AT(struct part, *list)->previous = ADDRESS(part);
    part->next = *list;
    part->previous = 0;
    *list = ADDRESS(part);
}

static void put_last(struct part *part, REF(struct part) *list) {
    if (*list) {
        list_append(part, AT(struct part, *list));
    } else {
        part->previous = part->next = 0;
        *list = ADDRESS(part);
    }
}

/* A part of the object itself, before its others or after them */
void part_add(struct part *part, struct object *object) {
    put_first(part, &object->parts);
    part->parent = 0;
    part_visit(part, FUNCTION(part_belongs_to), ADDRESS(object), 0);
}

void part_add_last(struct part *part, struct object *object) {
    put_last(part, &object->parts);
    part->parent = 0;
    part_visit(part, FUNCTION(part_belongs_to), ADDRESS(object), 0);
}

/* A part that hangs on another one and goes where that goes */
void part_hang(struct part *part, struct part *on) {
    put_first(part, &on->parts);
    part->parent = ADDRESS(on);
    part_visit(part, FUNCTION(part_belongs_to), on->object, 0);
}

void part_hang_last(struct part *part, struct part *on) {
    put_last(part, &on->parts);
    part->parent = ADDRESS(on);
    part->object = on->object;
    part_visit(part, FUNCTION(part_belongs_to), on->object, 0);
}

void part_hang_as_process(struct part *part, struct part *on) {
    stack_big();
    part_hang(part, on);
    stack_small();
}

/* Takes a part off whatever it hangs on, with all that hangs on it. */
void part_take_off(struct part *part) {
    ref after = part->next;
    if (part->parent && AT(struct part, part->parent)->parts == ADDRESS(part)) AT(struct part, part->parent)->parts = after;
    if (part->object && AT(struct object, part->object)->parts == ADDRESS(part)) AT(struct object, part->object)->parts = after;
    list_remove(part);
    part_visit(part, FUNCTION(part_belongs_to_nobody), 0, 0);
}

void part_take_off_as_process(struct part *part) {
    stack_big();
    part_take_off(part);
    stack_small();
}
