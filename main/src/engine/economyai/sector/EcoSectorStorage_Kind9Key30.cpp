/*
 * EcoSectorStorage_Kind9Key30.cpp - EcoSectorStorage::FindKind9Key30ByPackedPoint (0x1980DB30, EconomyAI.dll). Unlike
 * FindKind9ByPackedPoint (0x1980BA80), this scan walks the list by index (EcoNodeList::FindByIndex, 0x19802CC0) and returns the
 * key30 of the match, not the record. The names are guesses from the listing; the packed point test is the same.
 */
#include "msvc6.h"
#include "engine/economyai/nodes/EcoNode.hpp"
#include "engine/economyai/nodes/EcoNodeList.hpp"
#include "engine/economyai/sector/EcoSectorStorage.hpp"

namespace engine::economyai {

namespace {

/* the record kind searched (EcoNode::kind) and the stateFlag that excludes a record */
constexpr int32_t kPackedPointKind = 9;
constexpr int32_t kExcludedStateFlag = 3;

/* the packed point: x in the low 16 bits (zero extended), y in the high 16 bits (arithmetic shift) */
constexpr uint32_t kPackedPointLowMask = 0xFFFFu;
constexpr int32_t kPackedPointYShift = 16;

} /* namespace */

/* 0x1980DB30 (thiscall, two arguments: x, then y; ret 8; returns key30, or 0 when no record matches). */
int32_t EcoSectorStorage::FindKind9Key30ByPackedPoint(int32_t x, int32_t y)
{
    const int32_t count = records->count;
    for (int32_t index = 0; index < count; ++index) {
        EcoNode *node = reinterpret_cast<EcoNode *>(records->FindByIndex(index));
        if (node->stateFlag == kExcludedStateFlag)
            continue;
        if (node->kind != kPackedPointKind)
            continue;
        const uint32_t packedPoint = node->state44;
        if ((packedPoint & kPackedPointLowMask) != static_cast<uint32_t>(x))
            continue;
        if ((static_cast<int32_t>(packedPoint) >> kPackedPointYShift) != y)
            continue;
        return node->field30;
    }
    return 0;
}

/* hook thunk: 0x1980DB30 (thiscall, two arguments; ret 8; returns eax) */
int32_t CC_THISCALL S4R_EcoSectorStorage_FindKind9Key30ByPackedPoint(EcoSectorStorage *self, int32_t x, int32_t y)
{
    const int32_t result = self->FindKind9Key30ByPackedPoint(x, y);
    S4R_NO_TAIL_JUMP();
    return result;
}

} /* namespace engine::economyai */
