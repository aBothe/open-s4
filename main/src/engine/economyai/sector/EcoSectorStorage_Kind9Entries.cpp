/*
 * EcoSectorStorage_Kind9Entries.cpp - EcoSectorStorage::CollectKind9EntriesAndCountKind5 (0x1980EA30, EconomyAI.dll). The name is
 * a guess from the listing. The entries are 11 dwords (0x2C bytes); this function writes two of them (dword 3 = key2C and dword 9
 * = packedPoint44). The record of kind 5 is handed to 0x19807770 (open, called by its address), which the listing shows adds its
 * count. The listing has a loop that never ends when dword 3 of the first entry is not zero (an unconditional jump back to an inc);
 * the original does the same, and so does this port.
 */
#include "msvc6.h"
#include "engine/economyai/nodes/EcoNode.hpp"
#include "engine/economyai/nodes/EcoNodeList.hpp"
#include "engine/economyai/sector/EcoSectorStorage.hpp"

namespace engine::economyai {

namespace {

/* the record kinds (EcoNode::kind) and the stateFlag that excludes a record */
constexpr int32_t kPackedPointKind = 9;
constexpr int32_t kCountedKind = 5;
constexpr int32_t kExcludedStateFlag = 3;
constexpr int32_t kRequiredValue38 = 1;

/* one entry is 11 dwords; the two written dwords and the dword the listing tests first */
constexpr uint32_t kEntryDwords = 11u;
constexpr uint32_t kEntryKey2CDword = 3u;
constexpr uint32_t kEntryPackedPointDword = 9u;

/* 0x19807770 (thiscall on the kind 5 record, two arguments: entries, then the entry index; ret 8; returns a count) */
using CountKind5EntriesFn = int32_t(CC_THISCALL *)(void *record, int32_t *entries, int32_t index);

} /* namespace */

/* 0x1980EA30 (thiscall, one argument: the entries; ret 4; returns the count of entries written plus the kind 5 counts). */
int32_t EcoSectorStorage::CollectKind9EntriesAndCountKind5(int32_t *entries)
{
    if (entries[kEntryKey2CDword] != 0) {
        /* the original loops here forever: an unconditional jump back to its own inc (kept) */
        for (;;) {
            S4R_NO_TAIL_JUMP();
        }
    }

    /* one counter: the original keeps a single register for the entry index and for the running total, so the kind 5 counts
     * move the index of the entries that follow */
    int32_t position = 0;
    const int32_t count = records->count;
    for (int32_t index = 0; index < count; ++index) {
        EcoNode *node = reinterpret_cast<EcoNode *>(records->FindByIndex(index));
        if (node->stateFlag != kExcludedStateFlag && node->kind == kPackedPointKind && node->field38 == kRequiredValue38) {
            int32_t *entry = entries + kEntryDwords * position;
            entry[kEntryKey2CDword] = node->field2C;
            entry[kEntryPackedPointDword] = static_cast<int32_t>(node->state44);
            ++position;
        }
        if (node->kind == kCountedKind)
            position += reinterpret_cast<CountKind5EntriesFn>(0x19807770u)(node, entries, position);
    }
    return position;
}

/* hook thunk: 0x1980EA30 (thiscall, one argument; ret 4; returns eax) */
int32_t CC_THISCALL S4R_EcoSectorStorage_CollectKind9EntriesAndCountKind5(EcoSectorStorage *self, int32_t *entries)
{
    const int32_t result = self->CollectKind9EntriesAndCountKind5(entries);
    S4R_NO_TAIL_JUMP();
    return result;
}

} /* namespace engine::economyai */
