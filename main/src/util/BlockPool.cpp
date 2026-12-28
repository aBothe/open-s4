/**
 * @file BlockPool.cpp
 * @brief util::BlockPool: the block pool shared by the animals, buildings, piles, settlers and deco objects
 * @details
 *   Refill (0x5888A0), Mark (0x5888E0) and Unmark (0x588910, ret 4: the debug check of a freed block). The pool's
 *   discipline is in its methods: AllocBlock(size) (the `Sizes mismatch.` throw, refill, head, Mark) and
 *   FreeBlock(block) (Unmark, head). The settler, animal, pile, building and deco pools' alloc and free functions call
 *   these on their own pool (the settlers' and animals' allocs also throw on a too large size, as the original).
 *   Verification: build; checkrets 0 mismatches; Romans 1 seed trace identical with the pool hooks left out; a quick
 *   save of the rebuild loads in the original.
 */
#include "engine/ExeImage.hpp"
#include "s4.h"
#include "util/BlockPool.hpp"
#include "util/GameHeap.hpp"

namespace util {

/* 0x5888A0 (fastcall) */
void BlockPool::Refill()
{
    int count = perChunk;
    int size = blockSize;
    uint8_t *chunk = util::NewBytes<uint8_t>(size * count + 4);
    int left = count - 1;
    uint8_t *cur = chunk + 4;
    *(void **)chunk = chunks;
    chunks = chunk;
    freeHead = cur;
    while (left > 0) {
        uint8_t *next = cur + size;
        left--;
        *(void **)cur = next;
        cur = next;
    }
    *(void **)cur = 0;
}

/* 0x588870 (thiscall, no arguments; ret 0): the chunks are freed with util::Free (the game's delete, paired with NewBytes in Refill),
   each through the link at its first dword; chunks is cleared at the end. freeHead is left as it is, as in the original.
   eax is 0 on both paths of the original, so the result is 0. */
int32_t BlockPool::ReleaseChunks()
{
    void *chunk = chunks;
    while (chunk != nullptr) {
        void *next = *static_cast<void **>(chunk);
        Free(static_cast<uint8_t *>(chunk));
        chunk = next;
    }
    chunks = nullptr;
    return 0;
}

/* 0x5888E0 (thiscall, one argument) */
int BlockPool::Mark(void **local)
{
    *(uint32_t *)*local = 0xBBBBBBBB;
    int at = (int)(intptr_t)*local;
    *local = (void *)(intptr_t)(at + 4);
    *(uint32_t *)(tailOffset + at + 4) = 0x55555555;
    return (int)(intptr_t)*local;
}

namespace {

#define BLOCK_TAIL_MARK   0x55555555u
#define BLOCK_HEAD_MARK   0xBBBBBBBBu
const char *TailOverrunText() { return reinterpret_cast<const char *>(EXE_ADDRESS(0x0066676C)); } /* "Block tail has been overrun." */
const char *HeadOverrunText() { return reinterpret_cast<const char *>(EXE_ADDRESS(0x0066674C)); } /* "Block header has been overrun." */

/* the exception is a const char * (throw info 0x60C4C8), thrown through the game's _CxxThrowException (stdcall, no return) */
void __attribute__((noinline)) ThrowOverrun(const char *text)
{
    const char *message = text;
    msvc6::CxxThrowException(&message, util::BlockPool::ConstCharThrowInfo());
    for (;;) {
    } /* not reached */
}

}

/* the exception of a size larger than the block: a const char * ("Sizes mismatch.", throw info 0x60C4C8, as the original) */
namespace {
void __attribute__((noinline)) ThrowSizesMismatch()
{
    const char *message = (const char *)EXE_ADDRESS(0x00626550);
    msvc6::CxxThrowException(&message, util::BlockPool::ConstCharThrowInfo());
    for (;;) {
    } /* not reached: _CxxThrowException does not return */
}
}

void *BlockPool::AllocBlock(int size)
{
    if (size != 0 && static_cast<uint32_t>(blockSize) < static_cast<uint32_t>(size))
        ThrowSizesMismatch();
    if (freeHead == nullptr)
        Refill();
    void *block = freeHead;
    freeHead = *static_cast<void **>(block);
    if (debug != 0) {
        void *local = block;
        return reinterpret_cast<void *>(static_cast<intptr_t>(Mark(&local)));
    }
    return block;
}

void BlockPool::FreeBlock(void *block)
{
    void *local = block;
    if (debug != 0)
        Unmark(&local);
    *static_cast<void **>(local) = freeHead;
    freeHead = local;
}

/* 0x4653A0 and 0x4609F0 (cdecl, one argument, ret 0): FreeBlock on the global pool at 0x731EF8 */
void BlockPool::FreeShipPool(void *block)
{
    BlockPool::Instance().FreeBlock(block);
}

/* 0x465330 and 0x4684A0 (cdecl, one argument: the size; ret 0): AllocBlock on the global pool at 0x731EF8 */
void *BlockPool::AllocShipPool(int size)
{
    return BlockPool::Instance().AllocBlock(size);
}

/* 0x588910 (thiscall, one argument) */
void BlockPool::Unmark(void **local)
{
    uint8_t *user = static_cast<uint8_t *>(*local);
    uint8_t *header = user - 4;
    *local = header;
    if (*reinterpret_cast<uint32_t *>(user + tailOffset) != BLOCK_TAIL_MARK)
        ThrowOverrun(TailOverrunText());
    if (*reinterpret_cast<uint32_t *>(header) != BLOCK_HEAD_MARK)
        ThrowOverrun(HeadOverrunText());
}

} /* namespace util */

/* the hook entries */
void CC_FASTCALL S4R_BlockPool_Refill(util::BlockPool *self) { self->Refill(); }
/* 0x588870 (thiscall, no arguments; ret 0): not a tail call, so the ret stays in this thunk for tools/checkrets.py */
int32_t CC_THISCALL S4R_BlockPool_ReleaseChunks(util::BlockPool *self)
{
    const int32_t result = self->ReleaseChunks();
    S4R_NO_TAIL_JUMP();
    return result;
}
int CC_THISCALL S4R_BlockPool_Mark(util::BlockPool *self, void **local) { return self->Mark(local); }
/* 0x402D10 (thiscall, one argument: the size; ret 4; returns the block): AllocBlock, verified against the listing (the size check
 * throws only when blockSize < size, unsigned; the refill runs on an empty list; the debug mark's result is returned) */
void *CC_THISCALL S4R_BlockPool_AllocBlock(util::BlockPool *self, int size)
{
    void *block = self->AllocBlock(size);
    /* not a tail call: a jump at the end would hide this function's ret 4 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return block;
}
void CC_THISCALL S4R_BlockPool_Unmark(util::BlockPool *self, void **local)
{
    self->Unmark(local);
    /* not a tail call: a jump at the end would hide this function's ret 4 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
}
/* 0x43CA40: the free of a pool of its own (thiscall, the block; ret 4), the same code as FreeBlock */
void CC_THISCALL S4R_BlockPool_FreeBlock(util::BlockPool *self, void *block)
{
    self->FreeBlock(block);
    /* not a tail call: a jump at the end would hide this slot's ret from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
}

void CC_CDECL S4R_BlockPool_FreeShipPool_4653A0(void *block)
{
    util::BlockPool::FreeShipPool(block);
    /* not a tail call: a jump at the end would hide this function's ret 0 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
}

void CC_CDECL S4R_BlockPool_FreeShipPool_4609F0(void *block)
{
    util::BlockPool::FreeShipPool(block);
    /* not a tail call: a jump at the end would hide this function's ret 0 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
}

/* 0x468510 (cdecl, one argument, ret 0): the same code as 0x4653A0 (only the displacement of the call to 0x588910 differs) */
void CC_CDECL S4R_BlockPool_FreeShipPool_468510(void *block)
{
    util::BlockPool::FreeShipPool(block);
    S4R_NO_TAIL_JUMP();
}

namespace util {

/* 0x588820 (thiscall, three stack arguments; ret 0xC): the size is kept raw in tailOffset; blockSize is the size, at least 4,
   and 8 more with the debug flag. The chunk and free-list heads are cleared. */
void BlockPool::Init(uint32_t size, int32_t blocksPerChunk, uint8_t debugFlag)
{
    blockSize = static_cast<int>(size < 4u ? 4u : size);
    tailOffset = static_cast<int>(size);
    perChunk = blocksPerChunk;
    chunks = nullptr;
    freeHead = nullptr;
    debug = debugFlag;
    if (debugFlag != 0)
        blockSize += 8;
}

} /* namespace util */

void *CC_THISCALL S4R_BlockPool_Init588820(util::BlockPool *self, uint32_t size, int32_t blocksPerChunk, uint32_t debugFlag)
{
    self->Init(size, blocksPerChunk, static_cast<uint8_t>(debugFlag));
    /* not a tail call: a jump at the end would hide this function's ret 0xC from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return self;
}

/* 0x4036E0 (thiscall, two stack arguments: the blocks per chunk and the debug flag; ret 8): Init with the size 12 */
void *CC_THISCALL S4R_BlockPool_InitWrapper4036E0(util::BlockPool *self, int32_t blocksPerChunk, uint32_t debugFlag)
{
    self->Init(12u, blocksPerChunk, static_cast<uint8_t>(debugFlag));
    S4R_NO_TAIL_JUMP();
    return self;
}

void *CC_CDECL S4R_BlockPool_AllocShipPool(int size)
{
    void *block = util::BlockPool::AllocShipPool(size);
    S4R_NO_TAIL_JUMP(); /* keeps the ret 0 of this function */
    return block;
}
