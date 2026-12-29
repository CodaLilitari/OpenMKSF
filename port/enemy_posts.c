/* The posts of a level: when somebody comes to one, and the note that is made of him. What his orders would have a note do is
 * here as well.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "enemy_posts.h"

#include "animation_scripts.h"
#include "attacks_and_deaths.h"
#include "bearings.h"
#include "behaviors.h"
#include "enemy_lives.h"
#include "enemy_presence.h"
#include "floor_plans.h"
#include "level_geometry.h"
#include "lists.h"
#include "patrols.h"
#include "process.h"
#include "vector_math.h"

enum { STACK_WORDS = 124 };
enum { MOST_ENEMIES_THERE = 3 };

static const struct level *this_level(void) { return AT(const struct level, AT(const struct level_file, g_level)->level); }

/* ---- enemies --------------------------------------------------------------------------------------------------------- */

void enemy_clear(struct enemy *enemy) {
    if (enemy) *enemy = (struct enemy){.next = enemy->next, .previous = enemy->previous, .drops = DROPS_NOTHING};
}

void enemies_reset(void) {
    g_enemy_count = 0;
    g_enemy_unread = 6000;
    g_enemies = 0;
    g_enemy = 0;
    g_player_storey = 0;
    g_free_enemies = ADDRESS(g_enemy_notes);
    g_enemy_notes[0].next = g_enemy_notes[0].previous = 0;
    struct enemy *enemies = AT(struct enemy, g_enemy_memory);
    for (int i = 0; i < MOST_ENEMIES; i++) {
        enemy_clear(&enemies[i]);
        if (i > 0) list_insert(&enemies[i], AT(struct enemy, g_free_enemies));
    }
}

struct enemy *enemy_new(void) {
    struct enemy *enemy = AT(struct enemy, g_free_enemies);
    if (!enemy) return NULL;
    g_free_enemies = enemy->next;
    if (enemy->next) AT(struct enemy, enemy->next)->previous = 0;
    enemy_clear(enemy);
    return enemy;
}

/* The first of a list stays the first. */
static void add_to(REF(struct enemy) *list, struct enemy *enemy) {
    if (*list) {
        list_insert(enemy, AT(struct enemy, *list));
    } else {
        enemy->next = enemy->previous = 0;
        *list = ADDRESS(enemy);
    }
}

CHECK_WITH(enemy_free, "g_enemy=enemy")
void enemy_free(struct enemy *enemy) {
    if (g_enemy == ADDRESS(enemy)) g_enemy = enemy->next;
    if (g_enemies == ADDRESS(enemy)) {
        g_enemies = enemy->next;
        enemy->previous = 0;
    } else {
        list_remove(enemy);
    }
    add_to(&g_free_enemies, enemy);
}

void enemy_add(struct enemy *enemy) { add_to(&g_enemies, enemy); }

struct character *enemy_appear(struct enemy *enemy) {
    if (g_enemies_there >= g_most_enemies_there) return NULL;
    struct character *character = enemy_make_from_note(enemy);
    if (character) g_enemies_there++;
    return character;
}

/* ---- posts ----------------------------------------------------------------------------------------------------------- */

/* g_area is the same one by now. */
static void take_posts_of(int32_t area) {
    const struct enemy_posts *posts = AT(const struct enemy_posts, this_level()->posts);
    const struct enemy_area *areas = AT(const struct enemy_area, posts->areas);
    g_enemy_posts = ADDRESS(posts);
    g_area_posts = areas[area].posts;
    g_post_count = areas[area].post_count;
    g_enemies_seen_within = areas[g_area].seen_within;
    g_enemies_notice_within = areas[g_area].notices_within;
}

void enemy_posts_start(void) {
    if (!this_level()->posts) return;
    enemies_reset();
    process_start(ENEMY_POSTS_PROCESS, FUNCTION(enemy_posts_process), STACK_WORDS);
}

/* Asks a condition, or takes an action, for g_post, which is this number of the area's. `last` notes which it was. */
static uint32_t call_for_post(REF(ref) table, int32_t which, int32_t number, ref *last) {
    *last = table + which * sizeof(ref);
    return CALL(*AT(const ref, *last), g_post, number);
}

/* An action without success is tried again in the next frame. */
static void look_at_post(int32_t number) {
    const struct enemy_posts *posts = AT(const struct enemy_posts, g_enemy_posts);
    struct enemy_post *post = AT(struct enemy_post, g_post);
    if (post->wait) {
        post->wait--;
        return;
    }
    if (post->made < post->most && call_for_post(posts->conditions, post->condition, number, &g_post_condition)) {
        if (!call_for_post(posts->actions, post->action, number, &g_post_action)) return;
        post->made++;
    }
    post->wait = 1;
}

void enemy_posts_process(void) {
    enum { MOST_POSTS = 34 };
    g_enemies_there = 0;
    take_posts_of(g_area);
    process_start(ENEMIES_COME_OUT_PROCESS, FUNCTION(enemies_come_out_process), 500);
    if (g_post_count > MOST_POSTS) fault(3);
    for (;; process_sleep(1)) {
        g_post = g_area_posts;
        for (int16_t number = 0; number < g_post_count; number++) {
            look_at_post(number);
            g_post += sizeof(struct enemy_post);
        }
    }
}

/* Whoever is still alive counts as not made yet: he is at his post again when the player comes back. */
static void leave_area(void) {
    g_most_enemies_there = 0;
    for (ref at = g_enemies; at; at = AT(struct enemy, at)->next) {
        struct enemy *enemy = AT(struct enemy, at);
        if (enemy->health > 0) {
            struct enemy_post *post = &AT(struct enemy_post, g_area_posts)[enemy->post];
            g_post = ADDRESS(post);
            if (post->made) {
                post->made--;
                if (g_enemy_count) g_enemy_count--;
            }
            const struct character *character = AT(const struct character, enemy->character);
            if (character) character_put_away_itself(object_of(character), 0, 0);
        }
        enemy->order = 0;
    }
}

void enemy_posts_change_area(int32_t area) {
    if (g_area_posts) leave_area();
    take_posts_of(area);
    enemies_reset();
    alarm_end();
    process_start(ENEMIES_AGAIN_PROCESS, FUNCTION(enemies_again_process), STACK_WORDS);
}

void enemies_again_process(void) {
    while (g_enemies_there) process_sleep(1);
    process_sleep(60);
    g_most_enemies_there = MOST_ENEMIES_THERE;
    process_end();
}

/* ---- conditions ------------------------------------------------------------------------------------------------------ */

static int32_t player_distance(struct point from) {
    return distance_roughly(&object_of(the_player())->place, &from);
}

static struct point near_place(const struct enemy_post *post) {
    return (struct point){post->near_x * BLOCK, 0, post->near_z * BLOCK};
}

int32_t post_player_near(const struct enemy_post *post) { return player_distance(near_place(post)) < post->how * BLOCK; }

int32_t post_enemies_few(const struct enemy_post *post) {
    (void)post;
    return g_enemy_count < MOST_ENEMIES - 1;
}

int32_t post_level_marked(const struct enemy_post *post) { return (g_level_marks & post->how) && post_enemies_few(post); }

int32_t post_player_on_storey(const struct enemy_post *post) {
    return g_player_storey == post->how && post_enemies_few(post);
}

int32_t post_player_near_shut_door(const struct enemy_post *post) {
    if (player_distance(near_place(post)) >= 2 * BLOCK) return 0;
    const struct zone *door = &AT(const struct zone, g_level_zones)[post->how];
    return door_is_shut(&(struct point){door->x, door->y, door->z}) != 0;
}

/* ---- actions --------------------------------------------------------------------------------------------------------- */

struct enemy *post_fill(const struct enemy_post *post, int16_t number) {
    enum { HIGHEST = -50 * BLOCK };
    const struct enemy_order *order = &AT(const struct enemy_order, this_level()->orders)[post->order];
    const struct character_kind *kind = &g_character_kinds[post->who];
    struct enemy *enemy = enemy_new();
    if (!enemy) return NULL;
    enemy->place = (struct point){post->x * BLOCK, post->y * BLOCK, post->z * BLOCK};
    if (enemy->place.y < HIGHEST) fault(1110);
    enemy->goal = enemy->place;
    enemy->behavior = BEHAVIOR_ORDERS;
    enemy->storey = post->storey;
    enemy->character = 0;
    enemy->distance = player_distance(enemy->place);
    enemy->who = post->who;
    enemy->health = g_enemies_left[g_area] & (1u << number) ? kind->health : 0;     /* 0: Jax has killed him before */
    enemy->weapon = kind->weapon;
    enemy->drops = post->drops;
    enemy->order = order->script;
    enemy->count = 0;
    enemy->post = number;
    enemy->unread = 1;
    enemy_add(enemy);
    g_enemy_count++;
    return enemy;
}

int32_t post_enemy(const struct enemy_post *post, int16_t number) { return post_fill(post, number) != NULL; }

int32_t post_enemy_at_once(const struct enemy_post *post, int16_t number) {
    if (!post_fill(post, number)) return 0;
    enemies_must_look(0);
    enemies_must_fill();
    return 1;
}

/* ---- orders ---------------------------------------------------------------------------------------------------------- */

void enemy_order_go_on(struct enemy *enemy) {
    g_script = enemy->order;
    uint16_t command = script_half();
    int16_t argument = script_half();
    if (command < ORDER_COMMANDS) CALL(g_order_commands[command], ADDRESS(enemy), argument);
    else fault(16);
}

void order_die(struct enemy *enemy, int16_t unused) {
    (void)enemy;
    (void)unused;
}

void order_count_0(struct enemy *enemy, int16_t unused) {
    (void)unused;
    enemy->count = 0;
    enemy->order = g_script;
}

void order_stand(struct enemy *enemy, int16_t unused) {
    (void)unused;
    enemy->order = g_script;
}

void order_stand_twin(struct enemy *enemy, int16_t unused) { order_stand(enemy, unused); }

void order_count_random(struct enemy *enemy, int16_t below) {
    enemy->count = random_below(below);
    enemy->order = g_script;
}

/* 0 frames: as many as the count says */
void order_wait(struct enemy *enemy, int16_t frames) {
    if (frames > 0) enemy->count = frames;
    enemy->order = g_script;
    enemy->behavior = BEHAVIOR_WAITS;
}

/* In a frame he gets 8 further. */
static void walk_to_goal(struct enemy *enemy, uint8_t storey) {
    enemy->storey = storey;
    enemy->order = g_script;
    enemy->count = distance_roughly(&enemy->place, &enemy->goal) >> 3;
    enemy->behavior = BEHAVIOR_GOES;
}

void order_walk_to_cell(struct enemy *enemy, uint8_t storey) {
    struct plan_cell cell = {0};
    cell.row = script_half();
    cell.column = script_half();
    place_of_cell(&cell, &enemy->goal, storey);
    enemy->goal.y = enemy->place.y;
    walk_to_goal(enemy, storey);
}

void order_walk_to_xz(struct enemy *enemy, uint8_t storey) {
    enemy->goal.z = script_half();
    enemy->goal.x = script_half();
    enemy->goal.y = enemy->place.y;
    walk_to_goal(enemy, storey);
}

void order_walk_to(struct enemy *enemy, uint8_t storey) {
    enemy->goal.x = script_word();
    enemy->goal.y = script_word();
    enemy->goal.z = script_word();
    walk_to_goal(enemy, storey);
}

void order_count_cell(struct enemy *enemy, int16_t unused) {
    (void)unused;
    script_word();
    enemy->order = g_script;
}

void order_call(struct enemy *enemy, int16_t unused) {
    (void)unused;
    script_word();
    enemy->order = g_script;
}

static void jump_if(struct enemy *enemy, int holds) {
    ref to = script_word();
    enemy->order = holds ? to : g_script;
}

void order_jump(struct enemy *enemy, int16_t unused) {
    (void)unused;
    jump_if(enemy, 1);
}

void order_jump_plus(struct enemy *enemy, int16_t bytes) { enemy->order = script_word() + bytes; }

void order_jump_if(struct enemy *enemy, int16_t count) { jump_if(enemy, enemy->count == count); }
void order_jump_if_not(struct enemy *enemy, int16_t count) { jump_if(enemy, enemy->count != count); }
void order_jump_if_less(struct enemy *enemy, int16_t count) { jump_if(enemy, enemy->count < count); }
void order_jump_if_more(struct enemy *enemy, int16_t count) { jump_if(enemy, enemy->count > count); }
void order_jump_if_not_more(struct enemy *enemy, int16_t count) { jump_if(enemy, enemy->count <= count); }
void order_jump_if_not_less(struct enemy *enemy, int16_t count) { jump_if(enemy, enemy->count >= count); }

static void read_words(uint32_t *words, int count) {
    for (int i = 0; i < count; i++) words[i] = script_word();
}

CHECK_WITH(order_call_3, "g_script=&g_enemy_notes[29]", "g_enemy_notes[29].next=fire_start")
void order_call_3(struct enemy *enemy, int16_t argument) {
    ref function = script_word();
    uint32_t more[3];
    read_words(more, 3);
    enemy->order = g_script;
    CALL(function, ADDRESS(enemy), argument, more[0], more[1], more[2]);
}

CHECK_WITH(order_call_6, "g_script=&g_enemy_notes[29]", "g_enemy_notes[29].next=flame_throw_at")
void order_call_6(struct enemy *enemy, int16_t argument) {
    ref function = script_word();
    uint32_t more[6];
    read_words(more, 6);
    enemy->order = g_script;
    CALL(function, ADDRESS(enemy), argument, more[0], more[1], more[2], more[3], more[4], more[5]);
}

/* ---- events ---------------------------------------------------------------------------------------------------------- */

CHECK_WITH(level_event, "g_level->level->event_count=2", "g_level->level->events=&g_enemy_notes[24]",
           "g_level->level->events->event=event", "g_level->level->events->condition=post_enemies_few",
           "g_level->level->events->action=enemies_must_look")
/* Only the first thing that a level has for the event counts. */
void level_event(int32_t event, int32_t model) {
    const struct level *level = this_level();
    const struct level_event *it = AT(const struct level_event, level->events), *end = it + level->event_count;
    while (it < end && it->event != event) it++;
    if (it >= end) return;
    const uint32_t *w = it->for_condition;
    if (CALL(it->condition, -1, model, w[0], w[1], w[2], w[3], w[4], w[5], w[6], w[7]))
        CALL(it->action, it->for_action[0], it->for_action[1], it->for_action[2], it->for_action[3], it->for_action[4]);
}

void level_event_death(const struct character *character) { level_event(EVENT_DEATH, character->model); }
