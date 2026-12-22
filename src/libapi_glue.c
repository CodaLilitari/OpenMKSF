/* OpenMKSF: libapi's root counters, answered by psyq-recomp's runtime/libapi.c (Phase 4).
 *
 * The game runs its sound from root counter 2: SetRCnt with a target, StartRCnt, and an event on the
 * counter. With these the timers' registers are not touched, so they stay switched off
 * (--disable-device timers, with libetc_glue.c for irq). Neither build calls GetRCnt or ResetRCnt.
 */
#include "runtime.h"

/* ---- US retail (SLUS_008.24) ------------------------------------------------------------------ */
void mksf_libapi_set_rcnt(psx_cpu *c)   { psx_libapi_set_rcnt(c, 0x8008E05Cu); }
void mksf_libapi_start_rcnt(psx_cpu *c) { psx_libapi_start_rcnt(c, 0x8008E130u); }
void mksf_libapi_stop_rcnt(psx_cpu *c)  { psx_libapi_stop_rcnt(c, 0x8008E160u); }

/* ---- May 11, 1999 prototype (p1999) ----------------------------------------------------------- */
void mksf_p1999_libapi_set_rcnt(psx_cpu *c)   { psx_libapi_set_rcnt(c, 0x8007043Cu); }
void mksf_p1999_libapi_start_rcnt(psx_cpu *c) { psx_libapi_start_rcnt(c, 0x80070510u); }
void mksf_p1999_libapi_stop_rcnt(psx_cpu *c)  { psx_libapi_stop_rcnt(c, 0x80070540u); }
