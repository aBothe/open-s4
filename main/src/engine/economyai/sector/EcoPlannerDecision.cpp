/*
 * EcoPlannerDecision.cpp - 0x198115A0 of EconomyAI.dll (see the header): the frame, the jump table (at 0x1981308C) and the
 * steps that the cases share. The cases are in EcoPlannerDecision_Kinds.cpp and EcoPlannerDecision_OtherKinds.cpp.
 */
#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"
#include "engine/economyai/nodes/EcoKeyNode.hpp"
#include "engine/economyai/nodes/EcoNode.hpp"
#include "engine/economyai/nodes/EcoNodeRegistry.hpp"
#include "engine/economyai/nodes/EcoNumberedNodeRegistry.hpp"
#include "engine/economyai/nodes/EcoOwningListNode.hpp"
#include "engine/economyai/planning/EcoDecisionPlanner.hpp"
#include "engine/economyai/records/EcoLinkedRecord.hpp"
#include "engine/economyai/records/EcoLinkedRecordSource.hpp"
#include "engine/economyai/records/EcoProductionTable.hpp"
#include "engine/economyai/sector/EcoPlannerDecision.hpp"
#include "engine/economyai/sector/EcoSectorBuffer.hpp"
#include "engine/economyai/sector/EcoSectorPlanner.hpp"
#include "engine/economyai/sector/EcoSectorStorage.hpp"
#include "engine/economyai/sector/EcoStoragePointScoring.hpp"
#include "engine/economyai/support/EconomyMemory.hpp"
#include "game/ecosector/IAIEcoManager.hpp"

namespace engine::economyai {

EcoPlannerDecision::EcoPlannerDecision(EcoSectorPlanner &plannerObject, const EcoPlanRequest *requestObject)
    : planner(plannerObject), request(requestObject), resultList(nullptr)
{
    /* 0x198115C3: the slot records are constructed first (ResetState, 0x198130B0, on each element in order) */
    for (int32_t index = 0; index < kSlotRecordCount; ++index)
        reinterpret_cast<EcoDecisionPlanner *>(&SlotRecords()[index])->ResetState();

    /* the allocator bytes are copied from a flag byte that is not set yet; nothing reads them */
    scoredRecords.alloc = 0;
    scoredRecords.first = nullptr;
    scoredRecords.last = nullptr;
    scoredRecords.end = nullptr;
    cells.unknown00[0] = 0;
    cells.begin = nullptr;
    cells.end = nullptr;
    cells.capacityEnd = nullptr;
    candidates.alloc = 0;
    candidates.first = nullptr;
    candidates.last = nullptr;
    candidates.end = nullptr;
    windowCells.unknown00[0] = 0;
    windowCells.begin = nullptr;
    windowCells.end = nullptr;
    windowCells.capacityEnd = nullptr;

    __builtin_memset(nodeBufferBytes, 0, sizeof(nodeBufferBytes));
}

EcoOwningListNode *EcoPlannerDecision::Decide(EcoSectorPlanner &planner, int32_t kind, const EcoPlanRequest *request)
{
    EcoPlannerDecision decision(planner, request);

    /* 0x198116CB */
    decision.Storage()->CopyKind9Entries(reinterpret_cast<EcoSectorStorage::OutputEntry *>(&decision.NodeBuffer()));

    switch (kind) {
    case 3:
        decision.DecideKind3();
        break;
    case 4:
        decision.DecideKind4();
        break;
    case 5:
        decision.DecideKind5();
        break;
    case 6:
        decision.DecideKind6();
        break;
    case 8:
        decision.DecideKind8();
        break;
    case 9:
        decision.DecideKind9();
        break;
    case 10:
        decision.DecideKind10();
        break;
    default:
        break;
    }

    decision.Release();
    return decision.resultList;
}

/* 0x19812ED2..0x19813089 */
void EcoPlannerDecision::Release()
{
    EconomyDelete(windowCells.begin);
    windowCells.begin = nullptr;
    windowCells.end = nullptr;
    windowCells.capacityEnd = nullptr;
    /* a vector that no path fills */
    EconomyDelete(nullptr);

    EraseRecords(candidates);
    EconomyDelete(candidates.first);
    /* a second vector that no path fills */
    EconomyDelete(nullptr);
    candidates.first = nullptr;
    candidates.last = nullptr;
    candidates.end = nullptr;

    EconomyDelete(cells.begin);
    cells.begin = nullptr;
    cells.end = nullptr;
    cells.capacityEnd = nullptr;

    EraseRecords(scoredRecords);
    EconomyDelete(scoredRecords.first);
    scoredRecords.first = nullptr;
    scoredRecords.last = nullptr;
    scoredRecords.end = nullptr;

    for (int32_t index = kSlotRecordCount - 1; index >= 0; --index)
        reinterpret_cast<EcoSectorBuffer *>(&SlotRecords()[index])->ReleaseBlock();
}

EcoSectorStorage *EcoPlannerDecision::Storage() const
{
    return reinterpret_cast<EcoSectorStorage *>(static_cast<uintptr_t>(static_cast<uint32_t>(planner.valueOne)));
}

EcoNodeRegistry *EcoPlannerDecision::StorageRegistry() const
{
    return reinterpret_cast<EcoNodeRegistry *>(static_cast<uintptr_t>(static_cast<uint32_t>(planner.valueOne)));
}

EcoNodeRegistry *EcoPlannerDecision::ValueTwoRegistry() const
{
    return reinterpret_cast<EcoNodeRegistry *>(static_cast<uintptr_t>(static_cast<uint32_t>(planner.valueTwo)));
}

EcoNodeIndexView *EcoPlannerDecision::ValueTwoIndexView() const
{
    return reinterpret_cast<EcoNodeIndexView *>(static_cast<uintptr_t>(static_cast<uint32_t>(planner.valueTwo)));
}

EcoNumberedNodeRegistry *EcoPlannerDecision::ValueTwoNumberedRegistry() const
{
    return reinterpret_cast<EcoNumberedNodeRegistry *>(static_cast<uintptr_t>(static_cast<uint32_t>(planner.valueTwo)));
}

EcoCandidateNodeEntry::Buffer &EcoPlannerDecision::NodeBuffer()
{
    return *reinterpret_cast<EcoCandidateNodeEntry::Buffer *>(nodeBufferBytes);
}

EcoRecord *EcoPlannerDecision::SlotRecords()
{
    return reinterpret_cast<EcoRecord *>(slotRecordBytes);
}

bool EcoPlannerDecision::HasUnusedKindCNode(int32_t product) const
{
    const EcoNode *const node = StorageRegistry()->FindKindCNodeByField2C(product);
    return node != nullptr && node->field30 == 0;
}

int32_t EcoPlannerDecision::SearchCount(int32_t product) const
{
    const uint32_t childResult = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(planner.childResult));
    const int32_t row = EcoProductionTable::RowIndexTable()[static_cast<int32_t>(
        childResult * static_cast<uint32_t>(EcoProductionTable::kProductIdCount) + static_cast<uint32_t>(product))];
    return EcoProductionTable::Record(row).unknown08 / 16 + 1;
}

int32_t EcoPlannerDecision::CollectCandidates(int32_t product, const SearchCentre &centre, int32_t count)
{
    return static_cast<int32_t>(static_cast<game::ecosector::IAIEcoManager *>(planner.childObject)
                                    ->Slot7(static_cast<uint32_t>(product), &centre, &candidates, static_cast<uint32_t>(count)));
}

EcoOwningListNode *EcoPlannerDecision::NewList()
{
    EcoOwningListNode *const list = static_cast<EcoOwningListNode *>(EconomyNew(sizeof(EcoOwningListNode)));
    return list != nullptr ? list->ConstructWithList() : nullptr;
}

EcoAllocatedRecord *EcoPlannerDecision::NewScoreList()
{
    /* the block is 0x18 bytes; EcoAllocatedRecord maps the first 0x14 */
    EcoAllocatedRecord *const scores = static_cast<EcoAllocatedRecord *>(EconomyNew(0x18));
    return scores != nullptr ? scores->Construct(kScoreListCapacity) : nullptr;
}

void EcoPlannerDecision::AppendKeyNode(EcoOwningListNode *list, int32_t keyWordA, int32_t keyWordB, int32_t keyWordC,
                                       int32_t keyWordD)
{
    EcoKeyNode *node = static_cast<EcoKeyNode *>(EconomyNew(sizeof(EcoKeyNode)));
    if (node != nullptr)
        node = node->ConstructWithKey(static_cast<uint32_t>(keyWordA), static_cast<uint32_t>(keyWordB),
                                      static_cast<uint32_t>(keyWordC), static_cast<uint32_t>(keyWordD));
    list->AppendListNode(node);
}

void EcoPlannerDecision::InsertCandidate(EcoAllocatedRecord *scores, const EcoRecord *area, int32_t tableIndex,
                                         int32_t fourthValue, int32_t score)
{
    EcoLinkedRecord *record = static_cast<EcoLinkedRecord *>(EconomyNew(sizeof(EcoLinkedRecord)));
    if (record != nullptr)
        record = record->ConstructFromSource(planner.valueOne, reinterpret_cast<const EcoLinkedRecordSource *>(area),
                                             tableIndex, fourthValue, score);
    /* a null record is inserted too, and a null list is not tested, as in the original */
    scores->InsertByScore(reinterpret_cast<EcoListNode *>(record));
}

int32_t EcoPlannerDecision::AddNumberedCandidate(const EcoListNode *entry, int32_t parentNumber)
{
    const EcoLinkedRecord *const record = reinterpret_cast<const EcoLinkedRecord *>(entry);
    /* _ftol (0x198149B6): truncation through 64 bits, the low dword is used */
    const int32_t value = static_cast<int32_t>(static_cast<int64_t>(record->doubleValue));
    return ValueTwoNumberedRegistry()->AddNumberedNode(record->copiedWordAt08, record->copiedWordAt00,
                                                       record->copiedWordAt04, record->tableWord, record->tableFlag, value,
                                                       parentNumber);
}

void EcoPlannerDecision::DeleteScoreList(EcoAllocatedRecord *scores)
{
    /* slot 0 of the list's table 0x198162D8 */
    if (scores != nullptr)
        scores->DeletingDestructor(1);
}

void EcoPlannerDecision::EraseRecords(msvc6::Vector<EcoRecord> &records)
{
    EcoRecord *const first = records.first;
    EcoRecord *const last = records.last;
    for (EcoRecord *record = first; record != last; ++record) {
        /* the original has two shapes of this (0x198141B0, and the no-op calls 0x198142A0/C0 with 0x198142B0 and three
         * stores): both free the block and zero the three pointers */
        EcoStoragePointScoring::ReleaseEntries(
            *reinterpret_cast<msvc6::Vector<EcoIndexPair> *>(&record->vectorAllocator));
    }
    records.last = first;
}

EcoOwningListNode *CC_THISCALL S4R_EcoPlannerDecision_Decide(EcoSectorPlanner *self, int32_t kind, const EcoPlanRequest *request)
{
    EcoOwningListNode *const result = EcoPlannerDecision::Decide(*self, kind, request);
    S4R_NO_TAIL_JUMP();
    return result;
}

} /* namespace engine::economyai */
