/*
 * EcoListNode.hpp - the node base of the EconomyAI.dll list (a singly linked list with a position index). Its name is a guess
 * from the list code (0x19802C10..0x19802E80). The DLL's table of this class is 0x198160D0: slot 0 the scalar deleting
 * destructor (0x19802000), slot 1 the index as a float (0x19802CB0).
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
    /* 0x19802C90 (thiscall, ret 0): next and index 0 */
    EcoListNode() : next(nullptr), index(0) {}

    /* slot 0 (0x19802000) */
    virtual ~EcoListNode();

    /* 0x19802CB0 (slot 1; thiscall, one stack argument the callee ignores; ret 4; the index on the x87 stack, as fild does it) */
    virtual float IndexAsFloat(int32_t ignoredArgument) const;

    EcoListNode *next;        /* +0x04: the following node, 0 at the end */
    int32_t index;            /* +0x08: position in the list, written by EcoNodeList::RenumberNodes */
};

static_assert(offsetof(EcoListNode, next) == 0x04, "EcoListNode::next");
static_assert(offsetof(EcoListNode, index) == 0x08, "EcoListNode::index");
static_assert(sizeof(EcoListNode) == 0x0C, "EcoListNode size");

} /* namespace economyai */
} /* namespace engine */

#endif
