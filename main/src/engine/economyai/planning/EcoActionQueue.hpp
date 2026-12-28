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

namespace engine {
namespace economyai {

class EcoActionQueue {
public:
    /* 0x19801220 (thiscall, five stack arguments: prNr, and the four words of the new part; ret 0x14; returns the result of
     * 0x19801300). Creates a part (0x19802970, operator new 0x1C) and an entry (EcoCandidateEntry, operator new 0x18), inserts
     * them through 0x19801300, then deletes both temporaries (the part through its vtable slot 0 with flag 1, the entry through
     * its empty destructor body and operator delete). Either is skipped when its allocation returns 0. */
    int32_t InsertNode(int32_t prNr, int32_t partWordFirst, int32_t partWordSecond, int32_t partWordThird, int32_t partWordFourth);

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

} /* namespace economyai */
} /* namespace engine */

#endif
