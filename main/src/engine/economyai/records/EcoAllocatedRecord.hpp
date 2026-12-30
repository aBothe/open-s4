/*
 * EcoAllocatedRecord.hpp - a list of EconomyAI.dll that keeps its items (EcoScoredNode) ordered by score (table 0x198162D8,
 * only the deleting destructor 0x19813EB0). It owns an EcoNodeList. The class name is a guess.
 */
#ifndef S4R_ECONOMYAI_ECOALLOCATEDRECORD_HPP
#define S4R_ECONOMYAI_ECOALLOCATEDRECORD_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"

namespace engine {
namespace economyai {

class EcoListNode;
class EcoNodeList;
class EcoScoredNode;

class EcoAllocatedRecord final {
public:
    /* the size the DLL's creation sites pass to operator new (the object uses the first 0x14 bytes) */
    static constexpr uint32_t kAllocationSize = 0x18;

    /* 0x19813E40 (thiscall, one argument: value; ret 4; returns this): allocates the EcoNodeList (0x0C bytes), zeroes
     * zeroedFieldA, stores value in storedValue and zeroes zeroedFieldB. The exception frame is not reproduced. */
    explicit EcoAllocatedRecord(uint32_t value);

    /* 0x19813ED0 (body) / 0x19813EB0 (slot 0): when the list is not null, clears it and frees it */
    virtual ~EcoAllocatedRecord();

    /* 0x19813FF0 (thiscall, one argument: index; ret 4; returns the node in eax): walks the list from its head, index steps
     * along next; null when the list is shorter. */
    EcoListNode *NodeAtPosition(int32_t index) const;

    /* 0x19813EF0 (thiscall, one argument: item; ret 4; returns al): inserts item into the list in order of score. The score of
     * an item is its slot 2, truncated. An item scoring below the cut-off (+0x10, signed) is destroyed and the result is false.
     * Otherwise the item is put before the first node with a lower score; when the walk passes the capacity (+0x0C, signed) the
     * cut-off becomes the score of the last node visited and an item not yet placed is destroyed. +0x08 receives the list count
     * when the count is within the capacity. */
    bool InsertByScore(EcoScoredNode *item);

    EcoNodeList *ownedBlock; /* +0x04: the list; freed by the destructor */
    uint32_t zeroedFieldA;  /* +0x08: the count after an insert within the capacity */
    uint32_t storedValue;   /* +0x0C: the argument of the constructor: the capacity */
    uint32_t zeroedFieldB;  /* +0x10: the cut-off score */
};

static_assert(offsetof(EcoAllocatedRecord, ownedBlock) == 0x04, "EcoAllocatedRecord::ownedBlock");
static_assert(offsetof(EcoAllocatedRecord, zeroedFieldA) == 0x08, "EcoAllocatedRecord::zeroedFieldA");
static_assert(offsetof(EcoAllocatedRecord, storedValue) == 0x0C, "EcoAllocatedRecord::storedValue");
static_assert(offsetof(EcoAllocatedRecord, zeroedFieldB) == 0x10, "EcoAllocatedRecord::zeroedFieldB");
static_assert(sizeof(EcoAllocatedRecord) == 0x14, "EcoAllocatedRecord size");

} /* namespace economyai */
} /* namespace engine */

#endif
