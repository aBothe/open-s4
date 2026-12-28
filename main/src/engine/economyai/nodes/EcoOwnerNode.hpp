/*
 * EcoOwnerNode.hpp - a list node of EconomyAI.dll that owns a node (+0x10) and a candidate entry (+0x14) (vtable 0x198160D8,
 * derived from EcoListNode). The class name is a guess from the destructor, which deletes both owned objects. The owned node is
 * deleted through its vtable slot 0 with flag 1, as the original does; the entry is freed after its empty destructor body.
 * Rebuilt: 0x198020E0 (constructor), 0x19802040 (deleting destructor), 0x19802060 (destructor body), 0x19801F50 (setter of +0x14).
 * The setter's caller 0x198130D0 is outside this group, so the owner class of +0x14 is a guess.
 */
#ifndef S4R_ENGINE_ECONOMYAI_ECOOWNERNODE_HPP
#define S4R_ENGINE_ECONOMYAI_ECOOWNERNODE_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"
#include "engine/economyai/nodes/EcoListNode.hpp"
#include "engine/economyai/planning/EcoCandidateEntry.hpp"

namespace engine {
namespace economyai {

class EcoOwnerNode : public EcoListNode {
public:
    /* 0x198160D8 is the vptr of this class */
    static constexpr uintptr_t kVtableAddress = 0x198160D8u;

    /* 0x198020E0 (thiscall, three stack arguments; ret 0xC; returns this) */
    EcoOwnerNode *Construct(int32_t value, EcoListNode *ownedNode, EcoCandidateEntry *entry);
    /* 0x19802020 (thiscall, no arguments; ret 0; returns this): base construction and the vptr 0x198160D8; the three fields
     * after the links are not set. */
    EcoOwnerNode *ConstructNodeOnly();
    /* 0x19802040 (thiscall, one stack argument: flags; ret 4; returns this) */
    EcoOwnerNode *DeletingDestructor(uint32_t flags);
    /* 0x19802060 (thiscall, no arguments; ret 0): deletes the owned node, then the entry; the vptr ends as EcoListNode's table */
    void DestructorBody();
    /* 0x19801F50 (stdcall: this and the entry as stack arguments; ret 8): stores the entry at +0x14 */
    void SetEntry(EcoCandidateEntry *value);

    int32_t value0C;           /* +0x0C: the first argument of the constructor */
    EcoListNode *ownedNode;    /* +0x10: deleted through its vtable slot 0 by the destructor body */
    EcoCandidateEntry *entry;  /* +0x14: freed by the destructor body */
};

static_assert(offsetof(EcoOwnerNode, value0C) == 0x0C, "EcoOwnerNode::value0C");
static_assert(offsetof(EcoOwnerNode, ownedNode) == 0x10, "EcoOwnerNode::ownedNode");
static_assert(offsetof(EcoOwnerNode, entry) == 0x14, "EcoOwnerNode::entry");
static_assert(sizeof(EcoOwnerNode) == 0x18, "EcoOwnerNode size");

EcoOwnerNode *CC_THISCALL S4R_EcoOwnerNode_ConstructNodeOnly(EcoOwnerNode *self);
EcoOwnerNode *CC_THISCALL S4R_EcoOwnerNode_Construct(EcoOwnerNode *self, int32_t value, EcoListNode *ownedNode, EcoCandidateEntry *entry);
EcoOwnerNode *CC_THISCALL S4R_EcoOwnerNode_DeletingDestructor(EcoOwnerNode *self, uint32_t flags);
void CC_THISCALL S4R_EcoOwnerNode_DestructorBody(EcoOwnerNode *self);
void CC_STDCALL S4R_EcoOwnerNode_SetEntry(EcoOwnerNode *self, EcoCandidateEntry *value);

} /* namespace economyai */
} /* namespace engine */

#endif
