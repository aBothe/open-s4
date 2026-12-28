/*
 * EcoActionQueue_Nodes.cpp - AppendAction (0x19801170) and the keyed-tree walk of EcoActionQueue (0x19801CF0, 0x19801D80,
 * 0x19801D10; see EcoActionQueue.hpp). The walk was three copies of one loop that differ only in the vtable slot they call
 * (7 or 8), so they share ApplySlotToKeyedTree. The thunks at the bottom keep the calling convention and ret N of each entry.
 */
#include "msvc6.h"
#include "engine/economyai/planning/EcoActionQueue.hpp"
#include "engine/economyai/planning/EcoActionNode.hpp"
#include "engine/economyai/nodes/EcoKeyedListNode.hpp"
#include "engine/economyai/nodes/EcoNodeList.hpp"
#include "engine/economyai/support/EconomyMemory.hpp"

namespace engine {
namespace economyai {

/* 0x19801170 (thiscall, ret 8; eax = the result of EcoNodeList::Append):
 *   node = new(0x14) ? EcoActionNode::Construct(arg1, arg2) : 0;  return nodes->Append(node);
 * The original's exception frame only matters when the constructor throws; it is not reproduced. */
int32_t EcoActionQueue::AppendAction(int32_t actionId, int32_t prNr)
{
    EcoActionNode *node = nullptr;
    void *block = EconomyNew(0x14u);
    if (block != nullptr)
        node = static_cast<EcoActionNode *>(block)->Construct(actionId, prNr);
    return nodes->Append(node);
}

/* 0x19801CF0 (thiscall, ret 4): if (node != 0) ApplySlot7ToKeyedTree(node) */
void EcoActionQueue::ApplySlot7ToKeyedTreeIfPresent(EcoKeyedListNode *node)
{
    if (node != nullptr)
        ApplySlot7ToKeyedTree(node);
}

/* 0x19801D80 (thiscall, ret 4): the slot-7 walk */
void EcoActionQueue::ApplySlot7ToKeyedTree(EcoKeyedListNode *node)
{
    ApplySlotToKeyedTree(node, 7);
}

/* 0x19801D10 (thiscall, ret 4): the slot-8 walk */
void EcoActionQueue::ApplySlot8ToKeyedTree(EcoKeyedListNode *node)
{
    ApplySlotToKeyedTree(node, 8);
}

/* 0x19801D80 and 0x19801D10 (thiscall, ret 4) in one body, with the slot as the only difference:
 *   for (i = 0; i < node.list.count; i++) { child = node.list.FindByIndex(i); ++nodeCount; walk(child); --nodeCount; }
 *   vtable[slot](this, node.storedValue, node.keyNode)
 * The original calls the vtable with the stored value as the first argument and the key node pointer as the second. */
void EcoActionQueue::ApplySlotToKeyedTree(EcoKeyedListNode *node, uint32_t slotIndex)
{
    using SlotFn = void(CC_THISCALL *)(void *, int32_t, int32_t);

    if (node->list->count > 0) {
        for (int32_t childIndex = 0; childIndex < node->list->count; ++childIndex) {
            EcoKeyedListNode *child = static_cast<EcoKeyedListNode *>(node->list->FindByIndex(childIndex));
            ++nodeCount;
            ApplySlotToKeyedTree(child, slotIndex);
            --nodeCount;
        }
    }
    reinterpret_cast<SlotFn>(VFUNC(this, slotIndex))(this, node->storedValue, static_cast<int32_t>(reinterpret_cast<uintptr_t>(node->keyNode)));
}

/* ---- thunks: original calling convention and ret N ---- */

int32_t CC_THISCALL S4R_EcoActionQueue_AppendAction(EcoActionQueue *self, int32_t actionId, int32_t prNr)
{
    const int32_t result = self->AppendAction(actionId, prNr);
    S4R_NO_TAIL_JUMP();
    return result;
}

void CC_THISCALL S4R_EcoActionQueue_ApplySlot7ToKeyedTreeIfPresent(EcoActionQueue *self, EcoKeyedListNode *node)
{
    self->ApplySlot7ToKeyedTreeIfPresent(node);
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_EcoActionQueue_ApplySlot7ToKeyedTree(EcoActionQueue *self, EcoKeyedListNode *node)
{
    self->ApplySlot7ToKeyedTree(node);
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_EcoActionQueue_ApplySlot8ToKeyedTree(EcoActionQueue *self, EcoKeyedListNode *node)
{
    self->ApplySlot8ToKeyedTree(node);
    S4R_NO_TAIL_JUMP();
}

} /* namespace economyai */
} /* namespace engine */
