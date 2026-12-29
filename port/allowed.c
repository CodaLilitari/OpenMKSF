/* Where the C may leave something else than the original does, for the check that compares the two (psyq-recomp's
 * docs/port.md). Nothing in the game reads any of it for what it is.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "animation_scripts.h"
#include "heap.h"
#include "library.h"
#include "process.h"

/* The stack that processes with a small one take for a while; and the scratchpad. That is where the original has its stack while it
 * draws, and where quad_split and leaf_set_unpack do their work. Nothing is ever kept there. */
int port_is_stack(uint32_t address) {
    return (address >= 0x801044F8u && address < 0x80104D30u) || (address & 0x1FFFFC00u) == 0x1F800000u;
}

int port_may_differ(uint32_t address) {
    /* A process that sleeps keeps its place on its fiber, not in these. */
    uint32_t in_process = address - g_running;
    if (in_process >= offsetof(struct process, entry) && in_process < offsetof(struct process, began)) return 1;
    /* Where in the game's code a block was asked for */
    if (address - 0x80104E68u < sizeof g_blocks) return (address & 7) == (0x80104E68u + 4) % 8;
    if (address - 0x80106768u < sizeof g_kept_blocks) return (address & 7) == (0x80106768u + 4) % 8;
    if (address == 0x800AE760u) return 1;                   /* where InitGeom, of the library, was called from */
    return address == 0x800B4C10u;                          /* g_small_stack */
}

#define IN(data) (address - ADDRESS(&(data)) < sizeof(data))

/* What is the same for as long as the game runs, so that no trial has another value there */
int port_never_changes(uint32_t address) {
    /* What the compiler put between the first function and the others: texts, numbers and the tables of switches */
    if (address >= 0x800104E0u && address < 0x80014144u) return 1;
    /* "sf.cdf". Each source file of the original that asks for the archive had the name for itself. */
    static const uint32_t names[] = {0x800B43E8u, 0x800B4410u, 0x800B445Cu, 0x800B446Cu, 0x800B4534u, 0x800B4638u, 0x800B4AC0u};
    for (unsigned i = 0; i < sizeof names / sizeof names[0]; i++)
        if (address - names[i] < 8) return 1;
    if (address - 0x800B3FE0u < 12) return 1;               /* constants of the library's sprintf; ours is that of C */
    if (IN(g_animation_commands) || IN(g_animation_states)) return 1;
    if (IN(g_motion_banks[9])) return 1;                    /* always 0: there are only nine files */
    return address == 0x800B4C20u;                          /* g_big_stack */
}

/* What a command for the drive has with it. For those that have nothing it is one byte and not none, since then the check would
 * compare the pointers themselves. */
uint32_t port_looks_at(uint32_t function, unsigned argument, uint32_t first, uint32_t bytes) {
    int is_command = function == FUNCTION(CdControl) || function == FUNCTION(CdControlF) || function == FUNCTION(CdControlB);
    if (!is_command || argument != 1) return bytes;
    switch (first) {
    case 2: case 3: case 6: case 21: case 22: case 27: return 3;                /* a place on the disc: to go there, play or read */
    case 13: return 2;                                                          /* a file and a channel */
    default: return 1;                                                          /* a mode, or nothing */
    }
}
