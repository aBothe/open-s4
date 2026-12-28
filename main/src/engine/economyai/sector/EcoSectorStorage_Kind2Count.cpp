/*
 * EcoSectorStorage_Kind2Count.cpp - the count of kind 2 records by their +0x54 entry (EconomyAI.dll, 0x1980DB90). Ported here:
 * 0x1980DB90. StatusCode and the other ported functions of EcoSectorStorage_KeyScans.cpp call it by its address.
 */
#include "msvc6.h"
#include "engine/economyai/nodes/EcoNode.hpp"
#include "engine/economyai/nodes/EcoNodeList.hpp"
#include "engine/economyai/sector/EcoSectorStorage.hpp"

namespace engine::economyai {

namespace {

/* the record kind counted here (EcoNode::kind) and the stateFlag that excludes a record (the "excluded" test of the listing) */
constexpr int32_t kCountedKind = 2;
constexpr int32_t kExcludedStateFlag = 3;

} /* namespace */

/* 0x1980DB90 (thiscall, one argument: key54; ret 4; returns eax): counts the records of the list (records, head at +0) whose
 * stateFlag is not kExcludedStateFlag, whose kind is kCountedKind and whose field54 equals key54. */
int32_t EcoSectorStorage::CountKind2RecordsByKey54(int32_t key54)
{
    int32_t count = 0;
    for (EcoNode *node = records->head; node != nullptr; node = node->next) {
        if (node->stateFlag == kExcludedStateFlag)
            continue;
        if (node->kind != kCountedKind)
            continue;
        if (node->field54 == key54)
            ++count;
    }
    return count;
}

/* hook thunk: 0x1980DB90 (thiscall, one argument; ret 4; returns eax) */
int32_t CC_THISCALL S4R_EcoSectorStorage_CountKind2RecordsByKey54(EcoSectorStorage *self, int32_t key54)
{
    const int32_t result = self->CountKind2RecordsByKey54(key54);
    S4R_NO_TAIL_JUMP();
    return result;
}

} /* namespace engine::economyai */
