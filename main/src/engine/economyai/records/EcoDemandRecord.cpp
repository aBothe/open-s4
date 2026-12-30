/*
 * EcoDemandRecord.cpp - the record of kind 10 of EconomyAI.dll (see EcoDemandRecord.hpp). Slot 3 is in
 * EcoDemandRecord_Plan.cpp.
 */
#include "engine/economyai/records/EcoDemandRecord.hpp"
#include "engine/economyai/nodes/EcoKeyedListNode.hpp"
#include "engine/economyai/nodes/EcoNodeRegistry.hpp"
#include "engine/economyai/sector/EcoSectorPlanner.hpp"
#include "engine/economyai/sector/EcoSectorStorage.hpp"
#include "engine/economyai/support/EconomyMemory.hpp"

namespace engine::economyai {

namespace {

/* the owner's first word, the object that 0x1980A7C0, 0x1980A7D0 and 0x1980A820 run on */
EcoSectorStorage *FirstWordOf(const EcoSectorStorage *owner)
{
    return reinterpret_cast<EcoSectorStorage *>(static_cast<uintptr_t>(owner->keyAtZero));
}

} /* namespace */

/* 0x19807E60 (thiscall, six arguments; ret 0x18; returns this): base constructor, then the vtable and the fields */
EcoDemandRecord::EcoDemandRecord(int32_t argumentOne, int32_t argumentTwo, int32_t argumentThree, int32_t argumentFour,
                                 int32_t argumentFive, int32_t argumentSix)
{
    mode = 0;
    pendingObject = nullptr;
    kind = 10;
    subKind = 2;
    storedValue = argumentOne;
    flagByte = 0;
    auxiliaryBlock = nullptr;
    auxiliaryFlag = 0;
    for (int32_t &code : requiredCodes)
        code = 0;
    secondValue = argumentTwo;
    thirdValue = argumentThree;
    fourthValue = argumentFour;
    fifthValue = argumentFive;
    fifthValueCopy = argumentFive;
    sixthValue = argumentSix;
}

/* 0x19807EF0 (thiscall, ret 0): the original's frame (fs:[0] of the body) is not reproduced: only the cleanup of an
 * exception that escapes the body would differ. The pending object is deleted through its slot 0 with flag 1. */
EcoDemandRecord::~EcoDemandRecord()
{
    if (pendingObject != nullptr)
        delete pendingObject;
    if (auxiliaryBlock != nullptr) {
        auxiliaryBlock->DestroyBody();
        EconomyDelete(auxiliaryBlock);
    }
}

/* 0x19807F60 (thiscall, ret 0; returns al): owner query, identifier check, pending object and owner acceptance */
bool EcoDemandRecord::Review()
{
    EcoSectorStorage *const ownerFirstWord = FirstWordOf(owner);
    const int32_t queried = static_cast<int32_t>(ownerFirstWord->SecondArgument());
    if (queried == 0) {
        ownerFirstWord->TryClaimSecondArgument(static_cast<uint32_t>(id));
    } else if (queried != id) {
        continueScanFlag = 1;
        return false;
    }
    if (pendingObject != nullptr) {
        continueScanFlag = 1;
        return false;
    }
    if (reinterpret_cast<EcoNodeRegistry *>(owner)->NoUnclaimedKindBNodeWith(id) == 0) {
        continueScanFlag = 1;
        return false;
    }
    return true;
}

/* 0x19808230 (thiscall, ret 0; returns al): mode 1 and mode 2 advance the owner; other modes keep the state */
bool EcoDemandRecord::IsReadyToStart()
{
    EcoNodeRegistry *const registry = reinterpret_cast<EcoNodeRegistry *>(owner);
    if (mode == 1) {
        subKind = kExcludedSubKind;
        FirstWordOf(owner)->ResetWhenSecondArgumentIs(static_cast<uint32_t>(id));
        registry->SetNodeStateFromFlag(storedValue, 0);
        return false;
    }
    if (mode == 2) {
        registry->SetNodeStateFromFlag(storedValue, 1);
        FirstWordOf(owner)->ResetWhenSecondArgumentIs(static_cast<uint32_t>(id));
        subKind = kExcludedSubKind;
        return false;
    }
    return true;
}

/* 0x198082A0 (thiscall, ret 0; returns al): the owner accepts the identifier */
bool EcoDemandRecord::TryStart()
{
    return reinterpret_cast<EcoNodeRegistry *>(owner)->NoUnclaimedKindBNodeWith(id) != 0;
}

} /* namespace engine::economyai */
