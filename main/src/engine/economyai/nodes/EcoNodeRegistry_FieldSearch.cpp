/*
 * EcoNodeRegistry_FieldSearch.cpp - the search of EcoNodeRegistry by the key in field2C, with the id check and the two-level
 * child search over the child lists at +0x30 (EconomyAI.dll, 0x1980A020). Ported here: 0x1980A020.
 *
 * Note on +0x30: EcoNode types field30 as an int32 (other functions compare it with 0 or 2). In the nodes walked here it is the
 * EcoNodeList pointer of the node's children (a list is walked only when its pointer is read as a list). ChildListOf reads it so.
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

/* the child list of a node: its field30 read as the EcoNodeList pointer (see the file note) */
EcoNodeList *ChildListOf(const EcoNode *node)
{
    return reinterpret_cast<EcoNodeList *>(static_cast<uintptr_t>(static_cast<uint32_t>(node->field30)));
}

} /* namespace */

/* 0x1980A020 (thiscall, three stack arguments: key, out pointer, id; ret 0xC; returns al). The original's order of tests:
 *   for each node i of the registry's list:
 *     if node.field2C == key and (node.id == id or id == 0): *out = node, return true.
 *     if IsEqualOrDecimalPrefix(node.field2C, key): *out = node; search the child list of the node:
 *       for each child j (restarting at 0 whenever a child is taken as the new current node):
 *         if child.field2C == key and (child.id == id or id == 0): *out = child, return true.
 *         if IsEqualOrDecimalPrefix(child.field2C, key): *out = child; current = child; j = 0; continue with its children.
 *         j++
 *       return false (*out keeps the last node taken)
 *   return false with *out = 0 when the registry list is empty (1980A034 jumps to the same exit as the no-match case); when no
 *   node matches at the top level, *out = 0. */
bool EcoNodeRegistry::FindNodeByField2CAndId(int32_t key, EcoNode **foundNode, int32_t id)
{
    EcoNodeList *nodeList = nodes;
    const int32_t nodeCount = nodeList->count;
    if (nodeCount <= 0) {
        *foundNode = nullptr;
        return false;
    }
    for (int32_t nodeIndex = 0; nodeIndex < nodeCount; ++nodeIndex) {
        EcoNode *node = FindNodeByIndex(nodeList, nodeIndex);
        if (node->field2C == key && (node->id == id || id == 0)) {
            *foundNode = node;
            return true;
        }
        if (!EcoIdPrefixRelation::IsEqualOrDecimalPrefix(node->field2C, key))
            continue;

        *foundNode = node;
        EcoNode *current = node;
        int32_t childIndex = 0;
        while (childIndex < ChildListOf(current)->count) {
            EcoNode *child = FindNodeByIndex(ChildListOf(current), childIndex);
            if (child->field2C == key && (child->id == id || id == 0)) {
                *foundNode = child;
                return true;
            }
            if (EcoIdPrefixRelation::IsEqualOrDecimalPrefix(child->field2C, key)) {
                *foundNode = child;
                current = child;
                childIndex = 0;
                continue;
            }
            ++childIndex;
        }
        return false;
    }
    *foundNode = nullptr;
    return false;
}

/* 0x19809F70 (thiscall, two stack arguments: key, id; ret 8; returns eax): searches with FindNodeByField2CAndId (key, id). When
 * it finds a node whose field2C is the key and whose id is the argument (or the argument id is 0), returns the node's field18;
 * else 0. */
int32_t EcoNodeRegistry::FindField18ByKeyAndId(int32_t key, int32_t id)
{
    EcoNode *found = nullptr;
    if (!FindNodeByField2CAndId(key, &found, id) || found == nullptr)
        return 0;
    if (found->field2C != key)
        return 0;
    if (found->id == id || id == 0)
        return found->field18;
    return 0;
}

/* 0x19809FC0 (thiscall, two stack arguments: node, key; ret 8; returns al): when FindNodeByField2CAndId (key, id 0) finds nothing
 * that returns true, the node is appended to the child list (+0x30) of the node the search left in its out pointer, or to the
 * registry list when the out pointer is null; returns true. Returns false when the search succeeded. */
bool EcoNodeRegistry::AppendNodeUnlessKeyFound(EcoListNode *node, int32_t key)
{
    EcoNode *found = nullptr;
    if (FindNodeByField2CAndId(key, &found, 0))
        return false;
    EcoNodeList *target = found != nullptr ? ChildListOf(found) : nodes;
    target->Append(node);
    return true;
}

/* hook thunk: 0x1980A020 (thiscall, three stack arguments; ret 0xC; returns al) */
bool CC_THISCALL S4R_EcoNodeRegistry_FindNodeByField2CAndId(EcoNodeRegistry *self, int32_t key, EcoNode **foundNode, int32_t id)
{
    const bool result = self->FindNodeByField2CAndId(key, foundNode, id);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* hook thunk: 0x19809F70 (thiscall, two stack arguments; ret 8; returns eax) */
int32_t CC_THISCALL S4R_EcoNodeRegistry_FindField18ByKeyAndId(EcoNodeRegistry *self, int32_t key, int32_t id)
{
    const int32_t result = self->FindField18ByKeyAndId(key, id);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* hook thunk: 0x19809FC0 (thiscall, two stack arguments; ret 8; returns al) */
bool CC_THISCALL S4R_EcoNodeRegistry_AppendNodeUnlessKeyFound(EcoNodeRegistry *self, EcoListNode *node, int32_t key)
{
    const bool result = self->AppendNodeUnlessKeyFound(node, key);
    S4R_NO_TAIL_JUMP();
    return result;
}

} /* namespace engine::economyai */
