/*
 * EcoSectorStorage_Key54Pairs.cpp - EcoSectorStorage::CollectKind2PairsByKey54 (0x1980DAD0, EconomyAI.dll), the pair collector
 * of CollectRecordPairsWithinLimit. The names are guesses from the listing. The walk and the
 * exclusion test are the ones of CountKind2RecordsByKey54 (0x1980DB90): the records are walked from records->head by next.
 * The original's final call operator delete(0) (0x19814822) is kept; the listing makes it on every path.
 */
#include "msvc6.h"
#include "engine/economyai/nodes/EcoNodeList.hpp"
#include "engine/economyai/planning/EcoModeTask.hpp"
#include "engine/economyai/sector/EcoSectorStorage.hpp"
#include "engine/economyai/support/EconomyMemory.hpp"

namespace engine::economyai {

namespace {

/* the record kind collected here */
constexpr int32_t kCollectedKind = 2;

} /* namespace */

/* 0x1980DAD0 (thiscall, two arguments: key54, then the out pairs; ret 8; returns the count of pairs). For each matching record,
 * pairs[2n] = firstArgument and pairs[2n + 1] = secondArgument, and the dword after the pair is set to 0 (the list ends with it). The caller's
 * buffer must hold 2 * count + 1 dwords. */
int32_t EcoSectorStorage::CollectKind2PairsByKey54(int32_t key54, int32_t *pairs)
{
    int32_t pairCount = 0;
    for (EcoListNode *node = records->First(); node != nullptr; node = node->next) {
        const EcoSectorRecord *const record = static_cast<const EcoSectorRecord *>(node);
        if (record->subKind == EcoSectorRecord::kExcludedSubKind)
            continue;
        if (record->kind != kCollectedKind)
            continue;
        const EcoModeTask *const task = static_cast<const EcoModeTask *>(record);
        if (task->mode != key54)
            continue;
        pairs[2 * pairCount] = task->firstArgument;
        pairs[2 * pairCount + 1] = task->secondArgument;
        pairs[2 * pairCount + 2] = 0;
        ++pairCount;
    }
    EconomyDelete(nullptr);
    return pairCount;
}

} /* namespace engine::economyai */
