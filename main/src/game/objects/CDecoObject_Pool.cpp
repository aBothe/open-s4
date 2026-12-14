/**
 * @file CDecoObject_Pool.cpp
 * @brief game (the deco pool at 0x682A38, the AnimalPool layout; no class of its own)
 * @details
 *   the deco pool's alloc 0x40DCD0 (`DecoPoolAlloc`: "Sizes mismatch." check, refill and debug mark through the animals' RefillPool and MarkBlock) and free 0x40DD40 (`DecoPoolFree`): the debug check 0x588910 (kept original, boundary) when the flag at +0x14 is set, then the block goes to the head of the free list.
 */

/*
 * game/objects/CDecoObject_Pool.cpp - the free of the deco pool (0x40DD40, cdecl, one argument: the block; ret 0). The pool at 0x682A38
 * has the layout of the block pool AnimalPool (block size +0, free head +0x10, debug flag +0x14; the same allocator, not a
 * deco class of its own). The debug check of a block being freed (0x588910, thiscall) is kept original: it throws
 * "Block tail / header has been overrun." when the marks are wrong. The alloc (0x40DCD0) uses the animals' RefillPool
 * and MarkBlock (AnimalPool.cpp, rebuilt).
 */
#include "s4.h"
#include "game/objects/CDecoObject.hpp"
#include "game/animals/AnimalPool.hpp"

namespace game::simulation {

#define DECO_POOL ((game::animals::AnimalPool *)(uintptr_t)0x00682A38)   /* the deco pool (AnimalPool's layout) */

/* 0x588910 (thiscall, one argument: the block pointer's address; ret 4): the debug check and unmark of a block being freed;
   it moves the pointer back to the block's header (not rebuilt) */
#define DECO_POOL_UNMARK(pool, local) (((void (CC_THISCALL *)(void *, void **))0x00588910)((pool), (local)))

/* 0x40DD40 (cdecl, one argument: the block; ret 0): the deco pool's free. With the debug flag the block is checked first
   (the check may change the pointer, so the original reads it back from its argument slot); the block goes to the head of
   the free list. */
void DecoPoolFree(void *block)
{
    void *local = block;
    if (DECO_POOL->debug != 0)
        DECO_POOL_UNMARK(DECO_POOL, &local);
    *(void **)local = DECO_POOL->freeHead;
    DECO_POOL->freeHead = local;
}

/* the exception of a size larger than the block: a const char * ("Sizes mismatch.", throw info 0x60C4C8, as the original) */
static void __attribute__((noinline)) ThrowSizesMismatch()
{
    const char *message = (const char *)0x00626550;
    ((void (CC_STDCALL *)(void *, const void *))0x005B0280)(&message, (const void *)0x0060C4C8);
    for (;;) {
    } /* not reached: _CxxThrowException does not return */
}

/* 0x40DCD0 (cdecl, one argument: the size; ret 0): a block of the deco pool. A nonzero size larger than the block size throws
   "Sizes mismatch."; an empty free list is refilled (the animals' RefillPool, 0x5888A0, the same pool code); the block is
   taken from the head; with the debug flag it is marked (the animals' MarkBlock, 0x5888E0) and the marked pointer is returned. */
void *DecoPoolAlloc(int size)
{
    game::animals::AnimalPool *pool = DECO_POOL;
    if (size != 0 && (uint32_t)pool->blockSize < (uint32_t)size)
        ThrowSizesMismatch();
    if (pool->freeHead == 0)
        game::animals::RefillPool(pool);
    void *block = pool->freeHead;
    pool->freeHead = *(void **)block;
    if (pool->debug != 0) {
        void *local = block;
        return (void *)(intptr_t)game::animals::MarkBlock(pool, &local);
    }
    return block;
}

}

/* the hook entries (cdecl, one argument) */
void CC_CDECL S4R_DecoPool_Free(void *block) { game::simulation::DecoPoolFree(block); }
void *CC_CDECL S4R_DecoPool_Alloc(int size) { return game::simulation::DecoPoolAlloc(size); }
