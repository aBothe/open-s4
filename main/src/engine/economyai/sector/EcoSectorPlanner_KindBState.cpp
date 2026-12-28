/*
 * EcoSectorPlanner_KindBState.cpp - 0x19813AA0 of EconomyAI.dll (EcoSectorPlanner::ReadKindBNodeState, a name guess). The
 * function is slot 10 of the 0x19816298 table (slot 15 of the 0x19816284 table). Listing, arguments count (+8) and request (+0x10):
 *   if count < 4 return 0; if count > 5 and count != 8 return 0;
 *   id = registry(+0x2C)->FindIdOfKindBNode(+0x1C, count, request->key, request->firstValue, request->secondValue, request->thirdValue);
 *   if id == 0 return 0; return registry(+0x2C)->ReadNodeReference(id);
 * The registry is a pointer kept in an int32 field (see EcoSectorPlanner.hpp).
 */
#include <stdint.h>
#include "msvc6.h"
#include "engine/economyai/sector/EcoSectorPlanner.hpp"
#include "engine/economyai/planning/EcoPlanRequest.hpp"
#include "engine/economyai/nodes/EcoNodeRegistry.hpp"

namespace engine::economyai {

/* 0x19813AA0 (thiscall, two arguments: count, request; ret 8; returns eax) */
int32_t EcoSectorPlanner::ReadKindBNodeState(int32_t count, const EcoPlanRequest *request)
{
    constexpr int32_t kMinimumCount = 4;
    constexpr int32_t kLastCountBeforeGap = 5;
    constexpr int32_t kEightCount = 8;
    if (count < kMinimumCount || (count > kLastCountBeforeGap && count != kEightCount))
        return 0;

    EcoNodeRegistry *registry = reinterpret_cast<EcoNodeRegistry *>(static_cast<uintptr_t>(static_cast<uint32_t>(valueOne)));
    const int32_t nodeId = registry->FindIdOfKindBNode(configuredValue, count, request->key, request->firstValue,
                                                       request->secondValue, request->thirdValue);
    if (nodeId == 0)
        return 0;
    return registry->ReadNodeReference(nodeId);
}

/* 0x19813AA0 thunk: thiscall, two arguments, ret 8 */
int32_t CC_THISCALL S4R_EcoSectorPlanner_ReadKindBNodeState(EcoSectorPlanner *self, int32_t count, const EcoPlanRequest *request)
{
    const int32_t result = self->ReadKindBNodeState(count, request);
    S4R_NO_TAIL_JUMP();
    return result;
}

} /* namespace engine::economyai */
