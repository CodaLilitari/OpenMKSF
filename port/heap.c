/* The game's own memory: all that is behind the program, up to its stack.
 *
 * Free blocks are on a list by address, and one that is given back joins its neighbours. A block that somebody has is
 *
 *     its size, all of this included, a multiple of eight
 *     the size of the rest                                <- what heap_take returns
 *     what was asked for                                  <- what heap_allocate returns
 *     the size of the rest once more, changed by BLOCK_GUARD
 *
 * and is noted in g_blocks. So the game notices if something was written past the end of a block.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "heap.h"

#include "library.h"
#include "lists.h"
#include "objects.h"
#include "process.h"

#define END_OF_HEAP 0x801FD000u

void level_block_reset(void) { g_level_block = 0; }

void heap_reset(void) {
    kept_blocks_reset();
    ref first = bios_malloc(4) + g_heap_offset_1 + g_heap_offset_2;
    heap_start(AT(struct free_block, first), END_OF_HEAP - first);
    g_most_bytes = 0;
    g_most_blocks = 0;
    g_bytes = 0;
    g_block_count = 0;
    g_allocations = 0;
    g_heap_was_full = 0;
    g_heap_frees = 0;
    g_heap_allocates = 0;
    memset(g_blocks, 0, sizeof g_blocks);
}

void kept_blocks_reset(void) { memset(g_kept_blocks, 0, sizeof g_kept_blocks); }

/* Gives everything back, but for the process that asks for it. */
void heap_free_all(void) {
    for (unsigned i = 0; i < MOST_KEPT_BLOCKS; i++) {
        struct block_note *kept = &g_kept_blocks[i];
        for (unsigned k = 0; kept->block && k < MOST_BLOCKS; k++) {
            if (g_blocks[k].block != kept->block) continue;
            heap_free(AT(void, kept->block));
            kept->block = kept->asked_from = 0;
        }
    }
    for (unsigned i = 0; i < MOST_BLOCKS; i++)
        if (g_blocks[i].block && !(g_processes_run && g_blocks[i].block == g_running)) heap_free(AT(void, g_blocks[i].block));
}

/* For what stays as long as the level: from the other end, so that the free blocks do not get cut to pieces. */
void *heap_allocate_kept(int32_t bytes) {
    g_from_the_top = 1;
    void *block = heap_allocate(bytes);
    g_from_the_top = 0;
    unsigned i = 0;
    while (i < MOST_KEPT_BLOCKS && g_kept_blocks[i].block) i++;
    if (i < MOST_KEPT_BLOCKS) g_kept_blocks[i] = (struct block_note){.block = ADDRESS(block)};
    return block;
}

/* The same as heap_take. If there is no room, the parts that nobody uses go first. */
static void *take_after_all(uint32_t bytes) {
    void *block = heap_take(bytes);
    if (block || !g_free_parts) return block;
    free_parts_free();
    return heap_take(bytes);
}

/* Nothing calls it. */
int32_t heap_has_room(int32_t bytes) {
    if (g_most_blocks >= MOST_BLOCKS) return 0;
    void *block = take_after_all(((bytes + 3) & ~3) + 8);
    if (!block) return 0;
    heap_give(block);
    return 1;
}

void *heap_allocate(int32_t bytes) {
    if (g_most_blocks >= MOST_BLOCKS) return NULL;
    uint32_t size = ((bytes + 3) & ~3) + 8;
    g_heap_allocates = 1;
    g_allocations++;
    uint32_t *block = take_after_all(size);
    if (!block) {
        g_heap_was_full = 1;
        g_heap_allocates = 0;
        fault(31);
        return NULL;
    }
    g_block_count++;
    if (g_block_count > g_most_blocks) {
        g_most_blocks = g_block_count;
        if (g_most_blocks >= MOST_BLOCKS) fault(30);
    }
    g_bytes += size;
    if (g_bytes > g_most_bytes) g_most_bytes = g_bytes;
    block[0] = size;
    block[size / 4 - 1] = size ^ BLOCK_GUARD;
    for (uint32_t i = 0; i < g_most_blocks; i++) {
        if (g_blocks[i].block) continue;
        g_blocks[i] = (struct block_note){.block = ADDRESS(block + 1)};
        break;
    }
    g_heap_allocates = 0;
    port_fresh(block + 1, size - 8);
    return block + 1;
}

void heap_free(void *block) {
    if (!block) return;
    g_heap_frees = 1;
    int known = 0;
    for (uint32_t i = 0; i < g_most_blocks && !known; i++) {
        if (g_blocks[i].block != ADDRESS(block)) continue;
        g_blocks[i] = (struct block_note){.block = 0};
        known = 1;
    }
    if (!known) fault(32);
    uint32_t *size = (uint32_t *)block - 1;
    if (!heap_block_whole(block)) fault(33);
    g_block_count--;
    g_bytes -= *size;
    heap_give(size);
    g_heap_frees = 0;
}

int32_t heap_block_whole(const uint32_t *block) {
    uint32_t size = block[-1];
    return (AT(uint32_t, ADDRESS(block) + size)[-2] ^ BLOCK_GUARD) == size;
}

/* How the free memory is: for whoever wants to know while the game is made. */
int32_t heap_free_count(void) {
    int32_t count = 0;
    for (ref at = g_free_blocks.next; at; at = AT(struct free_block, at)->next) count++;
    return count;
}

uint32_t heap_free_bytes(void) {
    uint32_t bytes = 0;
    for (ref at = g_free_blocks.next; at; at = AT(struct free_block, at)->next) bytes += AT(struct free_block, at)->bytes;
    return bytes;
}

int32_t heap_free_count_again(void) { return heap_free_count(); }

uint32_t heap_largest_free(void) {
    uint32_t most = 0;
    for (ref at = g_free_blocks.next; at; at = AT(struct free_block, at)->next)
        if (AT(struct free_block, at)->bytes > most) most = AT(struct free_block, at)->bytes;
    return most;
}

/* ---- free blocks ------------------------------------------------------------------------------------------------------ */

void heap_start(struct free_block *at, uint32_t bytes) {
    g_free_blocks.next = ADDRESS(at);
    g_free_blocks.bytes = 0;
    g_from_the_top = 0;
    at->next = 0;
    at->bytes = bytes & ~7u;
}

/* The first free block of just that size, or if `exact` is not set, of at least that; from the top the last one. `before`
 * is the one in front of it on the list. */
static struct free_block *find_free(uint32_t bytes, int exact, struct free_block **before) {
    struct free_block *found = NULL, *last = &g_free_blocks;
    while (last->next) {
        struct free_block *block = AT(struct free_block, last->next);
        if (exact ? block->bytes == bytes : block->bytes >= bytes) {
            found = block;
            *before = last;
            if (!g_from_the_top) break;
        }
        last = block;
    }
    return found;
}

void *heap_take(uint32_t bytes) {
    enum { NOT_WORTH_CUTTING = 72 };
    bytes = bytes + 4 < 8 ? 8 : (bytes + 11) & ~7u;
    struct free_block *before, *block = find_free(bytes, 1, &before);
    if (!block) block = find_free(bytes, 0, &before);
    if (!block) return NULL;
    uint32_t rest = block->bytes - bytes;
    if (rest < NOT_WORTH_CUTTING) {
        before->next = block->next;
    } else if (g_from_the_top) {
        block->bytes = rest;
        block = AT(struct free_block, ADDRESS(block) + rest);
        block->bytes = bytes;
    } else {
        struct free_block *left = AT(struct free_block, ADDRESS(block) + bytes);
        before->next = ADDRESS(left);
        left->next = block->next;
        left->bytes = rest;
        block->bytes = bytes;
    }
    return &block->next;
}

void heap_give(void *given) {
    struct free_block *block = (struct free_block *)((uint8_t *)given - 4), *before = &g_free_blocks;
    ref at = ADDRESS(block);
    while (before->next && (int32_t)before->next <= (int32_t)at) before = AT(struct free_block, before->next);
    block->next = before->next;
    before->next = at;
    if (block->next && at + block->bytes == block->next) {
        struct free_block *after = AT(struct free_block, block->next);
        block->bytes += after->bytes;
        block->next = after->next;
    }
    if (before != &g_free_blocks && ADDRESS(before) + before->bytes == at) {
        before->bytes += block->bytes;
        before->next = block->next;
    }
}
