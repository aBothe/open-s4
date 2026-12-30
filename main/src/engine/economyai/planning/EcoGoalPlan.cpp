/*
 * EcoGoalPlan.cpp - the record of kind 7 of EconomyAI.dll (see EcoGoalPlan.hpp). The exception frames of the listings are not
 * reproduced.
 */
#include "msvc6.h"
#include "engine/economyai/planning/EcoGoalPlan.hpp"
#include "engine/economyai/records/EcoDemandRecord.hpp"
#include "engine/economyai/sector/EcoSectorStorage.hpp"

namespace engine::economyai {

namespace {

/* the kind of the demand record that Execute adds (the second value of its constructor) */
constexpr int32_t kDemandChildKind = 0x0B;

} /* namespace */

/* 0x19804740 (thiscall, three arguments, ret 0xC; returns this):
 *   call 0x19802C90; the first argument is stored at +0x20 (dword), its low byte at +0x30 and +0x40; the second at +0x50, the
 *   third at +0x58; +0x2C, +0x34, +0x38, +0x3C, +0x44, +0x48, +0x4C, +0x5C, +0x60, +0x68, +0x6C = 0; +0x10 = 7; +0x14 = 2;
 *   vtable 0x19816170; mov eax,esi; ret 0xC */
EcoGoalPlan::EcoGoalPlan(int32_t firstValue, int32_t secondValue, int32_t thirdValue)
{
    storedValue = firstValue;
    firstVector.allocator = static_cast<uint8_t>(firstValue);
    secondVector.allocator = static_cast<uint8_t>(firstValue);
    secondArgument = secondValue;
    thirdArgument = thirdValue;
    candidates = nullptr;
    firstVector.begin = nullptr;
    firstVector.end = nullptr;
    firstVector.capacityEnd = nullptr;
    secondVector.begin = nullptr;
    secondVector.end = nullptr;
    secondVector.capacityEnd = nullptr;
    unmappedWordAt5C = 0;
    unmappedWordAt60 = 0;
    threshold = 0;
    planState = 0;
    kind = 7;
    subKind = 2;
}

/* 0x19804F50 (thiscall, no arguments; ret 0; returns 1 in eax):
 *   block = operator new(0x70); child = block ? demand(id, 0x0B, +0x58, 0, 0, 0) : 0;
 *   +0x54 = owner->AddRecordWithValue(child, id); +0x14 = 1; return 1 */
bool EcoGoalPlan::Execute()
{
    void *const block = operator new(sizeof(EcoDemandRecord));
    EcoDemandRecord *const child =
        block != nullptr ? ::new (block) EcoDemandRecord(id, kDemandChildKind, thirdArgument, 0, 0, 0) : nullptr;
    demandRecordId = owner->AddRecordWithValue(child, id);
    subKind = 1;
    return true;
}

/* 0x19804FD0 (thiscall, ret 0): mov al,1; ret */
bool EcoGoalPlan::IsReadyToStart()
{
    return true;
}

} /* namespace engine::economyai */
