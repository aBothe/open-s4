/*
 * EcoSectorStorage_SecondArgument.cpp - the second-argument accessors of EcoSectorStorage (EconomyAI.dll, 0x1980A7C0, 0x1980A7D0,
 * 0x1980A820). The owners call them with the storage read from the first dword of their owner object (EcoDemandRecord and
 * EcoStockRecord); the storage is taken as this here (a guess from the fields the listings use: +0x14, +0x18, +0x0C, +0x10).
 */
#include "msvc6.h"
#include "engine/economyai/nodes/EcoNodeRegistry.hpp"
#include "engine/economyai/sector/EcoSectorStorage.hpp"

namespace engine::economyai {

namespace {

/* 0x19802E40 (thiscall, no arguments; ret 0): EcoNodeList::Clear, the body the list clear 0x19802C20 calls. Original. */
using NodeListClearFn = void(CC_THISCALL *)(void *list);

} /* namespace */

/* 0x1980A7C0 (thiscall, no arguments; ret 0; returns eax): mov eax, [ecx + 0x14]; ret */
uint32_t EcoSectorStorage::SecondArgument() const
{
    return secondArgument;
}

/* 0x1980A7D0 (thiscall, one argument: value; ret 4; returns al):
 *   if (secondArgument != 0) return false; if (kind != 0 && kind != value) return false;
 *   secondArgument = value; kind = 0; return true. */
bool EcoSectorStorage::TryClaimSecondArgument(uint32_t value)
{
    if (secondArgument != 0)
        return false;
    if (static_cast<uint32_t>(kind) != 0 && static_cast<uint32_t>(kind) != value)
        return false;
    secondArgument = value;
    kind = 0;
    return true;
}

/* 0x1980A820 (thiscall, one argument: value; ret 4; returns al):
 *   if (secondArgument != value) return false;
 *   secondArgument = 0; RemoveMatchingNodes(0, null) on the record list (this as EcoNodeRegistry, +0x04 is the list);
 *   EcoNodeList::Clear(economyObject) (0x19802E40); recordCursor = 0; counter = 1; return true. */
bool EcoSectorStorage::ResetWhenSecondArgumentIs(uint32_t value)
{
    if (secondArgument != value)
        return false;
    secondArgument = 0;
    reinterpret_cast<EcoNodeRegistry *>(this)->RemoveMatchingNodes(0, nullptr);
    reinterpret_cast<NodeListClearFn>(static_cast<uintptr_t>(0x19802E40u))(economyObject);
    recordCursor = 0;
    counter = 1;
    return true;
}

/* hook thunks: the original calling convention and ret N of each entry */
uint32_t CC_THISCALL S4R_EcoSectorStorage_SecondArgument(EcoSectorStorage *self)
{
    const uint32_t result = self->SecondArgument();
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_EcoSectorStorage_TryClaimSecondArgument(EcoSectorStorage *self, uint32_t value)
{
    const bool result = self->TryClaimSecondArgument(value);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_EcoSectorStorage_ResetWhenSecondArgumentIs(EcoSectorStorage *self, uint32_t value)
{
    const bool result = self->ResetWhenSecondArgumentIs(value);
    S4R_NO_TAIL_JUMP();
    return result;
}

} /* namespace engine::economyai */
