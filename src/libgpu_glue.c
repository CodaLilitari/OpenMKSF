/* OpenMKSF: this game's data for psyq-recomp's native libgpu entries (Phase 4).
 *
 * The attribute assemblers need no game data: the texture-page entry at 0x8008D29C
 * packs its four arguments into the texture-page bit layout, and the CLUT entry at
 * 0x8008D2DC packs a position into a CLUT identifier halfword.
 */
#include "runtime.h"

void mksf_libgpu_texture_page(psx_cpu *c) { psx_libgpu_texture_page(c, 0x8008D29Cu); }
void mksf_libgpu_clut_id(psx_cpu *c) { psx_libgpu_clut_id(c, 0x8008D2DCu); }
