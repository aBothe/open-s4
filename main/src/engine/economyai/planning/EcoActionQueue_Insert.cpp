/*
 * EcoActionQueue_Insert.cpp - the base constructor (0x19801000) and the recursive insertion of EcoActionQueue (0x19801300,
 * 0x19801670, 0x19801AC0). The calls between them and to 0x198019A0 go to the original addresses, so that each hook can be
 * skipped on its own. The exception frames are not reproduced.
 */
#include "msvc6.h"
#include "engine/economyai/planning/EcoActionQueue.hpp"
#include "engine/economyai/planning/EcoActionNode.hpp"
#include "engine/economyai/nodes/EcoListOwner.hpp"
#include "engine/economyai/nodes/EcoOwnerNode.hpp"
#include "engine/economyai/nodes/EcoOwningListNode.hpp"
#include "engine/economyai/nodes/EcoPartHolderNode.hpp"
#include "engine/economyai/support/EconomyMemory.hpp"

namespace engine {
namespace economyai {

namespace {

/* the slots of the planner's table that the insertion calls (thiscall); slot 1 is called by ScoreKeyedNode */
constexpr uint32_t kSlotCandidatesOfAction = 0; /* (actionId, part): returns a new EcoListOwner of EcoOwnerNode */
constexpr uint32_t kSlotCheckAction = 2;        /* (actionId, part): 0 rejects, 2 makes the entry optional */
constexpr uint32_t kSlotRequirements = 3;       /* (actionId, part): returns a new list node of parts, or 0 */
constexpr uint32_t kSlotVisitAction = 4;        /* (actionId, part) */

constexpr int32_t kCheckRejected = 0;
constexpr int32_t kCheckDone = 2;

constexpr int32_t kInitialNodeLimit = 200;

using InsertIntoListFn = EcoKeyedListNode *(CC_THISCALL *)(EcoActionQueue *, int32_t, EcoListNode *, EcoCandidateEntry *);
using ChooseAlternativeFn = EcoKeyedListNode *(CC_THISCALL *)(EcoActionQueue *, EcoNodeListNode *, EcoCandidateEntry *);
/* 0x198019A0 returns in st0; ScoreAndKeepIfBetter reads it there */

EcoNodeList *NewNodeList()
{
    void *block = EconomyNew(0x0Cu);
    if (block == nullptr)
        return nullptr;
    static_cast<EcoNodeList *>(block)->Construct();
    return static_cast<EcoNodeList *>(block);
}

/* slot 0 with flag 1, skipped for a null pointer */
void DeleteNode(EcoListNode *node)
{
    if (node != nullptr)
        reinterpret_cast<void(CC_THISCALL *)(void *, uint32_t)>(VFUNC(node, 0))(node, 1);
}

void DeleteCandidates(EcoListOwner *candidates)
{
    if (candidates != nullptr) {
        candidates->ReleaseList();
        EconomyDelete(candidates);
    }
}

EcoKeyedListNode *NewKeyedNode(const EcoPartHolderNode *action)
{
    void *block = EconomyNew(0x18u);
    if (block == nullptr)
        return nullptr;
    return static_cast<EcoKeyedListNode *>(block)->Construct(action->value0C, static_cast<const EcoKeyNode *>(action->part));
}

EcoListOwner *CandidatesOf(EcoActionQueue *queue, const EcoPartHolderNode *action)
{
    using SlotFn = EcoListOwner *(CC_THISCALL *)(void *, int32_t, EcoListNode *);
    return reinterpret_cast<SlotFn>(VFUNC(queue, kSlotCandidatesOfAction))(queue, action->value0C, action->part);
}

int32_t CheckAction(EcoActionQueue *queue, const EcoPartHolderNode *action)
{
    using SlotFn = int32_t(CC_THISCALL *)(void *, int32_t, EcoListNode *);
    return reinterpret_cast<SlotFn>(VFUNC(queue, kSlotCheckAction))(queue, action->value0C, action->part);
}

void VisitAction(EcoActionQueue *queue, const EcoPartHolderNode *action)
{
    using SlotFn = void(CC_THISCALL *)(void *, int32_t, EcoListNode *);
    reinterpret_cast<SlotFn>(VFUNC(queue, kSlotVisitAction))(queue, action->value0C, action->part);
}

/* the tail of one candidate: probe it, else insert it, with the node limit of its entry in force. Returns what was inserted.
 * savedLimit is the limit before the last change. */
int32_t ProbeOrInsert(EcoActionQueue *queue, const EcoOwnerNode *candidate)
{
    const int32_t part = static_cast<int32_t>(reinterpret_cast<uintptr_t>(candidate->ownedNode));
    int32_t inserted = queue->ProbeAndApply(candidate->value0C, part);
    if (inserted == 0) {
        inserted = static_cast<int32_t>(reinterpret_cast<uintptr_t>(reinterpret_cast<InsertIntoListFn>(0x19801300u)(
            queue, candidate->value0C, candidate->ownedNode, candidate->entry)));
    }
    return inserted;
}

/* a candidate's entry can only lower the second limit (0 means no limit) */
void LowerSecondaryLimit(EcoActionQueue *queue, const EcoOwnerNode *candidate)
{
    const int32_t limit = candidate->entry->value0C;
    if (limit != 0 && (limit < queue->secondaryLimit || queue->secondaryLimit == 0))
        queue->secondaryLimit = limit;
}

/* calls 0x198019A0 (node, maximize = entry's count, mode = entry's cursor) and, on the x87 stack, compares it with *best:
 * keeps it (returns 1, *best updated) when it is below and the entry asks for the lowest (count 0), or when it is not below
 * and the count is exactly 1. An unordered compare counts as below. */
__attribute__((naked)) uint8_t CC_CDECL ScoreAndKeepIfBetter(EcoActionQueue *queue, EcoKeyedListNode *node,
                                                             const EcoCandidateEntry *entry, double *best)
{
    __asm__ __volatile__(
        "movl 12(%esp), %eax\n\t"
        "pushl 8(%eax)\n\t"
        "pushl 4(%eax)\n\t"
        "pushl 16(%esp)\n\t"
        "movl 16(%esp), %ecx\n\t"
        "movl $0x198019a0, %eax\n\t"
        "calll *%eax\n\t"
        "movl 16(%esp), %edx\n\t"
        "fcoml (%edx)\n\t"
        "fnstsw %ax\n\t"
        "testb $1, %ah\n\t"
        "movl 12(%esp), %eax\n\t"
        "movl 4(%eax), %eax\n\t"
        "jne 1f\n\t"
        "cmpl $1, %eax\n\t"
        "je 2f\n\t"
        "jmp 3f\n"
        "1:\n\t"
        "testl %eax, %eax\n\t"
        "jne 3f\n"
        "2:\n\t"
        "fstpl (%edx)\n\t"
        "movb $1, %al\n\t"
        "retl\n"
        "3:\n\t"
        "fstp %st(0)\n\t"
        "xorl %eax, %eax\n\t"
        "retl\n\t");
}

static_assert(offsetof(EcoCandidateEntry, nodes) + offsetof(EcoNodeList, count) == 4, "the maximize word of the entry");
static_assert(offsetof(EcoCandidateEntry, nodes) + offsetof(EcoNodeList, cursor) == 8, "the mode word of the entry");

} /* namespace */

/* 0x19801000 (thiscall, ret 0; eax = this) */
EcoActionQueue *EcoActionQueue::Construct()
{
    vtable = reinterpret_cast<void *>(kVtableAddress);
    nodes = NewNodeList();
    checkedActions = NewNodeList();
    nodeCount = 0;
    maximumNodeCount = kInitialNodeLimit;
    secondaryLimit = kInitialNodeLimit;
    return this;
}

/* 0x19801AC0 (thiscall, ret 4; returns al) */
bool EcoActionQueue::IsCheckedAction(int32_t actionId) const
{
    for (int32_t index = 0; index < checkedActions->count; ++index) {
        if (actionId == static_cast<const EcoActionNode *>(checkedActions->FindByIndex(index))->actionId)
            return true;
    }
    return false;
}

/* 0x19801300 (thiscall, ret 0xC). The temporary "requirements" node holds one EcoPartHolderNode (action id, part) for every
 * action of nodes whose prNr is the argument. */
EcoKeyedListNode *EcoActionQueue::InsertIntoList(int32_t prNr, EcoListNode *part, EcoCandidateEntry *entry)
{
    nodeCount = static_cast<int32_t>(static_cast<uint32_t>(nodeCount) + 1u);
    if (nodeCount > maximumNodeCount) {
        --nodeCount;
        return nullptr;
    }
    if (nodeCount > secondaryLimit && secondaryLimit != 0) {
        --nodeCount;
        return nullptr;
    }

    EcoNodeListNode *actions = nullptr;
    void *block = EconomyNew(0x10u);
    if (block != nullptr)
        actions = static_cast<EcoNodeListNode *>(block)->Construct();
    /* the same layout as EcoOwningListNode, whose members the original calls on it */
    EcoOwningListNode *actionList = reinterpret_cast<EcoOwningListNode *>(actions);

    for (int32_t index = 0; index < nodes->count; ++index) {
        const EcoActionNode *node = static_cast<const EcoActionNode *>(nodes->FindByIndex(index));
        if (node->prNr != prNr)
            continue;
        using SlotFn = EcoOwningListNode *(CC_THISCALL *)(void *, int32_t, EcoListNode *);
        EcoOwningListNode *required = reinterpret_cast<SlotFn>(VFUNC(this, kSlotRequirements))(this, node->actionId, part);
        if (required == nullptr) {
            actionList->AppendRecord(static_cast<uint32_t>(node->actionId), static_cast<uint32_t>(reinterpret_cast<uintptr_t>(part)));
        } else {
            if (required->ListCount() != 0) {
                for (int32_t child = 0; child < required->ListCount(); ++child) {
                    EcoListNode *requiredPart = required->FindListNodeByIndex(child);
                    actionList->AppendRecord(static_cast<uint32_t>(node->actionId),
                                             static_cast<uint32_t>(reinterpret_cast<uintptr_t>(requiredPart)));
                }
            }
            DeleteNode(required);
        }
    }

    if (actionList->ListCount() == 0) {
        --nodeCount;
        DeleteNode(actions);
        return nullptr;
    }
    if (actionList->ListCount() > 1) {
        EcoKeyedListNode *best = reinterpret_cast<ChooseAlternativeFn>(0x19801670u)(this, actions, entry);
        --nodeCount;
        DeleteNode(actions);
        return best;
    }

    const EcoPartHolderNode *action = static_cast<const EcoPartHolderNode *>(actions->nodes->FindByIndex(0));
    if (IsCheckedAction(action->value0C)) {
        const int32_t check = CheckAction(this, action);
        if (check == kCheckRejected) {
            --nodeCount;
            DeleteNode(actions);
            return nullptr;
        }
        if (check == kCheckDone) {
            --nodeCount;
            DeleteNode(actions);
            entry->value10 = 0;
            return nullptr;
        }
    }

    EcoKeyedListNode *keyed = NewKeyedNode(action);
    VisitAction(this, action);
    EcoListOwner *candidates = CandidatesOf(this, action);
    if (candidates->ListCount() > 0) {
        /* bug of the original kept: every candidate can lower the limit, but only the last one is tried */
        int32_t savedLimit = 0;
        const EcoOwnerNode *candidate = nullptr;
        for (int32_t index = 0; index < candidates->ListCount(); ++index) {
            candidate = static_cast<const EcoOwnerNode *>(candidates->FindListNodeByIndex(index));
            savedLimit = secondaryLimit;
            LowerSecondaryLimit(this, candidate);
        }
        const int32_t inserted = ProbeOrInsert(this, candidate);
        secondaryLimit = savedLimit;
        if (inserted != 0) {
            keyed->AppendNode(reinterpret_cast<EcoListNode *>(static_cast<uintptr_t>(inserted)));
        } else if (candidate->entry->value10 == 1) {
            --nodeCount;
            DeleteNode(actions);
            DeleteCandidates(candidates);
            DeleteNode(keyed);
            return nullptr;
        }
    }

    --nodeCount;
    DeleteCandidates(candidates);
    DeleteNode(actions);
    return keyed;
}

/* 0x19801670 (thiscall, ret 8). The best node so far is not deleted when a better one replaces it (bug of the original kept:
 * it leaks), nor when an alternative ends the search with "done". */
EcoKeyedListNode *EcoActionQueue::ChooseAlternative(EcoNodeListNode *alternatives, EcoCandidateEntry *entry)
{
    const EcoOwningListNode *alternativeList = reinterpret_cast<const EcoOwningListNode *>(alternatives);
    EcoKeyedListNode *best = nullptr;
    double bestScore = entry->nodes.count != 0 ? -100000.0 : 100000.0;
    int32_t scored = 0;

    for (int32_t index = 0; index < alternativeList->ListCount(); ++index) {
        const EcoPartHolderNode *action = static_cast<const EcoPartHolderNode *>(alternatives->nodes->FindByIndex(index));
        if (IsCheckedAction(action->value0C)) {
            const int32_t check = CheckAction(this, action);
            if (check == kCheckRejected)
                continue;
            if (check == kCheckDone) {
                EcoKeyedListNode *unused = NewKeyedNode(action);
                entry->value10 = 0;
                DeleteNode(unused);
                return nullptr;
            }
        }

        VisitAction(this, action);
        EcoListOwner *candidates = CandidatesOf(this, action);
        EcoKeyedListNode *keyed = nullptr;
        if (candidates->ListCount() > 0) {
            keyed = NewKeyedNode(action);
            for (int32_t child = 0; child < candidates->ListCount(); ++child) {
                const EcoOwnerNode *candidate = static_cast<const EcoOwnerNode *>(candidates->FindListNodeByIndex(child));
                const int32_t savedLimit = secondaryLimit;
                LowerSecondaryLimit(this, candidate);
                const int32_t inserted = ProbeOrInsert(this, candidate);
                secondaryLimit = savedLimit;
                if (inserted == 0) {
                    DeleteNode(keyed);
                    keyed = nullptr;
                    break;
                }
                keyed->AppendNode(reinterpret_cast<EcoListNode *>(static_cast<uintptr_t>(inserted)));
            }
        } else {
            keyed = NewKeyedNode(action);
        }
        DeleteCandidates(candidates);

        if (keyed != nullptr) {
            ++scored;
            if (ScoreAndKeepIfBetter(this, keyed, entry, &bestScore) != 0)
                best = keyed;
            else
                DeleteNode(keyed);
            if (scored == entry->value14 && entry->value14 != 0)
                break;
        }
    }
    return best;
}

EcoActionQueue *CC_THISCALL S4R_EcoActionQueue_Construct(EcoActionQueue *self)
{
    EcoActionQueue *result = self->Construct();
    S4R_NO_TAIL_JUMP();
    return result;
}

EcoKeyedListNode *CC_THISCALL S4R_EcoActionQueue_InsertIntoList(EcoActionQueue *self, int32_t prNr, EcoListNode *part, EcoCandidateEntry *entry)
{
    EcoKeyedListNode *result = self->InsertIntoList(prNr, part, entry);
    S4R_NO_TAIL_JUMP();
    return result;
}

EcoKeyedListNode *CC_THISCALL S4R_EcoActionQueue_ChooseAlternative(EcoActionQueue *self, EcoNodeListNode *alternatives, EcoCandidateEntry *entry)
{
    EcoKeyedListNode *result = self->ChooseAlternative(alternatives, entry);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_EcoActionQueue_IsCheckedAction(EcoActionQueue *self, int32_t actionId)
{
    const bool result = self->IsCheckedAction(actionId);
    S4R_NO_TAIL_JUMP();
    return result;
}

} /* namespace economyai */
} /* namespace engine */
