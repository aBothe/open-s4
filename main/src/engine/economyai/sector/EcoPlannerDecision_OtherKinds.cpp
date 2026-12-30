/*
 * EcoPlannerDecision_OtherKinds.cpp - the cases of kinds 4, 8, 9 and 10 of 0x198115A0 (EconomyAI.dll, see
 * EcoPlannerDecision.hpp). The block addresses in the comments are the original's.
 */
#include <stdint.h>
#include "msvc6.h"
#include "engine/economyai/nodes/EcoKeyNode.hpp"
#include "engine/economyai/nodes/EcoNode.hpp"
#include "engine/economyai/nodes/EcoNodeRegistry.hpp"
#include "engine/economyai/nodes/EcoNumberedNodeRegistry.hpp"
#include "engine/economyai/nodes/EcoOwningListNode.hpp"
#include "engine/economyai/planning/EcoCandidateArea.hpp"
#include "engine/economyai/planning/EcoCandidateSearch.hpp"
#include "engine/economyai/planning/EcoGoalPlan.hpp"
#include "engine/economyai/records/EcoAllocatedRecord.hpp"
#include "engine/economyai/records/EcoLinkedRecord.hpp"
#include "engine/economyai/records/EcoProductionTable.hpp"
#include "engine/economyai/sector/EcoCellEntry.hpp"
#include "engine/economyai/sector/EcoPlannerDecision.hpp"
#include "engine/economyai/sector/EcoSectorPlanner.hpp"
#include "engine/economyai/sector/EcoSectorRecord.hpp"
#include "engine/economyai/sector/EcoSectorStorage.hpp"
#include "engine/economyai/support/EcoGridArithmetic.hpp"
#include "engine/economyai/support/EconomyMemory.hpp"

namespace engine::economyai {

namespace {

const EcoCandidateArea *AreaOf(const EcoRecord *record)
{
    return reinterpret_cast<const EcoCandidateArea *>(record);
}

/* (y << 16) + x */
int32_t PackedPoint(int32_t x, int32_t y)
{
    return static_cast<int32_t>((static_cast<uint32_t>(y) << 16) + static_cast<uint32_t>(x));
}

/* the middle of the cell (x, y) in sixteenths, packed: ((y << 16) + x) * 16 + 0x80008 */
int32_t MiddleOfCell(int32_t x, int32_t y)
{
    return static_cast<int32_t>((static_cast<uint32_t>(PackedPoint(x, y)) << 4) + 0x80008u);
}

/* the list of target nodes of a kind 7 record */
EcoAllocatedRecord *TargetsOf(const EcoSectorRecord *record)
{
    return static_cast<const EcoGoalPlan *>(record)->candidates;
}

} /* namespace */

/* 0x198122CF */
void EcoPlannerDecision::DecideKind4()
{
    EcoOwningListNode *const list = NewList();
    resultList = list;
    const int32_t product = EcoProductionTable::FindNthProductIdByMatchKey(
        request->key, 0, static_cast<int32_t>(reinterpret_cast<uintptr_t>(planner.childResult)));
    Storage()->ClearKind2Flags();
    bool nothingAdded = true;
    uint32_t outValue;
    Storage()->CollectKindSlotCells(product, &cells, 0, &outValue);

    bool numberNewNodes = false;
    int32_t number = 1;
    for (;;) {
        /* begin and end are read again on every pass */
        const EcoCellEntry *const first = reinterpret_cast<const EcoCellEntry *>(cells.begin);
        if (first == nullptr)
            break;
        const int32_t count = static_cast<int32_t>(cells.end - cells.begin) >> 4;
        if (static_cast<uint32_t>(number - 1) >= static_cast<uint32_t>(count))
            break;
        const int32_t offset = number - 1;

        if (ValueTwoRegistry()->FindField18ByKeyAndId(1, 0) == 0)
            numberNewNodes = true;
        if (numberNewNodes) {
            const EcoCellEntry &entry = reinterpret_cast<const EcoCellEntry *>(cells.begin)[offset];
            const uint32_t point = entry.packedPoint;
            const int32_t x = static_cast<int32_t>(point & 0xFFFFu);
            const int32_t y = static_cast<int32_t>(point) >> 16;
            const int32_t added = ValueTwoNumberedRegistry()->AddNumberedNode(
                static_cast<int32_t>(entry.slotKey), x, y, static_cast<int32_t>(point), 0, 0, number);
            /* the entry is read again after the calls */
            void *const block = EconomyNew(sizeof(EcoKeyNode));
            EcoKeyNode *node = nullptr;
            if (block != nullptr) {
                const EcoCellEntry &current = reinterpret_cast<const EcoCellEntry *>(cells.begin)[offset];
                node = ::new (block) EcoKeyNode(current.slotKey, static_cast<uint32_t>(added), 0, current.key2C);
            }
            list->AppendListNode(node);
            nothingAdded = false;
        } else {
            const int32_t found = ValueTwoRegistry()->FindField18ByKeyAndId(number, 0);
            if (found != 0) {
                void *const block = EconomyNew(sizeof(EcoKeyNode));
                EcoKeyNode *node = nullptr;
                if (block != nullptr) {
                    const EcoCellEntry &current = reinterpret_cast<const EcoCellEntry *>(cells.begin)[offset];
                    node = ::new (block) EcoKeyNode(static_cast<uint32_t>(product), static_cast<uint32_t>(found), 0, current.key2C);
                }
                list->AppendListNode(node);
                nothingAdded = false;
            }
        }
        ++number;
    }
    /* end = begin (null when there is no block) */
    cells.end = cells.begin;
    if (nothingAdded)
        planner.status = 3;
}

/* 0x19812486 */
void EcoPlannerDecision::DecideKind8()
{
    const int32_t product = request->key;
    const int32_t nodeId = request->firstValue;
    int32_t nodeKind;
    int32_t nodeState;
    ValueTwoNumberedRegistry()->FindNodeWords(nodeId, &nodeKind, &nodeState);
    const int32_t parentKey = ValueTwoNumberedRegistry()->Field2COfNode(nodeId);

    EcoOwningListNode *const list = NewList();
    resultList = list;
    const int32_t firstSlotKey = EcoIndexInTenWideRows(parentKey, 1);
    bool nothingAdded = true;

    if (ValueTwoRegistry()->FindField18ByKeyAndId(firstSlotKey, 0) != 0) {
        /* 0x1981281C */
        int32_t found = ValueTwoRegistry()->FindField18ByKeyAndId(EcoIndexInTenWideRows(parentKey, 1), 0);
        if (found == 0) {
            planner.status = 3;
            return;
        }
        int32_t number = 2;
        do {
            AppendKeyNode(list, product, found, 0, 0);
            nothingAdded = false;
            found = ValueTwoRegistry()->FindField18ByKeyAndId(EcoIndexInTenWideRows(parentKey, number), 0);
            ++number;
        } while (found != 0);
    } else {
        SearchCentre centre;
        centre.radius = kSearchRadius;
        centre.x = nodeKind / 16;
        centre.id = 0;
        centre.y = nodeState / 16;

        if (!HasUnusedKindCNode(product)) {
            planner.status = 1;
            return;
        }

        const int32_t radius = SearchCount(product);
        EraseRecords(candidates);
        int32_t candidateCount = CollectCandidates(product, centre, radius);
        if (candidateCount == 0)
            candidateCount = CollectCandidates(product, centre, 2);

        EcoAllocatedRecord *const scores = NewScoreList();

        for (int32_t index = 0; index < candidateCount; ++index) {
            int32_t bestScore;
            int32_t bestIndex;
            if (EcoCandidateSearch::FindBestPoint(*Storage(), product, AreaOf(candidates.first + index), NodeBuffer(),
                                                  &bestScore, &bestIndex, PackedPoint(nodeKind, nodeState),
                                                  planner.unknownAt44, 1))
                InsertCandidate(scores, candidates.first + index, bestIndex, 0, bestScore);
        }

        EraseRecords(candidates);

        if (static_cast<int32_t>(scores->zeroedFieldA) > 0) {
            nothingAdded = false;
            int32_t index = 0;
            do {
                const int32_t slotKey = EcoIndexInTenWideRows(parentKey, index + 1);
                const EcoListNode *const entry = scores->NodeAtPosition(index);
                const int32_t number = AddNumberedCandidate(entry, slotKey);
                AppendKeyNode(list, reinterpret_cast<const EcoLinkedRecord *>(entry)->copiedWordAt08, number, 0, 0);
                ++index;
            } while (index < static_cast<int32_t>(scores->zeroedFieldA));
        }
        DeleteScoreList(scores);
    }

    /* 0x1981246E */
    if (nothingAdded)
        planner.status = 3;
}

/* 0x198128A9 */
void EcoPlannerDecision::DecideKind9()
{
    SearchCentre centre;
    centre.radius = kSearchRadius;
    centre.id = 0;
    const int32_t targetPoint = request->firstValue;
    const int32_t product = request->key;
    const int32_t x = targetPoint & 0xFFFF;
    centre.x = x / 16;
    const int32_t y = targetPoint >> 16;
    centre.y = y / 16;

    EcoOwningListNode *const list = NewList();
    resultList = list;

    if (!HasUnusedKindCNode(product)) {
        planner.status = 1;
        return;
    }

    int32_t candidateCount = CollectCandidates(product, centre, 4);
    if (candidateCount < 5)
        candidateCount = CollectCandidates(product, centre, 8);

    EcoAllocatedRecord *const scores = NewScoreList();

    for (int32_t index = 0; index < candidateCount; ++index) {
        int32_t bestScore;
        int32_t bestIndex;
        if (EcoCandidateSearch::FindBestPoint(*Storage(), product, AreaOf(candidates.first + index), NodeBuffer(), &bestScore,
                                              &bestIndex, PackedPoint(x, y), planner.unknownAt44, 1))
            InsertCandidate(scores, candidates.first + index, bestIndex, 0, bestScore);
    }

    EraseRecords(candidates);

    int32_t index = 0;
    if (static_cast<int32_t>(scores->zeroedFieldA) > 0) {
        do {
            const EcoLinkedRecord *const entry = reinterpret_cast<const EcoLinkedRecord *>(scores->NodeAtPosition(index));
            void *const block = EconomyNew(sizeof(EcoKeyNode));
            EcoKeyNode *node = nullptr;
            if (block != nullptr)
                node = ::new (block) EcoKeyNode(static_cast<uint32_t>(product), static_cast<uint32_t>(entry->tableWord), 0,
                                              static_cast<uint32_t>(targetPoint));
            list->AppendListNode(node);
            ++index;
        } while (index < static_cast<int32_t>(scores->zeroedFieldA));
    }
    if (index == 0)
        planner.status = 3;
    DeleteScoreList(scores);
}

/* 0x19812B42 */
void EcoPlannerDecision::DecideKind10()
{
    const int32_t key = request->key;
    const EcoSectorRecord *const record = Storage()->FindKind7ByKey58(key);
    if (record == nullptr) {
        planner.status = 3;
        return;
    }

    EcoAllocatedRecord *const scores = NewScoreList();

    int32_t pointCount;
    if (key != -5) {
        const EcoAllocatedRecord *const targets = TargetsOf(record);
        if (targets == nullptr) {
            /* the score list is not deleted here, as in the original */
            planner.status = 3;
            return;
        }
        pointCount = static_cast<int32_t>(targets->zeroedFieldA);
    } else {
        pointCount = Storage()->CollectWindowCellsAroundKind6Points(-5, 0, &windowCells);
    }

    int32_t searchedPoint = 0; /* the last argument of the records; set only for keys other than -5 */
    for (int32_t pointIndex = 0; pointIndex < pointCount; ++pointIndex) {
        int32_t x;
        int32_t y;
        int32_t point;
        if (key != -5) {
            /* the node's +0x0C, +0x10 and +0x18, read through the key node's layout */
            const EcoKeyNode *const target =
                reinterpret_cast<const EcoKeyNode *>(TargetsOf(record)->NodeAtPosition(pointIndex));
            const int32_t linked = static_cast<int32_t>(target->keyWordD);
            if (linked == 0)
                continue;
            searchedPoint = MiddleOfCell(static_cast<int32_t>(target->keyWordA), static_cast<int32_t>(target->keyWordB));
            point = searchedPoint;
            x = linked & 0xFFFF;
            y = linked >> 16;
        } else {
            const int32_t cell = windowCells.begin[pointIndex];
            x = cell & 0xFFFF;
            y = cell >> 16;
            point = MiddleOfCell(x, y);
        }

        SearchCentre centre;
        centre.radius = kSearchRadius;
        centre.x = x;
        centre.y = y;
        centre.id = 0;

        /* bug of the original kept: a new list every pass; the previous one is not freed */
        resultList = NewList();

        if (!HasUnusedKindCNode(0x2E)) {
            planner.status = 1;
            break;
        }

        EraseRecords(candidates);
        const int32_t candidateCount = CollectCandidates(0x2E, centre, 1);
        for (int32_t index = 0; index < candidateCount; ++index) {
            int32_t bestScore;
            int32_t bestIndex;
            if (EcoCandidateSearch::FindBestPoint(*Storage(), 0x2E, AreaOf(candidates.first + index), NodeBuffer(), &bestScore,
                                                  &bestIndex, 0, point, 1))
                InsertCandidate(scores, candidates.first + index, bestIndex, searchedPoint, bestScore);
        }
        EraseRecords(candidates);
    }

    /* 0x19812E52: the key nodes of all passes go to the list of the last pass */
    int32_t index = 0;
    if (static_cast<int32_t>(scores->zeroedFieldA) > 0) {
        do {
            const EcoLinkedRecord *const entry = reinterpret_cast<const EcoLinkedRecord *>(scores->NodeAtPosition(index));
            void *const block = EconomyNew(sizeof(EcoKeyNode));
            EcoKeyNode *node = nullptr;
            if (block != nullptr)
                node = ::new (block) EcoKeyNode(0x2E, static_cast<uint32_t>(entry->tableWord),
                                              static_cast<uint32_t>(static_cast<int32_t>(static_cast<int8_t>(entry->tableFlag))),
                                              static_cast<uint32_t>(entry->conditionalWord));
            resultList->AppendListNode(node);
            ++index;
        } while (index < static_cast<int32_t>(scores->zeroedFieldA));
    }
    if (index == 0)
        planner.status = 3;
    DeleteScoreList(scores);
}

} /* namespace engine::economyai */
