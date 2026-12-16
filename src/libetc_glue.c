/* OpenMKSF: this game's data for psyq-recomp's native libetc VSync (Phase 4, first slice).
 *
 * The guest VSync at 0x80081F8C keeps its state in the library data area. From its code:
 * the word at 0x800AC8F8 holds the GPUSTAT address (1F801814h) and the word at 0x800AC8FC
 * the timer 1 value address (1F801110h) - both read out of the executable image; the word
 * at 0x800ADA30 is the vblank counter its interrupt handler increments; 0x800AC904 and
 * 0x800AC900 are the counter and timer values the last waiting call left behind. The
 * handler and every other library function stay recompiled; only VSync itself is native.
 */
#include "runtime.h"

void mksf_libetc_vsync(psx_cpu *c) {
    static const psx_libetc_vsync_layout layout = {
        0x800ADA30u,    /* counter */
        0x800AC904u,    /* last_counter */
        0x800AC900u,    /* last_timer */
        0x800AC8F8u,    /* gpustat_ptr */
        0x800AC8FCu,    /* timer_ptr */
    };
    psx_libetc_vsync(c, 0x80081F8Cu, &layout);
}
