/* OpenMKSF: clean-room direct libgpu boundary glue (Phase 4).
 *
 * Routes the 16 hardware-touching libgpu entries in both SLUS_008.24 (us) and the
 * May 11, 1999 prototype (p1999) directly to psyq-recomp's runtime/libgpu_direct.c,
 * bypassing GPU MMIO (1F801810..1F801817), DMA2 (GPU), and DMA6 (OTC) completely so
 * `--disable-device gpu` holds alongside `sio0` and `cdrom`.
 */
#include "runtime.h"

/* ---- US retail (SLUS_008.24) ------------------------------------------------------------------ */
void mksf_gpu_direct_reset_graph(psx_cpu *c)   { psx_libgpu_direct_reset_graph(c, 0x8008A28Cu, 0x8008219Cu); }
void mksf_gpu_direct_set_debug(psx_cpu *c)     { psx_libgpu_direct_set_debug(c, 0x8008A400u); }
void mksf_gpu_direct_draw_sync_cb(psx_cpu *c)  { psx_libgpu_direct_draw_sync_cb(c, 0x8008A510u); }
void mksf_gpu_direct_set_disp_mask(psx_cpu *c) { psx_libgpu_direct_set_disp_mask(c, 0x8008A570u); }
void mksf_gpu_direct_draw_sync(psx_cpu *c)     { psx_libgpu_direct_draw_sync(c, 0x8008A608u); }
void mksf_gpu_direct_clear_image(psx_cpu *c)   { psx_libgpu_direct_clear_image(c, 0x8008A78Cu); }
void mksf_gpu_direct_clear_image2(psx_cpu *c)  { psx_libgpu_direct_clear_image2(c, 0x8008A81Cu); }
void mksf_gpu_direct_load_image(psx_cpu *c)    { psx_libgpu_direct_load_image(c, 0x8008A8B4u); }
void mksf_gpu_direct_store_image(psx_cpu *c)   { psx_libgpu_direct_store_image(c, 0x8008A914u); }
void mksf_gpu_direct_move_image(psx_cpu *c)    { psx_libgpu_direct_move_image(c, 0x8008A974u); }
void mksf_gpu_direct_clear_otag_r(psx_cpu *c)  { psx_libgpu_direct_clear_otag_r(c, 0x8008AAF4u); }
void mksf_gpu_direct_draw_prim(psx_cpu *c)     { psx_libgpu_direct_draw_prim(c, 0x8008ABA0u); }
void mksf_gpu_direct_draw_otag(psx_cpu *c)     { psx_libgpu_direct_draw_otag(c, 0x8008ABFCu); }
void mksf_gpu_direct_put_draw_env(psx_cpu *c)  { psx_libgpu_direct_put_draw_env(c, 0x8008AC6Cu); }
void mksf_gpu_direct_put_disp_env(psx_cpu *c)  { psx_libgpu_direct_put_disp_env(c, 0x8008AE38u); }
void mksf_gpu_direct_get_disp_env(psx_cpu *c)  { psx_libgpu_direct_get_disp_env(c, 0x8008B330u); }

/* ---- May 11, 1999 prototype (p1999) ----------------------------------------------------------- */
void mksf_p1999_gpu_direct_reset_graph(psx_cpu *c)   { psx_libgpu_direct_reset_graph(c, 0x8006C67Cu, 0x80063FFCu); }
void mksf_p1999_gpu_direct_set_debug(psx_cpu *c)     { psx_libgpu_direct_set_debug(c, 0x8006C7F0u); }
void mksf_p1999_gpu_direct_draw_sync_cb(psx_cpu *c)  { psx_libgpu_direct_draw_sync_cb(c, 0x8006C900u); }
void mksf_p1999_gpu_direct_set_disp_mask(psx_cpu *c) { psx_libgpu_direct_set_disp_mask(c, 0x8006C960u); }
void mksf_p1999_gpu_direct_draw_sync(psx_cpu *c)     { psx_libgpu_direct_draw_sync(c, 0x8006C9F8u); }
void mksf_p1999_gpu_direct_clear_image(psx_cpu *c)   { psx_libgpu_direct_clear_image(c, 0x8006CB7Cu); }
void mksf_p1999_gpu_direct_clear_image2(psx_cpu *c)  { psx_libgpu_direct_clear_image2(c, 0x8006CC0Cu); }
void mksf_p1999_gpu_direct_load_image(psx_cpu *c)    { psx_libgpu_direct_load_image(c, 0x8006CCA4u); }
void mksf_p1999_gpu_direct_store_image(psx_cpu *c)   { psx_libgpu_direct_store_image(c, 0x8006CD04u); }
void mksf_p1999_gpu_direct_move_image(psx_cpu *c)    { psx_libgpu_direct_move_image(c, 0x8006CD64u); }
void mksf_p1999_gpu_direct_clear_otag_r(psx_cpu *c)  { psx_libgpu_direct_clear_otag_r(c, 0x8006CEE4u); }
void mksf_p1999_gpu_direct_draw_prim(psx_cpu *c)     { psx_libgpu_direct_draw_prim(c, 0x8006CF90u); }
void mksf_p1999_gpu_direct_draw_otag(psx_cpu *c)     { psx_libgpu_direct_draw_otag(c, 0x8006CFECu); }
void mksf_p1999_gpu_direct_put_draw_env(psx_cpu *c)  { psx_libgpu_direct_put_draw_env(c, 0x8006D05Cu); }
void mksf_p1999_gpu_direct_put_disp_env(psx_cpu *c)  { psx_libgpu_direct_put_disp_env(c, 0x8006D228u); }
void mksf_p1999_gpu_direct_get_disp_env(psx_cpu *c)  { psx_libgpu_direct_get_disp_env(c, 0x8006D720u); }
