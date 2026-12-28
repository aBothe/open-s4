/*
 * EcoValueListNode.hpp - a list node of EconomyAI.dll with the vtable 0x19816268 that derives from EcoListNode (the class
 * name is a guess: the node carries three values after the list fields). Its constructors 0x1980A8C0 and 0x1980A900, its
 * destructor body 0x1980A930 and its scalar deleting destructor 0x1980A8E0 are ported here.
 *
 * Ported here (original address, convention, ret N):
 *   0x1980A8C0 InitializeEmpty                thiscall, no arguments, ret 0, returns this
 *   0x1980A900 InitializeWithValues           thiscall, 3 arguments, ret 0xC, returns this
 *   0x1980A930 DestructBody                   thiscall, no arguments, ret 0 (sets the EcoListNode vtable 0x198160D0)
 *   0x1980A8E0 DeletingDestructor             thiscall, 1 argument (flags), ret 4, returns this
 * Not ported: 0x1980A940 (constructor of a 0x34-byte node with a list, exception frame) and 0x1980A9D0 (a deleting destructor
 * that calls 0x1980A9F0, outside this group).
 */
#ifndef S4R_ENGINE_ECONOMYAI_ECOVALUELISTNODE_HPP
#define S4R_ENGINE_ECONOMYAI_ECOVALUELISTNODE_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"
#include "engine/economyai/nodes/EcoListNode.hpp"

namespace engine::economyai {

class EcoValueListNode : public EcoListNode {
public:
    /* 0x1980A8C0 (thiscall, no arguments; ret 0; returns this): EcoListNode::Construct, then the vtable 0x19816268.
     * The three values are not set. */
    EcoValueListNode *InitializeEmpty();

    /* 0x1980A900 (thiscall, three arguments; ret 0xC; returns this): EcoListNode::Construct, the three arguments into the
     * values, then the vtable 0x19816268. */
    EcoValueListNode *InitializeWithValues(int32_t firstValue, int32_t secondValue, int32_t thirdValue);

    /* 0x1980A930 (thiscall, no arguments; ret 0): sets the vtable back to the EcoListNode table 0x198160D0. Nothing else. */
    void DestructBody();

    /* 0x1980A8E0 (thiscall, one argument: flags; ret 4; returns this): DestructBody(); when bit 0 of flags is set, the block is
     * freed with the DLL's operator delete. */
    EcoValueListNode *DeletingDestructor(uint8_t flags);

    /* 0x19816268 is the vtable of this class (the vptr is stored as the original address, see EcoListNode). */
    static constexpr uintptr_t kVtableAddress = 0x19816268u;

    /* data members after the EcoListNode part (+0x00 vtable, +0x04 next, +0x08 index) */
    int32_t firstValue;   /* +0x0C: first argument of InitializeWithValues (meaning not known) */
    int32_t secondValue;  /* +0x10: second argument of InitializeWithValues (meaning not known) */
    int32_t thirdValue;   /* +0x14: third argument of InitializeWithValues (meaning not known) */
};

static_assert(offsetof(EcoValueListNode, firstValue) == 0x0C, "EcoValueListNode::firstValue");
static_assert(offsetof(EcoValueListNode, secondValue) == 0x10, "EcoValueListNode::secondValue");
static_assert(offsetof(EcoValueListNode, thirdValue) == 0x14, "EcoValueListNode::thirdValue");

/* hook thunks: the original calling convention and ret N, defined in EcoValueListNode.cpp */
EcoValueListNode *CC_THISCALL S4R_EcoValueListNode_InitializeEmpty(EcoValueListNode *self);
EcoValueListNode *CC_THISCALL S4R_EcoValueListNode_InitializeWithValues(EcoValueListNode *self, int32_t firstValue,
                                                                        int32_t secondValue, int32_t thirdValue);
void CC_THISCALL S4R_EcoValueListNode_DestructBody(EcoValueListNode *self);
EcoValueListNode *CC_THISCALL S4R_EcoValueListNode_DeletingDestructor(EcoValueListNode *self, uint8_t flags);

} /* namespace engine::economyai */

#endif
