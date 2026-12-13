/**
 * @file AnimalPool.cpp
 * @brief AnimalPool (guess: the fixed block pool of the animal objects, the first member of the animal manager at 0x68CDB8)
 * @details
 *   the allocation 0x4184C0 (`AllocBlock`: the free head, the debug marks when the flag at +0x14 is set; returns the mark's pointer then), the refill 0x5888A0 (`RefillPool`: a chunk of perChunk blocks of blockSize, linked) and the debug mark 0x5888E0 (`MarkBlock`). The original's 'Sizes mismatch.' throw is not reproduced (the animal objects fit). Checked: 16 allocations in a Romans 1 start (temporary counter, removed); seed trace identical with and without the hooks.
 */

/*
 * AnimalPool.cpp - the block pool of the animal objects (AnimalPool.hpp): 0x4184C0, 0x5888A0 and 0x5888E0.
 */
#include "s4.h"
#include "util/GameHeap.hpp"
#include "game/animals/AnimalPool.hpp"
#include "game/animals/CAnimalManager.hpp"

namespace game {
namespace animals {

/* 0x4184C0 (cdecl, one argument) */
void *AllocBlock(int size)
{
    AnimalPool *pool = &CAnimalManager::Instance().pool;
    /* bug of the original kept: nothing checks the size against the block size here; the original throws */
    if (pool->freeHead == 0)
        RefillPool(pool);
    void *block = pool->freeHead;
    pool->freeHead = *(void **)block;
    if (pool->debug != 0) {
        void *local = block;
        return (void *)(intptr_t)MarkBlock(pool, &local);
    }
    return block;
}

/* 0x5888A0 (fastcall) */
void RefillPool(AnimalPool *pool)
{
    int count = pool->perChunk;
    int size = pool->blockSize;
    uint8_t *chunk = util::NewBytes<uint8_t>(size * count + 4);
    int left = count - 1;
    uint8_t *cur = chunk + 4;
    *(void **)chunk = pool->chunks;
    pool->chunks = chunk;
    pool->freeHead = cur;
    while (left > 0) {
        uint8_t *next = cur + size;
        left--;
        *(void **)cur = next;
        cur = next;
    }
    *(void **)cur = 0;
}

/* 0x5888E0 (thiscall, one argument) */
int MarkBlock(AnimalPool *pool, void **local)
{
    *(uint32_t *)*local = 0xBBBBBBBB;
    int at = (int)(intptr_t)*local;
    *local = (void *)(intptr_t)(at + 4);
    *(uint32_t *)(pool->pad04 + at + 4) = 0x55555555;
    return (int)(intptr_t)*local;
}

}
}

/* the hook entries */
void *CC_CDECL S4R_AllocAnimalBlock(int size) { return game::animals::AllocBlock(size); }
void CC_FASTCALL S4R_AnimalPool_Refill(game::animals::AnimalPool *self) { game::animals::RefillPool(self); }
int CC_THISCALL S4R_AnimalPool_Mark(game::animals::AnimalPool *self, void **local) { return game::animals::MarkBlock(self, local); }
