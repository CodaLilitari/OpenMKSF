/* OpenMKSF: clean-room native libmcrd boundary glue (Phase 4).
 *
 * Routes all 11 US SLUS_008.24 memory card library entries (called from 0x8006f128..0x8006f708)
 * directly to psyq-recomp's runtime/libmcrd.c over host card images (runtime/card.c),
 * eliminating BIOS card event polling (_bu_init, InitCard, StartCard, _card_info, OpenEvent,
 * TestEvent) and SIO0 card traffic.
 */
#include "runtime.h"

void mksf_mcrd_init(psx_cpu *c)        { psx_libmcrd_init(c, 0x8008E61Cu); }
void mksf_mcrd_end(psx_cpu *c)         { psx_libmcrd_end(c, 0x8008E648u); }
void mksf_mcrd_start(psx_cpu *c)       { psx_libmcrd_start(c, 0x8008E668u); }
void mksf_mcrd_stop(psx_cpu *c)        { psx_libmcrd_stop(c, 0x8008E6B8u); }
void mksf_mcrd_exist(psx_cpu *c)       { psx_libmcrd_exist(c, 0x8008E6F8u); }
void mksf_mcrd_accept(psx_cpu *c)      { psx_libmcrd_accept(c, 0x8008E934u); }
void mksf_mcrd_read_file(psx_cpu *c)   { psx_libmcrd_read_file(c, 0x8008F184u); }
void mksf_mcrd_write_file(psx_cpu *c)  { psx_libmcrd_write_file(c, 0x8008F3A4u); }
void mksf_mcrd_sync(psx_cpu *c)        { psx_libmcrd_sync(c, 0x8008F838u); }
void mksf_mcrd_create_file(psx_cpu *c) { psx_libmcrd_create_file(c, 0x8008F954u); }
void mksf_mcrd_format(psx_cpu *c)      { psx_libmcrd_format(c, 0x8008FD18u); }
