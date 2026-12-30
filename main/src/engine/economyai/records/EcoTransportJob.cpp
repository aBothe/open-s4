/*
 * EcoTransportJob.cpp - the object with vtable 0x19816140 of EconomyAI.dll (see EcoTransportJob.hpp). The thunks at the bottom
 * keep the calling convention and the ret N of each original entry.
 */
#include "msvc6.h"
#include "engine/economyai/records/EcoBaseRecordCalls.hpp"
#include "engine/economyai/support/EconomyMemory.hpp"
#include "engine/economyai/records/EcoTransportJob.hpp"

namespace engine::economyai {

/* 0x19804040 (thiscall, seven arguments, ret 0x1C; returns this):
 *   push esi; mov esi,ecx; call 0x19802C90; the arguments are stored at +0x2C (1), +0x48 (2), +0x3C (3), +0x40 (4), +0x44 (5),
 *   +0x30 (6), +0x34 (7); +0x54 = (argument6 != 0); +0x38 = 4; +0x10 = 9; +0x14 = 2; +0x50 and +0x55 = 0; mov eax,esi; ret 0x1C */
EcoTransportJob *EcoTransportJob::Construct(int32_t firstArgument, int32_t secondArgument, int32_t thirdArgument,
                                            int32_t fourthArgument, int32_t fifthArgument, int32_t sixthArgument,
                                            int32_t seventhArgument)
{
    ConstructBaseRecord(this);
    productId = firstArgument;
    argument2 = secondArgument;
    cellX = thirdArgument;
    cellY = fourthArgument;
    packedPoint = fifthArgument;
    buildingId = sixthArgument;
    buildingState = seventhArgument;
    modeTaskChecked = sixthArgument != 0 ? 1 : 0;
    step = 4;
    kind = 9;
    subKind = 2;
    countdown = 0;
    shortfallAsked = 0;
    vtable = reinterpret_cast<void *>(0x19816140u);
    return this;
}

/* 0x198040B0 (thiscall, one argument, ret 4; returns this):
 *   push esi; mov esi,ecx; call 0x198040D0; test byte [esp+8],1; je; push esi; call 0x19814822 (delete); mov eax,esi; ret 4 */
void *EcoTransportJob::DeletingDestructor(uint32_t flags)
{
    DestructorBody();
    if ((flags & 1u) != 0)
        EconomyDelete(this);
    return this;
}

/* 0x198040D0 (thiscall, ret 0): mov dword [ecx],0x198160D0; ret */
void EcoTransportJob::DestructorBody()
{
    StepDownToBaseRecordVtable(this);
}

/* ---- thunks: original calling convention and ret N ---- */

EcoTransportJob *CC_THISCALL S4R_EcoTransportJob_Construct(EcoTransportJob *self, int32_t argument1, int32_t argument2,
                                                           int32_t argument3, int32_t argument4, int32_t argument5,
                                                           int32_t argument6, int32_t argument7)
{
    EcoTransportJob *result = self->Construct(argument1, argument2, argument3, argument4, argument5, argument6, argument7);
    S4R_NO_TAIL_JUMP();
    return result;
}

void *CC_THISCALL S4R_EcoTransportJob_DeletingDestructor(EcoTransportJob *self, uint32_t flags)
{
    void *result = self->DeletingDestructor(flags);
    S4R_NO_TAIL_JUMP();
    return result;
}

void CC_THISCALL S4R_EcoTransportJob_DestructorBody(EcoTransportJob *self)
{
    self->DestructorBody();
    S4R_NO_TAIL_JUMP();
}

} /* namespace engine::economyai */
