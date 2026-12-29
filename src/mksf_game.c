/* OpenMKSF: native code linked into the recompiled game.
 *
 * Registers the cooperative process-kernel reset and per-vblank Phase 4 hooks
 * (widescreen frustum sync in mksf_widescreen.c and direct mouse aiming in mksf_aim.c),
 * starts new games at the level --option level=NAME asks for (mksf_level.c), and lets bodies and blood
 * stay with --option bodies=stay and blood=stay (mksf_remains.c).
 */
#include "devices.h"
#include "port.h"

void mksf_process_kernel_reset(void);
void mksf_widescreen_reset(void);
void mksf_widescreen_on_frame(psx_cpu *c);
void mksf_aim_reset(void);
void mksf_aim_on_frame(psx_cpu *c);
int mksf_is_prototype(void);
void mksf_level_reset(void);
void mksf_level_on_frame(uint64_t frame);
void mksf_remains_reset(void);

static void mksf_on_frame(psx_cpu *c, uint64_t frame) {
    mksf_level_on_frame(frame);
    mksf_widescreen_on_frame(c);
    mksf_aim_on_frame(c);
}

void psx_game_init(psx_cpu *c) {
    port_cpu = c;
    mksf_process_kernel_reset();
    mksf_widescreen_reset();
    mksf_aim_reset();
    mksf_level_reset();
    mksf_remains_reset();
    psx_game_frame_hook = mksf_on_frame;
    /* The library's own ResetGraph writes down how large video memory is. The native one does not, and what is still recompiled
     * goes by it: without it, SetDrawArea leaves nothing to draw in. */
    psx_libgpu_direct_init_guest_env(mksf_is_prototype() ? 0x800954DCu : 0x800B3E90u);
}
