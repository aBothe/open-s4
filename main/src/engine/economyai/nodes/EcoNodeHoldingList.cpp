/*
 * EcoNodeHoldingList.cpp - the destructor body of EcoNodeHoldingList (EconomyAI.dll, vtable 0x19816270, 0x1980A9F0). The list clear
 * (0x19802C20, EcoNodeList::Clear, original) and the base destructor body (0x1980A930, original) are called by their addresses.
 */
#include "msvc6.h"
#include "engine/economyai/support/EconomyMemory.hpp"
#include "engine/economyai/nodes/EcoNodeHoldingList.hpp"

namespace engine::economyai {

namespace {

/* 0x19802C20 (thiscall, no arguments; ret 0): empties the list. Not in this group. */
using NodeListClearFn = void(CC_THISCALL *)(void *list);

/* 0x1980A930 (thiscall, no arguments; ret 0): sets the vtable of an EcoListNode to 0x198160D0. Not in this group. */
using ListNodeBaseBodyFn = void(CC_THISCALL *)(void *self);

} /* namespace */

/* 0x1980A9F0 (thiscall, no arguments; ret 0): destructor body */
void EcoNodeHoldingList::DestructBody()
{
    listNode.vtable = reinterpret_cast<void *>(static_cast<uintptr_t>(kVtableAddress));
    if (list != nullptr) {
        reinterpret_cast<NodeListClearFn>(static_cast<uintptr_t>(0x19802C20u))(list);
        EconomyDelete(list);
    }
    reinterpret_cast<ListNodeBaseBodyFn>(static_cast<uintptr_t>(0x1980A930u))(this);
}

/* 0x1980A940 (thiscall, four stack arguments; ret 0x10; returns this):
 *   EcoListNode base constructor (listing: 0x1980A8C0 builds the base, then the vtable is overwritten), the four arguments into
 *   +0x0C, +0x10, +0x14, +0x2C; vtable 0x19816270; list = operator new(12) ? EcoNodeList::Construct : 0. */
EcoNodeHoldingList *EcoNodeHoldingList::Construct(int32_t firstValueArgument, int32_t secondValueArgument, int32_t thirdValueArgument,
                                                  int32_t fourthValueArgument)
{
    listNode.Construct();
    firstValue = firstValueArgument;
    secondValue = secondValueArgument;
    thirdValue = thirdValueArgument;
    fourthValue = fourthValueArgument;
    listNode.vtable = reinterpret_cast<void *>(static_cast<uintptr_t>(kVtableAddress));
    EcoNodeList *allocatedList = static_cast<EcoNodeList *>(EconomyNew(sizeof(EcoNodeList)));
    if (allocatedList != nullptr) {
        allocatedList->Construct();
        list = allocatedList;
    } else {
        list = nullptr;
    }
    return this;
}

/* 0x1980A9D0 (thiscall, one stack argument: flags; ret 4; returns this):
 *   push esi; mov esi, ecx; call 0x1980A9F0; if (flags & 1) operator delete(esi); mov eax, esi; ret 4 */
EcoNodeHoldingList *EcoNodeHoldingList::DeletingDestructor(uint8_t flags)
{
    DestructBody();
    if ((flags & 1u) != 0)
        EconomyDelete(this);
    return this;
}

/* hook thunks: the calling convention and the stack cleanup of the original; S4R_NO_TAIL_JUMP keeps the ret visible */
void CC_THISCALL S4R_EcoNodeHoldingList_DestructBody(EcoNodeHoldingList *self)
{
    self->DestructBody();
    S4R_NO_TAIL_JUMP();
}

EcoNodeHoldingList *CC_THISCALL S4R_EcoNodeHoldingList_Construct(EcoNodeHoldingList *self, int32_t firstValue, int32_t secondValue,
                                                                 int32_t thirdValue, int32_t fourthValue)
{
    EcoNodeHoldingList *result = self->Construct(firstValue, secondValue, thirdValue, fourthValue);
    S4R_NO_TAIL_JUMP();
    return result;
}

EcoNodeHoldingList *CC_THISCALL S4R_EcoNodeHoldingList_DeletingDestructor(EcoNodeHoldingList *self, uint8_t flags)
{
    EcoNodeHoldingList *result = self->DeletingDestructor(flags);
    S4R_NO_TAIL_JUMP();
    return result;
}

} /* namespace engine::economyai */
