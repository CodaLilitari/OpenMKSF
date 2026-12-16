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

void mksf_libcd_mix(psx_cpu *c) {
    /* The four words at 0x800ADDDC.. hold 1F801800h..03h in this game's library data,
     * in the helper's read order: index port, command port, then the two data ports. */
    static const psx_libcd_mix_layout layout = {
        0x800ADDDCu,    /* holds 1F801800h */
        0x800ADDE0u,    /* holds 1F801801h */
        0x800ADDE4u,    /* holds 1F801802h */
        0x800ADDE8u,    /* holds 1F801803h */
    };
    psx_libcd_mix(c, 0x80083304u, &layout);
}
