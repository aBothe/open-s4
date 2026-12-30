/*
 * EcoActionQueue.hpp - the owner of the action node list of EconomyAI.dll (the object whose +0x04 is an EcoNodeList), the
 * abstract base of EcoSectorPlanner. Its 11 virtual slots are those of the original's tables (the base table 0x1981609C has
 * only _purecall). The class name is a guess from the node types it inserts (EcoActionNode-like parts with a priority number).
 * Rebuilt: 0x19801000, 0x198010A0, 0x19801170, 0x19801220, 0x19801300, 0x19801670, 0x198019A0, 0x19801950, 0x19801AC0 and the tree walks.
 * Not reproduced: the exception frames, which would free the temporaries when a callee throws.
 */
#ifndef S4R_ENGINE_ECONOMYAI_ECOACTIONQUEUE_HPP
#define S4R_ENGINE_ECONOMYAI_ECOACTIONQUEUE_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"
#include "engine/economyai/nodes/EcoNodeList.hpp"
#include "engine/economyai/nodes/EcoKeyedListNode.hpp"
#include "engine/economyai/nodes/EcoOwningListNode.hpp"
#include "engine/economyai/planning/EcoCandidateEntry.hpp"
#include "engine/economyai/nodes/EcoListOwner.hpp"

namespace engine {
namespace economyai {

class EcoActionQueue {
public:
    /* 0x19801000 (thiscall, no arguments; ret 0; returns this): two new empty lists (null when the allocation fails),
     * nodeCount 0 and both limits 200. */
    EcoActionQueue();

    /* 0x198010A0 (thiscall, ret 0): both lists are cleared, freed and reset. Not virtual: the original's tables have no
     * destructor slot. */
    ~EcoActionQueue();

    /* slot 0: a new list of the candidates of an action */
    virtual EcoListOwner *CandidatesOfAction(int32_t actionId, EcoListNode *part) = 0;
    /* slot 1: the score of one node of a keyed tree (the maximize and mode words of ScoreKeyedNode). The naked
     * ScoreKeyedNode calls it at byte offset 4 of the table, so it stays the second virtual. */
    virtual double ScoreAction(int32_t actionId, const EcoListNode *part, int32_t maximize, int32_t mode) = 0;
    /* slot 2: asked for a checked action: 0 rejects it, 2 means it is done */
    virtual int32_t CheckAction(int32_t actionId, EcoListNode *part) = 0;
    /* slot 3: a new list of the parts the action needs, or null */
    virtual EcoOwningListNode *RequirementsOfAction(int32_t actionId, EcoListNode *part) = 0;
    /* slot 4: called before the candidates of an action are built */
    virtual void VisitAction(int32_t actionId, EcoListNode *part) = 0;
    /* slots 5 and 6: nothing rebuilt calls them */
    virtual int32_t UnusedSlot5() = 0;
    virtual void UnusedSlot6(int32_t argument) = 0;
    /* slot 7: the step of one node of a keyed tree, run by ApplyStepToKeyedTree */
    virtual int32_t ApplyStep(int32_t actionId, EcoListNode *part) = 0;
    /* slot 8: nothing rebuilt calls it */
    virtual void UnusedSlot8(int32_t firstArgument, int32_t secondArgument) = 0;
    /* slot 9: whether ApplyAction handles the action (1 or 2) */
    virtual int32_t ProbeAction(int32_t actionId, EcoListNode *part) = 0;
    /* slot 10: what exists for the action already, or 0 */
    virtual int32_t ApplyAction(int32_t actionId, EcoListNode *part) = 0;

    /* 0x19801300 (thiscall, three stack arguments: prNr, part, entry; ret 0xC; returns the new keyed node or 0): expands the
     * actions whose prNr is the argument into an EcoKeyedListNode, recursively through the candidates of the chosen action.
     * entry limits the search: value0C lowers secondaryLimit, value10 == 1 means a failed child fails the whole insertion. */
    EcoKeyedListNode *InsertIntoList(int32_t prNr, EcoListNode *part, EcoCandidateEntry *entry);

    /* 0x19801670 (thiscall, two stack arguments: the alternatives, the entry; ret 8; returns the best keyed node or 0): builds a
     * keyed node for each alternative and keeps the one with the best ScoreKeyedNode. entry: nodes.count != 0 asks for the
     * highest score (else the lowest), nodes.cursor is the score mode, value14 limits the number scored. */
    EcoKeyedListNode *ChooseAlternative(EcoOwningListNode *alternatives, EcoCandidateEntry *entry);

    /* 0x19801AC0 (thiscall, one stack argument: actionId; ret 4; returns al): true when checkedActions holds a node with that id */
    bool IsCheckedAction(int32_t actionId) const;

    /* 0x19801220 (thiscall, five stack arguments: prNr, and the four words of the new part; ret 0x14; returns the result of
     * InsertIntoList). Creates a part (0x19802970, operator new 0x1C) and an entry (EcoCandidateEntry, operator new 0x18), inserts
     * them through 0x19801300, then deletes both temporaries (the part through its vtable slot 0 with flag 1, the entry through
     * its empty destructor body and operator delete). Either is skipped when its allocation returns 0. */
    int32_t InsertNode(int32_t prNr, int32_t partWordFirst, int32_t partWordSecond, int32_t partWordThird, int32_t partWordFourth);

    /* 0x19801170 (thiscall, two stack arguments: actionId, prNr; ret 8; returns the result of EcoNodeList::Append on the nodes):
     * a new EcoActionNode (operator new 0x14, constructed with the two arguments; null when the allocation fails) is appended.
     * The original's exception frame (it frees nothing on the normal path) is not reproduced. */
    int32_t AppendAction(int32_t actionId, int32_t prNr);

    /* 0x19801CF0 (thiscall, one stack argument: a keyed node or 0; ret 4): when the node is not 0, ApplyStepToKeyedTree */
    void ApplyStepToKeyedTreeIfPresent(EcoKeyedListNode *node);

    /* 0x19801D80 (thiscall, one stack argument: keyed node; ret 4): the children are walked in order (each one with
     * nodeCount + 1 while it is walked), then ApplyStep is called with the node's stored value and key node. The list of the
     * children is read again at each step. */
    void ApplyStepToKeyedTree(EcoKeyedListNode *node);

    /* 0x19801950 (thiscall, two stack arguments; ret 8): state = ProbeAction; when it is 1 or 2 the result of ApplyAction,
     * otherwise 0. */
    int32_t ProbeAndApply(int32_t actionId, EcoListNode *part);

    EcoNodeList *nodes;             /* +0x04: the list of the nodes (EcoNodeList: count at +4 is read by 0x19801300) */
    EcoNodeList *checkedActions;    /* +0x08: ids (+0x0C) of the actions that slot 2 has to accept first (name guessed from that) */
    int32_t nodeCount;              /* +0x0C: count of the nodes; set to 0 by InsertNode before the insertion */
    int32_t maximumNodeCount;       /* +0x10: limit compared with nodeCount + 1 by 0x19801300 */
    int32_t secondaryLimit;         /* +0x14: second limit of 0x19801300 (used only when not 0); meaning not known */
};

static_assert(offsetof(EcoActionQueue, nodes) == 0x04, "EcoActionQueue::nodes");
static_assert(offsetof(EcoActionQueue, checkedActions) == 0x08, "EcoActionQueue::checkedActions");
static_assert(offsetof(EcoActionQueue, nodeCount) == 0x0C, "EcoActionQueue::nodeCount");
static_assert(offsetof(EcoActionQueue, maximumNodeCount) == 0x10, "EcoActionQueue::maximumNodeCount");
static_assert(offsetof(EcoActionQueue, secondaryLimit) == 0x14, "EcoActionQueue::secondaryLimit");
static_assert(sizeof(EcoActionQueue) == 0x18, "EcoActionQueue size");

/* 0x198019A0 (thiscall, three stack arguments: the keyed node, maximize, mode; ret 0xC; returns st0): the score of a keyed tree.
 * Slot 1 scores one node; the children's scores are multiplied (mode 1) or added (any other mode) onto 1.0 or 0.0, and the
 * node's own score likewise. Naked: the listing as x87 code, because the value decides what the AI does. */
double CC_THISCALL S4R_EcoActionQueue_ScoreKeyedNode(EcoActionQueue *self, EcoKeyedListNode *node, int32_t maximize, int32_t mode)
    __asm__("s4r_EcoActionQueue_ScoreKeyedNode"); /* a plain name, for the calls in inline assembly */

} /* namespace economyai */
} /* namespace engine */

#endif
