/*
 * EcoSectorStorage_Key54Pairs.cpp - EcoSectorStorage::CollectKind2PairsByKey54 (0x1980DAD0, EconomyAI.dll), the pair collector
 * that CollectRecordPairsWithinLimit calls through its address. The names are guesses from the listing. The walk and the
 * exclusion test are the ones of CountKind2RecordsByKey54 (0x1980DB90): records are read through records->head and next.
 * The original's final call operator delete(0) (0x19814822) is kept; the listing makes it on every path.
 */
#include "msvc6.h"
#include "engine/economyai/nodes/EcoNode.hpp"
#include "engine/economyai/nodes/EcoNodeList.hpp"
#include "engine/economyai/sector/EcoSectorStorage.hpp"
#include "engine/economyai/support/EconomyMemory.hpp"

namespace engine::economyai {

namespace {

/* the record kind collected here (EcoNode::kind) and the stateFlag that excludes a record */
constexpr int32_t kCollectedKind = 2;
constexpr int32_t kExcludedStateFlag = 3;

} /* namespace */

/* 0x1980DAD0 (thiscall, two arguments: key54, then the out pairs; ret 8; returns the count of pairs). For each matching record,
 * pairs[2n] = field2C and pairs[2n + 1] = field30, and the dword after the pair is set to 0 (the list ends with it). The caller's
 * buffer must hold 2 * count + 1 dwords. */
int32_t EcoSectorStorage::CollectKind2PairsByKey54(int32_t key54, int32_t *pairs)
{
    int32_t pairCount = 0;
    for (EcoNode *node = records->head; node != nullptr; node = node->next) {
        if (node->stateFlag == kExcludedStateFlag)
            continue;
        if (node->kind != kCollectedKind)
            continue;
        if (node->field54 != key54)
            continue;
        pairs[2 * pairCount] = node->field2C;
        pairs[2 * pairCount + 1] = node->field30;
        pairs[2 * pairCount + 2] = 0;
        ++pairCount;
    }
    EconomyDelete(nullptr);
    return pairCount;
}

/* hook thunk: 0x1980DAD0 (thiscall, two arguments; ret 8; returns eax) */
int32_t CC_THISCALL S4R_EcoSectorStorage_CollectKind2PairsByKey54(EcoSectorStorage *self, int32_t key54, int32_t *pairs)
{
    const int32_t result = self->CollectKind2PairsByKey54(key54, pairs);
    S4R_NO_TAIL_JUMP();
    return result;
}

} /* namespace engine::economyai */
