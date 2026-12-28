/*
 * EcoListOwner_OwnerNodes.cpp - AddOwnerNode (0x198027A0) and InsertOwnerNodeSorted (0x198027E0) of EcoListOwner (see
 * EcoListOwner.hpp). The thunks at the bottom keep the calling convention and ret N of each entry.
 */
#include "msvc6.h"
#include "engine/economyai/nodes/EcoListOwner.hpp"
#include "engine/economyai/nodes/EcoNodeList.hpp"
#include "engine/economyai/nodes/EcoOwnerNode.hpp"
#include "engine/economyai/planning/EcoCandidateEntry.hpp"
#include "engine/economyai/support/EconomyMemory.hpp"

namespace engine::economyai {

namespace {

/* The first dword of a candidate entry, which is its list head (EcoCandidateEntry::nodes.head). The sorted insert compares
 * these words as signed values. */
int32_t EntryFirstWord(const EcoCandidateEntry *entry)
{
    return static_cast<int32_t>(reinterpret_cast<uintptr_t>(entry->nodes.head));
}

/* new(0x18) and EcoOwnerNode::Construct(value, ownedNode, entry); null when the allocation fails */
EcoOwnerNode *ConstructOwnerNode(int32_t value, EcoListNode *ownedNode, EcoCandidateEntry *entry)
{
    void *block = EconomyNew(0x18u);
    if (block == nullptr)
        return nullptr;
    return static_cast<EcoOwnerNode *>(block)->Construct(value, ownedNode, entry);
}

} /* namespace */

/* 0x198027A0 (thiscall, ret 8; eax = the result of 0x198027E0):
 *   entry = new(0x18) ? EcoCandidateEntry::Construct() : 0;  return InsertOwnerNodeSorted(arg1, arg2, entry); */
int32_t EcoListOwner::AddOwnerNode(int32_t value, EcoListNode *ownedNode)
{
    EcoCandidateEntry *entry = nullptr;
    void *block = EconomyNew(0x18u);
    if (block != nullptr)
        entry = static_cast<EcoCandidateEntry *>(block)->Construct();
    return InsertOwnerNodeSorted(value, ownedNode, entry);
}

/* 0x198027E0 (thiscall, ret 0xC; eax = the result of the list call):
 *   if (list.count <= 0) return list.Append(new EcoOwnerNode(arg1, arg2, arg3));
 *   index = 0; while (index < list.count && !(arg3.first > FindByIndex(index).entry.first)) index++;
 *   return list.InsertAt(new EcoOwnerNode(arg1, arg2, arg3), index);
 * The new node is built after the search, as the original does. */
int32_t EcoListOwner::InsertOwnerNodeSorted(int32_t value, EcoListNode *ownedNode, EcoCandidateEntry *entry)
{
    if (list->count <= 0)
        return list->Append(ConstructOwnerNode(value, ownedNode, entry));

    int32_t insertIndex = 0;
    for (; insertIndex < list->count; ++insertIndex) {
        const EcoOwnerNode *existing = static_cast<const EcoOwnerNode *>(list->FindByIndex(insertIndex));
        if (EntryFirstWord(entry) > EntryFirstWord(existing->entry))
            break;
    }
    return list->InsertAt(ConstructOwnerNode(value, ownedNode, entry), insertIndex);
}

/* ---- thunks: original calling convention and ret N ---- */

int32_t CC_THISCALL S4R_EcoListOwner_AddOwnerNode(EcoListOwner *self, int32_t value, EcoListNode *ownedNode)
{
    const int32_t result = self->AddOwnerNode(value, ownedNode);
    S4R_NO_TAIL_JUMP();
    return result;
}

int32_t CC_THISCALL S4R_EcoListOwner_InsertOwnerNodeSorted(EcoListOwner *self, int32_t value, EcoListNode *ownedNode, EcoCandidateEntry *entry)
{
    const int32_t result = self->InsertOwnerNodeSorted(value, ownedNode, entry);
    S4R_NO_TAIL_JUMP();
    return result;
}

} /* namespace engine::economyai */
