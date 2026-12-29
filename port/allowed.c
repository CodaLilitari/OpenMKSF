/* Where the C may leave something else than the original does, for the check that compares the two (psyq-recomp's
 * docs/port.md). Nothing in the game reads any of it for what it is.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "heap.h"
#include "library.h"
#include "process.h"

/* The stack that processes with a small one take for a while */
int port_is_stack(uint32_t address) { return address >= 0x801044F8u && address < 0x80104C98u; }

int port_may_differ(uint32_t address) {
    /* A process that sleeps keeps its place on its fiber, not in these. */
    uint32_t in_process = address - g_running;
    if (in_process >= offsetof(struct process, entry) && in_process < offsetof(struct process, began)) return 1;
    /* Where in the game's code a block was asked for */
    if (address - 0x80104E68u < sizeof g_blocks) return (address & 7) == (0x80104E68u + 4) % 8;
    if (address - 0x80106768u < sizeof g_kept_blocks) return (address & 7) == (0x80106768u + 4) % 8;
    /* Where InitGeom, and a function of the library's that it calls, keep their way back */
    if (address == 0x800AE760u || address == 0x8011C010u) return 1;
    /* Where DivideF4 keeps what it works on: g_quad_divider, behind the three numbers that it is given */
    if (address >= 0x801136D4u && address < 0x80113A00u) return 1;
    return address == 0x800B4C10u;                          /* g_small_stack */
}

int port_never_changes(uint32_t address) {
    /* The libraries' own: the tables of libgte (sines, arctangents, roots), and how libgpu is set up */
    if (address >= 0x800ADF50u && address < 0x800B3F60u) return 1;
    return address == 0x800B4C20u;                          /* g_big_stack */
}

/* What a command for the drive has with it: a place on the disc, a file and a channel, or a mode */
uint32_t port_looks_at(uint32_t function, unsigned argument, uint32_t first, uint32_t bytes) {
    int is_command = function == FUNCTION(CdControl) || function == FUNCTION(CdControlF) || function == FUNCTION(CdControlB);
    if (!is_command || argument != 1) return bytes;
    return first == 2 ? 3 : first == 13 ? 2 : first == 14 ? 1 : 0;
}
