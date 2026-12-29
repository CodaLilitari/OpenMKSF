/* OpenMKSF: native code linked into the recompiled game.
 *
 * Sets up the processes (process_kernel.c), aiming with the mouse (mksf_aim.c), the level that a new game
 * begins with (mksf_level.c), and what is added to the game's own C (added/).
 */
#include "devices.h"
#include "port.h"

void mksf_process_kernel_reset(void);
void mksf_aim_reset(void);
void mksf_aim_on_frame(psx_cpu *c);
int mksf_is_prototype(void);
void mksf_level_reset(void);
void mksf_level_on_frame(uint64_t frame);
void mksf_remains_reset(void);

/* Without the game's own C, as in the prototype, there is nothing for added/remains.c to add to. */
__attribute__((weak)) void mksf_remains_reset(void) {
    if (psx_game_option("bodies")) psx_game_option_reject("bodies");
    if (psx_game_option("blood")) psx_game_option_reject("blood");
}

static void mksf_on_frame(psx_cpu *c, uint64_t frame) {
    mksf_level_on_frame(frame);
    mksf_aim_on_frame(c);
}

void psx_game_init(psx_cpu *c) {
    port_cpu = c;
    mksf_process_kernel_reset();
    mksf_aim_reset();
    mksf_level_reset();
    mksf_remains_reset();
    psx_game_frame_hook = mksf_on_frame;
    /* The library's own ResetGraph writes down how large video memory is. The native one does not, and what is still recompiled
     * goes by it: without it, SetDrawArea leaves nothing to draw in. */
    psx_libgpu_direct_init_guest_env(mksf_is_prototype() ? 0x800954DCu : 0x800B3E90u);
    /* Retail walks and aims with a stick, but only once the player has pressed ANALOG, which no gamepad of today has. The
     * prototype asks for it itself. */
    if (!mksf_is_prototype()) psx_libpad_begin_analog(1);
}
