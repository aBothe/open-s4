/* game/animals/AnimalPool.cpp - the alloc of the animal objects, 0x4184C0 (AnimalPool.hpp). */
#include "msvc6.h"
#include "game/animals/AnimalPool.hpp"
#include "game/animals/CAnimalManager.hpp"
#include "util/BlockPool.hpp"

namespace game {
namespace animals {

/* 0x4184C0 (cdecl, one argument) */
void *AllocBlock(int size)
{
    return CAnimalManager::Instance().pool.AllocBlock(size);
}

/* 0x418530 (cdecl, one argument: the block; ret 0) */
void FreeBlock(void *block)
{
    CAnimalManager::Instance().pool.FreeBlock(block);
}

}
}

/* the hook entries */
void *CC_CDECL S4R_AllocAnimalBlock(int size) { return game::animals::AllocBlock(size); }

void CC_CDECL S4R_FreeAnimalBlock(void *block)
{
    game::animals::FreeBlock(block);
    S4R_NO_TAIL_JUMP();
}
