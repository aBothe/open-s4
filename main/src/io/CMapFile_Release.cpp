/* io/CMapFile_Release.cpp - CMapFile::ReleaseChunk (0x404780). The tree searches, the inserts and the distance counts are not
   rebuilt and are called at their addresses; trees1 (+0x5C) holds the chunk data, trees2 (+0x6C) the use counts. */
#include "engine/ExeImage.hpp"
#include "s4.h"
#include "io/CMapFile.hpp"

namespace io {

namespace {

/* the std::pair<key, value> given to an insert, and the std::pair<iterator, bool> it returns */
struct ChunkEntry {
    uint32_t key;
    void    *value;
};
struct InsertResult {
    MapNode *node;
    uint32_t inserted; /* the low byte */
};

/* lower_bound / upper_bound of a tree (thiscall: out, the key pointer; ret 8; returns out) */
typedef MapNode **(CC_THISCALL *BoundFn)(MapTree *, MapNode **, const uint32_t *);
/* map::insert (thiscall: out, the pair; ret 8; returns out) */
typedef InsertResult *(CC_THISCALL *InsertFn)(MapTree *, InsertResult *, const ChunkEntry *);
/* std::distance (cdecl: first, last, the counter, the iterator tag) */
typedef void (CC_CDECL *DistanceFn)(MapNode *, MapNode *, int *, uint32_t);

template <class F> F At(uintptr_t address) { return reinterpret_cast<F>(address); }

}

uint32_t CMapFile::ReleaseChunk(uint32_t id, uint32_t a)
{
    uint32_t key = ((a & 0xFFFF) << 16) + (id & 0xFFFF);
    MapNode *head = trees2.head;

    MapNode *found = nullptr;
    At<BoundFn>(EXE_ADDRESS(0x00406320))(&trees2, &found, &key);        /* lower_bound of trees2 */
    if (found == trees2.head || key < found->key)
        found = trees2.head;
    if (found == head)
        return static_cast<uint32_t>(reinterpret_cast<uintptr_t>(&found));

    /* --trees2[key] (the key exists, so the insert only finds it) */
    ChunkEntry entry = { key, nullptr };
    InsertResult result;
    At<InsertFn>(EXE_ADDRESS(0x00405500))(&trees2, &result, &entry);
    result.node->value = reinterpret_cast<void *>(reinterpret_cast<uintptr_t>(result.node->value) - 1);

    entry.key = key;
    entry.value = nullptr;
    At<InsertFn>(EXE_ADDRESS(0x00405500))(&trees2, &result, &entry);
    if (result.node->value != nullptr)
        return static_cast<uint32_t>(reinterpret_cast<uintptr_t>(&result));

    /* the last use: delete trees1[key], then erase the key from both trees */
    entry.key = key;
    entry.value = nullptr;
    At<InsertFn>(EXE_ADDRESS(0x00405190))(&trees1, &result, &entry);
    game_delete(result.node->value);

    MapNode *upper = nullptr;
    MapNode *lower = nullptr;
    MapNode **upperIt = At<BoundFn>(EXE_ADDRESS(0x00406650))(&trees1, &upper, &key); /* upper_bound of trees1 */
    MapNode **lowerIt = At<BoundFn>(EXE_ADDRESS(0x00406610))(&trees1, &lower, &key); /* lower_bound of trees1 */
    MapNode *const last1 = *upperIt;
    MapNode *const first1 = *lowerIt;
    int count = 0;
    At<DistanceFn>(EXE_ADDRESS(0x00406B10))(first1, last1, &count, key);
    MapNode *after = nullptr;
    trees1.EraseRange1(&after, first1, last1);

    MapNode **upper2It = At<BoundFn>(EXE_ADDRESS(0x004067D0))(&trees2, &upper, &key); /* upper_bound of trees2 */
    MapNode **lower2It = At<BoundFn>(EXE_ADDRESS(0x00406320))(&trees2, &lower, &key);
    MapNode *const first2 = *lower2It;
    MapNode *const last2 = *upper2It;
    count = 0;
    At<DistanceFn>(EXE_ADDRESS(0x00406B70))(first2, last2, &count, key);
    trees2.EraseRange2(&after, first2, last2);
    return static_cast<uint32_t>(reinterpret_cast<uintptr_t>(&after));
}

}

uint32_t CC_THISCALL S4R_CMapFile_ReleaseChunk(io::CMapFile *self, uint32_t id, uint32_t a)
{
    const uint32_t result = self->ReleaseChunk(id, a);
    S4R_NO_TAIL_JUMP();
    return result;
}
