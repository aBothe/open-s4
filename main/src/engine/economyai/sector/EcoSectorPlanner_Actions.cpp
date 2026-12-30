/*
 * EcoSectorPlanner_Actions.cpp - the rating of a request (slot 1, 0x198138A0, with its helper 0x198140D0) and the step that
 * queues a job (slot 7, 0x19813D00) of EcoSectorPlanner. The exception frame of 0x19813D00 is not reproduced.
 */
#include <stdint.h>
#include "msvc6.h"
#include "engine/economyai/planning/EcoPlanRequest.hpp"
#include "engine/economyai/records/EcoRecordTable.hpp"
#include "engine/economyai/records/EcoTransportJob.hpp"
#include "engine/economyai/sector/EcoSectorPlanner.hpp"
#include "engine/economyai/sector/EcoSectorStorage.hpp"
#include "engine/economyai/nodes/EcoNode.hpp"
#include "engine/economyai/nodes/EcoNumberedNodeRegistry.hpp"

namespace engine::economyai {

namespace {


/* the request key for which the parent is asked about the point first, and the key it turns into */
constexpr int32_t kQueryKey = 0x2E;
constexpr int32_t kAnsweredKey = 0x2F;

EcoNumberedNodeRegistry *Registry(const EcoSectorPlanner &planner)
{
    return reinterpret_cast<EcoNumberedNodeRegistry *>(static_cast<uintptr_t>(static_cast<uint32_t>(planner.valueTwo)));
}

EcoSectorStorage *Storage(const EcoSectorPlanner &planner)
{
    return reinterpret_cast<EcoSectorStorage *>(static_cast<uintptr_t>(static_cast<uint32_t>(planner.valueOne)));
}

/* the pair (fourthValue + index, fifthValue + index) of the record table row that starts at the planner's row. The index
 * can reach into the following rows; it is not checked, as in the original. */
void ReadRowPair(const EcoSectorPlanner &planner, int32_t index, int32_t *first, int32_t *second)
{
    const uint32_t offset = static_cast<uint32_t>(index) * 4u;
    *first = EcoRecordTable::Word(planner.rowIndex, 0x0Cu + offset);
    *second = EcoRecordTable::Word(planner.rowIndex, 0x10u + offset);
}

/* the flag word of the codes 3 and 5: this with its low byte replaced */
uint32_t FlagWord(const EcoSectorPlanner &planner, bool flag)
{
    return (static_cast<uint32_t>(reinterpret_cast<uintptr_t>(&planner)) & 0xFFFFFF00u) | (flag ? 1u : 0u);
}

} /* namespace */

/* 0x198140D0 (thiscall, four arguments; ret 0x10; returns st0 = fild of the result). No null test on the node. */
double EcoSectorPlanner::ScoreNode(int32_t code, int32_t nodeId, int32_t otherNodeId, uint32_t flagWord)
{
    EcoSectorPlanner &planner = *this;
    const EcoNode *const node = Registry(planner)->LinkedNodeOfId(nodeId);
    const int32_t value = static_cast<int8_t>(node->flag28);
    const int32_t thirdPoint = planner.unknownAt44;
    const int32_t otherPoint = Registry(planner)->LinkedIdOfNode(otherNodeId);
    const int32_t nodePoint = node->linkedId; /* +0x20 */
    return Storage(planner)->ScoreCodeAtPoints(code, 1, nodePoint, otherPoint, thirdPoint, static_cast<int32_t>(flagWord),
                                               value);
}

/* 0x198138A0 (thiscall, four arguments; ret 0x10). The constants are the doubles at 0x198162C8 (0.0) and 0x198162D0 (1.0). */
double EcoSectorPlanner::ScoreAction(int32_t code, const EcoListNode *part, int32_t maximize, int32_t mode)
{
    EcoSectorPlanner &planner = *this;
    const EcoPlanRequest *const request = reinterpret_cast<const EcoPlanRequest *>(part);
    switch (code) {
    case 1:
        return 0.0;
    case 3: {
        const int32_t nodeId = request->firstValue;
        int32_t first;
        int32_t second;
        ReadRowPair(planner, 0, &first, &second);
        return ScoreNode(first, nodeId, 0, FlagWord(planner, second == 0));
    }
    case 5: {
        const int32_t key = request->key;
        const int32_t nodeId = request->firstValue;
        const int32_t otherNodeId = request->thirdValue;
        int32_t first;
        int32_t second;
        ReadRowPair(planner, key, &first, &second);
        return ScoreNode(first, nodeId, otherNodeId, FlagWord(planner, second == 0));
    }
    case 6:
        return ScoreNode(request->key, request->firstValue, request->thirdValue, 1);
    case 8:
        return ScoreNode(request->key, request->firstValue, request->firstValue, 1);
    case 9:
        return Storage(planner)->ScoreCodeAtPoints(request->key, 1, request->firstValue, request->thirdValue,
                                                   request->thirdValue, 1, request->secondValue);
    case 10:
        return Storage(planner)->ScoreCodeAtPoints(request->key, 1, request->firstValue, 0, request->thirdValue, 1,
                                                   request->secondValue);
    default:
        return 1.0;
    }
}

/* 0x19813D00 (thiscall, two arguments; ret 8) */
int32_t EcoSectorPlanner::ApplyStep(int32_t step, EcoListNode *part)
{
    EcoSectorPlanner &planner = *this;
    EcoPlanRequest *const request = reinterpret_cast<EcoPlanRequest *>(part);
    if (step != 1)
        return static_cast<int32_t>(static_cast<uint32_t>(step) - 1u);

    int32_t x;
    int32_t y;
    int32_t packedPoint;
    if (request->firstValue != 0) {
        x = 0;
        y = 0; /* 0x1980A3A0 writes both (the original passes its two argument slots) */
        Registry(planner)->FindNodeWords(request->firstValue, &x, &y);
        packedPoint = Registry(planner)->LinkedIdOfNode(request->firstValue);
    } else {
        packedPoint = request->secondValue;
        x = packedPoint & 0xFFFF;
        y = packedPoint >> 16;
    }

    if (request->key == kQueryKey) {
        game::ai::sectors::IAISectorAI *const sectorAi = Storage(planner)->parent->sectorAi;
        /* not initialised in the original. Slot 2 writes a pair (0, 0x20) through its last argument, so there is room for two. */
        int32_t answer[2] = {0, 0};
        /* the original pushes five dwords (the object, x, y, 0, &answer) for a thiscall slot of five arguments: the object is
         * its first, unused argument (a bug of the original: ecx is not set for it, and the slot does not read it) */
        sectorAi->Slot2(static_cast<uint32_t>(reinterpret_cast<uintptr_t>(sectorAi)), static_cast<uint32_t>(x), static_cast<uint32_t>(y), 0,
                        reinterpret_cast<uint32_t *>(answer));
        /* the result of the search is not used */
        Storage(planner)->FindRecordById(planner.configuredValue);
        if (answer[0] != 0)
            request->key = kAnsweredKey;
        reinterpret_cast<EcoNodeRegistry *>(Storage(planner))->SetFieldsOfKindSevenChild(planner.configuredValue, request->key, x, y);
    }

    void *const block = operator new(sizeof(EcoTransportJob));
    EcoTransportJob *const job =
        block != nullptr ? ::new (block) EcoTransportJob(request->key, 0, x, y, packedPoint, 0, 1) : nullptr;
    return Storage(planner)->AddRecord(job);
}

} /* namespace engine::economyai */
