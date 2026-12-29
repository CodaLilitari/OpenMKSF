/* Behaviors: what enemies make of what they see, and what they do next. This is the mind of all whom the computer plays.
 *
 * Every frame behavior_run calls one function for each of them. Which one depends on three things: who it is, what it is up to
 * (character.behavior, BEHAVIOR_...), and whether it is alert, which it is as soon as it has seen the player or been hit. The
 * functions for those who are not are called calm_... here, the others alert_... . Bosses and a few others have their own.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKSF_BEHAVIORS_H
#define MKSF_BEHAVIORS_H

#include "enemy_posts.h"
#include "game.h"

/* ---- which behavior ------------------------------------------------------------------------------------------------------- */

/* The functions, two for each behavior: calm, alert. Eleven sets of them serve all kinds of characters. */
DATA(800aaae8, ref g_behaviors[11][16])
DATA(800aada8, ref g_behaviors_of[46])                  /* the set for each WHO_...; 0 for Jax */
DATA(800b52d8, ref g_behavior_now)                      /* the function called last; nothing reads it */

/* 80055134 */ void behavior_run(struct character *character);
/* 8005630c */ void behavior_change(struct character *character, int32_t to);   // to: 0 to 7
/* 800564e8 */ void enemy_becomes_alert(struct character *character);
/* 800564f4 */ void enemy_becomes_calm(struct character *character);

/* ---- the alarm ---------------------------------------------------------------------------------------------------------------- */

/* What all of them know of the player: the blow that he is at, or was last, and where somebody has seen him */
struct known_of_player {
    union {
        SIZE(0x3C)
        FIELD(0x00, int32_t blow_began)                 /* g_frames at that time */
        FIELD(0x04, int32_t blow_over)                  /* 0: player_blow_over_process, which would set it, is never started */
        FIELD(0x08, int32_t blow)                       /* BLOW_..., as in character.blow */
        FIELD(0x0C, REF(struct character) target)       /* whom he strikes at, or stands in front of */
        FIELD(0x10, REF(struct object) target_object)
        FIELD(0x14, int32_t blow_landed)                /* it has hit somebody */
        FIELD(0x18, struct point blow_place)            /* always 0: it would be where he stood */
        FIELD(0x28, struct point seen_at)
        FIELD(0x38, int32_t alarm_frames)               /* so long that is still news */
    };
};
DATA(80114cb0, struct known_of_player g_known_of_player)

enum { SOUND_MAN_CALLS = 88 };
/* 800528c4 */ void alarm_tick(void);                   /* once a frame */
/* 800528e8 */ void alarm_raise(const struct character *by, const struct point *place, uint16_t frames);  /* if it is new, with a cry; but women are silent */
/* 80052998 */ void alarm_keep_up(const struct point *place, uint16_t frames);
/* 800529e4 */ uint16_t alarm_left(void);
/* 800529f4 */ int32_t alarm_is_near(const struct point *place);
/* 80052a40 */ void alarm_end(void);
/* 80052ab0 */ void goal_from_alarm(struct character *character);               /* it goes where the player was seen, if that is near */
/* 80052a5c */ void goal_set(struct character *character, const struct point *place);  /* the original does this in place and never calls it */

/* ---- calm -------------------------------------------------------------------------------------------------------------------------- */

/* The first one takes the next command of its script: patrols.h. All do something only for one who has orders. Most who see or hear
 * the player raise the alarm and become alert. The careless ones, the women in bikinis and Xian, raise it and go on with what they
 * do. */
/* 80054850 */ void calm_follows_orders(struct character *character);
/* 80054b78 */ void calm_walks(struct character *character);
/* 80054df0 */ void calm_walks_without_listening(struct character *character);
/* 80054d1c */ void calm_walks_carelessly(struct character *character);
/* 80054908 */ void calm_waits(struct character *character);
/* 80054a88 */ void calm_waits_carelessly(struct character *character);
/* 80054ee0 */ void calm_turns(struct character *character);
/* 80055058 */ void calm_turns_carelessly(struct character *character);

/* ---- alert ---------------------------------------------------------------------------------------------------------------------------- */

/* 80052b70 */ void alert_calms_down(struct character *character);
/* 80052bbc */ void alert_follows(struct character *character);                 /* straight on, or around one corner */
/* 8005339c */ void alert_returns(struct character *character);                 /* to enemy.goal, on a way found on the floor plan */
/* 80053048 */ void alert_searches(struct character *character);                /* on a way found on the floor plan */
/* 8005362c */ void alert_approaches(struct character *character);
/* 80053c70 */ void alert_fights(struct character *character);
/* 8005417c */ void alert_keeps_off(struct character *character);
/* 80054484 */ void alert_shoots(struct character *character);

/* A way out for one whom something stops: a step ahead, back or to a side */
struct way_out { int32_t side, way; };                  /* as in struct character */
DATA(800aaa18, struct way_out g_ways_out[4])            /* STEP_AHEAD and so on (floor_plans.h) */
DATA(800aaa38, int32_t g_way_out_chances[12])           /* rows of these, the more likely ones more often */

/* Both answer whether it was stopped, also if there is no room for a step. */
/* 80052e9c */ int32_t way_out_around_somebody(struct character *character, int32_t heading);
/* 80052f78 */ int32_t way_out_along_wall(struct character *character, int32_t heading);

/* 80052e64 */ int32_t player_is_higher_or_lower(const struct character *character);  /* by 129 or more: on another storey, or on some stairs */
/* 80056634 */ int32_t player_is_level_with(const struct character *character); /* exactly */
/* 80053600 */ int32_t player_is_lost(const struct character *character);       /* always 0: it measures and forgets the result */

/* What it can do in a fight: FLAG_... for character.flags. The first is to block, the others strike; most take one of the
 * first sixteen. */
DATA(800aaa68, uint32_t g_fight_choices[32])
/* 80053ac0 */ int32_t fight_choice_count(void);        /* 32 */
/* 80053ac8 */ int32_t blows_are_alike(int32_t last, int32_t now);              /* the same blow, perhaps with the other fist */

/* 8005649c */ void enemy_take_stance(struct character *character, int32_t frames);  /* raises its fists, if they are down */
/* 800562c4 */ void enemy_leave_stance(struct character *character);

/* Special moves (script_cues.h) of enemies who are shot at and have no gun. The first one is Quin's, and its motions are only loaded
 * where he is. */
enum { SPECIAL_RUNS_AND_SHOOTS = 8, SPECIAL_WAVES = 20, SPECIAL_REELS = 21 };
/* 80056510 */ void enemy_runs_and_shoots(struct character *character);         /* nothing calls it */

/* Of those with guns only the one shoots that is nearest to the player; of two as near as each other, the one who shot last. */
DATA(800b5368, REF(struct character) g_last_shooter)
enum { NO_GUNMAN_NEARER, GUNMAN_NEARER, GUNMAN_AS_NEAR };
/* 80056530 */ int32_t gunman_is_nearer(const struct character *than, int32_t distance);  /* one of the three */
/* 80056610 */ int32_t shooter_may_go_on(const struct character *character);    /* it was the last one, or there was none */
/* 800565ec */ void shooter_is_gone(const struct character *character);

/* ---- numbers to tune ----------------------------------------------------------------------------------------------------------------- */

/* Distances are in the world's units: eyes are 160 above the floor. Angles have 4096 to a turn. */
DATA(800b4800, uint16_t g_stance_frames)                /* 250: how long fists stay up */
DATA(800b4802, uint16_t g_stance_distance)              /* 160: fists come down when the player is farther away */
DATA(800b4806, uint16_t g_call_distance)                /* 4000: how far others hear one who is shot */
DATA(800b4808, uint16_t g_alarm_frames)                 /* 300: for the alarm of one who sees the player */
DATA(800b480a, uint16_t g_alarm_frames_of_hit)          /* 16 */
DATA(800b480c, uint16_t g_shoots_back_distance)         /* 256: shot from nearer than that, they fight with their fists */
DATA(800b480e, uint16_t g_kick_distance)                /* 128: from farther away than that a fight begins with a kick */
DATA(800b4816, uint16_t g_sight_angle)                  /* 900: how far to either side they see */
DATA(800b4818, uint16_t g_facing_angle)                 /* 300: so little does not count as turned away */
DATA(800b481a, uint16_t g_return_tries)                 /* 600 */
DATA(800b481c, uint16_t g_answer_distance)              /* 256: nearer than that they answer the player's blows */
DATA(800b4820, int32_t g_choice_when_player_lies)       /* 16 */
DATA(800b4824, int32_t g_answer_frames)                 /* 50: so long a blow of the player's asks for an answer */
DATA(800b4828, int32_t g_frames_since_blow)             /* since that blow, when somebody last asked; nothing reads it */
DATA(800b482c, int32_t g_block_frames)                  /* 24 */
DATA(800b4830, int32_t g_same_blow_block_frames)        /* 20: when the player strikes the same blow again and again */
DATA(800b4834, int32_t g_patience_with_blocks)          /* 150: frames that they respect a player who blocks */
DATA(800b4838, int32_t g_same_blows)                    /* 10: that many are too many */
DATA(800b483c, int32_t g_hearing_distance)              /* 512 */
DATA(800b4844, uint16_t g_alert_ends)                   /* 1: they do become calm again */
DATA(800b484a, uint16_t g_idle_when_lost)               /* 0 */
DATA(800b484e, uint16_t g_partway_when_lost)            /* 1: who finds no way goes as far as the search got */
DATA(800b4854, uint8_t g_player_is_invisible)           /* nobody notices him. Only cheat_invisible sets it, which nothing calls. */

#endif
