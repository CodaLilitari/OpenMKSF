/* Which of the enemies are there, and when they come out.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "enemy_presence.h"

#include "attacks_and_deaths.h"
#include "bearings.h"
#include "enemy_posts.h"
#include "extras.h"
#include "floor_plans.h"
#include "gte_matrices.h"
#include "particles.h"
#include "process.h"
#include "vector_math.h"

static struct enemy *enemy_at(REF(struct enemy) enemy) { return AT(struct enemy, enemy); }
static const struct point *place_of(REF(struct character) character) {
    return &AT(struct object, AT(struct character, character)->object)->place;
}

/* Where the camera has a place */
static struct point in_view(const struct point *place) {
    const struct short_vector at = {place->x, place->y, place->z, 0};
    gte_load_matrix(&g_view);
    return gte_transform(&at);
}

/* ---- orders of those who are not there --------------------------------------------------------------------------------- */

void enemy_wait(struct enemy *enemy) {
    if (enemy->count > 0) enemy->count--;
    else enemy->behavior = BEHAVIOR_ORDERS;
}

void enemy_arrive(struct enemy *enemy) {
    enum { RADIUS = 512, FRAMES_MORE = 100 };
    const struct point goal = in_view(&enemy->goal);
    if (!sphere_out_of_view(&goal, RADIUS)) {
        enemy->count = FRAMES_MORE;
        return;
    }
    flash_put(&enemy->goal, PARTICLE_HIT);
    enemy->behavior = BEHAVIOR_ORDERS;
    enemy->place = enemy->goal;
}

int32_t enemy_is_at_goal(struct enemy *enemy) {
    if (distance_roughly(&enemy->place, &enemy->goal) >= g_enemy_at_goal_within) return 0;
    enemy->place = enemy->goal;
    return 1;
}

void enemy_go(struct enemy *enemy) {
    if (enemy->count) enemy->count--;
    else enemy_arrive(enemy);
}

void enemy_act(struct enemy *enemy) { (void)enemy; }

/* ---- who is seen ------------------------------------------------------------------------------------------------------- */

int32_t enemy_seen(struct enemy *enemy, int32_t radius) {
    enum { CLOSE_X = 4256, CLOSE_Y = 2080 };            /* for one who is beside the camera */
    const struct point *at = &enemy->in_view;
    const int32_t near = at->z - radius, far = at->z + radius;
    int32_t left = at->x - radius, right = at->x + radius, top = at->y - radius, bottom = at->y + radius;
    if (enemy->distance > g_enemies_seen_within || far <= 0 || near > g_enemies_seen_within) return ENEMY_UNSEEN;
    if (near <= 0) {
        const int32_t close_x = extra_half_width(CLOSE_X);
        const int is_near = left <= close_x && right >= -close_x && top <= CLOSE_Y && bottom >= -CLOSE_Y;
        return is_near ? ENEMY_AT_EDGE : ENEMY_UNSEEN;
    }

    const int is_far = near > g_enemies_in_view_within;
    const int32_t scale = 65536 / (is_far ? near : far), margin = is_far || !g_enemies_no_margin ? g_edge_margin : 0;
    left *= scale, right *= scale, top *= scale, bottom *= scale;
    if (left > extra_half_width(g_edge_right) + margin || right < -extra_half_width(-g_edge_left) - margin) return ENEMY_UNSEEN;
    if (top > g_edge_bottom + margin || bottom < g_edge_top - margin) return ENEMY_UNSEEN;
    if (is_far) return ENEMY_AT_EDGE;

    const int is_inside[] = {
        left > -extra_half_width(-g_edge_inner_left), right < extra_half_width(g_edge_inner_right),
        top > g_edge_inner_top, bottom < g_edge_inner_bottom
    };
    for (int i = 0; i < 4; i++) {
        if (!is_inside[i]) return ENEMY_AT_EDGE;
        if (g_enemies_no_margin && i < 3) enemy->seen = 20 + i;                 /* for those who made the game */
    }
    return ENEMY_IN_VIEW;
}

void enemy_note_seen(struct enemy *enemy) {
    const struct point *place = enemy->character ? place_of(enemy->character) : &enemy->place;
    enemy->distance = distance_roughly(place, place_of(g_player));
    enemy->in_view = in_view(place);
    int32_t seen = enemy_seen(enemy, g_enemy_radius);
    if (g_enemies_seen_simply || enemy->character) seen = seen == ENEMY_UNSEEN ? ENEMY_UNSEEN : ENEMY_AT_EDGE;
    else if (seen == ENEMY_AT_EDGE) g_enemy_at_edge = ADDRESS(enemy);
    enemy->seen = enemy->who >= WHO_FIRST_BOSS ? ENEMY_AT_EDGE : seen;
}

/* ---- coming and going -------------------------------------------------------------------------------------------------- */

/* Those who wait to be put away go now if Jax does not see them, or if they are dead. The others stay after all. */
static void put_waiting_away(void) {
    for (ref at = g_characters, next; at; at = next) {
        struct character *character = AT(struct character, at);
        next = character->next;
        if (!character->enemy || character->presence != PRESENCE_WAITS) continue;
        if (enemy_at(character->enemy)->seen == ENEMY_UNSEEN || character->health <= 0)
            character_put_away(AT(struct object, character->object), 0, 0);
        else character->presence = PRESENCE_ACTS;
    }
}

/* Whoever is out of Jax's sight or on another storey should wait, so that this one has room the next time. */
static void ask_for_room(const struct enemy *enemy) {
    for (ref at = g_characters; at; at = AT(struct character, at)->next) {
        struct character *character = AT(struct character, at);
        if (character->enemy == ADDRESS(enemy)) {
            if (character->presence == PRESENCE_WAITS) character->presence = PRESENCE_ACTS;
            return;
        }
        if (!character->enemy || character->health <= 0 || at == AT(struct character, g_player)->kombo_victim) continue;
        if (character->presence != PRESENCE_ACTS) continue;
        if (enemy_at(character->enemy)->seen == ENEMY_UNSEEN || AT(struct mind, character->mind)->storey != g_player_storey)
            character->presence = PRESENCE_SHOULD_WAIT;
    }
}

void enemy_come_out(struct enemy *enemy) {
    enum { HIGHEST = -12800 };
    put_waiting_away();
    if (!enemy || enemy->character) return;
    if (g_enemies_there >= g_most_enemies_there) {
        ask_for_room(enemy);
        return;
    }
    if (enemy->place.y < HIGHEST) fault(1110);
    enemy->character = ADDRESS(enemy_appear(enemy));
}

void enemies_come_out_process(void) {
    for (;;) {
        struct enemy *nearest = NULL;
        g_enemy = g_enemies;
        g_player_storey = storey_at(place_of(g_player)) & 0xFF;
        for (; g_enemy && !g_enemies_must_look; g_enemy = enemy_at(g_enemy)->next) {
            struct enemy *enemy = enemy_at(g_enemy);
            if (enemy->health <= 0) continue;
            if (!enemy->character) enemy_act(enemy);
            enemy_note_seen(enemy);
            if (enemy->character || enemy->seen != ENEMY_AT_EDGE || enemy->storey != g_player_storey) continue;
            if (!nearest || enemy->distance < nearest->distance) nearest = enemy;
        }
        enemy_come_out(nearest);
        process_sleep(1);
    }
}

void enemies_start_over(void) {
    const struct level *level = AT(struct level, AT(struct level_file, g_level)->level);
    const struct enemy_posts *posts = AT(struct enemy_posts, level->posts);
    if (!posts) return;
    enemies_reset();
    for (int32_t i = 0; i < level->areas; i++) {
        const struct enemy_area *area = AT(struct enemy_area, posts->areas) + i;
        struct enemy_post *post = AT(struct enemy_post, area->posts);
        for (int32_t left = area->post_count; left > 0; left--) post++->made = 0;
    }
}

/* ---- after a cut to another camera ------------------------------------------------------------------------------------- */

void enemies_must_look(int32_t keep_unseen) {
    g_enemies_must_look = 1;
    g_enemies_keep_unseen = keep_unseen;
}

void enemies_must_fill(void) { g_enemies_must_fill = 1; }

static void count_seen(void) {
    g_enemies_seen = 0;
    for (g_enemy = g_enemies; g_enemy; g_enemy = enemy_at(g_enemy)->next) {
        if (enemy_at(g_enemy)->health <= 0) continue;
        enemy_note_seen(enemy_at(g_enemy));
        if (enemy_at(g_enemy)->seen != ENEMY_UNSEEN) g_enemies_seen++;
    }
}

static void put_unseen_away(void) {
    for (ref at = g_characters, next; at; at = next) {
        const struct character *character = AT(struct character, at);
        const struct enemy *enemy = enemy_at(character->enemy);
        next = character->next;
        if (enemy && enemy->seen == ENEMY_UNSEEN && enemy->who < WHO_FIRST_BOSS)
            character_put_away(AT(struct object, character->object), 0, 0);
    }
}

/* The three nearest of those who are seen and are not there yet come out, the nearest one first. */
static void seen_come_out(void) {
    struct enemy *nearest[3] = {NULL};
    for (g_enemy = g_enemies; g_enemy; g_enemy = enemy_at(g_enemy)->next) {
        struct enemy *enemy = enemy_at(g_enemy);
        if (enemy->health <= 0 || enemy->character || enemy->seen == ENEMY_UNSEEN) continue;
        int place = 0;
        while (place < 3 && nearest[place] && nearest[place]->distance <= enemy->distance) place++;
        for (int i = 2; i > place; i--) nearest[i] = nearest[i - 1];
        if (place < 3) nearest[place] = enemy;
    }
    for (int i = 0; i < 3 && nearest[i]; i++) enemy_come_out(nearest[i]);
}

void enemies_look_again(void) {
    g_enemies_seen_simply = 1;
    count_seen();
    if (!g_enemies_keep_unseen || g_enemies_seen > g_most_enemies_there) put_unseen_away();
    seen_come_out();
    g_enemies_seen_simply = 0;
    g_enemies_must_look = 0;
    g_enemies_keep_unseen = 0;
    if (g_enemies_must_fill)
        for (g_enemy = g_enemies; g_enemy && g_enemies_there < g_most_enemies_there; g_enemy = enemy_at(g_enemy)->next)
            if (enemy_at(g_enemy)->health > 0 && !enemy_at(g_enemy)->character) enemy_come_out(enemy_at(g_enemy));
    g_enemies_must_fill = 0;
}
