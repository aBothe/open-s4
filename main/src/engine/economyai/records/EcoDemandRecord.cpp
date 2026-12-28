/*
 * EcoDemandRecord.cpp - EcoDemandRecord (vtable 0x19816220) of EconomyAI.dll. Names are guesses (see the header).
 * Callees outside this class are called by their original addresses; the destructor body 0x19807EF0 stays original.
 */
#include "engine/economyai/records/EcoDemandRecord.hpp"
#include "engine/economyai/support/EconomyMemory.hpp"

namespace engine::economyai {

namespace {

/* 0x19802C90 (thiscall, no argument; ret 0): base constructor of vtable 0x198160D0 */
using BaseConstructFn = void(CC_THISCALL *)(void *self);
/* 0x19811590 (thiscall, no argument; ret 0; the callee stores 0x19816298 and jumps to 0x198010A0): reset of the block */
using BlockResetFn = void(CC_THISCALL *)(void *self);
/* slot 0 of the pending object's vtable (its deleting destructor), thiscall with one argument (flags); ret 4 */
using SlotZeroDeleteFn = void *(CC_THISCALL *)(void *self, uint32_t flags);
/* 0x1980A7C0 (thiscall, no argument; ret 0; returns eax): owner query, the owner's first word is the object */
using OwnerQueryFn = int32_t(CC_THISCALL *)(void *self);
/* 0x1980A7D0 (thiscall, one argument; ret 4; returns eax): owner update */
using OwnerUpdateFn = int32_t(CC_THISCALL *)(void *self, int32_t value);
/* 0x1980A820 (thiscall, one argument; ret 4): owner step */
using OwnerStepFn = int32_t(CC_THISCALL *)(void *self, int32_t value);
/* 0x1980F5B0 (thiscall, two arguments; ret 8): owner action */
using OwnerActionFn = int32_t(CC_THISCALL *)(void *self, int32_t first, int32_t second);
/* 0x1980FC30 (thiscall, one argument; ret 4; returns al): owner accepts the identifier */
using OwnerAcceptFn = uint8_t(CC_THISCALL *)(void *self, int32_t value);

void CallBaseConstruct(void *self)
{
    reinterpret_cast<BaseConstructFn>(static_cast<uintptr_t>(0x19802C90u))(self);
}

void CallBlockReset(void *self)
{
    reinterpret_cast<BlockResetFn>(static_cast<uintptr_t>(0x19811590u))(self);
}

/* the pending object's slot 0 (the vtable word of the object, then its first entry), called with flags 1 */
void CallPendingDelete(void *pending)
{
    void *vtable = *static_cast<void **>(pending);
    void *slotZero = *static_cast<void **>(vtable);
    reinterpret_cast<SlotZeroDeleteFn>(slotZero)(pending, 1u);
}

int32_t CallOwnerQuery(void *self)
{
    return reinterpret_cast<OwnerQueryFn>(static_cast<uintptr_t>(0x1980A7C0u))(self);
}

int32_t CallOwnerUpdate(void *self, int32_t value)
{
    return reinterpret_cast<OwnerUpdateFn>(static_cast<uintptr_t>(0x1980A7D0u))(self, value);
}

int32_t CallOwnerStep(void *self, int32_t value)
{
    return reinterpret_cast<OwnerStepFn>(static_cast<uintptr_t>(0x1980A820u))(self, value);
}

int32_t CallOwnerAction(void *self, int32_t first, int32_t second)
{
    return reinterpret_cast<OwnerActionFn>(static_cast<uintptr_t>(0x1980F5B0u))(self, first, second);
}

uint8_t CallOwnerAccept(void *self, int32_t value)
{
    return reinterpret_cast<OwnerAcceptFn>(static_cast<uintptr_t>(0x1980FC30u))(self, value);
}

/* the vtable address the constructor stores (the original table at 0x19816220) */
void *VtableAddress()
{
    return reinterpret_cast<void *>(static_cast<uintptr_t>(0x19816220u));
}

} /* namespace */

/* 0x19807E60 (thiscall, six arguments; ret 0x18; returns this): base constructor, then the vtable and the fields */
EcoDemandRecord *EcoDemandRecord::Construct(int32_t argumentOne, int32_t argumentTwo, int32_t argumentThree,
                                            int32_t argumentFour, int32_t argumentFive, int32_t argumentSix)
{
    CallBaseConstruct(this);
    vtableAddress = VtableAddress();
    mode = 0;
    pendingObject = nullptr;
    limit = 10;
    state = 2;
    firstValue = argumentOne;
    flagByte = 0;
    auxiliaryBlock = nullptr;
    auxiliaryFlag = 0;
    pathList = nullptr;
    for (int32_t &slot : pathListSlotsRest)
        slot = 0;
    secondValue = argumentTwo;
    thirdValue = argumentThree;
    fourthValue = argumentFour;
    fifthValue = argumentFive;
    fifthValueCopy = argumentFive;
    sixthValue = argumentSix;
    return this;
}

/* 0x19807ED0 (thiscall, one argument: flags; ret 4; returns this): body, then the block itself when bit 0 is set */
EcoDemandRecord *EcoDemandRecord::DeletingDestructor(uint32_t flags)
{
    DestructBody();
    if ((flags & 1u) != 0)
        EconomyDelete(this);
    return this;
}

/* 0x19807EF0 (thiscall, ret 0): the original's frame (fs:[0] of the body) is not reproduced: only the cleanup of an
 * exception that escapes the body would differ. */
void EcoDemandRecord::DestructBody()
{
    vtableAddress = reinterpret_cast<void *>(static_cast<uintptr_t>(0x19816220u));
    if (pendingObject != nullptr)
        CallPendingDelete(pendingObject);
    void *block = auxiliaryBlock;
    if (block != nullptr) {
        CallBlockReset(block);
        EconomyDelete(block);
    }
    vtableAddress = reinterpret_cast<void *>(static_cast<uintptr_t>(0x198160D0u));
}

/* 0x19807F60 (thiscall, ret 0; returns al): owner query, identifier check, pending object and owner acceptance */
bool EcoDemandRecord::VerifyOwnerIdentifier()
{
    void *ownerFirstWord = *static_cast<void **>(ownerObject);
    int32_t queried = CallOwnerQuery(ownerFirstWord);
    if (queried == 0) {
        CallOwnerUpdate(ownerFirstWord, identifier);
    } else if (queried != identifier) {
        failureFlag = 1;
        return false;
    }
    if (pendingObject != nullptr) {
        failureFlag = 1;
        return false;
    }
    if (CallOwnerAccept(ownerObject, identifier) == 0) {
        failureFlag = 1;
        return false;
    }
    return true;
}

/* 0x19808230 (thiscall, ret 0; returns al): mode 1 and mode 2 advance the owner; other modes keep the state */
bool EcoDemandRecord::AdvanceState()
{
    if (mode == 1) {
        state = 3;
        CallOwnerStep(*static_cast<void **>(ownerObject), identifier);
        CallOwnerAction(ownerObject, firstValue, 0);
        return false;
    }
    if (mode == 2) {
        CallOwnerAction(ownerObject, firstValue, 1);
        CallOwnerStep(*static_cast<void **>(ownerObject), identifier);
        state = 3;
        return false;
    }
    return true;
}

/* 0x198082A0 (thiscall, ret 0; returns al): the owner accepts the identifier */
bool EcoDemandRecord::IsOwnerAcceptingIdentifier()
{
    return CallOwnerAccept(ownerObject, identifier) != 0;
}

/* hook thunks: the calling convention and the stack cleanup of each original; S4R_NO_TAIL_JUMP keeps the ret visible */
EcoDemandRecord *CC_THISCALL S4R_EcoDemandRecord_Construct(EcoDemandRecord *self, int32_t firstValue, int32_t secondValue,
                                                           int32_t thirdValue, int32_t fourthValue, int32_t fifthValue,
                                                           int32_t sixthValue)
{
    EcoDemandRecord *result = self->Construct(firstValue, secondValue, thirdValue, fourthValue, fifthValue, sixthValue);
    S4R_NO_TAIL_JUMP();
    return result;
}

EcoDemandRecord *CC_THISCALL S4R_EcoDemandRecord_DeletingDestructor(EcoDemandRecord *self, uint32_t flags)
{
    EcoDemandRecord *result = self->DeletingDestructor(flags);
    S4R_NO_TAIL_JUMP();
    return result;
}

void CC_THISCALL S4R_EcoDemandRecord_DestructBody(EcoDemandRecord *self)
{
    self->DestructBody();
    S4R_NO_TAIL_JUMP();
}

bool CC_THISCALL S4R_EcoDemandRecord_VerifyOwnerIdentifier(EcoDemandRecord *self)
{
    bool result = self->VerifyOwnerIdentifier();
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_EcoDemandRecord_AdvanceState(EcoDemandRecord *self)
{
    bool result = self->AdvanceState();
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_EcoDemandRecord_IsOwnerAcceptingIdentifier(EcoDemandRecord *self)
{
    bool result = self->IsOwnerAcceptingIdentifier();
    S4R_NO_TAIL_JUMP();
    return result;
}

} /* namespace engine::economyai */
