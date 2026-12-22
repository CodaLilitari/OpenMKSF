/* OpenMKSF: native code linked into the recompiled game.
 *
 * Registers the cooperative process-kernel reset and per-vblank Phase 4 hooks
 * (widescreen frustum sync in mksf_widescreen.c and direct mouse aiming in mksf_aim.c),
 * and starts new games at the level --option level=NAME asks for (mksf_level.c).
 */
#include "devices.h"

void mksf_process_kernel_reset(void);
void mksf_widescreen_reset(void);
void mksf_widescreen_on_frame(psx_cpu *c);
void mksf_aim_reset(void);
void mksf_aim_on_frame(psx_cpu *c);
void mksf_level_reset(void);
void mksf_level_on_frame(uint64_t frame);

static void mksf_on_frame(psx_cpu *c, uint64_t frame) {
    mksf_level_on_frame(frame);
    mksf_widescreen_on_frame(c);
    mksf_aim_on_frame(c);
}

void psx_game_init(psx_cpu *c) {
    (void)c;
    mksf_process_kernel_reset();
    mksf_widescreen_reset();
    mksf_aim_reset();
    mksf_level_reset();
    psx_game_frame_hook = mksf_on_frame;
}
