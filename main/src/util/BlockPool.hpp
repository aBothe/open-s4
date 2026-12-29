/* util/BlockPool.hpp - the game's fixed block pool (no RTTI: the name is ours). It is the first member of the objects that
   hand out game objects: the animals (CAnimalManager, 0x68CDB8), the buildings (CBuildingLists, 0x6E4F80), the piles
   (0x68CF60), the settlers (0x72C450) and the deco objects (0x682A38). 0x588820 constructs it (block size, blocks per
   chunk). The alloc and free of each pool are functions of their own in the original. */
#ifndef S4R_UTIL_BLOCKPOOL_HPP
#define S4R_UTIL_BLOCKPOOL_HPP

#include "msvc6.h"

namespace util {

struct BlockPool {
    /* the pool object at 0x731EF8 (the vehicles' pool) */
    static BlockPool &Instance() { alignas(4) static uint8_t storage[0x1CC]; return *reinterpret_cast<BlockPool *>(storage); } /* game::simulation::OwnerTables as a whole: the pool heads it */
    int      blockSize;   /* +0x00: the size of a block (an allocation may not be larger) */
    int      tailOffset;  /* +0x04: the distance from a marked block to its tail mark (read by Mark) */
    int      perChunk;    /* +0x08: the blocks of a new chunk */
    void    *chunks;      /* +0x0C: the chunks (each starts with the link to the one before) */
    void    *freeHead;    /* +0x10: the free blocks (each starts with the link to the next) */
    uint8_t  debug;       /* +0x14: nonzero: the blocks are marked when they are taken */
    uint8_t  pad15[3];

    /* 0x588820 (thiscall, three stack arguments: the size, the blocks per chunk, the debug flag; ret 0xC; returns this): the
       size is kept raw in tailOffset and is at least 4 as blockSize (plus 8 when debug); chunks, freeHead and debug are set. */
    void Init(uint32_t size, int32_t blocksPerChunk, uint8_t debugFlag);

    /* 0x5888A0 (fastcall): a new chunk of perChunk blocks, linked into the free list */
    void Refill();

    /* 0x588870 (thiscall, no arguments; ret 0; returns 0 in eax on both paths): every chunk is freed (util::Free, the game's
       delete 0x5AFEF6) through the link at its first dword; chunks is cleared. freeHead is not touched (the original leaves it). */
    int32_t ReleaseChunks();

    /* 0x5888E0 (thiscall, one argument): the debug mark of a taken block: 0xBBBBBBBB at its first dword, 0x55555555 at
       the dword tailOffset bytes after the next one; returns the pointer after the first dword */
    int Mark(void **local);

    /* The alloc of the pools (the settlers' 0x453640, the animals' 0x4184C0, the piles' 0x41A080, the buildings' 0x41EF40, the deco
       objects' 0x40DCD0 are this code on their own pool): a nonzero size larger than blockSize throws the const char *
       "Sizes mismatch." (throw info 0x60C4C8); an empty free list is refilled; the head block is taken; with the debug flag it is
       marked (Mark) and the pointer after the mark is returned. */
    void *AllocBlock(int size);

    /* The free of the pools (0x4536B0, 0x41A0F0, 0x41EFB0, 0x40DD40 on their own pool): with the debug flag the block is checked first
       (Unmark moves the pointer back to the header); the block goes to the head of the free list (its first dword is the link). */
    void FreeBlock(void *block);
    /* 0x4653A0, 0x4609F0 and 0x468510 (cdecl, one argument, ret 0; the same code at all three addresses): FreeBlock on the global
       pool at 0x731EF8, the pool of the ship and cart blocks (CFerryShip, CCart and CTransportShip give their blocks to it). */
    static void FreeShipPool(void *block) __attribute__((noinline));
    /* 0x465330 and 0x4684A0 (cdecl, one argument: the size; ret 0; the same code at both addresses): AllocBlock on the global
       pool at 0x731EF8 (the ship and cart blocks). */
    static void *AllocShipPool(int size);

    /* 0x588910 (thiscall, one argument: the address of the block pointer; ret 4): the debug check of a block being freed. The
       pointer is moved back by 4 to the block's header; the dword at the old pointer + tailOffset must be 0x55555555 (else the
       game throws the const char * "Block tail has been overrun.", throw info 0x60C4C8) and the header dword 0xBBBBBBBB (else
       "Block header has been overrun."). The twin of Mark. */
    void Unmark(void **local) __attribute__((noinline));

    /* 0x60C4C8: the throw info of a const char * exception (the "Sizes mismatch." and the block overrun messages) */
    static const void *ConstCharThrowInfo() { return reinterpret_cast<const void *>(0x0060C4C8u); }
};

static_assert(sizeof(BlockPool) == 0x18, "pool size");
static_assert(offsetof(BlockPool, freeHead) == 0x10, "freeHead");
static_assert(offsetof(BlockPool, debug) == 0x14, "debug");

} /* namespace util */

/* the hook entries */
void CC_FASTCALL S4R_BlockPool_Refill(util::BlockPool *self);
int32_t CC_THISCALL S4R_BlockPool_ReleaseChunks(util::BlockPool *self); /* 0x588870 (thiscall, ret 0; eax = 0) */
int CC_THISCALL S4R_BlockPool_Mark(util::BlockPool *self, void **local);
void CC_THISCALL S4R_BlockPool_Unmark(util::BlockPool *self, void **local);
void *CC_THISCALL S4R_BlockPool_AllocBlock(util::BlockPool *self, int size); /* 0x402D10 (thiscall, one argument; ret 4) */
void *CC_CDECL S4R_BlockPool_AllocShipPool(int size); /* 0x465330 and 0x4684A0 (cdecl, ret 0) */
void CC_CDECL S4R_BlockPool_FreeShipPool_4653A0(void *block); /* 0x4653A0 (cdecl, ret 0) */
void CC_CDECL S4R_BlockPool_FreeShipPool_4609F0(void *block); /* 0x4609F0 (cdecl, ret 0) */
void CC_CDECL S4R_BlockPool_FreeShipPool_468510(void *block); /* 0x468510 (cdecl, ret 0; the same code as 0x4653A0) */
void CC_THISCALL S4R_BlockPool_FreeBlock(util::BlockPool *self, void *block); /* 0x43CA40 (a pool of its own, the same code) */
void *CC_THISCALL S4R_BlockPool_Init588820(util::BlockPool *self, uint32_t size, int32_t blocksPerChunk, uint32_t debugFlag); /* 0x588820 (ret 0xC) */
void *CC_THISCALL S4R_BlockPool_InitWrapper4036E0(util::BlockPool *self, int32_t blocksPerChunk, uint32_t debugFlag); /* 0x4036E0 (ret 8): Init with size 12 */

#endif
