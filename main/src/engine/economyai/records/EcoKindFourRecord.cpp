/*
 * EcoKindFourRecord.cpp - the constructor, the deleting destructor and the countdown of EcoKindFourRecord (see
 * EcoKindFourRecord.hpp). The two callees 0x19805DF0 and 0x19805E20 (open, one argument, ret 4) are called by address.
 */
#include "msvc6.h"
#include "engine/economyai/support/EconomyMemory.hpp"
#include "engine/economyai/records/EcoKindFourRecord.hpp"

namespace engine::economyai {

namespace {

/* the record kind and subKind the constructor stores */
constexpr int32_t kKindFourRecordKind = 4;
constexpr int32_t kKindFourRecordSubKind = 2;

/* the value key30 takes in the constructor (the meaning is not known) */
constexpr int32_t kKindFourRecordKey30 = 1;

/* the countdown restarts at this value when it reaches 0 */
constexpr int32_t kKindFourCountdownRestart = 5;

/* 0x19805E20 and 0x19805DF0 (open, thiscall, one argument: key34; ret 4; return eax). Their meaning is not known. */
using KindFourCountFn = int32_t(CC_THISCALL *)(void *self, int32_t key34);

} /* namespace */

/* 0x198059D0 (thiscall, two arguments; ret 8; returns this):
 *   push esi; mov esi,ecx; call 0x19802C90; mov ecx,[esp+8]; mov edx,[esp+0xC]; xor eax,eax; mov [esi],0x198161AC;
 *   mov [esi+0x2C],eax; mov [esi+0x38],eax; mov [esi+0x3C],eax; mov [esi+0x10],4; mov [esi+0x14],2; mov [esi+0x34],ecx;
 *   mov [esi+0x30],1; mov [esi+0x40],edx; mov eax,esi; pop esi; ret 8 */
EcoKindFourRecord *EcoKindFourRecord::Construct(int32_t firstValue, int32_t secondValue)
{
    listNode.Construct();
    listNode.vtable = reinterpret_cast<void *>(kVtableAddress);
    key2C = 0;
    pointsBegin = nullptr;
    key3C = 0;
    kind = kKindFourRecordKind;
    subKind = kKindFourRecordSubKind;
    key34 = firstValue;
    key30 = kKindFourRecordKey30;
    key40 = secondValue;
    return this;
}

/* 0x19805A20 (thiscall, one argument: flags; ret 4; returns this):
 *   push esi; mov esi,ecx; call 0x19805A40 (mov [ecx],0x198160D0; ret); test byte [esp+8],1; je skip; push esi;
 *   call operator delete (0x19814822); add esp,4; skip: mov eax,esi; pop esi; ret 4 */
EcoKindFourRecord *EcoKindFourRecord::DeletingDestructor(uint8_t flags)
{
    listNode.StepDownToBaseVtable();
    if ((flags & 1) != 0)
        EconomyDelete(this);
    return this;
}

/* 0x19805A50 (thiscall, no arguments; ret 0; returns al):
 *   ecx = --[esi+0x3C]; eax = ecx; if (eax > 0) return 0;
 *   [esi+0x3C] = 5; a = 0x19805E20([esi+0x34]); b = 0x19805DF0([esi+0x34]); return b > a (setg) */
bool EcoKindFourRecord::TickCountdownAndCompare()
{
    key3C -= 1;
    if (key3C > 0)
        return false;
    key3C = kKindFourCountdownRestart;
    const int32_t first = reinterpret_cast<KindFourCountFn>(0x19805E20u)(this, key34);
    const int32_t second = reinterpret_cast<KindFourCountFn>(0x19805DF0u)(this, key34);
    return second > first;
}

/* ---- thunks: original calling convention and ret N ---- */

EcoKindFourRecord *CC_THISCALL S4R_EcoKindFourRecord_Construct(EcoKindFourRecord *self, int32_t firstValue, int32_t secondValue)
{
    EcoKindFourRecord *result = self->Construct(firstValue, secondValue);
    S4R_NO_TAIL_JUMP();
    return result;
}

EcoKindFourRecord *CC_THISCALL S4R_EcoKindFourRecord_DeletingDestructor(EcoKindFourRecord *self, uint8_t flags)
{
    EcoKindFourRecord *result = self->DeletingDestructor(flags);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_EcoKindFourRecord_TickCountdownAndCompare(EcoKindFourRecord *self)
{
    const bool result = self->TickCountdownAndCompare();
    S4R_NO_TAIL_JUMP();
    return result;
}

} /* namespace engine::economyai */
