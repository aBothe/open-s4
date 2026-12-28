/*
 * EcoKeyedListNode.hpp - an EcoListNode of EconomyAI.dll with the vtable 0x198160F8 (base table 0x198160D0). It owns one
 * EcoKeyNode copy at +0x0C, a stored int at +0x10 and an EcoNodeList at +0x14. The class name and the names of the two
 * owned parts are guesses from the constructor (0x19802560) and the destructor (0x198024F0). Size 0x18.
 */
#ifndef S4R_ENGINE_ECONOMYAI_ECOKEYEDLISTNODE_HPP
#define S4R_ENGINE_ECONOMYAI_ECOKEYEDLISTNODE_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"
#include "engine/economyai/nodes/EcoKeyNode.hpp"
#include "engine/economyai/nodes/EcoListNode.hpp"
#include "engine/economyai/nodes/EcoNodeList.hpp"

namespace engine::economyai {

class EcoKeyedListNode : public EcoListNode {
public:
    /* 0x198160F8 is the vptr of this class; its table has slot 0 (the deleting destructor 0x198024D0). */
    static constexpr uintptr_t kKeyedListNodeVtableAddress = 0x198160F8u;

    /* 0x19802560 (thiscall, two stack arguments: storedValue, keySource; ret 8; returns this): base construction; the key
     * node is a copy of keySource (null when its allocation fails); storedValue is kept at +0x10; the list at +0x14 is a new
     * EcoNodeList (null when its allocation fails). The exception frame of the original is not reproduced. */
    EcoKeyedListNode *Construct(int32_t storedValue, const EcoKeyNode *keySource);

    /* 0x198024B0 (thiscall, no arguments; ret 0; returns this): base construction and the vptr 0x198160F8 only; the three
     * fields after the links are left as they are (the original does not set them). */
    EcoKeyedListNode *ConstructNodeOnly();

    /* 0x198024D0 (thiscall, one argument: flags; ret 4; returns this): DestructBody(); deletes this when bit 0 of flags is set. */
    EcoKeyedListNode *ScalarDeletingDestructor(uint8_t flags);

    /* 0x198024F0 (thiscall, no arguments; ret 0): sets the vptr to 0x198160F8; clears and frees the list at +0x14 when it
     * exists; when the key node at +0x0C exists, calls its deleting destructor through its own table (slot 0, flags 1);
     * then sets the vptr to the base table 0x198160D0. */
    void DestructBody();

    /* 0x19802680 (thiscall, one argument: node; ret 4; returns the result of EcoNodeList::Append on the list at +0x14). */
    int32_t AppendNode(EcoListNode *node);

    /* data members (layout asserts below) */
    EcoKeyNode *keyNode;     /* +0x0C: a copy of the key argument; null when its allocation failed */
    int32_t storedValue;     /* +0x10: the first argument of Construct; meaning not known */
    EcoNodeList *list;       /* +0x14: the list the node owns; null when its allocation failed */
};

static_assert(offsetof(EcoKeyedListNode, keyNode) == 0x0C, "EcoKeyedListNode::keyNode");
static_assert(offsetof(EcoKeyedListNode, storedValue) == 0x10, "EcoKeyedListNode::storedValue");
static_assert(offsetof(EcoKeyedListNode, list) == 0x14, "EcoKeyedListNode::list");
static_assert(sizeof(EcoKeyedListNode) == 0x18, "EcoKeyedListNode size");

/* hook thunks of EcoKeyedListNode (the original calling conventions) */
EcoKeyedListNode *CC_THISCALL S4R_EcoKeyedListNode_Construct(EcoKeyedListNode *self, int32_t storedValue, const EcoKeyNode *keySource);
EcoKeyedListNode *CC_THISCALL S4R_EcoKeyedListNode_ConstructNodeOnly(EcoKeyedListNode *self);
EcoKeyedListNode *CC_THISCALL S4R_EcoKeyedListNode_ScalarDeletingDestructor(EcoKeyedListNode *self, uint8_t flags);
void CC_THISCALL S4R_EcoKeyedListNode_DestructBody(EcoKeyedListNode *self);
int32_t CC_THISCALL S4R_EcoKeyedListNode_AppendNode(EcoKeyedListNode *self, EcoListNode *node);

} /* namespace engine::economyai */

#endif
