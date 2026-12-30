/*
 * EcoActionQueue_Nodes.cpp - AppendAction (0x19801170) and the keyed-tree walk of EcoActionQueue (0x19801CF0, 0x19801D80;
 * see EcoActionQueue.hpp).
 */
#include "msvc6.h"
#include "engine/economyai/planning/EcoActionQueue.hpp"
#include "engine/economyai/planning/EcoActionNode.hpp"
#include "engine/economyai/nodes/EcoKeyedListNode.hpp"
#include "engine/economyai/nodes/EcoNodeList.hpp"

namespace engine {
namespace economyai {

/* 0x19801170 (thiscall, ret 8; eax = the result of EcoNodeList::Append):
 *   node = new EcoActionNode(arg1, arg2);  return nodes->Append(node);
 * The original's exception frame only matters when the constructor throws; it is not reproduced. */
int32_t EcoActionQueue::AppendAction(int32_t actionId, int32_t prNr)
{
    void *block = operator new(sizeof(EcoActionNode));
    EcoActionNode *node = block != nullptr ? ::new (block) EcoActionNode(actionId, prNr) : nullptr;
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

/* 0x19801D80 (thiscall, ret 4), with the slot as a parameter:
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

} /* namespace economyai */
} /* namespace engine */
