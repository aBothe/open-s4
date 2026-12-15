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
    return CAnimalManager::Instance().pool.AllocBlock(size);
}

}
}

/* the hook entry */
void *CC_CDECL S4R_AllocAnimalBlock(int size) { return game::animals::AllocBlock(size); }
