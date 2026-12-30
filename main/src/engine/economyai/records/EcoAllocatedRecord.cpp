/*
 * EcoAllocatedRecord.cpp - EcoAllocatedRecord of EconomyAI.dll (see EcoAllocatedRecord.hpp).
 */
#include "msvc6.h"
#include "engine/economyai/support/EconomyMemory.hpp"
#include "engine/economyai/records/EcoAllocatedRecord.hpp"
#include "engine/economyai/nodes/EcoListNode.hpp"
#include "engine/economyai/nodes/EcoNodeList.hpp"
#include "engine/economyai/records/EcoScoredNode.hpp"

namespace engine {
namespace economyai {

namespace {

/* the score of an item: its slot 2, truncated toward zero (the _ftol of the listing) */
int32_t ScoreOfItem(const EcoScoredNode *item)
{
    return static_cast<int32_t>(item->Score());
}

} /* namespace */

/* 0x19813E40 (thiscall, ret 4):
 *   push esi; mov esi, ecx; [esi] = 0x198162D8; block = operator new(0xC); if block != null, eax = base ctor 0x19802C10(block)
 *   (returns block); [esi+4] = eax; [esi+8] = 0; [esi+0xC] = argument; [esi+0x10] = 0; mov eax, esi; ret 4
 * The exception frame that the original sets up around the allocation is not reproduced (cleanup only). */
EcoAllocatedRecord::EcoAllocatedRecord(uint32_t value)
{
    void *block = EconomyNew(sizeof(EcoNodeList));
    ownedBlock = block != nullptr ? ::new (block) EcoNodeList() : nullptr;
    zeroedFieldA = 0;
    storedValue = value;
    zeroedFieldB = 0;
}

/* 0x19813ED0 (thiscall, ret 0):
 *   esi = [ecx+4]; [ecx] = 0x198162D8; if esi != 0 { ecx = esi; call 0x19802C20; push esi; call operator delete; } */
EcoAllocatedRecord::~EcoAllocatedRecord()
{
    EcoNodeList *block = ownedBlock;
    if (block != nullptr) {
        block->Destruct();
        EconomyDelete(block);
    }
}

/* 0x19813FF0 (thiscall, one argument: index; ret 4; eax = node):
 *   eax = [ecx+4] (the list); eax = [eax] (head); ecx = 0;
 *   while (eax != 0 && ecx != index) { eax = [eax+4]; ecx++; } return eax */
EcoListNode *EcoAllocatedRecord::NodeAtPosition(int32_t index) const
{
    EcoNodeList *list = ownedBlock;
    EcoListNode *node = list->First();
    int32_t position = 0;
    while (node != nullptr && position != index) {
        node = node->next;
        ++position;
    }
    return node;
}

/* 0x19813EF0 (thiscall, one argument: item; ret 4; al = result). Follows the listing; the names are the ones of the members.
 *   itemScore = score(item); if (itemScore < cutoff (+0x10)) { destroy item; return false; }
 *   position = 1; capacity = +0x0C; walk from the head: for each node, if (!inserted && score(node) < itemScore) insert item
 *   before it; then if (position > capacity) { cutoff = score(node) (the last one visited); if (inserted) return true;
 *   destroy item; return false; } position++; until the end. Not inserted: append at the end (previous node or head),
 *   count++, inserted = true. Finally, if (count <= capacity) +0x08 = count; return inserted. */
bool EcoAllocatedRecord::InsertByScore(EcoScoredNode *item)
{
    EcoNodeList *list = ownedBlock;
    const int32_t itemScore = ScoreOfItem(item);
    if (itemScore < static_cast<int32_t>(zeroedFieldB)) {
        delete item; /* slot 0 with flag 1; a null item is left alone */
        return false;
    }

    const int32_t capacity = static_cast<int32_t>(storedValue);
    bool inserted = false;
    EcoListNode *previous = nullptr;
    EcoListNode *node = list->First();
    int32_t position = 1;
    int32_t nodeScore = 0;
    while (node != nullptr) {
        nodeScore = ScoreOfItem(static_cast<EcoScoredNode *>(node));
        if (!inserted && nodeScore < itemScore) {
            item->next = node;
            if (node == list->First())
                list->First() = item;
            else
                previous->next = item;
            list->count++;
            inserted = true;
        }
        previous = node;
        node = node->next;
        if (position > capacity) {
            zeroedFieldB = static_cast<uint32_t>(nodeScore);
            if (inserted)
                return true;
            delete item; /* slot 0 with flag 1; a null item is left alone */
            return false;
        }
        ++position;
    }

    if (!inserted) {
        if (list->First() == nullptr)
            list->First() = item;
        else
            previous->next = item;
        list->count++;
        inserted = true;
    }

    const int32_t count = list->count;
    if (count <= capacity)
        zeroedFieldA = static_cast<uint32_t>(count);
    return inserted;
}

} /* namespace economyai */
} /* namespace engine */
