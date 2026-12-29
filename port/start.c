/* Before the game: its variables, its stack and the BIOS's memory. start.h says whose this is.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "start.h"

#include "game_loop.h"

void program_start(void) {
    /* Behind what is in the file come the variables that begin as 0, up to where the programs of the levels go, which begin with
     * one word more. The stack grows down from the end of the memory. What is left between them the BIOS can give away. */
    static const uint32_t variables = 0x800B4B78, programs = 0x80122600, end = 0x80200000, for_stack = 0x8000;
    memset(AT(void, variables), 0, programs - variables);
    port_cpu->r[29] = end;
    InitHeap(programs + 4, end - for_stack - programs);
    game_main();
}
