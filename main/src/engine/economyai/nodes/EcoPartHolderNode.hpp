/*
 * EcoPartHolderNode.hpp - a list node of EconomyAI.dll that holds one part object (+0x10, built by 0x19802970) and a value (+0x0C).
 * Two vtables share this layout: 0x198160E0 (constructor 0x19802140, destructor 0x198021D0 / body 0x198021F0) and 0x198160E8
 * (constructor 0x19802240, destructor 0x198022D0 / body 0x198022F0). The class name is a guess.
 * The constructor reads four words of its second argument (a caller's record: words 3..6, the offsets +0x0C..+0x18) for the part.
 */
#ifndef S4R_ENGINE_ECONOMYAI_ECOPARTHOLDERNODE_HPP
#define S4R_ENGINE_ECONOMYAI_ECOPARTHOLDERNODE_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"
#include "engine/economyai/nodes/EcoListNode.hpp"

namespace engine {
namespace economyai {

class EcoPartHolderNode : public EcoListNode {
public:
    /* the two vtables of this layout (both are stored by the constructors) */
    static constexpr uintptr_t kVtableAddressFirst = 0x198160E0u;
    static constexpr uintptr_t kVtableAddressSecond = 0x198160E8u;

    /* constructor body for one vtable (0x19802140 and 0x19802240, thiscall, two stack arguments; ret 8; returns this):
     * base constructor, +0x0C = value, vptr = vtableAddress, the part = operator new(0x1C) built by 0x19802970 with the words
     * partWords[3..6] (0 when the allocation fails); the part is stored at +0x10 last. */
    EcoPartHolderNode *Construct(uintptr_t vtableAddress, int32_t value, const int32_t *partWords);
    /* deleting destructor for one vtable (0x198021D0 and 0x198022D0, thiscall, one stack argument; ret 4; returns this) */
    EcoPartHolderNode *DeletingDestructor(uintptr_t vtableAddress, uint32_t flags);
    /* destructor body for one vtable (0x198021F0 and 0x198022F0, thiscall, no arguments; ret 0): deletes the part through its
     * vtable slot 0 with flag 1, then the vptr is EcoListNode's table */
    void DestructorBody(uintptr_t vtableAddress);

    int32_t value0C;       /* +0x0C: the first argument of the constructor */
    EcoListNode *part;     /* +0x10: the part object built by 0x19802970 */
};

static_assert(offsetof(EcoPartHolderNode, value0C) == 0x0C, "EcoPartHolderNode::value0C");
static_assert(offsetof(EcoPartHolderNode, part) == 0x10, "EcoPartHolderNode::part");

EcoPartHolderNode *CC_THISCALL S4R_EcoPartHolderNode_ConstructFirst(EcoPartHolderNode *self, int32_t value, const int32_t *partWords);
EcoPartHolderNode *CC_THISCALL S4R_EcoPartHolderNode_DeletingDestructorFirst(EcoPartHolderNode *self, uint32_t flags);
void CC_THISCALL S4R_EcoPartHolderNode_DestructorBodyFirst(EcoPartHolderNode *self);
EcoPartHolderNode *CC_THISCALL S4R_EcoPartHolderNode_ConstructSecond(EcoPartHolderNode *self, int32_t value, const int32_t *partWords);
EcoPartHolderNode *CC_THISCALL S4R_EcoPartHolderNode_DeletingDestructorSecond(EcoPartHolderNode *self, uint32_t flags);
void CC_THISCALL S4R_EcoPartHolderNode_DestructorBodySecond(EcoPartHolderNode *self);

} /* namespace economyai */
} /* namespace engine */

#endif
