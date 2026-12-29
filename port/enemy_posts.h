/* Where the enemies of a level wait, and what is kept of each while he is out of sight.
 *
 * A level says for each of its areas where somebody is to be: these are the posts. A post is filled once its condition
 * holds. Most ask for nothing but room for one more, so they are filled as the level begins; some wait until something
 * in the level is done, and in two areas of the Warehouse until the player comes near. That makes a `struct enemy`, which
 * is only a note: where he is, how healthy, how far in his orders. Three enemies at most are really there, as characters,
 * chosen by who can be seen; when one of them gets out of sight the character goes, and the note stays, wounds and all.
 * enemy_presence.h is about that choice.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKSF_ENEMY_POSTS_H
#define MKSF_ENEMY_POSTS_H

#include "game.h"

enum { ENEMY_POSTS_PROCESS = 36, ENEMIES_AGAIN_PROCESS = 206 };
enum { MOST_ENEMIES = 30 };
enum { BLOCK = 256 };                                   /* what the places of posts are counted in */
enum { DROPS_NOTHING = 255 };

/* ---- what a level says ------------------------------------------------------------------------------------------------------------- */

struct enemy_post {
    uint8_t wait;                                       /* frames until it is looked at again */
    uint8_t made, most;                                 /* how many came from here, and how many there are to be: 1 */
    uint8_t condition;                                  /* which of `conditions` */
    int16_t near_x, near_z;                             /* what this and the next are for depends on the condition: where the player has to be, */
    uint8_t how;                                        /* and how near; or bits of g_level_marks, or a storey */
    uint8_t action;                                     /* which of `actions` */
    uint8_t storey;                                     /* the storey of the level he is in: 0, 1 or 2 */
    uint8_t who;                                        /* WHO_..., his number in g_character_kinds */
    int16_t x, y, z;
    uint8_t order;                                      /* which of the level's `orders` */
    uint8_t drops;                                      /* which of the level's things he leaves when he dies, 255 for nothing */
};
struct enemy_area {
    int16_t post_count;
    int16_t seen_within;                                /* enemies are there up to this distance, */
    uint16_t notices_within;                            /* and up to this one they notice the player */
    int16_t unread;                                     /* 0 */
    REF(struct enemy_post) posts;
};
struct enemy_posts { REF(struct enemy_area) areas; REF(ref) conditions, actions; }; /* the last two are tables of functions */
struct enemy_order { int32_t unread; ref script; };     /* 0 or 1, and what he does until he notices the player */

/* ---- an enemy -------------------------------------------------------------------------------------------------------------------------- */

struct enemy {
    REF(struct enemy) next, previous;
    struct point place;
    int32_t state;                                      /* ENEMY_READS and so on */
    struct point in_view;                               /* where the camera has him: to its right, below it and in front of it */
    int32_t seen;                                       /* ENEMY_UNSEEN and so on (enemy_presence.h) */
    struct point goal;
    int32_t storey;                                     /* which of the level's plans for walking he is on */
    REF(struct character) character;                    /* 0 while he is not there */
    int32_t distance;                                   /* to the player, roughly */
    ref order;                                          /* where in his script he is */
    int16_t count;                                      /* what the script counts with, or frames it waits */
    int16_t health;                                     /* 0: he is dead, or was before */
    uint8_t who;
    uint8_t drops;                                      /* as in his post */
    uint8_t post;                                       /* the number of that */
    uint8_t unread;                                     /* 1 */
    uint16_t weapon;
    uint16_t alarmed;                                   /* he was after the player when he got out of sight: he goes for him at once */
};
enum { ENEMY_READS, ENEMY_WALKS, ENEMY_WAITS };         /* enemy.state: the next of his orders; on the way to `goal`; for `count` frames */

DATA(8009e218, int16_t g_enemy_count)                   /* 29 at most */
DATA(8009e21c, int32_t g_enemy_unread)                  /* 6000 */
DATA(8009e220, REF(struct enemy) g_enemy_memory)        /* g_enemy_notes */
DATA(80112308, struct enemy g_enemy_notes[30])
DATA(800b4580, REF(struct enemy) g_enemies)             /* those of the area, there or not */
DATA(800b4584, REF(struct enemy) g_free_enemies)
DATA(800b4588, REF(struct enemy) g_enemy)               /* the one that whoever goes through the list has come to */
DATA(800b4804, uint16_t g_enemies_notice_within)        /* as the area has it */

DATA(800b4f80, int16_t g_post_count)                    /* of the area */
DATA(800b4f84, REF(struct enemy_post) g_post)           /* the one that is looked at */
DATA(800b4f88, REF(struct enemy_post) g_area_posts)     /* the area's first */
DATA(800b4f8c, REF(struct enemy_posts) g_enemy_posts)
DATA(800b4f78, ref g_post_condition)                    /* where in the tables the last ones used are; nobody reads it */
DATA(800b4f7c, ref g_post_action)
DATA(80119678, uint32_t g_enemies_left[4])              /* by area: a bit for each post whose enemy is not dead yet */

/* 80024750 */ void enemy_clear(struct enemy *enemy);
/* 800247bc */ void enemies_reset(void);
/* 80024848 */ struct enemy *enemy_new(void);
/* 80024898 */ void enemy_free(struct enemy *enemy);
/* 8002492c */ void enemy_add(struct enemy *enemy);
/* 80025048 */ struct character *enemy_appear(struct enemy *enemy);  /* makes the character, if there may be one more */

/* ---- posts ------------------------------------------------------------------------------------------------------------------------------- */

/* 80024968 */ void enemy_posts_start(void);
/* 80024b94 */ void enemy_posts_process(void);
/* 80024a0c */ void enemy_posts_change_area(int32_t area);  /* the Warehouse's lift goes to another storey */  // area: 0 to 3
/* 800249bc */ void enemies_again_process(void);  /* once all are gone, others may be there after a second */

DATA(8009e224, ref g_post_conditions[4])
DATA(8009e234, ref g_post_actions[2])
/* 80024ea8 */ int32_t post_player_near(const struct enemy_post *post);
/* 80024f00 */ int32_t post_enemies_few(const struct enemy_post *post);
/* 80024f10 */ int32_t post_level_marked(const struct enemy_post *post);
/* 80024f4c */ int32_t post_player_on_storey(const struct enemy_post *post);
/* 80024f80 */ int32_t post_player_near_shut_door(const struct enemy_post *post);  /* `how` is one of the level's zones. No post has it. */
/* 80025098 */ struct enemy *post_fill(const struct enemy_post *post, int16_t number);  // number: 0 to 31
/* 8002525c */ int32_t post_enemy(const struct enemy_post *post, int16_t number);  // number: 0 to 31
/* 80025280 */ int32_t post_enemy_at_once(const struct enemy_post *post, int16_t number);  /* he is there in the same picture. No post has it. */  // number: 0 to 31

/* ---- orders ------------------------------------------------------------------------------------------------------------------------------- */

/* What enemies who are not there would do to go on with their orders. The game never lets them: nobody calls enemy_order_go_on.
 * Those who are there follow the same scripts, with functions of their own (the table at 800ABE00). */
DATA(8009e23c, ref g_order_commands[20])
/* 80025868 */ void enemy_order_go_on(struct enemy *enemy);
/* 800252c8 */ void order_die(struct enemy *enemy, int16_t unused);  /* does nothing to him */
/* 800252d0 */ void order_count_0(struct enemy *enemy, int16_t unused);
/* 800252f4 */ void order_stand(struct enemy *enemy, int16_t unused);
/* 800252e4 */ void order_stand_twin(struct enemy *enemy, int16_t unused);  /* nobody calls it */
/* 80025304 */ void order_count_random(struct enemy *enemy, int16_t below);
/* 80025340 */ void order_wait(struct enemy *enemy, int16_t frames);
/* 80025368 */ void order_walk_to_cell(struct enemy *enemy, uint8_t storey);  /* two halfwords: its row and its column in the storey's grid */  // storey: 0 to 2
/* 80025414 */ void order_walk_to_xz(struct enemy *enemy, uint8_t storey);  /* two halfwords: z and x */  // storey: 0 to 2
/* 800256b8 */ void order_walk_to(struct enemy *enemy, uint8_t storey);  /* three words: x, y, z */  // storey: 0 to 2
/* 800254a8 */ void order_count_cell(struct enemy *enemy, int16_t unused);  /* does not look at the cell, skips the word */
/* 800254c8 */ void order_call(struct enemy *enemy, int16_t unused);  /* does not call it, skips the word */
/* 800254e8 */ void order_jump(struct enemy *enemy, int16_t unused);  /* a word: where to, for all jumps */
/* 8002550c */ void order_jump_plus(struct enemy *enemy, int16_t bytes);
/* 80025540 */ void order_jump_if(struct enemy *enemy, int16_t count);
/* 8002557c */ void order_jump_if_not(struct enemy *enemy, int16_t count);
/* 800255b8 */ void order_jump_if_less(struct enemy *enemy, int16_t count);
/* 800255f8 */ void order_jump_if_more(struct enemy *enemy, int16_t count);
/* 80025638 */ void order_jump_if_not_more(struct enemy *enemy, int16_t count);
/* 80025678 */ void order_jump_if_not_less(struct enemy *enemy, int16_t count);
/* 80025744 */ void order_call_3(struct enemy *enemy, int16_t argument);  /* words: the function and three arguments more */
/* 800257b8 */ void order_call_6(struct enemy *enemy, int16_t argument);  /* and six */

/* ---- events ------------------------------------------------------------------------------------------------------------------------------- */

/* A level could say what is to happen after something. None does: event_count is 0 everywhere. */
struct level_event {
    int32_t event;                                      /* EVENT_... */
    ref condition;                                      /* called with -1, the model of the character, and these eight: */
    uint32_t for_condition[8];
    ref action;                                         /* if that says yes, called with these five */
    uint32_t for_action[5];
};
enum { EVENT_DEATH = 1 };
/* 80024d74 */ void level_event(int32_t event, int32_t model);
/* 80024e84 */ void level_event_death(const struct character *character);

#endif
