/* Where the C may leave something else than the original does, for the check that compares the two (psyq-recomp's
 * docs/port.md). Nothing in the game reads any of it for what it is.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "heap.h"
#include "process.h"

int port_is_stack(uint32_t address);
int port_may_differ(uint32_t address);
int port_never_changes(uint32_t address);

/* The stack that processes with a small one take for a while */
int port_is_stack(uint32_t address) { return address >= 0x801044F8u && address < 0x80104C98u; }

int port_may_differ(uint32_t address) {
    /* A process that sleeps keeps its place on its fiber, not in these. */
    uint32_t in_process = address - g_running;
    if (in_process >= offsetof(struct process, entry) && in_process < offsetof(struct process, began)) return 1;
    /* Where in the game's code a block was asked for */
    if (address - 0x80104E68u < sizeof g_blocks) return (address & 7) == (0x80104E68u + 4) % 8;
    if (address - 0x80106768u < sizeof g_kept_blocks) return (address & 7) == (0x80106768u + 4) % 8;
    return address == 0x800B4C10u;                          /* g_small_stack */
}

int port_never_changes(uint32_t address) { return address == 0x800B4C20u; }                 /* g_big_stack */
