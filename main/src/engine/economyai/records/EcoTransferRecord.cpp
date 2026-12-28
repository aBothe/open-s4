/*
 * EcoTransferRecord.cpp - EcoTransferRecord (vtable 0x19816250) of EconomyAI.dll. Names are guesses (see the header).
 *
 * Not ported: 0x198086A0 (a constructor without arguments that reads the byte at [esp+7]: it is not an argument, and the
 * fields around +0x3C..+0x48 look like an inlined empty vector, so the port would have to invent that byte), 0x19808DE0
 * (slot 3) and the destructor body 0x19808770. Both of those make stdcall virtual calls with the object as the first stack
 * argument, and they read the owner object's fields at +0x24 and +0x18; no header names that layout yet, so they are left
 * original. The deleting destructor calls the original body 0x19808770 by its address.
 */
#include "engine/economyai/records/EcoTransferRecord.hpp"
#include "engine/economyai/support/EconomyMemory.hpp"

namespace engine::economyai {

namespace {

/* 0x19802C90 (thiscall, no argument; ret 0): base constructor of vtable 0x198160D0 */
using BaseConstructFn = void(CC_THISCALL *)(void *self);
/* 0x19808770 (thiscall, no argument; ret 0): destructor body, not ported */
using DestructBodyFn = void(CC_THISCALL *)(void *self);

void CallBaseConstruct(void *self)
{
    reinterpret_cast<BaseConstructFn>(static_cast<uintptr_t>(0x19802C90u))(self);
}

void CallDestructBody(void *self)
{
    reinterpret_cast<DestructBodyFn>(static_cast<uintptr_t>(0x19808770u))(self);
}

} /* namespace */

/* 0x198086F0 (thiscall, one argument; ret 4; returns this): only the low byte of the argument is stored at +0x3C.
 * The copy loop of the original runs from [+0x44] to [+0x44] (the same register holds both), so it never runs. */
EcoTransferRecord *EcoTransferRecord::Construct(uint32_t argumentValue)
{
    CallBaseConstruct(this);
    argumentLowByte = static_cast<uint8_t>(argumentValue);
    pendingBlockA = nullptr;
    pendingBlockB = nullptr;
    unknown48 = 0;
    vtableAddress = reinterpret_cast<void *>(static_cast<uintptr_t>(0x19816250u));
    limit = 0xC;
    state = 2;
    value = static_cast<int32_t>(argumentValue);
    phase = 2;
    unknown34 = 0;
    completedByte = 1;
    completionFlag = 0;
    pendingBlockB = pendingBlockA;
    return this;
}

/* 0x198086D0 (thiscall, one argument: flags; ret 4; returns this): the original body, then the block when bit 0 is set */
EcoTransferRecord *EcoTransferRecord::DeletingDestructor(uint32_t flags)
{
    CallDestructBody(this);
    if ((flags & 1u) != 0)
        EconomyDelete(this);
    return this;
}

/* 0x19808810 (thiscall, ret 0; returns al): no completion flag -> false; phase 1 -> state 3, false; phase 2 -> true */
bool EcoTransferRecord::ReviewTransferStatus()
{
    if (completionFlag == 0)
        return false;
    if (phase == 1) {
        state = 3;
        return false;
    }
    if (phase == 2)
        return true;
    state = 1;
    return false;
}

/* hook thunks: the calling convention and the stack cleanup of each original; S4R_NO_TAIL_JUMP keeps the ret visible */
EcoTransferRecord *CC_THISCALL S4R_EcoTransferRecord_Construct(EcoTransferRecord *self, uint32_t argumentValue)
{
    EcoTransferRecord *result = self->Construct(argumentValue);
    S4R_NO_TAIL_JUMP();
    return result;
}

EcoTransferRecord *CC_THISCALL S4R_EcoTransferRecord_DeletingDestructor(EcoTransferRecord *self, uint32_t flags)
{
    EcoTransferRecord *result = self->DeletingDestructor(flags);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_EcoTransferRecord_ReviewTransferStatus(EcoTransferRecord *self)
{
    bool result = self->ReviewTransferStatus();
    S4R_NO_TAIL_JUMP();
    return result;
}

} /* namespace engine::economyai */
