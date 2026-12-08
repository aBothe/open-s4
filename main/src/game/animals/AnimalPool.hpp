/* game/animals/AnimalPool.hpp - the fixed block pool of the animal objects (0xAC bytes each). It is the first member
   of the animal manager (the global at 0x68CDB8); no RTTI, a guess from the code. See s4.h. */
#ifndef S4R_ANIMALPOOL_HPP
#define S4R_ANIMALPOOL_HPP

#include "msvc6.h"

namespace game {
namespace animals {

struct AnimalPool {
    int      blockSize;   /* +0x00: the size of a block (an allocation may not be larger) */
    int      pad04;       /* +0x04: read by the debug marks */
    int      perChunk;    /* +0x08: the blocks of a new chunk */
    void    *chunks;      /* +0x0C: the chunks (each starts with the link to the one before) */
    void    *freeHead;    /* +0x10: the free blocks (each starts with the link to the next) */
    uint8_t  debug;       /* +0x14: nonzero: the blocks are marked when they are taken */
    uint8_t  pad15[0x60 - 0x15];
};

static_assert(sizeof(AnimalPool) == 0x60, "pool size");
static_assert(offsetof(AnimalPool, freeHead) == 0x10, "freeHead");

/* 0x4184C0 (cdecl, one argument): a block for an animal object; the original throws "Sizes mismatch." when the
   size is larger than the block size (not reproduced: the animal objects fit) */
void *AllocBlock(int size);

/* 0x5888A0 (fastcall): a new chunk of perChunk blocks, linked into the free list */
void RefillPool(AnimalPool *pool);

/* 0x5888E0 (thiscall, one argument): the debug mark of a taken block: 0xBBBBBBBB at its first dword, 0x55555555 at
   the dword after it (through pad04); returns the pointer after the first dword */
int MarkBlock(AnimalPool *pool, void **local);

}
}

/* the hook entries */
void *CC_CDECL S4R_AllocAnimalBlock(int size);
void CC_FASTCALL S4R_AnimalPool_Refill(game::animals::AnimalPool *self);
int CC_THISCALL S4R_AnimalPool_Mark(game::animals::AnimalPool *self, void **local);

#endif
