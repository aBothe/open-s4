/*
 * EcoStockRecord.cpp - EcoStockRecord (vtable 0x19816238) of EconomyAI.dll. Names are guesses (see the header).
 * Callees outside this class are called by their original addresses.
 */
#include "engine/economyai/records/EcoStockRecord.hpp"
#include "engine/economyai/support/EconomyMemory.hpp"

namespace engine::economyai {

namespace {

/* 0x1980F820 (thiscall, one argument; ret 4; returns eax): owner lookup of the identifier */
using OwnerLookupFn = uint32_t(CC_THISCALL *)(void *self, int32_t value);
/* 0x1980A7C0 (thiscall, no argument; ret 0; returns eax): owner query, called with the owner's first word */
using OwnerQueryFn = int32_t(CC_THISCALL *)(void *self);
/* 0x1980FC30 (thiscall, one argument; ret 4; returns al): owner accepts the identifier */
using OwnerAcceptFn = uint8_t(CC_THISCALL *)(void *self, int32_t value);
/* 0x19802130 (thiscall, no argument; ret 0): reset of the auxiliary block, called before it is freed */
using AuxiliaryResetFn = void(CC_THISCALL *)(void *self);
/* 0x19802C90 (thiscall, no argument; ret 0): base constructor of vtable 0x198160D0 */
using BaseConstructFn = void(CC_THISCALL *)(void *self);
/* 0x19813B00 (thiscall, two arguments: the owner and the zeroed slots; ret 8): initialises the subobject */
using SubobjectInitFn = void(CC_THISCALL *)(void *self, void *owner, void *slots);

void CallBaseConstruct(void *self)
{
    reinterpret_cast<BaseConstructFn>(static_cast<uintptr_t>(0x19802C90u))(self);
}

void CallSubobjectInit(void *subobject, void *owner, void *slots)
{
    reinterpret_cast<SubobjectInitFn>(static_cast<uintptr_t>(0x19813B00u))(subobject, owner, slots);
}

uint32_t CallOwnerLookup(void *self, int32_t value)
{
    return reinterpret_cast<OwnerLookupFn>(static_cast<uintptr_t>(0x1980F820u))(self, value);
}

int32_t CallOwnerQuery(void *self)
{
    return reinterpret_cast<OwnerQueryFn>(static_cast<uintptr_t>(0x1980A7C0u))(self);
}

uint8_t CallOwnerAccept(void *self, int32_t value)
{
    return reinterpret_cast<OwnerAcceptFn>(static_cast<uintptr_t>(0x1980FC30u))(self, value);
}

void CallAuxiliaryReset(void *self)
{
    reinterpret_cast<AuxiliaryResetFn>(static_cast<uintptr_t>(0x19802130u))(self);
}

} /* namespace */

/* 0x198082C0 (thiscall, eight arguments; ret 0x20; returns this): base constructor, the vtable 0x19816238 and the fields,
 * then 0x19813B00 initialises the subobject with this record and the zeroed slots. The exception frame is not reproduced. */
EcoStockRecord *EcoStockRecord::Construct(void *subobjectArgument, int32_t valueArgument, int32_t thirdArgument,
                                          int32_t fourthArgument, int32_t fifthArgument, int32_t sixthArgument,
                                          int32_t seventhArgument, void *auxiliaryArgument)
{
    CallBaseConstruct(this);
    vtableAddress = reinterpret_cast<void *>(static_cast<uintptr_t>(0x19816238u));
    limit = 0xB;
    state = 2;
    value = valueArgument;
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
    CallSubobjectInit(subobject, this, zeroedSlots);
    flagByte = 0;
    return this;
}

/* 0x19808370 (thiscall, one argument: flags; ret 4; returns this): body, then the block itself when bit 0 is set */
EcoStockRecord *EcoStockRecord::DeletingDestructor(uint32_t flags)
{
    DestructBody();
    if ((flags & 1u) != 0)
        EconomyDelete(this);
    return this;
}

/* 0x19808390 (thiscall, ret 0): the vtable is 0x19816238 while the auxiliary block is reset and freed, then 0x198160D0 */
void EcoStockRecord::DestructBody()
{
    vtableAddress = reinterpret_cast<void *>(static_cast<uintptr_t>(0x19816238u));
    void *auxiliary = auxiliaryBlock;
    if (auxiliary != nullptr) {
        CallAuxiliaryReset(auxiliary);
        EconomyDelete(auxiliary);
    }
    vtableAddress = reinterpret_cast<void *>(static_cast<uintptr_t>(0x198160D0u));
}

/* 0x198083F0 (thiscall, ret 0; returns al): owner lookup equals the owner query, no pending object, owner accepts */
bool EcoStockRecord::VerifyOwnerStock()
{
    uint32_t looked = CallOwnerLookup(ownerObject, identifier);
    int32_t queried = CallOwnerQuery(*static_cast<void **>(ownerObject));
    if (static_cast<uint32_t>(queried) != looked) {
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

/* 0x19808640 (thiscall, ret 0; returns al): a lookup result of 0 moves the state to 3 */
bool EcoStockRecord::AdvanceStock()
{
    if (CallOwnerLookup(ownerObject, value) != 0)
        return true;
    state = 3;
    return false;
}

/* 0x19808670 (thiscall, ret 0; returns al): the owner accepts the identifier and no pending object exists */
bool EcoStockRecord::IsOwnerAcceptingIdentifier()
{
    if (CallOwnerAccept(ownerObject, identifier) == 0)
        return false;
    return pendingObject == nullptr;
}

/* hook thunks: the calling convention and the stack cleanup of each original; S4R_NO_TAIL_JUMP keeps the ret visible */
EcoStockRecord *CC_THISCALL S4R_EcoStockRecord_Construct(EcoStockRecord *self, void *subobjectArgument, int32_t valueArgument,
                                                         int32_t thirdArgument, int32_t fourthArgument, int32_t fifthArgument,
                                                         int32_t sixthArgument, int32_t seventhArgument,
                                                         void *auxiliaryArgument)
{
    EcoStockRecord *result = self->Construct(subobjectArgument, valueArgument, thirdArgument, fourthArgument, fifthArgument,
                                             sixthArgument, seventhArgument, auxiliaryArgument);
    S4R_NO_TAIL_JUMP();
    return result;
}

EcoStockRecord *CC_THISCALL S4R_EcoStockRecord_DeletingDestructor(EcoStockRecord *self, uint32_t flags)
{
    EcoStockRecord *result = self->DeletingDestructor(flags);
    S4R_NO_TAIL_JUMP();
    return result;
}

void CC_THISCALL S4R_EcoStockRecord_DestructBody(EcoStockRecord *self)
{
    self->DestructBody();
    S4R_NO_TAIL_JUMP();
}

bool CC_THISCALL S4R_EcoStockRecord_VerifyOwnerStock(EcoStockRecord *self)
{
    bool result = self->VerifyOwnerStock();
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_EcoStockRecord_AdvanceStock(EcoStockRecord *self)
{
    bool result = self->AdvanceStock();
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_EcoStockRecord_IsOwnerAcceptingIdentifier(EcoStockRecord *self)
{
    bool result = self->IsOwnerAcceptingIdentifier();
    S4R_NO_TAIL_JUMP();
    return result;
}

} /* namespace engine::economyai */
