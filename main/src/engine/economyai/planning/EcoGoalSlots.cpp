/*
 * EcoGoalSlots.cpp - the record of kind 3 of EconomyAI.dll (see EcoGoalSlots.hpp). Review, Update and SelectRequest are in
 * EcoGoalSlots_Step.cpp.
 */
#include "msvc6.h"
#include "engine/economyai/records/EcoDemandRecord.hpp"
#include "engine/economyai/sector/EcoSectorStorage.hpp"
#include "engine/economyai/sector/EcoStorageScoring.hpp"
#include "engine/economyai/planning/EcoGoalSlots.hpp"

namespace engine::economyai {

namespace {

constexpr int32_t kGoalSlotsRecordKind = 3;
constexpr int32_t kCentrePointCode = 0x15;
constexpr int32_t kDemandRecordSecondValue = 9;

/* the keys of the eleven records, in order */
const int32_t kRecordKeys[11] = {7, 0x20, 0x0E, 4, 0x12, 0x19, 0x1F, 0x1C, 0x1D, 0x1B, 8};

} /* namespace */

/* 0x19802F30 (thiscall, no arguments; ret 0; returns this). The exception frame, the store of the intermediate base table
 * 0x19816128 and the array constructor iterator (its element constructor and destructor do nothing) are not reproduced.
 * The destructor 0x19803240 only destroys the array of records with a destructor that does nothing. */
EcoGoalSlots::EcoGoalSlots()
{
    kind = kGoalSlotsRecordKind;
    gateValue = 0;
    subKind = 2;
    requestState = 2;
    requestBuildingId = 0;
    requestColumn = 0;
    acceptedBuildingCount = 0;
    for (uint32_t index = 0; index < 11; ++index)
        records[index].Initialize(kRecordKeys[index]);
    targetBuildingId = 0;
    for (int32_t &slot : fiveSlots)
        slot = 0;
    for (int32_t &slot : tenSlots)
        slot = 0;
}

/* 0x198034A0 (thiscall, no arguments; ret 0; returns al = 0):
 *   kindId = 0x1980DDC0(owner, 0x15); demand = new(0x70) ? demand(id, 9, 0x15, kindId, 0, 0) : 0;
 *   +0x20 = owner->AddRecord(demand); +0x14 = 1; return false. The exception frame is not reproduced. */
bool EcoGoalSlots::Execute()
{
    const int32_t kindId = EcoStorageScoring::CentrePointForCode(*owner, kCentrePointCode);
    void *block = operator new(sizeof(EcoDemandRecord));
    EcoDemandRecord *const demand =
        block != nullptr ? ::new (block) EcoDemandRecord(id, kDemandRecordSecondValue, kCentrePointCode, kindId, 0, 0) : nullptr;
    storedValue = owner->AddRecord(demand);
    subKind = 1;
    return false;
}

/* 0x19803530 (thiscall, ret 0): mov al,1; ret */
bool EcoGoalSlots::IsReadyToStart()
{
    return true;
}

/* 0x19803540 (thiscall, ret 0): push esi; mov esi,ecx; push 0; call 0x19803670; mov eax,[esi+0x58]; test; setne al; ret */
bool EcoGoalSlots::TryStart()
{
    Update(0);
    return gateValue != 0;
}

/* 0x19803560 (thiscall, one argument, ret 4):
 *   xor eax,eax; lea edx,[ecx+0x110]; loop over five dwords: the first zero entry takes the argument and eax is its index;
 *   when none is zero, eax is 5 and nothing is stored. */
int32_t EcoGoalSlots::StoreInFirstFreeFiveSlot(int32_t value)
{
    int32_t index = 0;
    while (index < 5 && fiveSlots[index] != 0)
        ++index;
    if (index < 5)
        fiveSlots[index] = value;
    return index;
}

/* 0x19803590 (thiscall, two arguments, ret 8): a found entry is cleared when the second argument's low byte is not 0;
 * al is 1 when the value was found, else 0. */
bool EcoGoalSlots::RemoveFromFiveSlots(int32_t value, uint8_t clearSlot)
{
    for (int32_t index = 0; index < 5; ++index) {
        if (fiveSlots[index] == value) {
            if (clearSlot != 0)
                fiveSlots[index] = 0;
            return true;
        }
    }
    return false;
}

/* 0x198035D0 (thiscall, one argument, ret 4): first zero entry of tenSlots takes the value; false when all ten are set */
bool EcoGoalSlots::StoreInFirstFreeTenSlot(int32_t value)
{
    for (int32_t index = 0; index < 10; ++index) {
        if (tenSlots[index] == 0) {
            tenSlots[index] = value;
            return true;
        }
    }
    return false;
}

/* 0x19803600 (thiscall, one argument, ret 4): true when value equals an entry of tenSlots */
bool EcoGoalSlots::ContainsInTenSlots(int32_t value)
{
    for (int32_t index = 0; index < 10; ++index) {
        if (tenSlots[index] == value)
            return true;
    }
    return false;
}

/* 0x19803630 (thiscall, one argument, ret 4): the matching entry of tenSlots is set to 0; true when found */
bool EcoGoalSlots::RemoveFromTenSlots(int32_t value)
{
    for (int32_t index = 0; index < 10; ++index) {
        if (tenSlots[index] == value) {
            tenSlots[index] = 0;
            return true;
        }
    }
    return false;
}

/* 0x19803C80 (thiscall, ret 0): xor al,al; ret */
bool EcoGoalSlots::ReturnsFalse()
{
    return false;
}

/* 0x19803C90 (thiscall, one argument, ret 4): the record keys are at +0x60, sixteen bytes apart; eleven records */
int32_t EcoGoalSlots::FindRecordIndex(int32_t key)
{
    for (int32_t index = 0; index < 11; ++index) {
        if (records[index].key == key)
            return index;
    }
    return 11;
}

} /* namespace engine::economyai */
