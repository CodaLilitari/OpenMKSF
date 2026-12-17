/* OpenMKSF: native code linked into the recompiled game.
 *
 * Registers the cooperative process-kernel reset and per-vblank Phase 4 hooks
 * (widescreen frustum sync in mksf_widescreen.c and direct mouse aiming in mksf_aim.c).
 */
#include "devices.h"

void mksf_process_kernel_reset(void);
void mksf_widescreen_reset(void);
void mksf_widescreen_on_frame(psx_cpu *c);
void mksf_aim_reset(void);
void mksf_aim_on_frame(psx_cpu *c);

static void mksf_on_frame(psx_cpu *c, uint64_t frame) {
    (void)frame;
    mksf_widescreen_on_frame(c);
    mksf_aim_on_frame(c);
}

void psx_game_init(psx_cpu *c) {
    (void)c;
    mksf_process_kernel_reset();
    mksf_widescreen_reset();
    mksf_aim_reset();
    psx_game_frame_hook = mksf_on_frame;
}
