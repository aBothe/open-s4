/*
 * EcoPlannerDecision_Kinds.cpp - the cases of kinds 3, 5 and 6 of 0x198115A0 (EconomyAI.dll, see EcoPlannerDecision.hpp).
 * The block addresses in the comments are the original's.
 */
#include <stdint.h>
#include "msvc6.h"
#include "engine/economyai/nodes/EcoNode.hpp"
#include "engine/economyai/nodes/EcoNodeRegistry.hpp"
#include "engine/economyai/nodes/EcoNumberedNodeRegistry.hpp"
#include "engine/economyai/nodes/EcoOwningListNode.hpp"
#include "engine/economyai/planning/EcoCandidateArea.hpp"
#include "engine/economyai/planning/EcoCandidateSearch.hpp"
#include "engine/economyai/records/EcoRecordTable.hpp"
#include "engine/economyai/sector/EcoNodeIndexView.hpp"
#include "engine/economyai/sector/EcoPlannerDecision.hpp"
#include "engine/economyai/sector/EcoSectorPlanner.hpp"
#include "engine/economyai/sector/EcoSectorStorage.hpp"
#include "engine/economyai/sector/EcoStoragePointScoring.hpp"
#include "engine/economyai/support/EcoGridArithmetic.hpp"
#include "game/ecosector/IAIEcoManager.hpp"

namespace engine::economyai {

namespace {

/* 0x198108F0 (thiscall on a vector of EcoRecord: position, count, value; ret 0xC): its insert */
using InsertRecordsFn = void(CC_THISCALL *)(msvc6::Vector<EcoRecord> *vector, EcoRecord *position, uint32_t count,
                                            const EcoRecord *value);

/* one dword of a kind row (0x20-byte entries at 0x19819CB8) */
int32_t KindRowWord(int32_t rowIndex, uint32_t byteOffset)
{
    const uint8_t *const row = reinterpret_cast<const uint8_t *>(EcoRecordTable::EntryAt(static_cast<uint32_t>(rowIndex)));
    return *reinterpret_cast<const int32_t *>(row + byteOffset);
}

const EcoCandidateArea *AreaOf(const EcoRecord *record)
{
    return reinterpret_cast<const EcoCandidateArea *>(record);
}

} /* namespace */

/* 0x19811705 */
void EcoPlannerDecision::DecideKind3()
{
    const uint32_t childResult = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(planner.childResult));
    /* the 43-wide index table at 0x19819FF8 */
    planner.rowIndex = EcoRecordTable::IndexAt(childResult, static_cast<uint32_t>(request->key));
    int32_t flagWord = 0;
    if (request->secondValue != 0) {
        planner.unknownAt44 = request->secondValue;
        if (KindRowWord(planner.rowIndex, 0x10) == 0)
            flagWord = 1;
    } else {
        planner.unknownAt44 = 0;
    }
    const int32_t product = KindRowWord(planner.rowIndex, 0x0C);

    EcoOwningListNode *const list = NewList();
    resultList = list;

    if (ValueTwoRegistry()->FindField18ByKeyAndId(1, product) != 0) {
        /* 0x19811A9A: nodes exist; one key node per value of the running number 1, 2, ... (1 is asked twice) */
        int32_t found = ValueTwoRegistry()->FindField18ByKeyAndId(1, product);
        if (found == 0)
            return;
        int32_t number = 1;
        do {
            found = ValueTwoRegistry()->FindField18ByKeyAndId(number, product);
            if (found != 0)
                AppendKeyNode(list, 0, found, 0, 0);
            ++number;
        } while (found != 0);
        return;
    }

    if (!HasUnusedKindCNode(product)) {
        planner.status = 1;
        return;
    }

    const int32_t candidateCount = static_cast<int32_t>(
        static_cast<game::ecosector::IAIEcoManager *>(planner.childObject)
            ->Slot8(0x40, static_cast<uint32_t>(product),
                    reinterpret_cast<game::ecosector::CEcoRecordList *>(&candidates)));
    EcoCandidateSearch::CollectRelatedNodes(*ValueTwoRegistry(), 0, NodeBuffer());
    EcoAllocatedRecord *const scores = NewScoreList();

    for (int32_t candidate = 0; candidate < candidateCount; ++candidate) {
        int32_t found = static_cast<int32_t>(
            static_cast<game::ecosector::IAIEcoManager *>(planner.childObject)
                ->Slot66(static_cast<uint32_t>(product), 0x10,
                         reinterpret_cast<const game::ecosector::LevelQuery *>(candidates.first + candidate),
                         reinterpret_cast<game::ecosector::CEcoRecord *>(SlotRecords())));
        if (found < 0) {
            /* a negative count: the call only empties the output and returns its size, 0 */
            found = EcoStoragePointScoring::CollectScoredRecords(
                *Storage(), product, SlotRecords(), static_cast<int32_t>(reinterpret_cast<uintptr_t>(&NodeBuffer())),
                &scoredRecords, found, planner.unknownAt44);
        } else {
            EraseRecords(scoredRecords);
            for (int32_t index = 0; index < found; ++index)
                reinterpret_cast<InsertRecordsFn>(0x198108F0u)(&scoredRecords, scoredRecords.last, 1, SlotRecords() + index);
        }

        for (int32_t index = 0; index < found; ++index) {
            int32_t bestScore;
            int32_t bestIndex;
            if (EcoCandidateSearch::FindBestPoint(*Storage(), product, AreaOf(scoredRecords.first + index), NodeBuffer(),
                                                  &bestScore, &bestIndex, 0, planner.unknownAt44, flagWord))
                InsertCandidate(scores, scoredRecords.first + index, bestIndex, 0, bestScore);
        }

        EraseRecords(scoredRecords);
    }

    EraseRecords(candidates);

    int32_t index = 0;
    if (static_cast<int32_t>(scores->zeroedFieldA) > 0) {
        int32_t sequence = 0;
        do {
            const EcoListNode *const entry = scores->NodeAtPosition(index);
            ++sequence;
            const int32_t number = AddNumberedCandidate(entry, sequence);
            AppendKeyNode(list, 0, number, 0, 0);
            ++index;
        } while (index < static_cast<int32_t>(scores->zeroedFieldA));
    }
    DeleteScoreList(scores);
    if (index == 0)
        planner.status = 3;
}

/* 0x19811B10 */
void EcoPlannerDecision::DecideKind5()
{
    const int32_t key = request->key;
    const int32_t thirdValue = request->thirdValue;
    const EcoNode *const linkedNode = ValueTwoIndexView()->LinkedNodeOfId(thirdValue);
    if (linkedNode == nullptr) {
        planner.status = 3;
        return;
    }

    const uint32_t columnOffset = static_cast<uint32_t>(key) * 4u;
    const int32_t product = KindRowWord(planner.rowIndex, 0x0C + columnOffset);
    int32_t flagWord = 0;
    if (planner.unknownAt44 != 0 && KindRowWord(planner.rowIndex, 0x10 + columnOffset) == 0)
        flagWord = 1;

    SearchCentre centre;
    centre.radius = kSearchRadius;
    centre.x = linkedNode->kind;
    centre.y = linkedNode->stateFlag;
    centre.id = linkedNode->id;

    EcoOwningListNode *const list = NewList();
    const int32_t parentKey = linkedNode->field2C;
    resultList = list;

    const int32_t firstSlotKey = EcoIndexInTenWideRows(parentKey, 1);
    if (ValueTwoRegistry()->FindField18ByKeyAndId(firstSlotKey, product) != 0) {
        /* 0x19811E55 */
        int32_t found = ValueTwoRegistry()->FindField18ByKeyAndId(firstSlotKey, product);
        if (found == 0)
            return;
        int32_t number = 2;
        do {
            AppendKeyNode(list, key, found, 0, thirdValue);
            found = ValueTwoRegistry()->FindField18ByKeyAndId(EcoIndexInTenWideRows(parentKey, number), product);
            ++number;
        } while (found != 0);
        return;
    }

    if (!HasUnusedKindCNode(product)) {
        planner.status = 3;
        return;
    }

    int32_t candidateCount = CollectCandidates(product, centre, SearchCount(product));
    if (candidateCount < 2)
        candidateCount = CollectCandidates(product, centre, 3);

    EcoAllocatedRecord *const scores = NewScoreList();
    EcoCandidateSearch::CollectRelatedNodes(*ValueTwoRegistry(), parentKey, NodeBuffer());

    for (int32_t index = 0; index < candidateCount; ++index) {
        int32_t bestScore;
        int32_t bestIndex;
        if (EcoCandidateSearch::FindBestPoint(*Storage(), product, AreaOf(candidates.first + index), NodeBuffer(), &bestScore,
                                              &bestIndex, linkedNode->linkedId, planner.unknownAt44, flagWord))
            InsertCandidate(scores, candidates.first + index, bestIndex, thirdValue, bestScore);
    }

    EraseRecords(candidates);

    int32_t index = 0;
    if (static_cast<int32_t>(scores->zeroedFieldA) > 0) {
        do {
            const int32_t slotKey = EcoIndexInTenWideRows(parentKey, index + 1);
            const int32_t number = AddNumberedCandidate(scores->NodeAtPosition(index), slotKey);
            AppendKeyNode(list, key, number, 0, thirdValue);
            ++index;
        } while (index < static_cast<int32_t>(scores->zeroedFieldA));
    }
    if (index == 0)
        planner.status = 3;
    DeleteScoreList(scores);
}

/* 0x19811EE5 */
void EcoPlannerDecision::DecideKind6()
{
    const int32_t product = request->key;
    const int32_t thirdValue = request->thirdValue;
    int32_t nodeKind;
    int32_t nodeState;
    ValueTwoIndexView()->FindNodeWords(thirdValue, &nodeKind, &nodeState);
    /* not tested for null; its linkedId is read only when a candidate is scored */
    const EcoNode *const linkedNode = ValueTwoIndexView()->LinkedNodeOfId(thirdValue);

    SearchCentre centre;
    centre.x = nodeKind;
    centre.radius = kSearchRadius;
    centre.y = nodeState;
    centre.id = ValueTwoIndexView()->IdOfLinkedNode(thirdValue);

    EcoOwningListNode *const list = NewList();
    resultList = list;
    const int32_t parentKey = ValueTwoIndexView()->Field2COfNode(thirdValue);

    if (ValueTwoRegistry()->FindField18ByKeyAndId(EcoIndexInTenWideRows(parentKey, 1), product) != 0) {
        /* 0x1981223A */
        int32_t found = ValueTwoRegistry()->FindField18ByKeyAndId(EcoIndexInTenWideRows(parentKey, 1), product);
        if (found == 0)
            return;
        int32_t number = 2;
        do {
            AppendKeyNode(list, product, found, 0, thirdValue);
            found = ValueTwoRegistry()->FindField18ByKeyAndId(EcoIndexInTenWideRows(parentKey, number), product);
            ++number;
        } while (found != 0);
        return;
    }

    EcoCandidateSearch::CollectRelatedNodes(*ValueTwoRegistry(), parentKey, NodeBuffer());
    if (!HasUnusedKindCNode(product)) {
        planner.status = 1;
        return;
    }

    int32_t candidateCount = CollectCandidates(product, centre, SearchCount(product));
    if (candidateCount == 0)
        candidateCount = CollectCandidates(product, centre, 3);

    EcoAllocatedRecord *const scores = NewScoreList();

    for (int32_t index = 0; index < candidateCount; ++index) {
        int32_t bestScore;
        int32_t bestIndex;
        if (EcoCandidateSearch::FindBestPoint(*Storage(), product, AreaOf(candidates.first + index), NodeBuffer(), &bestScore,
                                              &bestIndex, linkedNode->linkedId, planner.unknownAt44, 1))
            InsertCandidate(scores, candidates.first + index, bestIndex, thirdValue, bestScore);
        /* bug of the original kept: the candidates are released inside the loop, so from the second pass on the elements
         * are behind the end of the vector and have no points */
        EraseRecords(candidates);
    }

    int32_t index = 0;
    if (static_cast<int32_t>(scores->zeroedFieldA) > 0) {
        do {
            const int32_t slotKey = EcoIndexInTenWideRows(parentKey, index + 1);
            const int32_t number = AddNumberedCandidate(scores->NodeAtPosition(index), slotKey);
            AppendKeyNode(list, product, number, 0, thirdValue);
            ++index;
        } while (index < static_cast<int32_t>(scores->zeroedFieldA));
    }
    if (index == 0)
        planner.status = 3;
    DeleteScoreList(scores);
}

} /* namespace engine::economyai */
