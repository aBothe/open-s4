/*
 * EcoAllocatedRecord.cpp - the constructor and the destructor of EcoAllocatedRecord (vtable 0x198162D8). The thunks at the
 * bottom keep the original calling convention and ret N.
 */
#include "msvc6.h"
#include "engine/economyai/EconomyMemory.hpp"
#include "engine/economyai/EcoAllocatedRecord.hpp"

namespace engine {
namespace economyai {

namespace {

/* the vtable this record has once its destructor body has run (0x19813ED0: mov [ecx], 0x198162D8) */
constexpr uint32_t kAllocatedRecordVtable = 0x198162D8u;

/* base destructor of the owned block (0x19802C20: jmp 0x19802E40, a thiscall without arguments that returns nothing) */
using OwnedBlockBaseDestructorFn = void(CC_THISCALL *)(void *);

/* base constructor of the owned block (0x19802C10: thiscall without arguments; zeroes its first three dwords; eax = this) */
using OwnedBlockBaseConstructorFn = void *(CC_THISCALL *)(void *);

/* size of the owned block (0x19813E40: push 0xC before operator new) */
constexpr uint32_t kOwnedBlockSize = 0x0C;

} /* namespace */

/* 0x19813E40 (thiscall, ret 4):
 *   push esi; mov esi, ecx; [esi] = 0x198162D8; block = operator new(0xC); if block != null, eax = base ctor 0x19802C10(block)
 *   (returns block); [esi+4] = eax; [esi+8] = 0; [esi+0xC] = argument; [esi+0x10] = 0; mov eax, esi; ret 4
 * The exception frame that the original sets up around the allocation is not reproduced (cleanup only). */
EcoAllocatedRecord *EcoAllocatedRecord::Construct(uint32_t value)
{
    vtable = kAllocatedRecordVtable;
    void *block = EconomyNew(kOwnedBlockSize);
    if (block != nullptr)
        block = reinterpret_cast<OwnedBlockBaseConstructorFn>(static_cast<uintptr_t>(0x19802C10u))(block);
    ownedBlock = block;
    zeroedFieldA = 0;
    storedValue = value;
    zeroedFieldB = 0;
    return this;
}

/* 0x19813ED0 (thiscall, ret 0):
 *   esi = [ecx+4]; [ecx] = 0x198162D8; if esi != 0 { ecx = esi; call 0x19802C20; push esi; call operator delete; }
 * The stored vtable and the owned block are read in that order; nothing reads eax afterwards. */
void EcoAllocatedRecord::DestructBody()
{
    void *block = ownedBlock;
    vtable = kAllocatedRecordVtable;
    if (block != nullptr) {
        reinterpret_cast<OwnedBlockBaseDestructorFn>(static_cast<uintptr_t>(0x19802C20u))(block);
        EconomyDelete(block);
    }
}

/* 0x19813EB0 (thiscall, ret 4):
 *   push esi; mov esi, ecx; call 0x19813ED0; if (flags & 1) { push esi; call operator delete; } mov eax, esi; ret 4 */
EcoAllocatedRecord *EcoAllocatedRecord::DeletingDestructor(uint32_t flags)
{
    DestructBody();
    if ((flags & 1u) != 0)
        EconomyDelete(this);
    return this;
}

/* 0x19813E40 thunk: Construct (thiscall, one stack argument; ret 4; eax = this) */
EcoAllocatedRecord *CC_THISCALL S4R_EcoAllocatedRecord_Construct(EcoAllocatedRecord *self, uint32_t value)
{
    EcoAllocatedRecord *result = self->Construct(value);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x19813ED0 thunk: DestructBody (thiscall, no arguments; ret 0) */
void CC_THISCALL S4R_EcoAllocatedRecord_DestructBody(EcoAllocatedRecord *self)
{
    self->DestructBody();
    S4R_NO_TAIL_JUMP();
}

/* 0x19813EB0 thunk: DeletingDestructor (thiscall, one stack argument; ret 4; eax = this) */
EcoAllocatedRecord *CC_THISCALL S4R_EcoAllocatedRecord_DeletingDestructor(EcoAllocatedRecord *self, uint32_t flags)
{
    EcoAllocatedRecord *result = self->DeletingDestructor(flags);
    S4R_NO_TAIL_JUMP();
    return result;
}

} /* namespace economyai */
} /* namespace engine */
