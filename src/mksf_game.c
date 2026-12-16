/* OpenMKSF: native code linked into the recompiled game.
 *
 * Nothing is overridden yet. The first override will be Midway's process kernel
 * (0x800164C0 and 0x80016538, see config/slus_00824.json): it switches stacks and jumps into the
 * middle of functions, which one C function per guest function cannot follow, so each process
 * will get a host fiber instead.
 */
#include "runtime.h"

void psx_game_init(psx_cpu *c) { (void)c; }
