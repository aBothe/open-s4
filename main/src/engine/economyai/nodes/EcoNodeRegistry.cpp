/*
 * EcoNodeRegistry.cpp - the functions of EconomyAI.dll that walk the node list of an EcoNodeRegistry (see the header for the
 * addresses). The object is always the sector storage, seen through its record list at +0x04: the nodes are the sector
 * records (kinds 2..12), and the lookup by id is EcoSectorStorage::FindRecordById (0x1980B890, same ecx as the original).
 * A record is downcast only after its kind has been tested, as in the listing.
 */
#include "msvc6.h"
#include "engine/economyai/planning/EcoGoalPlan.hpp"
#include "engine/economyai/planning/EcoGoalSlots.hpp"
#include "engine/economyai/planning/EcoModeTask.hpp"
#include "engine/economyai/planning/EcoTaskRecord.hpp"
#include "engine/economyai/records/EcoDemandRecord.hpp"
#include "engine/economyai/records/EcoKindEightRecord.hpp"
#include "engine/economyai/records/EcoKindFourRecord.hpp"
#include "engine/economyai/records/EcoStockRecord.hpp"
#include "engine/economyai/records/EcoTransferRecord.hpp"
#include "engine/economyai/sector/EcoSectorStorage.hpp"
#include "engine/economyai/support/EcoPackedKeyList.hpp"
#include "engine/economyai/nodes/EcoNodeKind.hpp"
#include "engine/economyai/nodes/EcoNodeList.hpp"
#include "engine/economyai/nodes/EcoNodeRegistry.hpp"

namespace engine::economyai {

namespace {

EcoSectorRecord *FindRecordById(EcoNodeRegistry *registry, int32_t id)
{
    return reinterpret_cast<EcoSectorStorage *>(registry)->FindRecordById(id);
}

EcoSectorRecord *RecordAt(EcoNodeList *list, int32_t index)
{
    return static_cast<EcoSectorRecord *>(list->FindByIndex(index));
}

} /* namespace */

/* 0x1980F5B0 (thiscall, ret 8):
 *   node = FindNodeById(a1); if (!node) return 0; switch (node->kind - 2) (unsigned, 0..6; else return 0) through the table at
 *   0x1980F6C4: kind 2: if (stateFlag == 3) return 1 (nothing written), else field5C = v; kind 3: state58 = v; kind 4: field38 = v;
 *   kind 5: linkedId = 0, state48 = v; kind 6: state44 = v; kind 7: field6C = v; kind 8: linkedId = 0, field34 = v; return 1.
 *   v = 1 when the flag byte is 0, else 2. */
bool EcoNodeRegistry::SetNodeStateFromFlag(int32_t id, uint8_t flag)
{
    EcoSectorRecord *record = FindRecordById(this, id);
    if (record == nullptr)
        return false;
    const int32_t value = flag == 0 ? 1 : 2;
    switch (record->kind) {
    case 2:
        if (record->subKind == EcoSectorRecord::kExcludedSubKind)
            return true;
        static_cast<EcoModeTask *>(record)->stateAt5C = value;
        return true;
    case 3:
        static_cast<EcoGoalSlots *>(record)->gateValue = value;
        return true;
    case 4:
        static_cast<EcoKindFourRecord *>(record)->value38 = value;
        return true;
    case 5:
        record->storedValue = 0;
        static_cast<EcoTaskRecord *>(record)->wordAt48 = static_cast<uint32_t>(value);
        return true;
    case 6:
        static_cast<EcoPackedKeyList *>(record)->planState = value;
        return true;
    case 7:
        static_cast<EcoGoalPlan *>(record)->planState = value;
        return true;
    case 8:
        record->storedValue = 0;
        static_cast<EcoKindEightRecord *>(record)->state = value;
        return true;
    default:
        return false;
    }
}

/* 0x1980F6E0 (thiscall, ret 0x18):
 *   for each record: if kind == B and storedValue (+0x20) == a1 and +0x3C == a2 and +0x2C == a3 and +0x30 == a4 and
 *   +0x34 == a5 and +0x38 == a6: return +0x40 == 0 ? 0 : id (the loop ends there). Else 0. */
int32_t EcoNodeRegistry::FindIdOfKindBNode(int32_t linkedId, int32_t thirdArgument, int32_t fourthArgument,
                                           int32_t fifthArgument, int32_t sixthArgument, int32_t seventhArgument)
{
    for (int32_t index = 0; index < nodes->count; ++index) {
        EcoSectorRecord *record = RecordAt(nodes, index);
        if (record->kind != EcoNodeKindB || record->storedValue != linkedId)
            continue;
        const EcoStockRecord *const stock = static_cast<const EcoStockRecord *>(record);
        if (stock->thirdArgument != thirdArgument || stock->fourthArgument != fourthArgument ||
            stock->fifthArgument != fifthArgument || stock->sixthArgument != sixthArgument ||
            stock->seventhArgument != seventhArgument)
            continue;
        return stock->unknownCounter == 0 ? 0 : record->id;
    }
    return 0;
}

/* 0x1980F760 (thiscall, ret 4): record = FindRecordById(id); kind A or B: subKind = 1 and return the dword at +0x44 (the
 * pending object of both classes); else 0. */
int32_t EcoNodeRegistry::ReadNodeReference(int32_t id)
{
    EcoSectorRecord *record = FindRecordById(this, id);
    if (record == nullptr)
        return 0;
    if (record->kind == EcoNodeKindB) {
        record->subKind = 1;
        return static_cast<int32_t>(reinterpret_cast<uintptr_t>(static_cast<EcoStockRecord *>(record)->pendingObject));
    }
    if (record->kind == EcoNodeKindA) {
        record->subKind = 1;
        return static_cast<int32_t>(reinterpret_cast<uintptr_t>(static_cast<EcoDemandRecord *>(record)->pendingObject));
    }
    return 0;
}

/* 0x1980F7A0 (thiscall, ret 4): for each record of kind A or B, the zero-terminated list of ids at +0x4C (requiredCodes or
 * zeroedSlots) is searched for the id. */
bool EcoNodeRegistry::ContainsIdInIdLists(int32_t id)
{
    for (int32_t index = 0; index < nodes->count; ++index) {
        EcoSectorRecord *record = RecordAt(nodes, index);
        if (record->kind != EcoNodeKindB && record->kind != EcoNodeKindA)
            continue;
        const int32_t *slot = record->kind == EcoNodeKindB ? static_cast<EcoStockRecord *>(record)->zeroedSlots
                                                           : static_cast<EcoDemandRecord *>(record)->requiredCodes;
        /* the original stops only at a zero, not at the end of the array: the compiler must not bound the walk by it */
        asm volatile("" : "+r"(slot));
        for (; *slot != 0; ++slot) {
            if (*slot == id)
                return true;
        }
    }
    return false;
}

/* 0x1980F820 (thiscall, ret 4):
 *   record = FindRecordById(a1); if (!record) return 0; if (record->kind != B) return a1; id = a1;
 *   loop: next = FindRecordById(record->storedValue); if (!next) return id; id = next->id;
 *   if (next->kind != B) return id; record = next. */
int32_t EcoNodeRegistry::FollowKindBChainId(int32_t id)
{
    EcoSectorRecord *record = FindRecordById(this, id);
    if (record == nullptr)
        return 0;
    if (record->kind != EcoNodeKindB)
        return id;
    int32_t resultId = id;
    for (;;) {
        EcoSectorRecord *next = FindRecordById(this, record->storedValue);
        if (next == nullptr)
            return resultId;
        resultId = next->id;
        if (next->kind != EcoNodeKindB)
            return resultId;
        record = next;
    }
}

/* 0x1980F8D0 (thiscall, ret 0): walks the list from its head by next; true on the first node of kind 7. */
bool EcoNodeRegistry::ContainsKindSevenNode()
{
    for (EcoListNode *node = nodes->First(); node != nullptr; node = node->next) {
        if (static_cast<EcoSectorRecord *>(node)->kind == EcoNodeKindSeven)
            return true;
    }
    return false;
}

/* 0x1980F900 (thiscall, ret 0x10; the second argument is not read):
 *   record = FindRecordById(nodeId); if (!record || record->kind != A) return false;
 *   child = FindRecordById(record->storedValue); if (!child || child->kind != 7) return false;
 *   child->+0x5C = a3; child->+0x60 = a4; return true. */
bool EcoNodeRegistry::SetFieldsOfKindSevenChild(int32_t nodeId, int32_t unusedArgument, int32_t value5C, int32_t value60)
{
    (void)unusedArgument;
    EcoSectorRecord *record = FindRecordById(this, nodeId);
    if (record == nullptr || record->kind != EcoNodeKindA)
        return false;
    EcoSectorRecord *child = FindRecordById(this, record->storedValue);
    if (child == nullptr || child->kind != EcoNodeKindSeven)
        return false;
    static_cast<EcoGoalPlan *>(child)->unmappedWordAt5C = value5C;
    static_cast<EcoGoalPlan *>(child)->unmappedWordAt60 = value60;
    return true;
}

/* 0x1980FC30 (thiscall, ret 4): false when a kind-B record has storedValue == the argument and both +0x44 and +0x40 are 0. */
bool EcoNodeRegistry::NoUnclaimedKindBNodeWith(int32_t linkedId)
{
    for (int32_t index = 0; index < nodes->count; ++index) {
        EcoSectorRecord *node = RecordAt(nodes, index);
        if (node->kind != EcoNodeKindB || node->storedValue != linkedId)
            continue;
        const EcoStockRecord *const stock = static_cast<const EcoStockRecord *>(node);
        if (stock->pendingObject == nullptr && stock->unknownCounter == 0)
            return false;
    }
    return true;
}

/* 0x1980FC80 (thiscall, ret 4): kind B with storedValue == the argument gets subKind 3. The original reads +0x44 and
 * discards it; that read has no effect and is not repeated. */
bool EcoNodeRegistry::MarkKindBNodesWithLinkedId(int32_t linkedId)
{
    for (int32_t index = 0; index < nodes->count; ++index) {
        EcoSectorRecord *node = RecordAt(nodes, index);
        if (node->kind == EcoNodeKindB && node->storedValue == linkedId)
            node->subKind = EcoSectorRecord::kExcludedSubKind;
    }
    return true;
}

/* 0x1980FCD0 (thiscall, ret 4): the first kind-C record whose value (+0x2C) is the argument; NULL when none. */
EcoTransferRecord *EcoNodeRegistry::FindKindCNodeByField2C(int32_t key)
{
    for (int32_t index = 0; index < nodes->count; ++index) {
        EcoSectorRecord *node = RecordAt(nodes, index);
        if (node->kind != EcoNodeKindC)
            continue;
        EcoTransferRecord *const transfer = static_cast<EcoTransferRecord *>(node);
        if (transfer->value == key)
            return transfer;
    }
    return nullptr;
}

} /* namespace engine::economyai */
