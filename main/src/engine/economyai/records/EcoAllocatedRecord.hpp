/*
 * EcoAllocatedRecord.hpp - a record of EconomyAI.dll with the vtable 0x198162D8 that owns one heap block at +0x04 (the
 * class name is a guess from its destructor). Its constructor 0x19813E40 and its destructor are ported here; the layout
 * the constructor and destructor touch is mapped (+0x00..+0x10). The rest of the object is not mapped.
 */
#ifndef S4R_ECONOMYAI_ECOALLOCATEDRECORD_HPP
#define S4R_ECONOMYAI_ECOALLOCATEDRECORD_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"

namespace engine {
namespace economyai {

class EcoListNode;

class EcoAllocatedRecord {
public:
    /* 0x19813E40 (thiscall, one argument: value; ret 4; returns this): sets the vtable to 0x198162D8, allocates a 0x0C-byte
     * block (operator new of the DLL), runs the base constructor 0x19802C10 on it (it returns the block in eax) and stores
     * that as ownedBlock; zeroes zeroedFieldA, stores value in storedValue and zeroes zeroedFieldB. The exception frame of
     * the original constructor is not reproduced. */
    EcoAllocatedRecord *Construct(uint32_t value);

    /* 0x19813ED0 (thiscall, no arguments; ret 0): sets the vtable to 0x198162D8; when the owned block (+0x04) is not null,
     * calls its base destructor 0x19802C20 with it as this, then frees it with operator delete of the DLL. */
    void DestructBody();

    /* 0x19813EB0 (thiscall, one argument: flags; ret 4; returns this): DestructBody(); when bit 0 of flags is set, frees
     * this with operator delete of the DLL. */
    EcoAllocatedRecord *DeletingDestructor(uint32_t flags);

    /* 0x19813FF0 (thiscall, one argument: index; ret 4; returns the node in eax): walks the list at +0x04 (an EcoNodeList,
     * the block Construct allocates) from its head, index steps along next; null when the list is shorter. */
    EcoListNode *NodeAtPosition(int32_t index) const;

    /* 0x19813EF0 (thiscall, one argument: item; ret 4; returns al): inserts item into the list at +0x04 in order of score. The
     * score of an item is slot 2 of its vtable, truncated. An item scoring below the cut-off (+0x10, signed) is destroyed and
     * the result is false. Otherwise the item is put before the first node with a higher score; when the walk passes the
     * capacity (+0x0C, signed) the cut-off becomes the score of the last node visited and an item not yet placed is
     * destroyed. +0x08 receives the list count when the count is within the capacity. */
    bool InsertByScore(EcoListNode *item);

    /* data members (layout asserts below) */
    uint32_t vtable; /* +0x00: 0x198162D8 */
    void *ownedBlock;       /* +0x04: a 0x0C-byte block allocated by Construct; freed by DestructBody */
    uint32_t zeroedFieldA;  /* +0x08: zeroed by Construct; meaning not known */
    uint32_t storedValue;   /* +0x0C: the argument of Construct; meaning not known (guess: a kind or id) */
    uint32_t zeroedFieldB;  /* +0x10: zeroed by Construct; meaning not known */
};

static_assert(offsetof(EcoAllocatedRecord, vtable) == 0x00, "EcoAllocatedRecord::vtable");
static_assert(offsetof(EcoAllocatedRecord, ownedBlock) == 0x04, "EcoAllocatedRecord::ownedBlock");
static_assert(offsetof(EcoAllocatedRecord, zeroedFieldA) == 0x08, "EcoAllocatedRecord::zeroedFieldA");
static_assert(offsetof(EcoAllocatedRecord, storedValue) == 0x0C, "EcoAllocatedRecord::storedValue");
static_assert(offsetof(EcoAllocatedRecord, zeroedFieldB) == 0x10, "EcoAllocatedRecord::zeroedFieldB");

/* thunks: the original calling convention and ret N, defined in EcoAllocatedRecord.cpp */
EcoAllocatedRecord *CC_THISCALL S4R_EcoAllocatedRecord_Construct(EcoAllocatedRecord *self, uint32_t value);
void CC_THISCALL S4R_EcoAllocatedRecord_DestructBody(EcoAllocatedRecord *self);
EcoAllocatedRecord *CC_THISCALL S4R_EcoAllocatedRecord_DeletingDestructor(EcoAllocatedRecord *self, uint32_t flags);
EcoListNode *CC_THISCALL S4R_EcoAllocatedRecord_NodeAtPosition(EcoAllocatedRecord *self, int32_t index);
bool CC_THISCALL S4R_EcoAllocatedRecord_InsertByScore(EcoAllocatedRecord *self, EcoListNode *item);

} /* namespace economyai */
} /* namespace engine */

#endif
