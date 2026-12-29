/* The sound chip as a whole: how loud it is, what comes from the disc, and the reverb.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "chip_volumes.h"

#include "library.h"
#include "sound_driver.h"

enum {                                                  /* the parts of a struct spu_common that count */
    MAIN_VOLUME_COUNTS = 0x003, DISC_VOLUME_COUNTS = 0x0C0, DISC_REVERB_COUNTS = 0x100, DISC_MIX_COUNTS = 0x200
};

void chip_start(void) {
    if (g_chip_has_started) return;
    g_chip_volumes_may_fade = 0;
    main_volume_set(0);
    disc_volume_set(0);
    SpuInit();
    g_chip_has_started = 1;
    SpuInitMalloc(1, ADDRESS(g_chip_memory_list));
    SpuSetTransferMode(0);
    chip_set_reverb(0, 0, 0, 0, 0);
    const struct spu_common how = {
        .what = MAIN_VOLUME_COUNTS | DISC_VOLUME_COUNTS | DISC_REVERB_COUNTS | DISC_MIX_COUNTS,
        .volume_left = CHIP_VOLUME, .volume_right = CHIP_VOLUME,
        .cd_left = DISC_VOLUME, .cd_right = DISC_VOLUME,
        .cd_reverb = 0, .cd_mix = 1,
    };
    SpuSetCommonAttr(&how);
    main_volume_set(CHIP_VOLUME);
    disc_volume_set(DISC_VOLUME);
    g_chip_volumes_may_fade = 1;
}

/* ---- volumes --------------------------------------------------------------------------------------------------------- */

/* Without the interrupt in between */
static void tell_chip(const struct spu_common *how) {
    g_chip_volumes_may_fade = 0;
    SpuSetCommonAttr(how);
    g_chip_volumes_may_fade = 1;
}

void main_volume_put(int16_t volume) {
    tell_chip(&(struct spu_common){.what = MAIN_VOLUME_COUNTS, .volume_left = volume, .volume_right = volume});
}

void disc_volume_put(int16_t volume) {
    tell_chip(&(struct spu_common){.what = DISC_VOLUME_COUNTS, .cd_left = volume, .cd_right = volume});
}

void disc_sound_on(void) { tell_chip(&(struct spu_common){.what = DISC_MIX_COUNTS, .cd_mix = 1}); }
void disc_sound_off(void) { tell_chip(&(struct spu_common){.what = DISC_MIX_COUNTS, .cd_mix = 0}); }

static void volume_is(struct fading_volume *it, int32_t volume) {
    g_chip_volumes_may_fade = 0;
    it->volume = volume;
    it->now = volume << 16;
    it->ticks = 0;
}

void main_volume_set(int32_t volume) {
    volume_is(&g_main_volume, volume);
    main_volume_put(volume);
}

void disc_volume_set(int32_t volume) {
    volume_is(&g_disc_volume, volume);
    disc_volume_put(volume);
}

int32_t main_volume(void) { return g_main_volume.volume; }
int32_t disc_volume(void) { return g_disc_volume.volume; }

/* ---- fading ---------------------------------------------------------------------------------------------------------- */

/* A step towards the goal; 1 if there was one to make */
static int volume_step(struct fading_volume *it) {
    if (it->ticks <= 0) return 0;
    it->now = --it->ticks ? it->now + it->step : it->goal;
    it->volume = it->now >> 16;
    return 1;
}

void chip_volumes_tick(void) {
    if (!g_chip_volumes_may_fade) return;
    if (volume_step(&g_disc_volume)) disc_volume_put(g_disc_volume.volume);
    if (volume_step(&g_main_volume)) main_volume_put(g_main_volume.volume);
}

static void volume_fade(struct fading_volume *it, int32_t time, int32_t volume, int32_t ticks_a_second) {
    g_chip_volumes_may_fade = 0;
    it->ticks = 0;
    if (g_driver_timer_runs) {
        it->ticks = time * ticks_a_second / 1000 + 1;
        it->goal = volume << 16;
        it->step = (it->goal - it->now) / it->ticks;
    }
    g_chip_volumes_may_fade = 1;
}

CHECK_WITH(main_volume_fade, "g_driver_timer_runs=1")
CHECK_WITH(disc_volume_fade, "g_driver_timer_runs=1")
void main_volume_fade(int32_t time, int32_t volume) { volume_fade(&g_main_volume, time, volume, 120); }
void disc_volume_fade(int32_t time, int32_t volume) { volume_fade(&g_disc_volume, time, volume, driver_ticks()); }

static void volume_stay(struct fading_volume *it) {
    g_chip_volumes_may_fade = 0;
    it->ticks = 0;
    g_chip_volumes_may_fade = 1;
}

void main_volume_stay(void) { volume_stay(&g_main_volume); }
void disc_volume_stay(void) { volume_stay(&g_disc_volume); }

int32_t main_volume_fades(void) { return g_main_volume.ticks > 1; }
int32_t disc_volume_fades(void) { return g_disc_volume.ticks > 1; }

/* ---- reverb ---------------------------------------------------------------------------------------------------------- */

/* While the room changes nothing is heard. */
void chip_set_reverb(int32_t mode, int16_t left, int16_t right, int32_t delay, int32_t feedback) {
    enum { ALL_PARTS_COUNT = 31 };
    g_chip_volumes_may_fade = 0;
    int32_t volume = main_volume();
    for (int32_t i = volume; i >= 0; i--) main_volume_set(i);
    g_chip_reverb = (struct spu_reverb){ALL_PARTS_COUNT, mode, left, right, delay, feedback};
    SpuSetReverbModeParam(&g_chip_reverb);
    SpuSetReverbDepth(&g_chip_reverb);
    SpuSetReverb(mode != 0);
    for (int32_t i = 0; i <= volume; i++) main_volume_set(i);
    g_chip_volumes_may_fade = 1;
}

void chip_set_reverb_depth(int16_t left, int16_t right) {
    g_chip_volumes_may_fade = 0;
    g_chip_reverb.depth_left = left;
    g_chip_reverb.depth_right = right;
    SpuSetReverbDepth(&g_chip_reverb);
    g_chip_volumes_may_fade = 1;
}
