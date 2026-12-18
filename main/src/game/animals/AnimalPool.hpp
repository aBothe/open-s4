/* game/animals/AnimalPool.hpp - the alloc of the animal objects (0xAC bytes each) from the block pool of the animal
   manager (util/BlockPool.hpp). */
#ifndef S4R_ANIMALPOOL_HPP
#define S4R_ANIMALPOOL_HPP

#include "msvc6.h"

namespace game {
namespace animals {

/* 0x4184C0 (cdecl, one argument): a block for an animal object; util::BlockPool::AllocBlock on the animal pool (throws
   "Sizes mismatch." when the size is larger than the block size, as the original) */
void *AllocBlock(int size);

/* 0x418530 (cdecl, one argument: the block; ret 0): the block goes back to the animal pool (util::BlockPool::FreeBlock on the
   manager's pool, the same code as the pool's own free; its debug unmark goes through 0x588910) */
void FreeBlock(void *block);

}
}

/* the hook entries */
void *CC_CDECL S4R_AllocAnimalBlock(int size);
void CC_CDECL S4R_FreeAnimalBlock(void *block); /* 0x418530 */

#endif
