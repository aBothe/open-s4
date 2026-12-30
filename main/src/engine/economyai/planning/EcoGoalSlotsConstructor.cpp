/*
 * EcoGoalSlotsConstructor.cpp - 0x19802F30 of EconomyAI.dll (see EcoGoalSlotsConstructor.hpp). The object is a record of the
 * sector storage (kind 3), so its header words are written through EcoSectorRecord. The exception frame, the store of the
 * intermediate base table 0x19816128 and the array constructor iterator (its element constructor and destructor do nothing)
 * are not reproduced.
 */
#include "msvc6.h"
#include "engine/economyai/planning/EcoGoalSlotsConstructor.hpp"
#include "engine/economyai/sector/EcoSectorRecord.hpp"

namespace engine::economyai {

namespace {

constexpr uintptr_t kGoalSlotsVtableAddress = 0x19816110u;
constexpr int32_t kGoalSlotsRecordKind = 3;

/* the keys of the eleven records, in order */
const int32_t kRecordKeys[11] = {7, 0x20, 0x0E, 4, 0x12, 0x19, 0x1F, 0x1C, 0x1D, 0x1B, 8};

} /* namespace */

EcoGoalSlots *EcoGoalSlotsConstructor::Construct(EcoGoalSlots *slots)
{
    EcoSectorRecord *record = reinterpret_cast<EcoSectorRecord *>(slots);
    record->listNode.Construct();
    record->listNode.vtable = reinterpret_cast<void *>(kGoalSlotsVtableAddress);
    record->kind = kGoalSlotsRecordKind;
    slots->gateValue = 0;
    record->subKind = 2;
    record->key34 = 2;
    record->key3C = 0;
    record->value38 = 0;
    record->key30 = 0;
    for (uint32_t index = 0; index < 11; ++index)
        slots->records[index].Initialize(kRecordKeys[index]);
    slots->unmappedWordAt5C = 0;
    for (int32_t &slot : slots->fiveSlots)
        slot = 0;
    for (int32_t &slot : slots->tenSlots)
        slot = 0;
    return slots;
}

EcoGoalSlots *CC_THISCALL S4R_EcoGoalSlots_Construct(EcoGoalSlots *self)
{
    EcoGoalSlots *result = EcoGoalSlotsConstructor::Construct(self);
    S4R_NO_TAIL_JUMP();
    return result;
}

} /* namespace engine::economyai */
