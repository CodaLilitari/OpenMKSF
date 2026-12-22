/* OpenMKSF: libetc's callbacks and VSync, answered by psyq-recomp's runtime/libetc.c (Phase 4).
 *
 * These are the entry points the game and its remaining recompiled libraries call. The library's own
 * interrupt handler never runs, so the interrupt controller stays switched off (--disable-device irq),
 * and the vertical blank count is the runtime's own. Nothing here depends on the library's data.
 *
 * The prototype links the same libetc: each entry point's code matches retail's, addresses aside.
 * Neither build calls StopCallback, RestartCallback or GetIntrMask, so those stay as they are.
 * probes/libetc.txt compares these with the originals.
 */
#include "runtime.h"

/* ---- US retail (SLUS_008.24) ------------------------------------------------------------------ */
void mksf_libetc_vsync(psx_cpu *c)              { psx_libetc_vsync(c, 0x80081F8Cu); }
void mksf_libetc_reset_callback(psx_cpu *c)     { psx_libetc_reset_callback(c, 0x8008219Cu); }
void mksf_libetc_interrupt_callback(psx_cpu *c) { psx_libetc_interrupt_callback(c, 0x800821CCu); }
void mksf_libetc_dma_callback(psx_cpu *c)       { psx_libetc_dma_callback(c, 0x800821FCu); }
void mksf_libetc_vsync_callback(psx_cpu *c)     { psx_libetc_vsync_callback(c, 0x8008222Cu); }
void mksf_libetc_vsync_callbacks(psx_cpu *c)    { psx_libetc_vsync_callbacks(c, 0x80082260u); }
void mksf_libetc_check_callback(psx_cpu *c)     { psx_libetc_check_callback(c, 0x800822F0u); }
void mksf_libetc_set_intr_mask(psx_cpu *c)      { psx_libetc_set_intr_mask(c, 0x80082318u); }

/* ---- May 11, 1999 prototype (p1999) ----------------------------------------------------------- */
void mksf_p1999_libetc_vsync(psx_cpu *c)              { psx_libetc_vsync(c, 0x80063DECu); }
void mksf_p1999_libetc_reset_callback(psx_cpu *c)     { psx_libetc_reset_callback(c, 0x80063FFCu); }
void mksf_p1999_libetc_interrupt_callback(psx_cpu *c) { psx_libetc_interrupt_callback(c, 0x8006402Cu); }
void mksf_p1999_libetc_dma_callback(psx_cpu *c)       { psx_libetc_dma_callback(c, 0x8006405Cu); }
void mksf_p1999_libetc_vsync_callback(psx_cpu *c)     { psx_libetc_vsync_callback(c, 0x8006408Cu); }
void mksf_p1999_libetc_vsync_callbacks(psx_cpu *c)    { psx_libetc_vsync_callbacks(c, 0x800640C0u); }
void mksf_p1999_libetc_check_callback(psx_cpu *c)     { psx_libetc_check_callback(c, 0x80064150u); }
void mksf_p1999_libetc_set_intr_mask(psx_cpu *c)      { psx_libetc_set_intr_mask(c, 0x80064178u); }
