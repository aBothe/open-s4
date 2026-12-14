/* util/BlockPool.cpp - BlockPool::Refill (0x5888A0) and BlockPool::Mark (0x5888E0), see BlockPool.hpp. */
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

/* 0x5888E0 (thiscall, one argument) */
int BlockPool::Mark(void **local)
{
    *(uint32_t *)*local = 0xBBBBBBBB;
    int at = (int)(intptr_t)*local;
    *local = (void *)(intptr_t)(at + 4);
    *(uint32_t *)(tailOffset + at + 4) = 0x55555555;
    return (int)(intptr_t)*local;
}

} /* namespace util */

/* the hook entries */
void CC_FASTCALL S4R_BlockPool_Refill(util::BlockPool *self) { self->Refill(); }
int CC_THISCALL S4R_BlockPool_Mark(util::BlockPool *self, void **local) { return self->Mark(local); }
