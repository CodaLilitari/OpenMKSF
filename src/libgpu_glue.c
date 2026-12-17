/* OpenMKSF: this game's data for psyq-recomp's native libgpu entries (Phase 4).
 *
 * The attribute assemblers need no game data: the texture-page entry at 0x8008D29C
 * packs its four arguments into the texture-page bit layout, and the CLUT entry at
 * 0x8008D2DC packs a position into a CLUT identifier halfword.
 */
#include "runtime.h"

void mksf_libgpu_texture_page(psx_cpu *c) { psx_libgpu_texture_page(c, 0x8008D29Cu); }
void mksf_libgpu_clut_id(psx_cpu *c) { psx_libgpu_clut_id(c, 0x8008D2DCu); }

/* The image load at 0x8008A8B4 guards under the name at 0x80013C44 through the
 * guard at 0x8008A670, then dispatches through the queue table whose pointer
 * the word at 0x800B3E88 holds. */
static const psx_libgpu_queue_layout queue_layout = {
    0x8008A670u,    /* debug guard */
    0x80013C44u,    /* the guard's name string */
    0x800B3E88u,    /* word holding the queue-table pointer */
};

void mksf_libgpu_load_image(psx_cpu *c) { psx_libgpu_load_image(c, 0x8008A8B4u, &queue_layout); }
