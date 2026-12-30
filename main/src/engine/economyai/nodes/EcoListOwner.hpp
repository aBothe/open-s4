/*
 * EcoListOwner.hpp - an object of EconomyAI.dll with no vtable that owns an EcoNodeList of EcoOwnerNode at +0x00. The class
 * name is a guess from its constructor (0x19802690) and the list calls it forwards (0x19802700..0x19802730). The size of the
 * object that contains this part is not known; only the pointer at +0x00 is mapped.
 */
#ifndef S4R_ENGINE_ECONOMYAI_ECOLISTOWNER_HPP
#define S4R_ENGINE_ECONOMYAI_ECOLISTOWNER_HPP

#include <stddef.h>
#include <stdint.h>
#include "engine/economyai/nodes/EcoListNode.hpp"
#include "engine/economyai/nodes/EcoNodeList.hpp"
#include "engine/economyai/planning/EcoCandidateEntry.hpp"

namespace engine::economyai {

class EcoListOwner {
public:
    /* 0x19802690 (thiscall, ret 0): a new EcoNodeList (null when the allocation fails). The exception frame of the original
     * is not reproduced. */
    EcoListOwner();

    /* 0x19802700 (thiscall, ret 0): clears and frees the list when it exists. The pointer is not reset. */
    void ReleaseList();

    /* 0x19802720 (thiscall, ret 0; the count of the list) */
    int32_t ListCount() const;

    /* 0x19802730 (thiscall, one argument: index; ret 4) */
    EcoListNode *FindListNodeByIndex(int32_t index) const;

    /* 0x198027A0 (thiscall, two stack arguments; ret 8; the result of InsertOwnerNodeSorted): a new candidate entry (null when
     * the allocation fails) is passed on as the entry */
    int32_t AddOwnerNode(int32_t value, EcoListNode *ownedNode);

    /* 0x198027E0 (thiscall, three stack arguments; ret 0xC; eax of the list call): a new EcoOwnerNode is placed in the list.
     * An empty list appends it. Otherwise the position is the first index whose node entry has a first word below this
     * entry's first word (signed compare of the two entries' list heads), or the count when none. */
    int32_t InsertOwnerNodeSorted(int32_t value, EcoListNode *ownedNode, EcoCandidateEntry *entry);

    EcoNodeList *list; /* +0x00: the owned list; null when its allocation failed */
};

static_assert(offsetof(EcoListOwner, list) == 0x00, "EcoListOwner::list");

} /* namespace engine::economyai */

#endif
