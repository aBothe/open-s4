/*
 * EcoTaskRecord.cpp - the owning record of EconomyAI.dll (see EcoTaskRecord.hpp). The thunks at the bottom keep the calling
 * convention and the ret N of each original entry.
 */
#include "msvc6.h"
#include "engine/economyai/EcoBaseRecordCalls.hpp"
#include "engine/economyai/EcoTaskRecord.hpp"
#include "engine/economyai/EconomyMemory.hpp"

namespace engine::economyai {

namespace {

/* 0x19802C20 (thiscall, ret 0): frees what the record at +0x4C owns (a jump to 0x19802E40); called before the buffer is deleted */
void ReleaseBufferContents(void *buffer)
{
    reinterpret_cast<void (CC_THISCALL *)(void *)>(0x19802C20u)(buffer);
}

} /* namespace */

/* 0x19806D70 (thiscall, ret 0; returns this): push esi; mov esi,ecx; call 0x19802C90; mov [esi],0x198161F4; mov eax,esi; ret */
EcoTaskRecord *EcoTaskRecord::Construct()
{
    ConstructBaseRecord(this);
    vtable = kVtable;
    return this;
}

/* 0x19806DB0 (thiscall, ret 4; returns this): base constructor; +0x2C = argument; +0x30 = (argument == 0x60 ? 0x28 : 0);
 * [esi]=0x198161F4; +0x10 = 5; +0x14 = 2; +0x38, +0x54, +0x4C, +0x20 = 0; byte +0x58 = 0; +0x5C = 0; +0x60 = 0xC8.
 * The sbb/and/add sequence on the flags of "argument - 0x60" gives 0x28 for 0x60 and 0 for every other argument. */
EcoTaskRecord *EcoTaskRecord::ConstructWithArgument(int32_t argument)
{
    ConstructBaseRecord(this);
    argumentWord2C = argument;
    limitWord30 = argument == 0x60 ? 0x28 : 0;
    vtable = kVtable;
    countA = 5;
    countB = 2;
    wordAt38 = 0;
    ownedObject54 = nullptr;
    ownedBuffer4C = nullptr;
    wordAt20 = 0;
    flagByte58 = 0;
    wordAt5C = 0;
    wordAt60 = 0xC8;
    return this;
}

/* 0x19806D90 (thiscall, ret 4; returns this): push esi; mov esi,ecx; call 0x19806E10; test byte [esp+8],1; je +;
 * push esi; call operator delete (0x19814822); add esp,4; mov eax,esi; pop esi; ret 4 */
EcoTaskRecord *EcoTaskRecord::DeletingDestructor(int32_t deleteFlags)
{
    ReleaseOwnedObjects();
    if ((deleteFlags & 1) != 0)
        EconomyDelete(this);
    return this;
}

/* 0x19806E10 (thiscall, ret 0): see EcoTaskRecord.hpp. The order of the steps follows the listing. */
void EcoTaskRecord::ReleaseOwnedObjects()
{
    vtable = kVtable;
    if (ownedBuffer4C != nullptr)
    {
        ReleaseBufferContents(ownedBuffer4C);
        EconomyDelete(ownedBuffer4C);
    }
    if (ownedObject54 != nullptr)
    {
        /* virtual deleting destructor: slot 0 of the object's vtable, called with argument 1 */
        const uint32_t objectVtable = *static_cast<const uint32_t *>(ownedObject54);
        const uint32_t slotZero = *reinterpret_cast<const uint32_t *>(objectVtable);
        reinterpret_cast<void (CC_THISCALL *)(void *, int32_t)>(slotZero)(ownedObject54, 1);
    }
    wordAt48 = 0;
    StepDownToBaseRecordVtable(this);
}

/* ---- hook thunks ---- */

EcoTaskRecord *CC_THISCALL S4R_EcoTaskRecord_Construct(EcoTaskRecord *self)
{
    EcoTaskRecord *result = self->Construct();
    S4R_NO_TAIL_JUMP();
    return result;
}

EcoTaskRecord *CC_THISCALL S4R_EcoTaskRecord_ConstructWithArgument(EcoTaskRecord *self, int32_t argument)
{
    EcoTaskRecord *result = self->ConstructWithArgument(argument);
    S4R_NO_TAIL_JUMP();
    return result;
}

EcoTaskRecord *CC_THISCALL S4R_EcoTaskRecord_DeletingDestructor(EcoTaskRecord *self, int32_t deleteFlags)
{
    EcoTaskRecord *result = self->DeletingDestructor(deleteFlags);
    S4R_NO_TAIL_JUMP();
    return result;
}

void CC_THISCALL S4R_EcoTaskRecord_ReleaseOwnedObjects(EcoTaskRecord *self)
{
    self->ReleaseOwnedObjects();
    S4R_NO_TAIL_JUMP();
}

} /* namespace engine::economyai */
