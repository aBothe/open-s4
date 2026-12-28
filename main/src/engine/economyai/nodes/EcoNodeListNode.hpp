/*
 * EcoNodeListNode.hpp - a list node of EconomyAI.dll that owns an EcoNodeList (+0x0C, allocated with operator new(0x0C)) (vtable
 * 0x198160F0, derived from EcoListNode). The class name is a guess. The destructor body clears that list through 0x19802C20
 * (EcoNodeList::Clear, a jump to 0x19802E40, not rebuilt) and frees it.
 * Rebuilt: 0x19802340 (constructor), 0x198023B0 (deleting destructor), 0x198023D0 (destructor body).
 */
#ifndef S4R_ENGINE_ECONOMYAI_ECONODELISTNODE_HPP
#define S4R_ENGINE_ECONOMYAI_ECONODELISTNODE_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"
#include "engine/economyai/nodes/EcoListNode.hpp"
#include "engine/economyai/nodes/EcoNodeList.hpp"

namespace engine {
namespace economyai {

class EcoNodeListNode : public EcoListNode {
public:
    /* 0x198160F0 is the vptr of this class */
    static constexpr uintptr_t kVtableAddress = 0x198160F0u;

    /* 0x19802340 (thiscall, no arguments; ret 0; returns this): base constructor, vptr, then the list is allocated and constructed
     * (0 when the allocation fails) */
    EcoNodeListNode *Construct();
    /* 0x198023B0 (thiscall, one stack argument: flags; ret 4; returns this) */
    EcoNodeListNode *DeletingDestructor(uint32_t flags);
    /* 0x198023D0 (thiscall, no arguments; ret 0): clears and frees the list, then the vptr is EcoListNode's table */
    void DestructorBody();

    EcoNodeList *nodes; /* +0x0C: the owned list */
};

static_assert(offsetof(EcoNodeListNode, nodes) == 0x0C, "EcoNodeListNode::nodes");
static_assert(sizeof(EcoNodeListNode) == 0x10, "EcoNodeListNode size");

EcoNodeListNode *CC_THISCALL S4R_EcoNodeListNode_Construct(EcoNodeListNode *self);
EcoNodeListNode *CC_THISCALL S4R_EcoNodeListNode_DeletingDestructor(EcoNodeListNode *self, uint32_t flags);
void CC_THISCALL S4R_EcoNodeListNode_DestructorBody(EcoNodeListNode *self);

} /* namespace economyai */
} /* namespace engine */

#endif
