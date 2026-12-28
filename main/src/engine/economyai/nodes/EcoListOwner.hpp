/*
 * EcoListOwner.hpp - an object of EconomyAI.dll with no vtable that owns an EcoNodeList at +0x00. The class name is a guess
 * from its constructor (0x19802690) and the list calls it forwards (0x19802700..0x19802730). The size of the object that
 * contains this part is not known; only the pointer at +0x00 is mapped.
 */
#ifndef S4R_ENGINE_ECONOMYAI_ECOLISTOWNER_HPP
#define S4R_ENGINE_ECONOMYAI_ECOLISTOWNER_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"
#include "engine/economyai/nodes/EcoListNode.hpp"
#include "engine/economyai/nodes/EcoNodeList.hpp"
#include "engine/economyai/planning/EcoCandidateEntry.hpp"

namespace engine::economyai {

class EcoListOwner {
public:
    /* 0x19802690 (thiscall, no arguments; ret 0; returns this): allocates an EcoNodeList (0x0C bytes), constructs it and stores
     * it at +0x00; stores null when the allocation fails. The exception frame of the original is not reproduced. */
    EcoListOwner *ConstructWithList();

    /* 0x19802700 (thiscall, no arguments; ret 0): clears and frees the list at +0x00 when it exists. The pointer is not reset. */
    void ReleaseList();

    /* 0x19802720 (thiscall, no arguments; ret 0; returns the count of the list). */
    int32_t ListCount() const;

    /* 0x19802730 (thiscall, one argument: index; ret 4; returns the node of that index, as EcoNodeList::FindByIndex gives it). */
    EcoListNode *FindListNodeByIndex(int32_t index) const;

    /* 0x198027A0 (thiscall, two stack arguments: value, ownedNode; ret 8; returns the result of InsertOwnerNodeSorted): a new
     * candidate entry (0x18 bytes, EcoCandidateEntry::Construct; null when the allocation fails) is passed on as the entry. */
    int32_t AddOwnerNode(int32_t value, EcoListNode *ownedNode);

    /* 0x198027E0 (thiscall, three stack arguments: value, ownedNode, entry; ret 0xC; returns eax of the list call): an EcoOwnerNode
     * (0x18 bytes, constructed with the three arguments) is placed in the list. An empty list appends it (EcoNodeList::Append).
     * Otherwise the position is the first index whose node entry has a first word below this entry's first word (signed
     * compare; the original compares the list heads of the two entries), or the count when none; EcoNodeList::InsertAt is called
     * with that index. The node's entry first word is EcoCandidateEntry::nodes.head. */
    int32_t InsertOwnerNodeSorted(int32_t value, EcoListNode *ownedNode, EcoCandidateEntry *entry);

    /* data member (+0x00 of the object that contains this part) */
    EcoNodeList *list; /* +0x00: the owned list; null when its allocation failed */
};

static_assert(offsetof(EcoListOwner, list) == 0x00, "EcoListOwner::list");

/* hook thunks of EcoListOwner (the original calling conventions) */
EcoListOwner *CC_THISCALL S4R_EcoListOwner_ConstructWithList(EcoListOwner *self);
void CC_THISCALL S4R_EcoListOwner_ReleaseList(EcoListOwner *self);
int32_t CC_THISCALL S4R_EcoListOwner_ListCount(const EcoListOwner *self);
EcoListNode *CC_THISCALL S4R_EcoListOwner_FindListNodeByIndex(const EcoListOwner *self, int32_t index);
int32_t CC_THISCALL S4R_EcoListOwner_AddOwnerNode(EcoListOwner *self, int32_t value, EcoListNode *ownedNode);
int32_t CC_THISCALL S4R_EcoListOwner_InsertOwnerNodeSorted(EcoListOwner *self, int32_t value, EcoListNode *ownedNode, EcoCandidateEntry *entry);

} /* namespace engine::economyai */

#endif
