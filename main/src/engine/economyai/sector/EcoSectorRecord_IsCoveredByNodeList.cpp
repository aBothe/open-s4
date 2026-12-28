/*
 * EcoSectorRecord_IsCoveredByNodeList.cpp - EcoSectorRecord::IsCoveredByNodeList (0x19807710), the kind 5 node-list test.
 */
#include <stdint.h>
#include "msvc6.h"
#include "engine/economyai/records/EcoAllocatedRecord.hpp"
#include "engine/economyai/records/EcoCounterRecord.hpp"
#include "engine/economyai/sector/EcoSectorRecord.hpp"

namespace engine::economyai {

/* 0x19807710 (thiscall, two arguments: firstValue, secondValue; ret 8; returns al):
 *   list = key54 (read as an EcoAllocatedRecord that holds the node list); for index in 0 .. list.count - 1:
 *     node = list.NodeAtPosition(index) (0x19813FF0); if node != 0 and firstValue - node.first < 1
 *     and secondValue - node.second < 1 then return true.
 *   return false. */
bool EcoSectorRecord::IsCoveredByNodeList(int32_t firstValue, int32_t secondValue)
{
    EcoAllocatedRecord *list = reinterpret_cast<EcoAllocatedRecord *>(static_cast<uintptr_t>(static_cast<uint32_t>(key54)));
    const int32_t count = static_cast<int32_t>(list->zeroedFieldA);
    for (int32_t index = 0; index < count; ++index) {
        const EcoCounterRecord *node = reinterpret_cast<const EcoCounterRecord *>(list->NodeAtPosition(index));
        if (node == nullptr)
            continue;
        if (firstValue - node->firstValue < 1 && secondValue - node->secondValue < 1)
            return true;
    }
    return false;
}

bool CC_THISCALL S4R_EcoSectorRecord_IsCoveredByNodeList(EcoSectorRecord *self, int32_t firstValue, int32_t secondValue)
{
    const bool result = self->IsCoveredByNodeList(firstValue, secondValue);
    S4R_NO_TAIL_JUMP();
    return result;
}

} /* namespace engine::economyai */
