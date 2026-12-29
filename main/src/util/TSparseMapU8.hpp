/* util/TSparseMapU8.hpp - the sparse map of the icon layer at 0x681CEC: RTTI TSparseMap<unsigned char> (the original vtable 0x5C1A5C; now a C++ class),
 * object size 0x2C, made by the world-buffer allocator; see the helper's report in docs/class-coverage.md). Only the members the
 * rebuilt code touches are named. The layout comes from the constructor 0x403060 and the reset 0x4AF420:
 *   +0x00 the vtable pointer (set by the constructor), +0x04 a byte (0 from the creator), +0x08/+0x0C/+0x10 the vector of bucket pointers (begin, end, end of storage;
 *   the vector object starts at +0x04: the original's capacity 0x403700 and size 0x403720 are called with this + 4),
 *   +0x18 the key of the sentinel nodes (the constructor argument: the largest key, so the list walks always stop), +0x1C the
 *   bucket count, +0x20 the node count (LoadChunk counts the inserted nodes; the icon code increments it too), +0x24 a dword the
 *   reset clears and the icon code stores a node address in, +0x28 a byte.
 * Each bucket is a sentinel node; its +4 is the first real node. A node is 12 bytes (the util::BlockPool at 0xA34540): key at +0
 * (sorted ascending), next at +4, the value byte at +8 (the first byte of a chunk entry). */
#ifndef S4R_UTIL_TSPARSEMAPU8_HPP
#define S4R_UTIL_TSPARSEMAPU8_HPP

#include "util/BlockPool.hpp"
#include "msvc6.h"

namespace io {
class CMapFile;
}

namespace util {

class TSparseMapU8 final {
public:
    /* the node pool of every sparse map (0xA34540; not yet initialised until the guard of 0x403670 is set) */
    static BlockPool &Nodes()
    {
        alignas(4) static uint8_t storage[sizeof(BlockPool)];
        return *reinterpret_cast<BlockPool *>(storage);
    }
    /* the icon layer map: a pointer at 0x681CEC to the TSparseMapU8 of the icon lists (the icon code and the save and the release
     * read it; the release clears it). A reference, because the game stores the pointer. */
    static TSparseMapU8 *&IconLayer() { static TSparseMapU8 *layer{}; /* 0x681CEC */
        return layer; }
    /* the init guard of the node pool used by FreeNode and the icon code (bit 0 set once the pool is initialised) */
    static uint8_t &NodePoolInitGuard() { static uint8_t value{}; return value; } /* 0xA340FC */
    /* the init guard of the node pool used by SparsePool and the line drawer (bit 0 set once the pool is initialised) */
    static uint8_t &SparsePoolInitGuard() { static uint8_t value{}; return value; } /* 0xA34520 */
    /* 0x4036C0 (cdecl, no arguments; ret 0): the atexit dtor of the node pool: the pool's ReleaseChunks (0x588870). It is registered
     * with atexit (0x5B0204) by FreeNode and SparsePool (TSparseMapU8.cpp) when the pool is first initialised. */
    static int32_t ReleaseNodesAtExit();

    struct Node {
        uint32_t key;      /* +0 */
        Node    *next;     /* +4 */
        uint8_t  value;    /* +8 */
    };

    /* 0x4AF420 (the chain part): for each bucket, every node except the last of the chain is unlinked and freed to the pool at
     * 0xA34540 (BlockPool::FreeBlock). The bucket count is read again for each bucket, as the original does. */
    void FreeChainsButLast();

    /* 0x403060 (thiscall, three stack arguments: the sentinel key, the bucket count and the flag byte; ret 0xC; the hook returns this):
     * the constructor, run on a 0x2C byte block by CellMapSetup (the hook builds the object with placement new). Defined in
     * util/TSparseMapU8Construct.cpp. Both the vtable pointer and the flag fields are set here. */
    TSparseMapU8(uint32_t sentinelKey, uint32_t count, uint8_t flag);

    /* Virtual slots, in the original's order (thiscall). The destructor is the third slot, declared last. */

    /* 0x403270 (thiscall, two stack arguments: the chunk file and the chunk id; ret 8; returns true; vtable slot 0): rebuilds the
     * map from a chunk. Every node of every bucket (each head first) goes to the pool. The bucket vector is reset (+0x20 and +0x24
     * cleared) and grown to bucketCount when its capacity is smaller. Each bucket gets a head (key = the sentinel key) and a last
     * node (key = the sentinel key, value 0) after it. Then the 12-byte entries of the chunk are inserted: the value is the entry's
     * first byte, the key its dword at +4, the bucket its dword at +8; the list ends at the first zero byte. The chunk is found by
     * the CMapFile chunk finder 0x4043E0; the closing call is CMapFile::ReleaseChunk (0x404780). */
    virtual uint8_t LoadChunk(io::CMapFile *file, uint32_t id);

    /* 0x4034F0 (thiscall, two stack arguments: the chunk file and the chunk id; ret 8; returns 1; vtable slot 1): writes the map as
     * one chunk through CMapFile::WriteChunk (0x404AF0). Defined in util/TSparseMapU8Save.cpp, with the bug of the original kept. */
    virtual uint8_t Save(io::CMapFile *file, uint32_t id);

    /* 0x4035D0 (vtable slot 2, the scalar deleting destructor; the body is ReleaseBuckets). The compiler makes the slot; the hook
     * thunk S4R_TSparseMapU8_ScalarDeleting calls the base destructor qualified and frees with bit 0 of the flags. */
    virtual ~TSparseMapU8();

    /* 0x4035F0 (thiscall, no arguments, ret 0; the body of the destructor): the bucket vector's begin is freed (operator delete
     * 0x5AFEF6) and its three pointers are zeroed. The copy loop in front of it runs zero times. */
    void ReleaseBuckets();

    /* 0x4B0940: a node with the value in front of any node of the key x in the row; nullptr when the pool gives none */
    Node *Insert(int32_t x, uint32_t row, uint8_t value);
    uint8_t Lookup(int32_t x, uint32_t row);

    uint8_t  pad04;            /* +0x04 */
    Node   **bucketsBegin;     /* +0x08 */
    Node   **bucketsEnd;       /* +0x0C */
    Node   **bucketsCapacity;  /* +0x10 */
    uint32_t pad14;            /* +0x14 */
    uint32_t pad18;            /* +0x18: the sentinel key (set by the constructor) */
    uint32_t bucketCount;      /* +0x1C */
    uint32_t nodeCount;          /* +0x20: the node count */
    uint32_t field24;          /* +0x24 */
    uint8_t  field28;          /* +0x28 */
};

static_assert(sizeof(TSparseMapU8) == 0x2C, "TSparseMapU8 size");
static_assert(offsetof(TSparseMapU8, bucketCount) == 0x1C, "bucketCount");
static_assert(offsetof(TSparseMapU8, nodeCount) == 0x20, "nodeCount");
static_assert(offsetof(TSparseMapU8, field24) == 0x24, "field24");

}

/* the hook entries (thunks in TSparseMapU8.cpp) */
uint8_t CC_THISCALL S4R_TSparseMapU8_LoadChunk(util::TSparseMapU8 *self, io::CMapFile *file, uint32_t id); /* 0x403270 (ret 8) */
uint8_t CC_THISCALL S4R_TSparseMapU8_Save(util::TSparseMapU8 *self, io::CMapFile *file, uint32_t id);                       /* 0x4034F0 (ret 8; returns 1) */
void CC_THISCALL S4R_TSparseMapU8_ReleaseBuckets(util::TSparseMapU8 *self);                                  /* 0x4035F0 (ret 0) */
void *CC_THISCALL S4R_TSparseMapU8_ScalarDeleting(util::TSparseMapU8 *self, uint32_t flags);                /* 0x4035D0 (ret 4) */
void CC_STDCALL S4R_TSparseMapU8_Ignored(uint32_t first, uint32_t second);                                  /* 0x4036B0 (stdcall, two arguments; ret 8): a no-op */
int32_t CC_CDECL S4R_TSparseMapU8_ReleaseNodesAtExit();                                                     /* 0x4036C0 (cdecl, no arguments; ret 0) */
void *CC_CDECL S4R_TSparseMapU8_SparsePool();                                                              /* 0x403670 (cdecl, no arguments; ret 0; returns the pool at 0xA34540) */

void *CC_THISCALL S4R_TSparseMapU8_Construct(util::TSparseMapU8 *self, uint32_t sentinelKey, uint32_t bucketCount, uint8_t flag); /* 0x403060 (thiscall, three stack arguments; ret 0xC; returns this) */

#endif
