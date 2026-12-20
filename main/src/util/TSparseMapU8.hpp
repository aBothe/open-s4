/* util/TSparseMapU8.hpp - the sparse map of the icon layer at 0x681CEC: RTTI TSparseMap<unsigned char> (vtable 0x5C1A5C,
 * object size 0x2C, made by the world-buffer allocator; see the helper's report in docs/class-coverage.md). Only the members the
 * rebuilt code touches are named. The layout comes from the constructor 0x403060 and the reset 0x4AF420:
 *   +0x00 vtable, +0x04 a byte (0 from the creator), +0x08/+0x0C/+0x10 the vector of bucket pointers (begin, end, end of storage),
 *   +0x18 a constructor argument (not named), +0x1C the bucket count, +0x20 and +0x24 (cleared by the reset), +0x28 a byte.
 * Each bucket is a sentinel node; its +4 is the first real node. A node is 12 bytes (the util::BlockPool at 0xA34540): key at +0
 * (sorted ascending), next at +4, the value byte at +8 (not named yet). */
#ifndef S4R_UTIL_TSPARSEMAPU8_HPP
#define S4R_UTIL_TSPARSEMAPU8_HPP

#include "msvc6.h"

namespace util {

class TSparseMapU8 {
public:
    struct Node {
        uint32_t key;      /* +0 */
        Node    *next;     /* +4 */
        uint8_t  value;    /* +8: not named yet */
    };

    /* 0x4AF420 (the chain part): for each bucket, every node except the last of the chain is unlinked and freed to the pool at
     * 0xA34540 (BlockPool::FreeBlock). The bucket count is read again for each bucket, as the original does. */
    void FreeChainsButLast();

    uint8_t *vtbl;             /* +0x00 */
    uint8_t  pad04;            /* +0x04 */
    Node   **bucketsBegin;     /* +0x08 */
    Node   **bucketsEnd;       /* +0x0C */
    Node   **bucketsCapacity;  /* +0x10 */
    uint32_t pad14;            /* +0x14 */
    uint32_t pad18;            /* +0x18 */
    uint32_t bucketCount;      /* +0x1C */
    uint32_t field20;          /* +0x20 */
    uint32_t field24;          /* +0x24 */
    uint8_t  field28;          /* +0x28 */
};

static_assert(sizeof(TSparseMapU8) == 0x2C, "TSparseMapU8 size");
static_assert(offsetof(TSparseMapU8, bucketCount) == 0x1C, "bucketCount");
static_assert(offsetof(TSparseMapU8, field20) == 0x20, "field20");
static_assert(offsetof(TSparseMapU8, field24) == 0x24, "field24");

}

#endif
