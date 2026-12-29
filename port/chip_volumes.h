/* The sound chip as a whole: how loud it is, what comes from the disc, and the reverb.
 *
 * Both volumes can fade by themselves, a little in each tick. The game never lets them, it only sets the main volume to 0 while
 * the reverb changes, against the noise. (What the player sets are other volumes: those of playing_sequences.h.)
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKSF_CHIP_VOLUMES_H
#define MKSF_CHIP_VOLUMES_H

#include "sound_driver.h"

DATA(800b4340, int32_t g_chip_has_started)
DATA(800b4344, int32_t g_chip_volumes_may_fade)         /* 0 while a function here is at work: the interrupt keeps away then */
DATA(80122520, struct spu_reverb g_chip_reverb)         /* as it was set last by chip_set_reverb. level_reverb goes past it. */
DATA(80122538, uint32_t g_chip_memory_list[4])          /* for SpuInitMalloc */

/* 80097c94 */ void chip_start(void);                   /* once: both volumes as they stay, no reverb */
/* 80097e70 */ void chip_volumes_tick(void);            /* for each tick */

/* ---- volumes ----------------------------------------------------------------------------------------------------------------------- */

struct fading_volume {
    int32_t volume;                                     /* 0 to 16383 */
    int32_t ticks;                                      /* until it has faded, 0 if it does not */
    int32_t now, goal, step;                            /* with 16 bits behind the point */
};
enum { CHIP_VOLUME = 16383, DISC_VOLUME = 15615 };      /* what they are set to at the start */
DATA(800b434c, struct fading_volume g_main_volume)      /* of all that the chip plays */
DATA(800b4360, struct fading_volume g_disc_volume)      /* of what comes from the disc */

/* 800980e8 */ void main_volume_set(int32_t volume);
/* 80098138 */ int32_t main_volume(void);
/* 80097f64 */ void disc_volume_set(int32_t volume);
/* 80097fb4 */ int32_t disc_volume(void);
/* The chip alone is told by these. */
/* 80097d60 */ void main_volume_put(int16_t volume);
/* 80097da4 */ void disc_volume_put(int16_t volume);

/* Nobody calls the rest. `time` is in thousandths of a second. Without a timer of the driver's own nothing fades. */
/* 80098148 */ void main_volume_fade(int32_t time, int32_t volume);             /* only right for 120 ticks a second */  // time: 0 to 100000, volume: 0 to 16383
/* 80098200 */ void main_volume_stay(void);             /* ends the fading where it is */
/* 80098224 */ int32_t main_volume_fades(void);         /* 1 if there is more than one tick to go */
/* 80097fc4 */ void disc_volume_fade(int32_t time, int32_t volume);             // time: 0 to 100000, volume: 0 to 16383
/* 800980ac */ void disc_volume_stay(void);
/* 800980d0 */ int32_t disc_volume_fades(void);
/* 80097de8 */ void disc_sound_on(void);
/* 80097e30 */ void disc_sound_off(void);

/* ---- reverb ---------------------------------------------------------------------------------------------------------------------------- */

/* `mode` is one of the library's rooms, 0 for none. The main volume goes down to 0 and back up, step by step, without waiting. */
/* 80097b24 */ void chip_set_reverb(int32_t mode, int16_t left, int16_t right, int32_t delay, int32_t feedback);
/* 80097c4c */ void chip_set_reverb_depth(int16_t left, int16_t right);         /* nobody calls it */

#endif
