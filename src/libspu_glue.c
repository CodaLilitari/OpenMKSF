/* OpenMKSF: clean-room direct libspu boundary glue (Phase 4).
 *
 * Routes all 15 PSY-Q libspu entries in both SLUS_008.24 (us) and the May 11, 1999
 * prototype (p1999) directly to psyq-recomp's runtime/libspu.c over spu.c's host
 * synthesizer, bypassing SPU MMIO (1F801C00..1F801FFF), DMA4 (SPU), and SPU_DELAY
 * completely so `--disable-device spu` holds alongside `sio0`, `cdrom`, `gpu`, and `mdec`.
 * mksf_spu_init is the library's _SpuInit, which SpuInit calls with 0.
 */
#include "runtime.h"

/* ---- US retail (SLUS_008.24) ------------------------------------------------------------------ */
void mksf_spu_init(psx_cpu *c)                  { psx_libspu_init(c, 0x80080F0Cu, 0x8008219Cu); }
void mksf_spu_write(psx_cpu *c)                 { psx_libspu_write(c, 0x80081D7Cu); }
void mksf_spu_read(psx_cpu *c)                  { psx_libspu_read(c, 0x80080C74u); }
void mksf_spu_set_transfer_start_addr(psx_cpu *c) { psx_libspu_set_transfer_start_addr(c, 0x80081DDCu); }
void mksf_spu_is_transfer_completed(psx_cpu *c) { psx_libspu_is_transfer_completed(c, 0x80081E3Cu); }
void mksf_spu_set_reverb(psx_cpu *c)            { psx_libspu_set_reverb(c, 0x800802FCu); }
void mksf_spu_set_reverb_mode_param(psx_cpu *c) { psx_libspu_set_reverb_mode_param(c, 0x800811ACu); }
void mksf_spu_set_reverb_depth(psx_cpu *c)      { psx_libspu_set_reverb_depth(c, 0x80081B5Cu); }
void mksf_spu_clear_reverb_work_area(psx_cpu *c){ psx_libspu_clear_reverb_work_area(c, 0x80081BDCu); }
void mksf_spu_set_reverb_voice(psx_cpu *c)      { psx_libspu_set_reverb_voice(c, 0x80096CE4u); }
void mksf_spu_set_key(psx_cpu *c)               { psx_libspu_set_key(c, 0x80096FD4u); }
void mksf_spu_set_key_on_with_attr(psx_cpu *c)  { psx_libspu_set_key_on_with_attr(c, 0x80097194u); }
void mksf_spu_get_all_keys_status(psx_cpu *c)   { psx_libspu_get_all_keys_status(c, 0x80097298u); }
void mksf_spu_set_voice_attr(psx_cpu *c)        { psx_libspu_set_voice_attr(c, 0x80097324u); }
void mksf_spu_set_common_attr(psx_cpu *c)       { psx_libspu_set_common_attr(c, 0x800982ECu); }

/* ---- May 11, 1999 prototype (p1999) ----------------------------------------------------------- */
void mksf_p1999_spu_init(psx_cpu *c)                  { psx_libspu_init(c, 0x80062D6Cu, 0x80063FFCu); }
void mksf_p1999_spu_write(psx_cpu *c)                 { psx_libspu_write(c, 0x80063BDCu); }
void mksf_p1999_spu_read(psx_cpu *c)                  { psx_libspu_read(c, 0x80062AD4u); }
void mksf_p1999_spu_set_transfer_start_addr(psx_cpu *c) { psx_libspu_set_transfer_start_addr(c, 0x80063C3Cu); }
void mksf_p1999_spu_is_transfer_completed(psx_cpu *c) { psx_libspu_is_transfer_completed(c, 0x80063C9Cu); }
void mksf_p1999_spu_set_reverb(psx_cpu *c)            { psx_libspu_set_reverb(c, 0x8006215Cu); }
void mksf_p1999_spu_set_reverb_mode_param(psx_cpu *c) { psx_libspu_set_reverb_mode_param(c, 0x8006300Cu); }
void mksf_p1999_spu_set_reverb_depth(psx_cpu *c)      { psx_libspu_set_reverb_depth(c, 0x800639BCu); }
void mksf_p1999_spu_clear_reverb_work_area(psx_cpu *c){ psx_libspu_clear_reverb_work_area(c, 0x80063A3Cu); }
void mksf_p1999_spu_set_reverb_voice(psx_cpu *c)      { psx_libspu_set_reverb_voice(c, 0x80076AE4u); }
void mksf_p1999_spu_set_key(psx_cpu *c)               { psx_libspu_set_key(c, 0x80076DD4u); }
void mksf_p1999_spu_set_key_on_with_attr(psx_cpu *c)  { psx_libspu_set_key_on_with_attr(c, 0x80076F94u); }
void mksf_p1999_spu_get_all_keys_status(psx_cpu *c)   { psx_libspu_get_all_keys_status(c, 0x80077098u); }
void mksf_p1999_spu_set_voice_attr(psx_cpu *c)        { psx_libspu_set_voice_attr(c, 0x80077124u); }
void mksf_p1999_spu_set_common_attr(psx_cpu *c)       { psx_libspu_set_common_attr(c, 0x800780ECu); }
