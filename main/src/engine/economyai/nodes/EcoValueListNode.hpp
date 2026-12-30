/*
 * EcoValueListNode.hpp - a list node of EconomyAI.dll (DLL table 0x19816268) that derives from EcoListNode (the class name is
 * a guess: the node carries three values after the list fields; EcoNumberedNodeRegistry reads it as an EcoNode: id, kind,
 * stateFlag). Its destructor (0x1980A8E0 / 0x1980A930) does nothing of its own.
 */
#ifndef S4R_ENGINE_ECONOMYAI_ECOVALUELISTNODE_HPP
#define S4R_ENGINE_ECONOMYAI_ECOVALUELISTNODE_HPP

#include <stddef.h>
#include <stdint.h>
#include "engine/economyai/nodes/EcoListNode.hpp"

namespace engine::economyai {

class EcoValueListNode : public EcoListNode {
public:
    /* 0x1980A8C0 (thiscall, ret 0): the three values are not set */
    EcoValueListNode() {}

    /* 0x1980A900 (thiscall, three arguments; ret 0xC) */
    EcoValueListNode(int32_t firstValue, int32_t secondValue, int32_t thirdValue)
        : firstValue(firstValue), secondValue(secondValue), thirdValue(thirdValue)
    {
    }

    int32_t firstValue;          /* +0x0C */
    int32_t secondValue;         /* +0x10 */
    int32_t thirdValue;          /* +0x14 */
    uint8_t unknown18[0x14];     /* +0x18 .. +0x2B: not set by the constructors */
};

static_assert(offsetof(EcoValueListNode, firstValue) == 0x0C, "EcoValueListNode::firstValue");
static_assert(offsetof(EcoValueListNode, secondValue) == 0x10, "EcoValueListNode::secondValue");
static_assert(offsetof(EcoValueListNode, thirdValue) == 0x14, "EcoValueListNode::thirdValue");
static_assert(sizeof(EcoValueListNode) == 0x2C, "EcoValueListNode size");

} /* namespace engine::economyai */

#endif
