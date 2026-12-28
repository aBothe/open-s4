/*
 * EcoNodeList_Clear.cpp - EcoNodeList::Clear (0x19802E40, see EcoNodeList.hpp). 0x19802C20 is a jump to this address, so the
 * hook here also serves that entry. The thunk at the bottom keeps the calling convention and ret 0.
 */
#include "msvc6.h"
#include "engine/economyai/nodes/EcoListNode.hpp"
#include "engine/economyai/nodes/EcoNodeList.hpp"

namespace engine {
namespace economyai {

namespace {

/* Calls slot 0 of a node's vtable (the scalar deleting destructor) with flag 1: push 1; call [vptr]. */
void DeleteNodeThroughVtable(EcoListNode *node)
{
    auto deletingDestructor = reinterpret_cast<EcoListNode *(CC_THISCALL *)(EcoListNode *, uint8_t)>(VFUNC(node, 0));
    deletingDestructor(node, 1);
}

} /* namespace */

/* 0x19802E40 (thiscall, ret 0): every node is deleted through its vtable slot 0 in list order (the next link is read before
 * the call), then head, count and cursor are set to 0. */
void EcoNodeList::Clear()
{
    EcoListNode *node = First();
    if (node != nullptr) {
        do {
            EcoListNode *following = node->next;
            DeleteNodeThroughVtable(node);
            node = following;
        } while (node != nullptr);
    }
    head = nullptr;
    count = 0;
    cursor = nullptr;
}

/* ---- thunk: original calling convention and ret N ---- */

void CC_THISCALL S4R_EcoNodeList_Clear(EcoNodeList *self)
{
    self->Clear();
    S4R_NO_TAIL_JUMP();
}

} /* namespace economyai */
} /* namespace engine */
