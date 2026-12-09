/*
 * game/CDecoObject_Pool.cpp - the free of the deco pool (0x40DD40, cdecl, one argument: the block; ret 0). The pool at 0x682A38
 * has the layout of the block pool AnimalPool (block size +0, free head +0x10, debug flag +0x14; the same allocator, not a
 * deco class of its own). The debug check of a block being freed (0x588910, thiscall) is kept original: it throws
 * "Block tail / header has been overrun." when the marks are wrong.
 */
#include "s4.h"
#include "game/CDecoObject.hpp"
#include "game/animals/AnimalPool.hpp"

namespace game {

#define DECO_POOL ((animals::AnimalPool *)(uintptr_t)0x00682A38)   /* the deco pool (AnimalPool's layout) */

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

}

/* the hook entry (cdecl, one argument) */
void CC_CDECL S4R_DecoPool_Free(void *block) { game::DecoPoolFree(block); }
