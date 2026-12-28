/*
 * EcoOwningListNode.hpp - an EcoListNode of EconomyAI.dll with the vtable 0x19816108 (base table 0x198160D0) that owns an
 * EcoNodeList at +0x0C. The class name is a guess from its constructor, destructor and the list calls it forwards
 * (0x19802A80, 0x19802AF0, 0x19802B10, 0x19802B70..0x19802B90). Size 0x10.
 * 0x19802430 has the same body as the list count 0x19802B70; its object's class is not confirmed, so the entry is hooked
 * on this class's member as a second thunk.
 */
#ifndef S4R_ENGINE_ECONOMYAI_ECOOWNINGLISTNODE_HPP
#define S4R_ENGINE_ECONOMYAI_ECOOWNINGLISTNODE_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"
#include "engine/economyai/nodes/EcoListNode.hpp"
#include "engine/economyai/nodes/EcoNodeList.hpp"

namespace engine::economyai {

class EcoOwningListNode : public EcoListNode {
public:
    /* 0x19816108 is the vptr of this class; its table has slot 0 (the deleting destructor 0x19802AF0). */
    static constexpr uintptr_t kOwningListNodeVtableAddress = 0x19816108u;

    /* 0x19802A80 (thiscall, no arguments; ret 0; returns this): base construction, the vptr, and a new EcoNodeList at +0x0C
     * (null when the allocation fails). */
    EcoOwningListNode *ConstructWithList();

    /* 0x19802AF0 (thiscall, one argument: flags; ret 4; returns this): DestructBody(); deletes this when bit 0 of flags is set. */
    EcoOwningListNode *ScalarDeletingDestructor(uint8_t flags);

    /* 0x19802B10 (thiscall, no arguments; ret 0): sets the vptr to 0x19816108, clears and frees the list at +0x0C when it exists,
     * then sets the vptr to the base table 0x198160D0. */
    void DestructBody();

    /* 0x19802B70 (thiscall, no arguments; ret 0; returns the count of the list). The same body is at 0x19802430. */
    int32_t ListCount() const;

    /* 0x19802B80 (thiscall, one argument: index; ret 4; returns the node of that index from the list, as FindByIndex gives it). */
    EcoListNode *FindListNodeByIndex(int32_t index) const;

    /* 0x19802B90 (thiscall, one argument: node; ret 4; returns the result of EcoNodeList::Append). */
    int32_t AppendListNode(EcoListNode *node);

    /* 0x19802440 (thiscall, two stack arguments: first, second; ret 8; returns the result of EcoNodeList::Append): allocates
     * a 0x14-byte record, constructs it with (first, second) through 0x19802140 (not ported; called by address), and appends
     * it to the list. The record is appended as null when the allocation fails. */
    int32_t AppendRecord(uint32_t first, uint32_t second);

    /* data members (layout asserts below) */
    EcoNodeList *list; /* +0x0C: the list the node owns; null when its allocation failed */
};

static_assert(offsetof(EcoOwningListNode, list) == 0x0C, "EcoOwningListNode::list");
static_assert(sizeof(EcoOwningListNode) == 0x10, "EcoOwningListNode size");

/* hook thunks of EcoOwningListNode (the original calling conventions) */
EcoOwningListNode *CC_THISCALL S4R_EcoOwningListNode_ConstructWithList(EcoOwningListNode *self);
EcoOwningListNode *CC_THISCALL S4R_EcoOwningListNode_ScalarDeletingDestructor(EcoOwningListNode *self, uint8_t flags);
void CC_THISCALL S4R_EcoOwningListNode_DestructBody(EcoOwningListNode *self);
int32_t CC_THISCALL S4R_EcoOwningListNode_ListCount(const EcoOwningListNode *self);
int32_t CC_THISCALL S4R_EcoOwningListNode_ListCountAt0x19802430(const EcoOwningListNode *self);
EcoListNode *CC_THISCALL S4R_EcoOwningListNode_FindListNodeByIndex(const EcoOwningListNode *self, int32_t index);
int32_t CC_THISCALL S4R_EcoOwningListNode_AppendListNode(EcoOwningListNode *self, EcoListNode *node);
int32_t CC_THISCALL S4R_EcoOwningListNode_AppendRecord(EcoOwningListNode *self, uint32_t first, uint32_t second);

} /* namespace engine::economyai */

#endif
