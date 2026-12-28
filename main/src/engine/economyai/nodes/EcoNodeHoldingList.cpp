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

/* hook thunk: the calling convention and the stack cleanup of the original; S4R_NO_TAIL_JUMP keeps the ret visible */
void CC_THISCALL S4R_EcoNodeHoldingList_DestructBody(EcoNodeHoldingList *self)
{
    self->DestructBody();
    S4R_NO_TAIL_JUMP();
}

} /* namespace engine::economyai */
