/* The game's own memory.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKSF_HEAP_H
#define MKSF_HEAP_H

#include "game.h"

/* A block that somebody has. Its first word is its size; one that is free has the next free one after it. */
struct free_block {
    union {
        SIZE(8)
        FIELD(0x00, uint32_t bytes)
        FIELD(0x04, REF(struct free_block) next)
    };
};

/* What the game notes of every block it has given out */
struct block_note {
    union {
        SIZE(8)
        FIELD(0x00, ref block)
        FIELD(0x04, ref asked_from)                     /* where in the game's code; the port has nothing to say there */
    };
};

enum { MOST_BLOCKS = 800, MOST_KEPT_BLOCKS = 30 };
#define BLOCK_GUARD 0xA5A5A5A5u

DATA(80104e68, struct block_note g_blocks[800])
DATA(80106768, struct block_note g_kept_blocks[30])     /* those that a level keeps until it ends */
DATA(80011874, uint32_t g_heap_offset_1)
DATA(8001187c, uint32_t g_heap_offset_2)
DATA(800b4d04, uint32_t g_most_bytes)
DATA(800b4d08, int32_t g_allocations)
DATA(800b4d0c, uint32_t g_bytes)
DATA(800b4d10, int32_t g_heap_frees)                    /* set while a block is given back */
DATA(800b4d14, int32_t g_from_the_top)                  /* new blocks come from the end of a free one */
DATA(800b4d18, uint32_t g_most_blocks)
DATA(800b4d1c, uint32_t g_block_count)
DATA(800b4d20, struct free_block g_free_blocks)
DATA(800b4d2c, int32_t g_heap_allocates)                /* set while a block is looked for */
DATA(800b4d30, int32_t g_heap_was_full)
DATA(800b52d0, ref g_level_block)                       /* one more, freed with the level */

/* 80019ae0 */ void level_block_reset(void);
/* 80019af0 */ void heap_reset(void);
/* 80019b84 */ void kept_blocks_reset(void);
/* 80019bb0 */ void heap_free_all(void);
/* 80019cc8 */ void *heap_allocate_kept(int32_t bytes);         // bytes: 0 to 200000
/* 80019e2c */ void *heap_allocate(int32_t bytes);              // bytes: 0 to 200000
/* 80019d78 */ void *heap_allocate_quietly(int32_t bytes);      // bytes: 0 to 200000
/* 80019fdc */ void heap_free(void *block);
/* 8001a0c4 */ int32_t heap_block_whole(const uint32_t *block);
/* 8001a0e8 */ int32_t heap_free_count(void);
/* 8001a110 */ uint32_t heap_free_bytes(void);
/* 8001a13c */ int32_t heap_free_count_again(void);
/* 8001a164 */ uint32_t heap_largest_free(void);
/* 8001a1a4 */ void heap_start(struct free_block *at, uint32_t bytes);
/* 8001a1c4 */ void *heap_take(uint32_t bytes);
/* 8001a31c */ void heap_give(void *block);

GONE(80016748, "finds the address heap_allocate was called from")
GONE(80016760, "finds the address heap_allocate_kept was called from")

#endif
