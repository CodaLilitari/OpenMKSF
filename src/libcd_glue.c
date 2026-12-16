/* OpenMKSF: this game's entries for psyq-recomp's native libcd conversions (Phase 4).
 *
 * The guest functions at 0x800834AC and 0x800833A8 are pure BCD position arithmetic
 * (named in config/slus_00824.json by their behaviour). They take their arguments the
 * usual way (a0 the bytes or the sector, a1 the output) and keep no state, so the
 * generic replacements in psyq-recomp's runtime/libcd.c answer them directly.
 */
#include "runtime.h"

void mksf_libcd_pos_to_int(psx_cpu *c) { psx_libcd_pos_to_int(c, 0x800834ACu); }
void mksf_libcd_int_to_pos(psx_cpu *c) { psx_libcd_int_to_pos(c, 0x800833A8u); }
