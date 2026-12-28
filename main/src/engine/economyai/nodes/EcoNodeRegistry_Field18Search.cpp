/*
 * EcoNodeRegistry_Field18Search.cpp - EcoNodeRegistry::FindNodeByField18 (0x1980A5C0, see EcoNodeRegistry.hpp). The name is a
 * guess from the test on field18. The children of a node are read from its field30 as an EcoNodeList pointer, as the other
 * registry searches do (EcoNodeRegistry_FieldSearch.cpp).
 */
#include "msvc6.h"
#include "engine/economyai/nodes/EcoNode.hpp"
#include "engine/economyai/nodes/EcoNodeList.hpp"
#include "engine/economyai/nodes/EcoNodeRegistry.hpp"

namespace engine::economyai {

namespace {

/* the child list of a node: its field30 read as the EcoNodeList pointer (see EcoNodeRegistry_FieldSearch.cpp) */
EcoNodeList *ChildListOf(const EcoNode *node)
{
    return reinterpret_cast<EcoNodeList *>(static_cast<uintptr_t>(static_cast<uint32_t>(node->field30)));
}

} /* namespace */

/* 0x1980A5C0 (thiscall, two arguments: key, node; ret 8; returns eax):
 *   node non-null: if node.field18 == key return node; else for each child i of the node's field30 list (count re-read each
 *   step): r = FindNodeByField18(key, child i); if r return r. Return null.
 *   node null: the same over the registry list (+0x04), with the same result. */
EcoNode *EcoNodeRegistry::FindNodeByField18(int32_t key, EcoNode *node)
{
    if (node != nullptr) {
        if (node->field18 == key)
            return node;
        EcoNodeList *children = ChildListOf(node);
        for (int32_t childIndex = 0; childIndex < children->count; ++childIndex) {
            EcoNode *found = FindNodeByField18(key, reinterpret_cast<EcoNode *>(children->FindByIndex(childIndex)));
            if (found != nullptr)
                return found;
        }
        return nullptr;
    }
    for (int32_t nodeIndex = 0; nodeIndex < nodes->count; ++nodeIndex) {
        EcoNode *found = FindNodeByField18(key, reinterpret_cast<EcoNode *>(nodes->FindByIndex(nodeIndex)));
        if (found != nullptr)
            return found;
    }
    return nullptr;
}

/* 0x1980A5C0 thunk: thiscall, two arguments; ret 8 */
EcoNode *CC_THISCALL S4R_EcoNodeRegistry_FindNodeByField18(EcoNodeRegistry *self, int32_t key, EcoNode *node)
{
    EcoNode *result = self->FindNodeByField18(key, node);
    S4R_NO_TAIL_JUMP();
    return result;
}

} /* namespace engine::economyai */
