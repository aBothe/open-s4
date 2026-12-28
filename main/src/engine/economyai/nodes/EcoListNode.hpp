/*
 * EcoListNode.hpp - the node base of the EconomyAI.dll list (a singly linked list with a position index). Its name is a guess
 * from the list code (0x19802C10..0x19802E80): the vtable 0x198160D0 has two slots (slot 0 the scalar deleting destructor
 * 0x19802000, slot 1 the index as a float 0x19802CB0). Derived node classes use their own vtables (0x198160D8, ...) and
 * call this constructor. There is no C++ vtable: the vptr is stored as the original address.
 */
#ifndef S4R_ENGINE_ECONOMYAI_ECOLISTNODE_HPP
#define S4R_ENGINE_ECONOMYAI_ECOLISTNODE_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"

namespace engine {
namespace economyai {

class EcoListNode {
public:
    /* 0x19802C90 (thiscall, ret 0): sets the vptr to 0x198160D0, next and index to 0. Used as the base constructor. */
    void Construct();

    /* 0x19802000 (slot 0 of 0x198160D0; thiscall, one argument flags; ret 4; returns this): sets the vptr back to 0x198160D0;
     * when bit 0 of flags is set, the block is freed with the DLL's operator delete. */
    EcoListNode *ScalarDeletingDestructor(uint8_t flags);

    /* 0x19802CB0 (slot 1 of 0x198160D0; thiscall, one stack argument the caller ignores; ret 4; returns the index on the x87
     * stack, as fild does it). */
    float IndexAsFloat(int32_t ignoredArgument) const;

    /* 0x198160D0 is the vptr of this base class; derived node classes store their own table address (0x198160D8, ...). */
    static constexpr uintptr_t kVtableAddress = 0x198160D0u;

    /* 0x198051A0 (thiscall, no arguments; ret 0): stores the base vtable 0x198160D0 only. The destructor bodies of the derived
     * records step down to it before their block is freed. */
    void StepDownToBaseVtable();

    /* 0x19801F10 (stdcall, three stack arguments: node, next, index; ret 0xC; returns node): stores the next link and the
     * index of a node (the layout of EcoListNode). Used for nodes that are not owned by a list yet. */
    static EcoListNode *SetNextAndIndex(EcoListNode *node, EcoListNode *next, int32_t index);

    /* data members: the vptr is the original table address (not a C++ vtable) */
    void *vtable;             /* +0x00 */
    EcoListNode *next;        /* +0x04: the following node, 0 at the end */
    int32_t index;            /* +0x08: position in the list, written by EcoNodeList::RenumberNodes */
};

static_assert(offsetof(EcoListNode, vtable) == 0x00, "EcoListNode::vtable");
static_assert(offsetof(EcoListNode, next) == 0x04, "EcoListNode::next");
static_assert(offsetof(EcoListNode, index) == 0x08, "EcoListNode::index");
static_assert(sizeof(EcoListNode) == 0x0C, "EcoListNode size");

} /* namespace economyai */
} /* namespace engine */

namespace engine {
namespace economyai {
EcoListNode *CC_THISCALL S4R_EcoListNode_ScalarDeletingDestructor(EcoListNode *self, uint8_t flags);
EcoListNode *CC_THISCALL S4R_EcoListNode_Construct(EcoListNode *self);
float CC_THISCALL S4R_EcoListNode_IndexAsFloat(EcoListNode *self, int32_t ignoredArgument);
void CC_THISCALL S4R_EcoListNode_StepDownToBaseVtable(EcoListNode *self);
EcoListNode *CC_STDCALL S4R_EcoListNode_SetNextAndIndex(EcoListNode *node, EcoListNode *next, int32_t index);
} /* namespace economyai */
} /* namespace engine */

#endif
