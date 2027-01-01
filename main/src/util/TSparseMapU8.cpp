/* util/TSparseMapU8.cpp - TSparseMapU8: the chain walk of 0x4AF420 (part) and the pool free it uses; the vtable slot 0 (0x403270,
 * LoadChunk), the destructor body 0x4035F0 (ReleaseBuckets) and the scalar deleting destructor 0x4035D0 (vtable slot 2). Slot 1
 * (0x4034F0, the save: TSparseMapU8::Save and its thunk) is in util/TSparseMapU8Save.cpp, with the bug of the original kept. */
#include "msvc6.h"
#include "util/TSparseMapU8.hpp"
#include "util/BlockPool.hpp"
#include "io/CMapFile.hpp"

namespace util {

namespace {

/* the pool of the nodes at 0xA34540 (a util::BlockPool; its init wrapper 0x4036E0 and the atexit dtor 0x4036C0 are original).
 * The init runs once, on the first free: the guard is bit 0 of the byte at 0xA340FC. */
void FreeNode(TSparseMapU8::Node *node)
{
    uint8_t guard = TSparseMapU8::NodePoolInitGuard();
    if ((guard & 1) == 0) {
        TSparseMapU8::NodePoolInitGuard() = static_cast<uint8_t>(guard | 1);
        /* 0x4036E0 (thiscall, two stack arguments: perChunk 0x10, debug 0; ret 8) */
        S4R_BlockPool_InitWrapper4036E0(&TSparseMapU8::Nodes(), 0x10, 0);
        /* 0x5B0204 (cdecl atexit) with the pool's dtor 0x4036C0 */
        msvc6::AtExit(reinterpret_cast<void *>(&S4R_TSparseMapU8_ReleaseNodesAtExit)); /* 0x4036C0 is the port of the pool dtor */
    }
    TSparseMapU8::Nodes().FreeBlock(node);
}

/* the node pool of the icon map (0xA34540): a node of 12 bytes (key x at +0, link at +4, value byte at +8). The guard (0xA340FC), the
   refill (0x5888A0) and the debug mark (0x5888E0) run as in the original. Returns the node, or nullptr when the pool gives none. */
uint8_t *AllocInsertNode()
{
    BlockPool &pool = TSparseMapU8::Nodes();
    const uint8_t guard = TSparseMapU8::NodePoolInitGuard();
    if ((guard & 1u) == 0) {
        TSparseMapU8::NodePoolInitGuard() = static_cast<uint8_t>(guard | 1u);
        /* 0x4036E0 (boundary; thiscall on the pool, perChunk 0x10, debug 0) */
        pool.Init(12u, 0x10, 0u);
        msvc6::AtExit(reinterpret_cast<void *>(&S4R_TSparseMapU8_ReleaseNodesAtExit)); /* 0x4036C0 */
    }
    void *slot = pool.freeHead;
    if (slot == nullptr) {
        /* 0x5888A0 (boundary; thiscall on the pool; refill) */
        pool.Refill();
        slot = pool.freeHead;
    }
    pool.freeHead = *reinterpret_cast<void *const *>(slot);
    void *node = slot;
    if (pool.debug != 0) {
        /* 0x5888E0: S4R_BlockPool_Mark (thiscall on the pool, one pointer argument; the debug mark) */
        node = reinterpret_cast<void *>(static_cast<uintptr_t>(static_cast<uint32_t>(S4R_BlockPool_Mark(&pool, &slot))));
    }
    return node == nullptr ? nullptr : static_cast<uint8_t *>(node);
}

/* 0x403670 (no arguments; returns the pool): the pool of the sparse map at 0xA34540. Its guard is bit 0 of the byte at 0xA34520 (the
 * slot 0 listing uses this byte, not 0xA340FC of FreeNode above): on the first use the guard is set, the pool is initialised by
 * 0x4036E0 (perChunk 0x10, debug 0) and its atexit dtor 0x4036C0 is registered with 0x5B0204. */
BlockPool &SparsePool()
{
    const uint8_t guard = TSparseMapU8::SparsePoolInitGuard();
    if ((guard & 1) == 0) {
        TSparseMapU8::SparsePoolInitGuard() = static_cast<uint8_t>(guard | 1);
        S4R_BlockPool_InitWrapper4036E0(&TSparseMapU8::Nodes(), 0x10, 0);
        msvc6::AtExit(reinterpret_cast<void *>(&S4R_TSparseMapU8_ReleaseNodesAtExit)); /* 0x4036C0 is the port of the pool dtor */
    }
    return TSparseMapU8::Nodes();
}

/* the inline free of slot 0 (0x403270): the pool's guard, then BlockPool::FreeBlock (the debug check, then the head of the list) */
void FreeSparseNode(TSparseMapU8::Node *node)
{
    SparsePool().FreeBlock(node);
}

/* operator new (0x5B0242, cdecl, the byte count) and operator delete (0x5AFEF6, cdecl, the block) */
void *NewBytes(uint32_t bytes)
{
    return msvc6::OperatorNew(bytes);
}

void DeleteBlock(void *block)
{
    msvc6::OperatorDelete(block);
}

/* 0x403700 (the capacity of the bucket vector, ecx = vector at +4): 0 without storage, else the storage end minus the begin, over 4
 * (arithmetic shift). The size 0x403720 is the same with the end. */
uint32_t BucketCapacity(TSparseMapU8::Node **begin, TSparseMapU8::Node **capacity)
{
    if (begin == nullptr) {
        return 0;
    }
    return static_cast<uint32_t>(static_cast<int32_t>(reinterpret_cast<uintptr_t>(capacity) - reinterpret_cast<uintptr_t>(begin)) >> 2);
}

uint32_t BucketSize(TSparseMapU8::Node **begin, TSparseMapU8::Node **end)
{
    if (begin == nullptr) {
        return 0;
    }
    return static_cast<uint32_t>(static_cast<int32_t>(reinterpret_cast<uintptr_t>(end) - reinterpret_cast<uintptr_t>(begin)) >> 2);
}

/* 0x403740 (stdcall, first, last and the destination; ret 0xC): copies the pointers of [first, last) to dest; a null dest is not
 * written (the position still moves on). */
void CopyBuckets(TSparseMapU8::Node **first, TSparseMapU8::Node **last, TSparseMapU8::Node **dest)
{
    while (first != last) {
        if (dest != nullptr) {
            *dest = *first;
        }
        ++first;
        ++dest;
    }
}

}

/* 0x4B0940 (thiscall, key x, row, value; ret 0xC): the sorted row walk (unsigned keys; the first node with key >= x), a node
 * linked after the last smaller one, the count +1. No key check: a duplicate is inserted before the existing node. The
 * cursor (+0x24), +0x14 and the default byte (+0x28) are not touched. */
TSparseMapU8::Node *TSparseMapU8::Insert(int32_t x, uint32_t row, uint8_t value)
{
    Node *prev = bucketsBegin[row];
    Node *node = prev->next;
    while (node->key < static_cast<uint32_t>(x)) {
        prev = node;
        node = node->next;
    }
    Node *const block = reinterpret_cast<Node *>(AllocInsertNode());
    if (block == nullptr) {
        return nullptr;
    }
    block->value = value;
    block->key = static_cast<uint32_t>(x);
    block->next = prev->next;
    prev->next = block;
    nodeCount += 1;
    return block;
}

/* the value of the first node of the key x in the row, or the default byte; the cursor at +0x24 follows the walk */
uint8_t TSparseMapU8::Lookup(int32_t x, uint32_t row)
{
    Node *cursor = bucketsBegin[row]->next;
    field24 = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(cursor));
    while (cursor->key < static_cast<uint32_t>(x)) {
        cursor = cursor->next;
        field24 = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(cursor));
    }
    return cursor->key == static_cast<uint32_t>(x) ? cursor->value : field28;
}

/* 0x4AF420, the walk over the buckets. A node is freed only when another node follows it in its chain, so the last node of
 * each chain stays (as the original). A null bucket or a null first node is skipped: the original would read through it. */
void TSparseMapU8::FreeChainsButLast()
{
    for (uint32_t i = 0; i < bucketCount; ++i) {
        Node *bucket = bucketsBegin[i];
        if (bucket == nullptr) {
            continue;
        }
        Node *node = bucket->next;
        if (node == nullptr) {
            continue;
        }
        while (node->next != nullptr) {
            bucket->next = node->next; /* unlink the node: the chain now starts at its successor */
            FreeNode(node);
            node = bucket->next;
        }
    }
}

/* 0x403270 (thiscall, two stack arguments: the chunk file (this of the chunk finder) and the chunk id; ret 8; returns true). */
uint8_t TSparseMapU8::LoadChunk(io::CMapFile *file, uint32_t id)
{
    /* 1. every bucket: its head is freed, then the nodes after it, each read before its own free. The original does not test the
     *    first node after the head: a head without a node reads through null (kept). */
    for (uint32_t i = 0; i < bucketCount; ++i) {
        Node *head = bucketsBegin[i];
        if (head == nullptr) {
            continue;
        }
        Node *node = head->next;
        FreeSparseNode(head);
        do {
            Node *next = node->next;
            FreeSparseNode(node);
            node = next;
        } while (node != nullptr);
    }

    /* 2. the counters, then the bucket vector grows to bucketCount when its capacity is smaller. The new size is bucketCount as a
     *    signed value (a negative one gives 0 bytes); the storage end takes the unsigned count, as the original does. */
    nodeCount = 0;
    field24 = 0;
    const uint32_t count = bucketCount;
    if (BucketCapacity(bucketsBegin, bucketsCapacity) < count) {
        const uint32_t newCount = static_cast<int32_t>(count) >= 0 ? count : 0u;
        Node **block = static_cast<Node **>(NewBytes(newCount * 4u));
        Node **oldBegin = bucketsBegin;
        Node **oldEnd = bucketsEnd;
        const uint32_t oldSize = BucketSize(oldBegin, oldEnd);
        CopyBuckets(oldBegin, oldEnd, block);
        /* 0x4036B0 (stdcall, two arguments; ret 8) is a no-op */
        DeleteBlock(oldBegin);
        bucketsCapacity = block + count;
        bucketsBegin = block;
        bucketsEnd = block + oldSize;
    }

    /* 3. every bucket gets a head (key = the sentinel key) and a last node (key = the sentinel key, value 0) linked after it */
    for (uint32_t i = 0; i < bucketCount; ++i) {
        Node *head = static_cast<Node *>(SparsePool().AllocBlock(12));
        head->key = pad18;
        bucketsBegin[i] = head;
        Node *last = static_cast<Node *>(SparsePool().AllocBlock(12));
        last->value = 0;
        last->key = pad18;
        last->next = nullptr;
        bucketsBegin[i]->next = last;
    }

    /* 4. the entries of the chunk: the chunk finder CMapFile::FindChunk (0x4043E0; the id, a = 0, the extra out pointer and a
     *    null size pointer) gives the first entry. An entry is 12 bytes; a zero byte at its start ends the list. */
    uint32_t extra = 0;
    uint8_t *entry = file->FindChunk(id, 0, &extra, nullptr);
    if (*entry != 0) {
        uint8_t *current = entry;
        for (;;) {
            const uint32_t key = *reinterpret_cast<const uint32_t *>(current + 4);
            const uint32_t bucket = *reinterpret_cast<const uint32_t *>(current + 8);
            Node *prev = bucketsBegin[bucket];
            Node *cand = prev->next;
            while (cand->key < key) {
                prev = cand;
                cand = cand->next;
            }
            Node *node = static_cast<Node *>(SparsePool().AllocBlock(12));
            if (node != nullptr) {
                node->value = current[0];
                node->key = key;
                node->next = prev->next;
                prev->next = node;
                ++nodeCount;
            }
            if (current[12] == 0) {
                break;
            }
            current += 12;
        }
    }

    /* 5. the closing call 0x404780 (thiscall on the file, two stack arguments: the id and 0; ret 8) */
    file->ReleaseChunk(id, 0);
    return 1;
}

/* 0x4035F0 (thiscall, no arguments, ret 0): the bucket vector's begin is freed and the pointers are zeroed. The
 * copy loop of the original starts with end == end, so it runs zero times. */
void TSparseMapU8::ReleaseBuckets()
{
    bucketsEnd = bucketsBegin;
    DeleteBlock(bucketsBegin);
    bucketsBegin = nullptr;
    bucketsEnd = nullptr;
    bucketsCapacity = nullptr;
}

}

/* 0x4035F0 is the body of the destructor: the scalar deleting slot (virtual, third) is made by the compiler */
util::TSparseMapU8::~TSparseMapU8()
{
    ReleaseBuckets();
}

/* 0x403270 (see the class): the thunk keeps the original convention (thiscall, two stack arguments, ret 8) */
uint8_t CC_THISCALL S4R_TSparseMapU8_LoadChunk(util::TSparseMapU8 *self, io::CMapFile *file, uint32_t id)
{
    const uint8_t result = self->LoadChunk(file, id);
    /* not a tail call: a jump at the end would hide this slot's ret 8 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x4035F0 (thiscall, ret 0) */
void CC_THISCALL S4R_TSparseMapU8_ReleaseBuckets(util::TSparseMapU8 *self)
{
    self->ReleaseBuckets();
    S4R_NO_TAIL_JUMP();
}

/* 0x4035D0 (thiscall, one stack argument: the flags; ret 4): the scalar deleting destructor. The body 0x4035F0 runs on this; with
 * bit 0 of the flags the object is freed (operator delete 0x5AFEF6). Returns this. */
void *CC_THISCALL S4R_TSparseMapU8_ScalarDeleting(util::TSparseMapU8 *self, uint32_t flags)
{
    self->util::TSparseMapU8::~TSparseMapU8();
    if ((flags & 1u) != 0) {
        msvc6::OperatorDelete(self);
    }
    /* not a tail call: a jump at the end would hide this slot's ret 4 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return self;
}

/* 0x4036C0 (cdecl, no arguments; ret 0; eax = the result of the pool's ReleaseChunks, 0): the atexit dtor of the node pool at
 * 0xA34540. The original is "mov ecx, 0xA34540; jmp 0x588870", so it is the pool's ReleaseChunks with the pool as this. */
int32_t util::TSparseMapU8::ReleaseNodesAtExit()
{
    return Nodes().ReleaseChunks();
}

int32_t CC_CDECL S4R_TSparseMapU8_ReleaseNodesAtExit()
{
    const int32_t r = util::TSparseMapU8::ReleaseNodesAtExit();
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x403670 (cdecl, no arguments; ret 0; returns the pool at 0xA34540): the guarded pool accessor, the body of SparsePool above */
void *CC_CDECL S4R_TSparseMapU8_SparsePool()
{
    util::BlockPool *pool = &util::SparsePool();
    /* not a tail call: a jump at the end would hide this function's ret 0 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return pool;
}

/* 0x4036B0 (stdcall, two stack arguments; ret 8): a no-op (the bucket growth calls it and it does nothing). */
void CC_STDCALL S4R_TSparseMapU8_Ignored(uint32_t first, uint32_t second)
{
    (void)first;
    (void)second;
}
