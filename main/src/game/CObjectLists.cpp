/**
 * @file CObjectLists.cpp
 * @brief CObjectLists
 * @details
 *   CObjectLists (CObjectLists.hpp): FirstObject (0x426020), and the object pool of the shared table (its block pool header at 0x6E4F80, the AnimalPool layout): the alloc 0x41EF40 (`AllocBlock`: the "Sizes mismatch." check, refill and debug mark through the animals' RefillPool and MarkBlock) and the free 0x41EFB0 (`FreeBlock`: the debug check 0x588910, kept original, then the head of the free list). Checked: build, checkrets (1154 hooks, 0 mismatches), Romans 1 seed trace identical with the six hooks left out (7 of 7 lines); the hit log shows the alloc 19 times in a Romans 1 run (the buildings).
 */

/* CObjectLists.cpp - CObjectLists (CObjectLists.hpp): FirstObject 0x426020, and the object pool's alloc 0x41EF40 and free 0x41EFB0.
   The pool is the block pool at 0x6E4F80 (the same code as the deco pool, CDecoObject_Pool.cpp, with another pool). */
#include "s4.h"
#include "game/CObjectLists.hpp"
#include "game/animals/AnimalPool.hpp"
using game::simulation::CObjectLists;

#define OBJECT_POOL ((game::animals::AnimalPool *)(uintptr_t)0x006E4F80)   /* the object pool (AnimalPool's layout) */

/* 0x588910 (thiscall, one argument: the address of the block pointer; ret 4): the debug check and unmark of a block being
   freed (not rebuilt; it may change the pointer, so the caller reads it back from its argument slot) */
#define OBJECT_POOL_UNMARK(pool, local) (((void (CC_THISCALL *)(void *, void **))0x00588910)((pool), (local)))

/* 0x426020 */
int CObjectLists::FirstObject(int player, int kind)
{
    return *(int *)((char *)this + 0x1C + 4 * (kind + 83 * player));
}

/* the exception of a size larger than the block: a const char * ("Sizes mismatch.", throw info 0x60C4C8, as the original) */
static void __attribute__((noinline)) ThrowObjectSizesMismatch()
{
    const char *message = (const char *)0x00626550;
    ((void (CC_STDCALL *)(void *, const void *))0x005B0280)(&message, (const void *)0x0060C4C8);
    for (;;) {
    } /* not reached: _CxxThrowException does not return */
}

/* 0x41EF40 (cdecl, one argument: the size; ret 0): see CObjectLists.hpp. The debug mark returns the pointer that
   MarkBlock gives back, as the original does. */
void *CObjectLists::AllocBlock(int size)
{
    game::animals::AnimalPool *pool = OBJECT_POOL;
    if (size != 0 && (uint32_t)pool->blockSize < (uint32_t)size)
        ThrowObjectSizesMismatch();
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

/* 0x41EFB0 (cdecl, one argument: the block; ret 0): see CObjectLists.hpp. The block goes to the head of the free list; the next
   pointer is the block's first dword. */
void CObjectLists::FreeBlock(void *block)
{
    void *local = block;
    if (OBJECT_POOL->debug != 0)
        OBJECT_POOL_UNMARK(OBJECT_POOL, &local);
    *(void **)local = OBJECT_POOL->freeHead;
    OBJECT_POOL->freeHead = local;
}

int CC_THISCALL S4R_CObjectLists_FirstObject(CObjectLists *self, int player, int kind) { return self->FirstObject(player, kind); }

void *CC_CDECL S4R_CObjectLists_AllocBlock(int size) { return CObjectLists::AllocBlock(size); }

void CC_CDECL S4R_CObjectLists_FreeBlock(void *block) { CObjectLists::FreeBlock(block); }
