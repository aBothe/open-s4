/* game/animals/AnimalPool.cpp - the alloc of the animal objects, 0x4184C0 (AnimalPool.hpp). */
#include "s4.h"
#include "game/animals/AnimalPool.hpp"
#include "game/animals/CAnimalManager.hpp"
#include "util/BlockPool.hpp"

namespace game {
namespace animals {

/* 0x4184C0 (cdecl, one argument) */
void *AllocBlock(int size)
{
    util::BlockPool *pool = &CAnimalManager::Instance().pool;
    /* bug of the original kept: nothing checks the size against the block size here; the original throws */
    if (pool->freeHead == 0)
        pool->Refill();
    void *block = pool->freeHead;
    pool->freeHead = *(void **)block;
    if (pool->debug != 0) {
        void *local = block;
        return (void *)(intptr_t)pool->Mark(&local);
    }
    return block;
}

}
}

/* the hook entry */
void *CC_CDECL S4R_AllocAnimalBlock(int size) { return game::animals::AllocBlock(size); }
