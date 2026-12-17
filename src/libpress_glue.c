/* OpenMKSF: clean-room direct libpress (MDEC) boundary glue (Phase 4).
 *
 * Routes the 8 hardware-touching libpress entries inside movilib.ovr for both
 * SLUS_008.24 (us) and the May 11, 1999 prototype (p1999) directly to psyq-recomp's
 * runtime/libpress.c, bypassing MDEC MMIO (1F801820..1F801827), DMA0 (MDEC in), and
 * DMA1 (MDEC out) so `--disable-device mdec` holds alongside `sio0`, `cdrom`, and `gpu`.
 */
#include "runtime.h"

/* ---- US retail (SLUS_008.24, movilib.ovr @ 0x80127674) ---------------------------------------- */
void mksf_press_dec_dct_reset(psx_cpu *c)    { psx_libpress_dec_dct_reset(c, 0x801276C4u); }
void mksf_press_dec_dct_set_iq(psx_cpu *c)   { psx_libpress_dec_dct_set_iq(c, 0x80127784u); }
void mksf_press_dec_dct_in(psx_cpu *c)       { psx_libpress_dec_dct_in(c, 0x80127828u); }
void mksf_press_dec_dct_out(psx_cpu *c)      { psx_libpress_dec_dct_out(c, 0x801278A4u); }
void mksf_press_dec_dct_in_sync(psx_cpu *c)  { psx_libpress_dec_dct_in_sync(c, 0x801278C4u); }
void mksf_press_dec_dct_out_sync(psx_cpu *c) { psx_libpress_dec_dct_out_sync(c, 0x80127900u); }
void mksf_press_dec_dct_in_cb(psx_cpu *c)    { psx_libpress_dec_dct_in_callback(c, 0x8012793Cu); }
void mksf_press_dec_dct_out_cb(psx_cpu *c)   { psx_libpress_dec_dct_out_callback(c, 0x80127960u); }

/* ---- May 11, 1999 prototype (p1999, movilib.ovr @ 0x801071A0) --------------------------------- */
void mksf_p1999_press_dec_dct_reset(psx_cpu *c)    { psx_libpress_dec_dct_reset(c, 0x801071F0u); }
void mksf_p1999_press_dec_dct_set_iq(psx_cpu *c)   { psx_libpress_dec_dct_set_iq(c, 0x801072B0u); }
void mksf_p1999_press_dec_dct_in(psx_cpu *c)       { psx_libpress_dec_dct_in(c, 0x80107354u); }
void mksf_p1999_press_dec_dct_out(psx_cpu *c)      { psx_libpress_dec_dct_out(c, 0x801073D0u); }
void mksf_p1999_press_dec_dct_in_sync(psx_cpu *c)  { psx_libpress_dec_dct_in_sync(c, 0x801073F0u); }
void mksf_p1999_press_dec_dct_out_sync(psx_cpu *c) { psx_libpress_dec_dct_out_sync(c, 0x8010742Cu); }
void mksf_p1999_press_dec_dct_in_cb(psx_cpu *c)    { psx_libpress_dec_dct_in_callback(c, 0x80107468u); }
void mksf_p1999_press_dec_dct_out_cb(psx_cpu *c)   { psx_libpress_dec_dct_out_callback(c, 0x8010748Cu); }
