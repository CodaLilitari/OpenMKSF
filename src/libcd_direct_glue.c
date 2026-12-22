/* OpenMKSF: clean-room direct-disc libcd boundary glue (Phase 4).
 *
 * Routes all 23 game-called libcd / STR streaming entry points in both SLUS_008.24
 * (us) and the May 11, 1999 prototype (p1999) straight to psyq-recomp's
 * runtime/libcd_direct.c, bypassing the emulated CD-ROM hardware registers
 * (1F801800..1F801803) and DMA3 (1F8010B0..1F8010BF) completely so
 * `--disable-device cdrom` holds across every run.
 */
#include "runtime.h"

/* ---- US retail (SLUS_008.24) ------------------------------------------------------------------ */
void mksf_cd_direct_init(psx_cpu *c)            { psx_libcd_direct_init(c, 0x80082C4Cu, 0x8008219Cu); }
void mksf_cd_direct_st_set_ring(psx_cpu *c)     { psx_libcd_direct_st_set_ring(c, 0x80082C1Cu); }
void mksf_cd_direct_sync(psx_cpu *c)            { psx_libcd_direct_sync(c, 0x80082EE0u); }
void mksf_cd_direct_ready(psx_cpu *c)           { psx_libcd_direct_ready(c, 0x80082F00u); }
void mksf_cd_direct_sync_callback(psx_cpu *c)   { psx_libcd_direct_sync_callback(c, 0x80082F20u); }
void mksf_cd_direct_data_callback(psx_cpu *c)   { psx_libcd_direct_data_callback(c, 0x80082F34u); }
void mksf_cd_direct_control(psx_cpu *c)         { psx_libcd_direct_control(c, 0x80082F48u); }
void mksf_cd_direct_control_f(psx_cpu *c)       { psx_libcd_direct_control_f(c, 0x80083084u); }
void mksf_cd_direct_control_b(psx_cpu *c)       { psx_libcd_direct_control_b(c, 0x800831B8u); }
void mksf_cd_direct_mix(psx_cpu *c)             { psx_libcd_direct_mix(c, 0x80083304u); }
void mksf_cd_direct_get_sector(psx_cpu *c)      { psx_libcd_direct_get_sector(c, 0x80083324u); }
void mksf_cd_direct_data_sync(psx_cpu *c)       { psx_libcd_direct_data_sync(c, 0x80083388u); }
void mksf_cd_direct_int_to_pos(psx_cpu *c)      { psx_libcd_direct_int_to_pos(c, 0x800833A8u); }
void mksf_cd_direct_pos_to_int(psx_cpu *c)      { psx_libcd_direct_pos_to_int(c, 0x800834ACu); }
void mksf_cd_direct_search_file(psx_cpu *c)     { psx_libcd_direct_search_file(c, 0x80084C8Cu); }
void mksf_cd_direct_read_sync(psx_cpu *c)       { psx_libcd_direct_read_sync(c, 0x80085CBCu); }
void mksf_cd_direct_stream_start(psx_cpu *c)    { psx_libcd_direct_stream_start(c, 0x80085DACu); }
void mksf_cd_direct_read_file(psx_cpu *c)       { psx_libcd_direct_read_file(c, 0x80085E5Cu); }
void mksf_cd_direct_stream_stop(psx_cpu *c)     { psx_libcd_direct_stream_stop(c, 0x8008610Cu); }
void mksf_cd_direct_st_set_stream(psx_cpu *c)   { psx_libcd_direct_st_set_stream(c, 0x8008627Cu); }
void mksf_cd_direct_st_free_ring(psx_cpu *c)    { psx_libcd_direct_st_free_ring(c, 0x8008630Cu); }
void mksf_cd_direct_st_get_next(psx_cpu *c)     { psx_libcd_direct_st_get_next(c, 0x800863FCu); }
void mksf_cd_direct_st_cd_interrupt(psx_cpu *c) { psx_libcd_direct_st_cd_interrupt(c, 0x800864DCu); }

/* ---- May 11, 1999 prototype (p1999) ----------------------------------------------------------- */
void mksf_p1999_cd_direct_init(psx_cpu *c)            { psx_libcd_direct_init(c, 0x80064AACu, 0x80063FFCu); }
void mksf_p1999_cd_direct_st_set_ring(psx_cpu *c)     { psx_libcd_direct_st_set_ring(c, 0x80064A7Cu); }
void mksf_p1999_cd_direct_sync(psx_cpu *c)            { psx_libcd_direct_sync(c, 0x80064D40u); }
void mksf_p1999_cd_direct_ready(psx_cpu *c)           { psx_libcd_direct_ready(c, 0x80064D60u); }
void mksf_p1999_cd_direct_sync_callback(psx_cpu *c)   { psx_libcd_direct_sync_callback(c, 0x80064D80u); }
void mksf_p1999_cd_direct_data_callback(psx_cpu *c)   { psx_libcd_direct_data_callback(c, 0x80064D94u); }
void mksf_p1999_cd_direct_control(psx_cpu *c)         { psx_libcd_direct_control(c, 0x80064DA8u); }
void mksf_p1999_cd_direct_control_f(psx_cpu *c)       { psx_libcd_direct_control_f(c, 0x80064EE4u); }
void mksf_p1999_cd_direct_control_b(psx_cpu *c)       { psx_libcd_direct_control_b(c, 0x80065018u); }
void mksf_p1999_cd_direct_mix(psx_cpu *c)             { psx_libcd_direct_mix(c, 0x80065164u); }
void mksf_p1999_cd_direct_get_sector(psx_cpu *c)      { psx_libcd_direct_get_sector(c, 0x80065184u); }
void mksf_p1999_cd_direct_data_sync(psx_cpu *c)       { psx_libcd_direct_data_sync(c, 0x800651E8u); }
void mksf_p1999_cd_direct_int_to_pos(psx_cpu *c)      { psx_libcd_direct_int_to_pos(c, 0x80065208u); }
void mksf_p1999_cd_direct_pos_to_int(psx_cpu *c)      { psx_libcd_direct_pos_to_int(c, 0x8006530Cu); }
void mksf_p1999_cd_direct_search_file(psx_cpu *c)     { psx_libcd_direct_search_file(c, 0x80066AECu); }
void mksf_p1999_cd_direct_read_sync(psx_cpu *c)       { psx_libcd_direct_read_sync(c, 0x80067B1Cu); }
void mksf_p1999_cd_direct_stream_start(psx_cpu *c)    { psx_libcd_direct_stream_start(c, 0x80067C0Cu); }
void mksf_p1999_cd_direct_read_file(psx_cpu *c)       { psx_libcd_direct_read_file(c, 0x80067CBCu); }
void mksf_p1999_cd_direct_stream_stop(psx_cpu *c)     { psx_libcd_direct_stream_stop(c, 0x80067F6Cu); }
void mksf_p1999_cd_direct_st_set_stream(psx_cpu *c)   { psx_libcd_direct_st_set_stream(c, 0x800680DCu); }
void mksf_p1999_cd_direct_st_free_ring(psx_cpu *c)    { psx_libcd_direct_st_free_ring(c, 0x8006816Cu); }
void mksf_p1999_cd_direct_st_get_next(psx_cpu *c)     { psx_libcd_direct_st_get_next(c, 0x8006825Cu); }
void mksf_p1999_cd_direct_st_cd_interrupt(psx_cpu *c) { psx_libcd_direct_st_cd_interrupt(c, 0x8006833Cu); }
