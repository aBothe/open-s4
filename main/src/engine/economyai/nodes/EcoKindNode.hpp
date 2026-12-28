/*
 * EcoKindNode.hpp - a list node of EconomyAI.dll with two values (vtable 0x19816278; constructor 0x1980AA50, deleting destructor
 * 0x1980AA80, destructor body 0x1980AAA0). The class name is a guess: it is a node of an EcoNodeList with an id and a kind (the two
 * values the constructor stores at +0x0C and +0x10). The base part is EcoListNode; slot 1 of the vtable is EcoListNode's IndexAsFloat.
 */
#ifndef S4R_ENGINE_ECONOMYAI_ECOKINDNODE_HPP
#define S4R_ENGINE_ECONOMYAI_ECOKINDNODE_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"
#include "engine/economyai/nodes/EcoListNode.hpp"

namespace engine::economyai {

class EcoKindNode {
public:
    /* 0x1980AA50 (thiscall, two arguments: the id, then the kind; ret 8; returns this): base constructor, then the id, the vtable
     * 0x19816278 and the kind. */
    EcoKindNode *Construct(int32_t id, int32_t kind);

    /* 0x1980AA80 (thiscall, one argument: flags; ret 4; returns this): slot 0 of the vtable, the deleting destructor. The block is
     * freed with the DLL's operator delete when bit 0 of flags is set. */
    EcoKindNode *DeletingDestructor(uint32_t flags);

    /* 0x1980AAA0 (thiscall, no arguments; ret 0): destructor body; the vtable becomes the base one, 0x198160D0. */
    void DestructBody();

    /* 0x19816278: the vtable of this class (the original table address; the class has no C++ virtual functions) */
    static constexpr uintptr_t kVtableAddress = 0x19816278u;

    EcoListNode listNode;  /* +0x00 .. +0x0B: the base part (vtable, next, index) */
    int32_t id;            /* +0x0C: the first argument of the constructor */
    int32_t kind;          /* +0x10: the second argument of the constructor */
};

static_assert(offsetof(EcoKindNode, listNode) == 0x00, "EcoKindNode::listNode");
static_assert(offsetof(EcoKindNode, id) == 0x0C, "EcoKindNode::id");
static_assert(offsetof(EcoKindNode, kind) == 0x10, "EcoKindNode::kind");

/* hook thunks (defined in EcoKindNode.cpp) */
EcoKindNode *CC_THISCALL S4R_EcoKindNode_Construct(EcoKindNode *self, int32_t id, int32_t kind);
EcoKindNode *CC_THISCALL S4R_EcoKindNode_DeletingDestructor(EcoKindNode *self, uint32_t flags);
void CC_THISCALL S4R_EcoKindNode_DestructBody(EcoKindNode *self);

} /* namespace engine::economyai */

#endif
