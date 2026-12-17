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

/* The mode swap at 0x80082318 (the entry every libgpu mode wrap runs
 * through) exchanges the halfword the word at 0x800AD9F8 points at. */
void mksf_libetc_swap_halfword(psx_cpu *c) {
    static const psx_libetc_swap_layout layout = {0x800AD9F8u};
    psx_libetc_swap_halfword(c, 0x80082318u, &layout);
}

/* The halfword getter at 0x800822F0 answers the halfword at
 * 0x800AC96A. */
void mksf_libetc_get_halfword(psx_cpu *c) {
    static const psx_libetc_halfword_layout layout = {0x800AC96Au};
    psx_libetc_get_halfword(c, 0x800822F0u, &layout);
}

/* The timer mark at 0x8008023C stores timer 2's value (1F801120h) at
 * 0x80119AC0 and its argument at 0x80119AC4. */
void mksf_libetc_store_timer_mark(psx_cpu *c) {
    static const psx_libetc_timer_mark_layout layout = {0x1F801120u, 0x80119AC0u};
    psx_libetc_store_timer_mark(c, 0x8008023Cu, &layout);
}

void mksf_libetc_check_state(psx_cpu *c) { psx_libetc_check_state(c, 0x8008020Cu); }

/* The control-bit setters at 0x80080E54 and 0x80080E7C work through
 * the pointer word at 0x800AC12C. */
void mksf_libetc_control_bits20(psx_cpu *c) {
    static const psx_libetc_control_layout layout = {0x800AC12Cu};
    psx_libetc_control_bits20(c, 0x80080E54u, &layout);
}
void mksf_libetc_control_bits22(psx_cpu *c) {
    static const psx_libetc_control_layout layout = {0x800AC12Cu};
    psx_libetc_control_bits22(c, 0x80080E7Cu, &layout);
}

/* The May 1999 build's VSync at 0x80063DEC, matched by its shape and by the
 * "VSync: timeout" its wait helper at 0x80063F64 prints: the counter lives at
 * 0x8008F07C; the last counter and last timer at 0x8008DF50 and 0x8008DF4C;
 * and the words at 0x8008DF44 and 0x8008DF48 hold the GPUSTAT and timer 1
 * addresses. Its handler stays guest code, as retail's does. */
void mksf_p1999_libetc_vsync(psx_cpu *c) {
    static const psx_libetc_vsync_layout layout = {
        0x8008F07Cu,    /* counter */
        0x8008DF50u,    /* last_counter */
        0x8008DF4Cu,    /* last_timer */
        0x8008DF44u,    /* gpustat_ptr */
        0x8008DF48u,    /* timer_ptr */
    };
    psx_libetc_vsync(c, 0x80063DECu, &layout);
}
