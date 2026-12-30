/*
 * EcoTransferRecord.cpp - the record of kind 12 of EconomyAI.dll (see EcoTransferRecord.hpp).
 */
#include "engine/economyai/records/EcoTransferRecord.hpp"
#include "engine/economyai/nodes/EcoNodeRegistry.hpp"
#include "engine/economyai/sector/EcoSectorStorage.hpp"
#include "engine/economyai/support/EconomyMemory.hpp"

namespace engine::economyai {

/* 0x198086F0 (thiscall, one argument; ret 4; returns this): only the low byte of the argument is stored at +0x3C.
 * The copy loop of the original runs from [+0x44] to [+0x44] (the same register holds both), so it never runs. */
EcoTransferRecord::EcoTransferRecord(uint32_t argumentValue)
{
    pendingPoints.alloc = static_cast<uint8_t>(argumentValue);
    pendingPoints.first = nullptr;
    pendingPoints.last = nullptr;
    pendingPoints.end = nullptr;
    kind = 0xC;
    subKind = 2;
    value = static_cast<int32_t>(argumentValue);
    phase = 2;
    unknown34 = 0;
    completedByte = 1;
    completionFlag = 0;
    pendingPoints.last = pendingPoints.first;
}

/* 0x19808770 (thiscall, no arguments; ret 0; eax 0): manager slot 4 (value); the pending vector is erased, freed and zeroed
 * (operator delete is called even for a null block). The exception frame is not reproduced. */
EcoTransferRecord::~EcoTransferRecord()
{
    owner->parent->evaluatorObject->Slot4(static_cast<uint32_t>(value));
    pendingPoints.last = pendingPoints.first;
    EconomyDelete(pendingPoints.first);
    pendingPoints.first = nullptr;
    pendingPoints.last = nullptr;
    pendingPoints.end = nullptr;
}

/* 0x19808810 (thiscall, ret 0; returns al): no completion flag -> false; phase 1 -> state 3, false; phase 2 -> true */
bool EcoTransferRecord::Review()
{
    if (completionFlag == 0)
        return false;
    if (phase == 1) {
        subKind = kExcludedSubKind;
        return false;
    }
    if (phase == 2)
        return true;
    subKind = 1;
    return false;
}

/* 0x19808E90 (thiscall, ret 0; returns al): when phase == 1, slot 4 of the manager with value, state 3, false; else true */
bool EcoTransferRecord::IsReadyToStart()
{
    if (phase != 1)
        return true;
    owner->parent->evaluatorObject->Slot4(static_cast<uint32_t>(value));
    subKind = kExcludedSubKind;
    return false;
}

/* 0x19808EC0 (thiscall, ret 0; returns al = 0): when the registry's id lists do not hold value, slot 4 of the manager and
 * state 3 */
bool EcoTransferRecord::TryStart()
{
    if (!reinterpret_cast<EcoNodeRegistry *>(owner)->ContainsIdInIdLists(value)) {
        owner->parent->evaluatorObject->Slot4(static_cast<uint32_t>(value));
        subKind = kExcludedSubKind;
    }
    return false;
}

} /* namespace engine::economyai */
