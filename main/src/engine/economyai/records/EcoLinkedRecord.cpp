/*
 * EcoLinkedRecord.cpp - the constructor, the base-table reset and the deleting destructor of EcoLinkedRecord (vtable
 * 0x198162DC). The thunks at the bottom keep the original calling convention and ret N.
 */
#include "msvc6.h"
#include "engine/economyai/support/EconomyMemory.hpp"
#include "engine/economyai/records/EcoLinkedRecord.hpp"

namespace engine {
namespace economyai {

namespace {

/* the vtable of this class (0x198162DC, stored by 0x19814010) and the base class table it falls back to (0x198160D0) */
constexpr uint32_t kLinkedRecordVtable = 0x198162DCu;
constexpr uint32_t kBaseRecordVtable = 0x198160D0u;

/* base constructor 0x19802C90 (thiscall, no arguments; ret 0; eax = this) */
using BaseRecordConstructorFn = void *(CC_THISCALL *)(void *);

} /* namespace */

/* 0x19814010 (thiscall, ret 0):
 *   push esi; mov esi, ecx; call 0x19802C90; mov [esi], 0x198162DC; mov eax, esi; pop esi; ret */
EcoLinkedRecord *EcoLinkedRecord::Construct()
{
    reinterpret_cast<BaseRecordConstructorFn>(static_cast<uintptr_t>(0x19802C90u))(this);
    vtable = kLinkedRecordVtable;
    return this;
}

/* 0x198140B0 (thiscall, ret 0): mov [ecx], 0x198160D0; ret */
void EcoLinkedRecord::ResetToBaseVtable()
{
    vtable = kBaseRecordVtable;
}

/* 0x19814030 (thiscall, ret 4):
 *   push esi; mov esi, ecx; call 0x198140B0; if (flags & 1) { push esi; call operator delete; } mov eax, esi; ret 4 */
EcoLinkedRecord *EcoLinkedRecord::DeletingDestructor(uint32_t flags)
{
    ResetToBaseVtable();
    if ((flags & 1u) != 0)
        EconomyDelete(this);
    return this;
}

/* 0x19814050 (thiscall, ret 0x14; eax = this):
 *   push esi; push edi; mov esi, ecx; call 0x19802C90 (base); [esi] = 0x198162DC;
 *   [esi+0x0C] = arg1; [esi+0x10] = P[+8]; [esi+0x14] = P[+0]; [esi+0x18] = P[+4];
 *   if ([esi+0x10] == 0x2E) [esi+0x2C] = arg4; edi = P[+0x40]; st0 = (double)arg5;
 *   [esi+0x28] = table[arg3].word; [esi+0x34] = arg4; [esi+0x20] = st0; [esi+0x30] = table[arg3].flag; eax = esi
 * The table entry is 8 bytes: the word at +0 and the flag byte at +4 (the listing's "ecx*8" addressing). */
EcoLinkedRecord *EcoLinkedRecord::ConstructFromSource(int32_t firstArgumentValue, const EcoLinkedRecordSource *source,
                                                      int32_t tableIndex, int32_t fourthArgumentValue, int32_t fifthArgumentValue)
{
    reinterpret_cast<BaseRecordConstructorFn>(static_cast<uintptr_t>(0x19802C90u))(this);
    vtable = kLinkedRecordVtable;
    firstArgument = firstArgumentValue;
    copiedWordAt08 = source->wordAt08;
    copiedWordAt00 = source->wordAt00;
    copiedWordAt04 = source->wordAt04;
    if (copiedWordAt08 == 0x2E)
        conditionalWord = fourthArgumentValue;
    const EcoLinkedRecordTableEntry &entry = source->table[tableIndex];
    tableWord = static_cast<int32_t>(entry.word);
    fourthArgument = fourthArgumentValue;
    doubleValue = static_cast<double>(fifthArgumentValue);
    tableFlag = entry.flag;
    return this;
}

/* 0x198140C0 (interface slot 2 of vtable 0x198162DC, thiscall, ret 0; st0 = result):
 *   fld qword [ecx+0x20]; ret */
double EcoLinkedRecord::StoredDouble() const
{
    return doubleValue;
}

/* 0x19814010 thunk: Construct (thiscall, no arguments; ret 0; eax = this) */
EcoLinkedRecord *CC_THISCALL S4R_EcoLinkedRecord_Construct(EcoLinkedRecord *self)
{
    EcoLinkedRecord *result = self->Construct();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x198140B0 thunk: ResetToBaseVtable (thiscall, no arguments; ret 0) */
void CC_THISCALL S4R_EcoLinkedRecord_ResetToBaseVtable(EcoLinkedRecord *self)
{
    self->ResetToBaseVtable();
    S4R_NO_TAIL_JUMP();
}

/* 0x19814050 thunk: ConstructFromSource (thiscall, five stack arguments; ret 0x14; eax = this) */
EcoLinkedRecord *CC_THISCALL S4R_EcoLinkedRecord_ConstructFromSource(EcoLinkedRecord *self, int32_t firstArgument,
                                                                     const EcoLinkedRecordSource *source, int32_t tableIndex,
                                                                     int32_t fourthArgument, int32_t fifthArgument)
{
    EcoLinkedRecord *result = self->ConstructFromSource(firstArgument, source, tableIndex, fourthArgument, fifthArgument);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x198140C0 thunk: StoredDouble (thiscall, no arguments; ret 0; the result is returned in st0) */
double CC_THISCALL S4R_EcoLinkedRecord_StoredDouble(EcoLinkedRecord *self)
{
    const double result = self->StoredDouble();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x19814030 thunk: DeletingDestructor (thiscall, one stack argument; ret 4; eax = this) */
EcoLinkedRecord *CC_THISCALL S4R_EcoLinkedRecord_DeletingDestructor(EcoLinkedRecord *self, uint32_t flags)
{
    EcoLinkedRecord *result = self->DeletingDestructor(flags);
    S4R_NO_TAIL_JUMP();
    return result;
}

} /* namespace economyai */
} /* namespace engine */
