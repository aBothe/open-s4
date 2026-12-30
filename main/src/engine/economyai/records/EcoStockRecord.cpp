/*
 * EcoStockRecord.cpp - the record of kind 11 of EconomyAI.dll (see EcoStockRecord.hpp). Slot 3 is in EcoStockRecord_Plan.cpp.
 */
#include "engine/economyai/records/EcoStockRecord.hpp"
#include "engine/economyai/nodes/EcoNodeRegistry.hpp"
#include "engine/economyai/sector/EcoSectorPlanner.hpp"
#include "engine/economyai/sector/EcoSectorStorage.hpp"
#include "engine/economyai/support/EconomyMemory.hpp"

namespace engine::economyai {

/* 0x198082C0 (thiscall, eight arguments; ret 0x20; returns this): base constructor, the vtable 0x19816238 and the fields,
 * then 0x19813B00 initialises the zeroed slots from the subobject and this record. The exception frame is not reproduced. */
EcoStockRecord::EcoStockRecord(EcoSectorPlanner *subobjectArgument, int32_t valueArgument, int32_t thirdArgument,
                               int32_t fourthArgument, int32_t fifthArgument, int32_t sixthArgument, int32_t seventhArgument,
                               void *auxiliaryArgument)
{
    kind = 0xB;
    subKind = 2;
    storedValue = valueArgument;
    this->thirdArgument = thirdArgument;
    this->fourthArgument = fourthArgument;
    this->fifthArgument = fifthArgument;
    this->sixthArgument = sixthArgument;
    this->seventhArgument = seventhArgument;
    unknownCounter = 0;
    pendingObject = nullptr;
    subobject = subobjectArgument;
    auxiliaryBlock = auxiliaryArgument;
    for (int32_t &slot : zeroedSlots)
        slot = 0;
    subobject->FillRequiredCodes(this, zeroedSlots);
    flagByte = 0;
}

/* 0x19808390 (thiscall, ret 0): frees the auxiliary block (its destructor 0x19802130 is empty) */
EcoStockRecord::~EcoStockRecord()
{
    if (auxiliaryBlock != nullptr)
        EconomyDelete(auxiliaryBlock);
}

/* 0x198083F0 (thiscall, ret 0; returns al): owner lookup equals the owner query, no pending object, owner accepts */
bool EcoStockRecord::Review()
{
    EcoNodeRegistry *const registry = reinterpret_cast<EcoNodeRegistry *>(owner);
    const uint32_t looked = static_cast<uint32_t>(registry->FollowKindBChainId(id));
    const uint32_t queried =
        reinterpret_cast<EcoSectorStorage *>(static_cast<uintptr_t>(owner->keyAtZero))->SecondArgument();
    if (queried != looked) {
        continueScanFlag = 1;
        return false;
    }
    if (pendingObject != nullptr) {
        continueScanFlag = 1;
        return false;
    }
    if (registry->NoUnclaimedKindBNodeWith(id) == 0) {
        continueScanFlag = 1;
        return false;
    }
    return true;
}

/* 0x19808640 (thiscall, ret 0; returns al): a lookup result of 0 moves the state to 3 */
bool EcoStockRecord::IsReadyToStart()
{
    if (reinterpret_cast<EcoNodeRegistry *>(owner)->FollowKindBChainId(storedValue) != 0)
        return true;
    subKind = kExcludedSubKind;
    return false;
}

/* 0x19808670 (thiscall, ret 0; returns al): the owner accepts the identifier and no pending object exists */
bool EcoStockRecord::TryStart()
{
    if (reinterpret_cast<EcoNodeRegistry *>(owner)->NoUnclaimedKindBNodeWith(id) == 0)
        return false;
    return pendingObject == nullptr;
}

} /* namespace engine::economyai */
