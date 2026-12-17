/* OpenMKSF: native libpad entries over psyq-recomp's runtime/libpad.c (Phase 4).
 *
 * Replaces the game-called controller library boundary directly from host input
 * so the SIO0 controller-port hardware model can be switched off (--disable-device sio0).
 */
#include "runtime.h"

/* US retail (SLUS_008.24) */
void mksf_libpad_init_direct(psx_cpu *c)   { psx_libpad_init_direct(c, 0x8007F74Cu); }
void mksf_libpad_start_com(psx_cpu *c)     { psx_libpad_start_com(c, 0x8007D66Cu); }
void mksf_libpad_stop_com(psx_cpu *c)      { psx_libpad_stop_com(c, 0x8007D68Cu); }
void mksf_libpad_get_state(psx_cpu *c)     { psx_libpad_get_state(c, 0x8007D6F8u); }
void mksf_libpad_vblank_flag(psx_cpu *c)   { psx_libpad_vblank_flag(c, 0x8007D64Cu); }
void mksf_libpad_set_act(psx_cpu *c)       { psx_libpad_set_act(c, 0x8007DAACu); }
void mksf_libpad_set_act_align(psx_cpu *c) { psx_libpad_set_act_align(c, 0x8007DA2Cu); }

/* May 11, 1999 prototype (PSX.EXE) */
void mksf_p1999_libpad_init_direct(psx_cpu *c)   { psx_libpad_init_direct(c, 0x800615ACu); }
void mksf_p1999_libpad_start_com(psx_cpu *c)     { psx_libpad_start_com(c, 0x8005F4CCu); }
void mksf_p1999_libpad_stop_com(psx_cpu *c)      { psx_libpad_stop_com(c, 0x8005F4ECu); }
void mksf_p1999_libpad_get_state(psx_cpu *c)     { psx_libpad_get_state(c, 0x8005F558u); }
void mksf_p1999_libpad_vblank_flag(psx_cpu *c)   { psx_libpad_vblank_flag(c, 0x8005F4ACu); }
void mksf_p1999_libpad_set_act(psx_cpu *c)       { psx_libpad_set_act(c, 0x8005F90Cu); }
void mksf_p1999_libpad_set_act_align(psx_cpu *c) { psx_libpad_set_act_align(c, 0x8005F88Cu); }
void mksf_p1999_libpad_set_main_mode(psx_cpu *c) { psx_libpad_set_main_mode(c, 0x8005F8C4u); }
