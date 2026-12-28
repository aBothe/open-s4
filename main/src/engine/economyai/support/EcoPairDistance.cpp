/*
 * EcoPairDistance.cpp - the pair distance record of EconomyAI.dll (see EcoPairDistance.hpp). The thunks at the bottom keep the
 * calling convention and the ret N of each original entry.
 */
#include "msvc6.h"
#include "engine/economyai/records/EcoBaseRecordCalls.hpp"
#include "engine/economyai/support/EcoPairDistance.hpp"
#include "engine/economyai/support/EconomyMemory.hpp"

namespace engine::economyai {

/* the packed position: the +0x44 dword of the object (the object's class is not in this port) */
uint32_t EcoPairDistance::PackedPositionOf(const void *object)
{
    return *reinterpret_cast<const uint32_t *>(static_cast<const uint8_t *>(object) + 0x44);
}

/* 0x19806C50 (thiscall, ret 8; the listing's register use: eax = first object, ebp = second object):
 *   push ebx,ebp,esi,edi; mov ebx,ecx; call 0x19802C90; mov ebp,[esp+0x18]; mov eax,[esp+0x14]; mov [ebx],0x198161DC;
 *   ecx = [ebp+0x44]; edx = [eax+0x44]; (signed high halves, unsigned low halves) differences DY (high) and DX (low);
 *   if DY ^ DX < 0: |DX| + |DY|, else max(|DX|, |DY|); [ebx+0xC] = that; [ebx+0x10] = ebp; mov eax,ebx; ret 8 */
EcoPairDistance *EcoPairDistance::Construct(void *fromObject, void *toObject)
{
    ConstructBaseRecord(this);
    vtable = kVtable;
    distance = DistanceBetweenPackedPositions(PackedPositionOf(fromObject), PackedPositionOf(toObject));
    this->toObject = toObject;
    return this;
}

int32_t EcoPairDistance::DistanceBetweenPackedPositions(uint32_t fromPacked, uint32_t toPacked)
{
    const int32_t fromHigh = static_cast<int32_t>(fromPacked) >> 16;
    const int32_t toHigh = static_cast<int32_t>(toPacked) >> 16;
    const int32_t fromLow = static_cast<int32_t>(fromPacked & 0xFFFFu);
    const int32_t toLow = static_cast<int32_t>(toPacked & 0xFFFFu);
    const int32_t deltaHigh = toHigh - fromHigh;
    const int32_t deltaLow = toLow - fromLow;
    const int32_t absoluteHigh = deltaHigh < 0 ? -deltaHigh : deltaHigh;
    const int32_t absoluteLow = deltaLow < 0 ? -deltaLow : deltaLow;
    if ((deltaHigh ^ deltaLow) < 0)
        return absoluteHigh + absoluteLow;
    return absoluteLow < absoluteHigh ? absoluteHigh : absoluteLow;
}

/* 0x19806CD0 (thiscall, ret 4; returns this): push esi; mov esi,ecx; call 0x19806CF0; test byte [esp+8],1; je; push esi;
 * call operator delete (0x19814822); add esp,4; mov eax,esi; ret 4 */
EcoPairDistance *EcoPairDistance::DeletingDestructor(int32_t deleteFlags)
{
    ResetToBaseVtable();
    if ((deleteFlags & 1) != 0)
        EconomyDelete(this);
    return this;
}

/* 0x19806CF0 (thiscall, ret 0): mov dword [ecx],0x198160D0; ret */
void EcoPairDistance::ResetToBaseVtable()
{
    StepDownToBaseRecordVtable(this);
}

/* 0x19806D00 (thiscall, ret 0; x87 result in st0): mov edx,[ecx+0xC]; mov eax,0x3E8; sub eax,edx; mov [esp],eax; fild [esp]; ret */
double EcoPairDistance::RemainingScore() const
{
    return static_cast<double>(static_cast<int32_t>(0x3E8u - static_cast<uint32_t>(distance)));
}

/* ---- hook thunks ---- */

EcoPairDistance *CC_THISCALL S4R_EcoPairDistance_Construct(EcoPairDistance *self, void *fromObject, void *toObject)
{
    EcoPairDistance *result = self->Construct(fromObject, toObject);
    S4R_NO_TAIL_JUMP();
    return result;
}

EcoPairDistance *CC_THISCALL S4R_EcoPairDistance_DeletingDestructor(EcoPairDistance *self, int32_t deleteFlags)
{
    EcoPairDistance *result = self->DeletingDestructor(deleteFlags);
    S4R_NO_TAIL_JUMP();
    return result;
}

void CC_THISCALL S4R_EcoPairDistance_ResetToBaseVtable(EcoPairDistance *self)
{
    self->ResetToBaseVtable();
    S4R_NO_TAIL_JUMP();
}

double CC_THISCALL S4R_EcoPairDistance_RemainingScore(EcoPairDistance *self)
{
    const double value = self->RemainingScore();
    S4R_NO_TAIL_JUMP();
    return value;
}

} /* namespace engine::economyai */
