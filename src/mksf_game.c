/* OpenMKSF: native code linked into the recompiled game.
 *
 * One override so far: Midway's process kernel (0x800164C0 and 0x80016538,
 * named under "overrides" in config/slus_00824.json), in process_kernel.c.
 */
#include "runtime.h"

void mksf_process_kernel_reset(void);

void psx_game_init(psx_cpu *c) {
    (void)c;
    mksf_process_kernel_reset();
}
