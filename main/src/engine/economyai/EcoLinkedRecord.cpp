/*
 * EcoLinkedRecord.cpp - the constructor, the base-table reset and the deleting destructor of EcoLinkedRecord (vtable
 * 0x198162DC). The thunks at the bottom keep the original calling convention and ret N.
 */
#include "msvc6.h"
#include "engine/economyai/EconomyMemory.hpp"
#include "engine/economyai/EcoLinkedRecord.hpp"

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

/* 0x19814030 thunk: DeletingDestructor (thiscall, one stack argument; ret 4; eax = this) */
EcoLinkedRecord *CC_THISCALL S4R_EcoLinkedRecord_DeletingDestructor(EcoLinkedRecord *self, uint32_t flags)
{
    EcoLinkedRecord *result = self->DeletingDestructor(flags);
    S4R_NO_TAIL_JUMP();
    return result;
}

} /* namespace economyai */
} /* namespace engine */
