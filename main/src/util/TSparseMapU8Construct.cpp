/* util/TSparseMapU8Construct.cpp - the constructor of TSparseMapU8 at 0x403060 (thiscall, three stack arguments: the sentinel key,
 * the bucket count and a flag byte; ret 0xC; returns this). The caller allocates the 0x2C bytes (game/CellMapSetup.cpp).
 * The nodes come from the sparse pool at 0xA34540: 0x403670 (S4R_TSparseMapU8_SparsePool) runs the same guard and init as the
 * original's inline code. The original's exception state (from the reserve to the end) frees the bucket vector: funclet 0x403640. */
#include "engine/ExeImage.hpp"
#include "s4.h"
#include "UnwindGuard.hpp"
#include "util/TSparseMapU8.hpp"
#include "util/BlockPool.hpp"

namespace util {

namespace {

/* one node of 12 bytes from the sparse pool (the pool is initialised on first use) */
TSparseMapU8::Node *AllocNode()
{
    BlockPool *pool = static_cast<BlockPool *>(S4R_TSparseMapU8_SparsePool());
    return static_cast<TSparseMapU8::Node *>(pool->AllocBlock(12));
}

} // namespace

/* 0x403060 (see the thunk below) */
void TSparseMapU8::Construct(uint32_t sentinelKey, uint32_t count, uint8_t flag)
{
    pad04 = flag;
    bucketsBegin = nullptr;
    bucketsEnd = nullptr;
    bucketsCapacity = nullptr;
    pad18 = sentinelKey;
    bucketCount = count;
    nodeCount = 0;
    field24 = 0;
    field28 = flag;
    vtbl = reinterpret_cast<uint8_t *>(EXE_ADDRESS(0x005C1A5Cu));

    /* the exception state of the original starts here: an exception frees the bucket vector (funclet 0x403640: the begin is
     * deleted and the three pointers are cleared) */
    msvc6::UnwindGuard releaseBuckets([this] {
        msvc6::OperatorDelete(bucketsBegin);
        bucketsBegin = nullptr;
        bucketsEnd = nullptr;
        bucketsCapacity = nullptr;
    });

    /* the reserve: the vector is empty (capacity 0), so a nonzero count (unsigned) gives a block of count * 4 bytes (a negative
     * count, as signed, gives 0 bytes). The capacity end is block + count (the original's lea with the count in edx); the end is
     * the begin, because the size is read from the old, empty vector. The original then runs a no-op copy of the empty range and
     * deletes the null old begin; both have no effect and are left out. */
    if (count != 0) {
        const uint32_t allocCount = static_cast<int32_t>(count) >= 0 ? count : 0u;
        Node **block = static_cast<Node **>(msvc6::OperatorNew(allocCount * 4u));
        bucketsCapacity = block + count;
        bucketsBegin = block;
        bucketsEnd = block;
    }

    /* every bucket gets a head (key = the sentinel key) and a last node (key = the sentinel key, value 0) linked after it. The
     * bucket array is read again for each bucket, as the original does. The end is not advanced (the original does not). */
    for (uint32_t i = 0; i < bucketCount; ++i) {
        Node *head = AllocNode();
        head->key = pad18;
        bucketsBegin[i] = head;
        Node *last = AllocNode();
        last->value = 0;
        last->key = pad18;
        last->next = nullptr;
        bucketsBegin[i]->next = last;
    }

    releaseBuckets.Dismiss();
}

} // namespace util

/* 0x403060 (thiscall, three stack arguments; ret 0xC; returns this) */
void *CC_THISCALL S4R_TSparseMapU8_Construct(util::TSparseMapU8 *self, uint32_t sentinelKey, uint32_t bucketCount, uint8_t flag)
{
    self->Construct(sentinelKey, bucketCount, flag);
    /* not a tail call: a jump at the end would hide this function's ret 0xC from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return self;
}
