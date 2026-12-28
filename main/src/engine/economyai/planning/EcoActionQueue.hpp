/*
 * EcoActionQueue.hpp - the owner of the action node list of EconomyAI.dll (the object whose +0x04 is an EcoNodeList). Its vtable
 * is set by a constructor outside this group; the slots 9 and 10 are called by ProbeAndApply and their owner is not known.
 * The class name is a guess from the node types it inserts (EcoActionNode-like parts with a priority number).
 * Rebuilt: 0x19801220 (InsertNode), 0x19801950 (ProbeAndApply). Still original and called by address: 0x19801300 (the insertion
 * into the list, which takes the new part and entry and returns its result).
 * Not reproduced: the exception frame of InsertNode, which would free the two temporaries when 0x19801300 throws.
 */
#ifndef S4R_ENGINE_ECONOMYAI_ECOACTIONQUEUE_HPP
#define S4R_ENGINE_ECONOMYAI_ECOACTIONQUEUE_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"
#include "engine/economyai/nodes/EcoNodeList.hpp"
#include "engine/economyai/nodes/EcoKeyedListNode.hpp"

namespace engine {
namespace economyai {

class EcoActionQueue {
public:
    /* 0x19801220 (thiscall, five stack arguments: prNr, and the four words of the new part; ret 0x14; returns the result of
     * 0x19801300). Creates a part (0x19802970, operator new 0x1C) and an entry (EcoCandidateEntry, operator new 0x18), inserts
     * them through 0x19801300, then deletes both temporaries (the part through its vtable slot 0 with flag 1, the entry through
     * its empty destructor body and operator delete). Either is skipped when its allocation returns 0. */
    int32_t InsertNode(int32_t prNr, int32_t partWordFirst, int32_t partWordSecond, int32_t partWordThird, int32_t partWordFourth);

    /* 0x19801170 (thiscall, two stack arguments: actionId, prNr; ret 8; returns the result of EcoNodeList::Append on the nodes):
     * a new EcoActionNode (operator new 0x14, constructed with the two arguments; null when the allocation fails) is appended.
     * The original's exception frame (it frees nothing on the normal path) is not reproduced. */
    int32_t AppendAction(int32_t actionId, int32_t prNr);

    /* 0x19801CF0 (thiscall, one stack argument: a keyed node or 0; ret 4): when the node is not 0, the tree below it is walked
     * with slot 7 (ApplySlotToKeyedTree). */
    void ApplySlot7ToKeyedTreeIfPresent(EcoKeyedListNode *node);

    /* 0x19801D80 (thiscall, one stack argument: keyed node; ret 4): ApplySlotToKeyedTree(node, 7) */
    void ApplySlot7ToKeyedTree(EcoKeyedListNode *node);

    /* 0x19801D10 (thiscall, one stack argument: keyed node; ret 4): ApplySlotToKeyedTree(node, 8). The original has no direct caller
     * in its DLL: it is reached through a table or from outside. */
    void ApplySlot8ToKeyedTree(EcoKeyedListNode *node);

    /* the common body of 0x19801D80 and 0x19801D10 (both are the same code except the vtable slot): the children are walked in
     * order (each one with nodeCount + 1 while it is walked), then vtable slot slotIndex is called with (this, node.storedValue,
     * node.keyNode). The list of the children is read again at each step. */
    void ApplySlotToKeyedTree(EcoKeyedListNode *node, uint32_t slotIndex);

    /* 0x19801950 (thiscall, two stack arguments; ret 8): state = slot 9 (+0x24) of the vtable with both arguments; when state is 1
     * or 2 the result of slot 10 (+0x28) with both arguments is returned, otherwise 0. */
    int32_t ProbeAndApply(int32_t firstArgument, int32_t secondArgument);

    void *vtable;                   /* +0x00: the vtable (set outside this group) */
    EcoNodeList *nodes;             /* +0x04: the list of the nodes (EcoNodeList: count at +4 is read by 0x19801300) */
    int32_t unknown08;              /* +0x08: not read by the ported functions */
    int32_t nodeCount;              /* +0x0C: count of the nodes; set to 0 by InsertNode before the insertion */
    int32_t maximumNodeCount;       /* +0x10: limit compared with nodeCount + 1 by 0x19801300 */
    int32_t secondaryLimit;         /* +0x14: second limit of 0x19801300 (used only when not 0); meaning not known */
};

static_assert(offsetof(EcoActionQueue, vtable) == 0x00, "EcoActionQueue::vtable");
static_assert(offsetof(EcoActionQueue, nodes) == 0x04, "EcoActionQueue::nodes");
static_assert(offsetof(EcoActionQueue, nodeCount) == 0x0C, "EcoActionQueue::nodeCount");
static_assert(offsetof(EcoActionQueue, maximumNodeCount) == 0x10, "EcoActionQueue::maximumNodeCount");
static_assert(offsetof(EcoActionQueue, secondaryLimit) == 0x14, "EcoActionQueue::secondaryLimit");

int32_t CC_THISCALL S4R_EcoActionQueue_InsertNode(EcoActionQueue *self, int32_t prNr, int32_t partWordFirst, int32_t partWordSecond,
                                                  int32_t partWordThird, int32_t partWordFourth);
int32_t CC_THISCALL S4R_EcoActionQueue_ProbeAndApply(EcoActionQueue *self, int32_t firstArgument, int32_t secondArgument);
int32_t CC_THISCALL S4R_EcoActionQueue_AppendAction(EcoActionQueue *self, int32_t actionId, int32_t prNr);
void CC_THISCALL S4R_EcoActionQueue_ApplySlot7ToKeyedTreeIfPresent(EcoActionQueue *self, EcoKeyedListNode *node);
void CC_THISCALL S4R_EcoActionQueue_ApplySlot7ToKeyedTree(EcoActionQueue *self, EcoKeyedListNode *node);
void CC_THISCALL S4R_EcoActionQueue_ApplySlot8ToKeyedTree(EcoActionQueue *self, EcoKeyedListNode *node);

} /* namespace economyai */
} /* namespace engine */

#endif
