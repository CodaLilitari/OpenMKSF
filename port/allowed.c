/* Where the C may leave something else than the original does, for the check that compares the two (psyq-recomp's
 * docs/port.md). Nothing in the game reads any of it for what it is.
 *
 * One line for each thing in the lists, so that several people can add to them at the same time.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "animation_scripts.h"
#include "heap.h"
#include "library.h"
#include "picture_buffers.h"
#include "process.h"

struct stretch { uint32_t address, bytes; };
#define ALL_OF(data) {ADDRESS_##data, sizeof data}

static int is_in(const struct stretch *list, unsigned count, uint32_t address) {
    for (unsigned i = 0; i < count; i++) if (address - list[i].address < list[i].bytes) return 1;
    return 0;
}
#define IS_IN(list, address) is_in(list, sizeof list / sizeof list[0], address)

/* ---- what may differ ----------------------------------------------------------------------------------------------------- */

static const struct stretch may_differ[] = {
    ALL_OF(g_small_stack),
};
/* The stack that processes with a small one take for a while; and the scratchpad. That is where the original has its stack while it
 * draws, and where quad_split and leaf_set_unpack do their work. Nothing is ever kept there. */
int port_is_stack(uint32_t address) {
    return (address >= 0x801044F8u && address < 0x80104D30u) || (address & 0x1FFFFC00u) == 0x1F800000u;
}

int port_may_differ(uint32_t address) {
    /* A process that sleeps keeps its place on its fiber, not in these. */
    uint32_t in_process = address - g_running;
    if (in_process >= offsetof(struct process, entry) && in_process < offsetof(struct process, began)) return 1;
    /* What a process has as its frame pointer when it begins is whatever lies in that register. */
    if (*(const uint32_t *)port_ram(address - offsetof(struct process, frame_pointer) + offsetof(struct process, guard)) == PROCESS_GUARD)
        return 1;
    /* Where in the game's code a block was asked for */
    if (address - ADDRESS_g_blocks < sizeof g_blocks) return (address - ADDRESS_g_blocks) & 4;
    if (address - ADDRESS_g_kept_blocks < sizeof g_kept_blocks) return (address - ADDRESS_g_kept_blocks) & 4;
    return IS_IN(may_differ, address);
    if (address - 0x80104E68u < sizeof g_blocks) return (address & 7) == (0x80104E68u + 4) % 8;
    if (address - 0x80106768u < sizeof g_kept_blocks) return (address & 7) == (0x80106768u + 4) % 8;
    if (address == 0x800AE760u) return 1;                   /* where InitGeom, of the library, was called from */
    return address == 0x800B4C10u;                          /* g_small_stack */
}

/* The stack that processes with a small one take for a while */
int port_is_stack(uint32_t address) { return address >= 0x801044F8u && address < 0x80104C98u; }
/* The stack that processes with a small one take for a while; and the scratchpad. That is where the original has its stack while it
 * draws, and where quad_split and leaf_set_unpack do their work. Nothing is ever kept there. */
int port_is_stack(uint32_t address) {
    return (address >= 0x801044F8u && address < 0x80104D30u) || (address & 0x1FFFFC00u) == 0x1F800000u;
}

/* ---- what is always the same --------------------------------------------------------------------------------------------- */

/* For as long as the game runs, so that no trial has another value there. */
static const struct stretch never_changes[] = {
    {0x800104E0u, 0x3C64},                                  /* what the compiler put between the first function and the others: */
                                                            /* texts, numbers and the tables of switches */
    {0x800B43E8u, 8},                                       /* "sf.cdf". Each source file of the original that asks for the */
    {0x800B4410u, 8},                                       /* archive had the name for itself. */
    {0x800B445Cu, 8},
    {0x800B446Cu, 8},
    {0x800B4534u, 8},
    {0x800B4638u, 8},
    {0x800B4AC0u, 8},
    {0x800B4630u, 8},                                       /* a backslash and ;1 for disc_path */
    ALL_OF(g_big_stack),
    ALL_OF(g_animation_commands),
    ALL_OF(g_animation_states),
    {ADDRESS_g_motion_banks + 4 * 9, 4},                    /* always 0: there are only nine files */
    ALL_OF(g_picture),                                      /* Packets go into the picture that is made, where it has room for */
    {ADDRESS_g_pictures, offsetof(struct picture, order_table)},                        /* them: never over something else. */
    {ADDRESS_g_pictures + sizeof(struct picture), offsetof(struct picture, order_table)},
};

int port_never_changes(uint32_t address) { return IS_IN(never_changes, address); }

/* ---- how much counts ----------------------------------------------------------------------------------------------------- */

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
