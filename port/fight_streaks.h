/* What one sees of a fight for a moment: the streak behind a fist or a foot, a burst of blood, the glint of a flying blade.
 *
 * Each has a process that makes an object, changes it frame by frame and frees it. All those objects are of the same size.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKSF_FIGHT_STREAKS_H
#define MKSF_FIGHT_STREAKS_H

#include "game.h"

enum { FIGHT_EFFECT_BYTES = 364, STREAK_PLACES = 5 };

/* These begin like every object. */
struct swing_streak {
    union {
        SIZE(0x16C)
        FIELD(0x58, uint8_t color[3])                   /* it gets darker towards its end */
        FIELD(0x64, struct short_vector outer[STREAK_PLACES])           /* where the first limb was, the last frame first; */
        FIELD(0xE4, struct short_vector inner[STREAK_PLACES])           /* and the other one. There is room for 16. */
    };
};

struct blood_burst {
    union {
        SIZE(0x16C)
        FIELD(0x58, uint8_t color[3])                   /* what it takes away from what is behind it */
        FIELD(0x64, struct short_vector place)
        FIELD(0x164, int32_t time)
        FIELD(0x168, int32_t size)
    };
};

struct blade_glint {
    union {
        SIZE(0x16C)
        FIELD(0x24, struct point place)
        FIELD(0x58, uint8_t color[3])
        FIELD(0x64, struct short_vector corners[4])
        FIELD(0xE6, int16_t angle)
        FIELD(0x164, int32_t time)                      /* nobody reads this and the next one */
        FIELD(0x168, int32_t length)
    };
};

/* The streak behind a blow, a band between two limbs. While the last blow of a kombo lasts, all of them are red. */
enum { STREAK_GRAY, STREAK_REDDISH, STREAK_BLUISH };
/* 80050908 */ void swing_streak_start(struct object *object, int32_t limb, int32_t other_limb, int32_t color, int32_t frames, int32_t unused);     /* limb: 0 to 29, other_limb: 0 to 29, frames: 0 to 100 */
/* 80050688 */ void swing_streak_process(struct object *object, uint32_t limbs, int32_t color, uint32_t frames);                                 /* frames: 0 to 100. The other limb is in the upper half of `limbs`; what is in that of `frames` nobody reads. */
void streak_show(struct object *object, uint32_t limbs, int32_t color, uint32_t frames, uint8_t red_in_kombo);     /* what that does, for the one in blows.h, too */
/* 8004fc78 */ void swing_streak_draw(struct swing_streak *streak);

/* A burst of blood at a limb, for 17 to 30 frames. It makes no use of what comes after the first limb. */
/* 80050960 */ void blood_burst_start(struct object *object, int32_t limb, int32_t other_limb, int32_t color, int32_t frames, int32_t unused);      /* limb: 0 to 29, other_limb: 0 to 29 */
/* 8004ffa0 */ void blood_burst_process(struct object *object, uint32_t limbs);           /* limbs: 0 to 29. Only the lower half counts, though callers fill both. */

/* A blade that flies leaves glints on its way: flat bars that lie as it lies and fade. */
/* 80050648 */ void blade_glint_start(REF(struct point) place, int32_t angle, int32_t length, int32_t frames);                                      /* frames: 1 to 100 */
/* 80050498 */ void blade_glint_process(const struct point *place, int32_t angle, int32_t length, int32_t frames);                               /* frames: 1 to 100 */
/* 8005013c */ void blade_glint_draw(struct blade_glint *glint);

/* Cues (script_cues.h). The number says for how many frames. */
/* 80050a58 */ void cue_streak_right_fist(struct object *object, int16_t frames, int32_t track);
/* 80050abc */ void cue_streak_left_fist(struct object *object, int16_t frames, int32_t track);
/* 80050b20 */ void cue_streak_right_foot(struct object *object, int16_t frames, int32_t track);
/* 80050b5c */ void cue_streak_left_foot(struct object *object, int16_t frames, int32_t track);
/* 800509b8 */ void cue_blood_right_fist(struct object *object, int16_t frames, int32_t track);       /* Jax's only. In no script, nor is the next. */
/* 80050a08 */ void cue_blood_left_fist(struct object *object, int16_t frames, int32_t track);

/* 8004fc70 */ void nothing_as_blow_begins(void);       /* It is empty. The original calls it when Jax strikes at somebody, the C does not. */

#endif
