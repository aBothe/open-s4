/*
 * EcoNodeRegistry_Remove.cpp - the recursive removal of nodes from an EcoNodeRegistry (EconomyAI.dll, 0x1980A110). Ported here:
 * 0x1980A110. The child lists at +0x30 are read as EcoNodeList pointers (see ChildListOf in EcoNodeRegistry_FieldSearch.cpp).
 */
#include "msvc6.h"
#include "engine/economyai/support/EcoIdPrefixRelation.hpp"
#include "engine/economyai/nodes/EcoNode.hpp"
#include "engine/economyai/nodes/EcoNodeList.hpp"
#include "engine/economyai/nodes/EcoNodeRegistry.hpp"

namespace engine::economyai {

namespace {

/* 0x19802CC0 (thiscall, ret 4, ecx = list): the node whose index field equals the argument, NULL when none. */
using FindNodeByIndexFn = EcoNode *(CC_THISCALL *)(EcoNodeList *, int32_t);

EcoNode *FindNodeByIndex(EcoNodeList *list, int32_t index)
{
    return reinterpret_cast<FindNodeByIndexFn>(0x19802CC0u)(list, index);
}

/* the child list of a node: its field30 read as the EcoNodeList pointer (see EcoNodeRegistry_FieldSearch.cpp) */
EcoNodeList *ChildListOf(const EcoNode *node)
{
    return reinterpret_cast<EcoNodeList *>(static_cast<uintptr_t>(static_cast<uint32_t>(node->field30)));
}

} /* namespace */

/* 0x1980A110 (thiscall, two stack arguments: key, parent; ret 8). The list walked is the registry list when parent is null, else
 * the child list of parent. For each node of that list, in order: the node is taken when key is 0 or when
 * IsEqualOrDecimalPrefix(node.field2C, key). A taken node first has its own children removed the same way (recursion with the
 * node as parent, when its child list is not empty), then it is removed from the walked list. The index is not advanced after a
 * removal, so the next node moves into it. */
void EcoNodeRegistry::RemoveMatchingNodes(int32_t key, EcoNode *parent)
{
    EcoNodeList *list = parent == nullptr ? nodes : ChildListOf(parent);
    int32_t index = 0;
    while (index < list->count) {
        EcoNode *node = FindNodeByIndex(list, index);
        if (key != 0 && !EcoIdPrefixRelation::IsEqualOrDecimalPrefix(node->field2C, key)) {
            ++index;
            continue;
        }
        if (ChildListOf(node)->count > 0)
            RemoveMatchingNodes(key, node);
        list->RemoveAt(index);
    }
}

/* hook thunk: 0x1980A110 (thiscall, two stack arguments; ret 8) */
void CC_THISCALL S4R_EcoNodeRegistry_RemoveMatchingNodes(EcoNodeRegistry *self, int32_t key, EcoNode *parent)
{
    self->RemoveMatchingNodes(key, parent);
    S4R_NO_TAIL_JUMP();
}

} /* namespace engine::economyai */
