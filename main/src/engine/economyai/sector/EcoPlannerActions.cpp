/*
 * EcoPlannerActions.cpp - 0x198138A0, 0x198140D0 and 0x19813D00 of EconomyAI.dll (see the header). The exception frame of
 * 0x19813D00 is not reproduced. Original calls left, by address: 0x1980A560, 0x1980A440, 0x1980A3A0, 0x1980E350,
 * 0x1980B890, 0x1980F900, 0x19804040, 0x1980B840.
 */
#include <stdint.h>
#include "msvc6.h"
#include "engine/economyai/planning/EcoPlanRequest.hpp"
#include "engine/economyai/records/EcoRecordTable.hpp"
#include "engine/economyai/sector/EcoPlannerActions.hpp"
#include "engine/economyai/sector/EcoSectorPlanner.hpp"
#include "engine/economyai/sector/EcoSectorStorage.hpp"
#include "engine/economyai/support/EconomyMemory.hpp"

namespace engine::economyai {

namespace {

/* 0x1980A560 (thiscall on the node registry: node id; ret 4): the node */
using FindNodeFn = const uint8_t *(CC_THISCALL *)(void *registry, int32_t nodeId);
/* 0x1980A440 (thiscall: node id; ret 4) */
using ReadNodeReferenceFn = int32_t(CC_THISCALL *)(void *registry, int32_t nodeId);
/* 0x1980A3A0 (thiscall: node id, out x, out y; ret 0xC) */
using ReadNodePositionFn = void(CC_THISCALL *)(void *registry, int32_t nodeId, int32_t *x, int32_t *y);
/* 0x1980E350 (thiscall on the storage, seven arguments; ret 0x1C) */
using ScoreCodeAtPointsFn = int32_t(CC_THISCALL *)(void *storage, int32_t code, int32_t mode, int32_t firstPoint,
                                                   int32_t secondPoint, int32_t thirdPoint, uint32_t flagWord, int32_t value);
/* 0x1980B890 (thiscall: record id; ret 4) */
using FindRecordByIdFn = void *(CC_THISCALL *)(void *storage, int32_t id);
/* 0x1980F900 (thiscall, four arguments; ret 0x10) */
using SetKindSevenChildFn = void(CC_THISCALL *)(void *storage, int32_t first, int32_t second, int32_t x, int32_t y);
/* 0x19804040 (thiscall, seven arguments; ret 0x1C; returns this): constructor of the 0x58-byte job */
using JobConstructFn = void *(CC_THISCALL *)(void *self, int32_t first, int32_t second, int32_t x, int32_t y,
                                             int32_t packedPoint, int32_t sixth, int32_t seventh);
/* 0x1980B840 (thiscall: record; ret 4): returns the record's id in eax */
using AddRecordFn = int32_t(CC_THISCALL *)(void *storage, void *record);
/* slot 2 of the object at +0x1C of the storage's parent (stdcall: object, x, y, zero, out) */
using QueryPointFn = int32_t(CC_STDCALL *)(void *object, int32_t x, int32_t y, int32_t zero, int32_t *out);

constexpr uint32_t kJobBytes = 0x58u;
/* offsets into a node of the registry */
constexpr uint32_t kNodePointOffset = 0x20u;
constexpr uint32_t kNodeValueOffset = 0x28u;

/* the request key for which the parent is asked about the point first, and the key it turns into */
constexpr int32_t kQueryKey = 0x2E;
constexpr int32_t kAnsweredKey = 0x2F;

void *Registry(const EcoSectorPlanner &planner)
{
    return reinterpret_cast<void *>(static_cast<uintptr_t>(static_cast<uint32_t>(planner.valueTwo)));
}

EcoSectorStorage *Storage(const EcoSectorPlanner &planner)
{
    return reinterpret_cast<EcoSectorStorage *>(static_cast<uintptr_t>(static_cast<uint32_t>(planner.valueOne)));
}

/* the pair (fourthValue + index, fifthValue + index) of the record table row that starts at the planner's row. The index
 * can reach into the following rows; it is not checked, as in the original. */
void ReadRowPair(const EcoSectorPlanner &planner, int32_t index, int32_t *first, int32_t *second)
{
    const uint32_t offset = static_cast<uint32_t>(planner.rowIndex) * 32u + static_cast<uint32_t>(index) * 4u;
    *first = *reinterpret_cast<const int32_t *>(static_cast<uintptr_t>(0x19819CC4u + offset));
    *second = *reinterpret_cast<const int32_t *>(static_cast<uintptr_t>(0x19819CC8u + offset));
}

/* the flag word of the codes 3 and 5: this with its low byte replaced */
uint32_t FlagWord(const EcoSectorPlanner &planner, bool flag)
{
    return (static_cast<uint32_t>(reinterpret_cast<uintptr_t>(&planner)) & 0xFFFFFF00u) | (flag ? 1u : 0u);
}

} /* namespace */

/* 0x198140D0 (thiscall, four arguments; ret 0x10; returns st0 = fild of the result). No null test on the node. */
double EcoPlannerActions::ScoreNode(EcoSectorPlanner &planner, int32_t code, int32_t nodeId, int32_t otherNodeId,
                                    uint32_t flagWord)
{
    const uint8_t *const node = reinterpret_cast<FindNodeFn>(0x1980A560u)(Registry(planner), nodeId);
    const int32_t value = *reinterpret_cast<const int8_t *>(node + kNodeValueOffset);
    const int32_t thirdPoint = planner.unknownAt44;
    const int32_t otherPoint = reinterpret_cast<ReadNodeReferenceFn>(0x1980A440u)(Registry(planner), otherNodeId);
    const int32_t nodePoint = *reinterpret_cast<const int32_t *>(node + kNodePointOffset);
    return reinterpret_cast<ScoreCodeAtPointsFn>(0x1980E350u)(Storage(planner), code, 1, nodePoint, otherPoint, thirdPoint,
                                                             flagWord, value);
}

/* 0x198138A0 (thiscall, four arguments; ret 0x10). The constants are the doubles at 0x198162C8 (0.0) and 0x198162D0 (1.0). */
double EcoPlannerActions::RateRequest(EcoSectorPlanner &planner, int32_t code, const EcoPlanRequest *request, int32_t unused,
                                      int32_t unusedLast)
{
    static_cast<void>(unused);
    static_cast<void>(unusedLast);
    switch (code) {
    case 1:
        return 0.0;
    case 3: {
        const int32_t nodeId = request->firstValue;
        int32_t first;
        int32_t second;
        ReadRowPair(planner, 0, &first, &second);
        return ScoreNode(planner, first, nodeId, 0, FlagWord(planner, second == 0));
    }
    case 5: {
        const int32_t key = request->key;
        const int32_t nodeId = request->firstValue;
        const int32_t otherNodeId = request->thirdValue;
        int32_t first;
        int32_t second;
        ReadRowPair(planner, key, &first, &second);
        return ScoreNode(planner, first, nodeId, otherNodeId, FlagWord(planner, second == 0));
    }
    case 6:
        return ScoreNode(planner, request->key, request->firstValue, request->thirdValue, 1);
    case 8:
        return ScoreNode(planner, request->key, request->firstValue, request->firstValue, 1);
    case 9:
        return reinterpret_cast<ScoreCodeAtPointsFn>(0x1980E350u)(Storage(planner), request->key, 1, request->firstValue,
                                                                 request->thirdValue, request->thirdValue, 1,
                                                                 request->secondValue);
    case 10:
        return reinterpret_cast<ScoreCodeAtPointsFn>(0x1980E350u)(Storage(planner), request->key, 1, request->firstValue, 0,
                                                                 request->thirdValue, 1, request->secondValue);
    default:
        return 1.0;
    }
}

/* 0x19813D00 (thiscall, two arguments; ret 8) */
int32_t EcoPlannerActions::QueueRequestJob(EcoSectorPlanner &planner, int32_t step, EcoPlanRequest *request)
{
    if (step != 1)
        return static_cast<int32_t>(static_cast<uint32_t>(step) - 1u);

    int32_t x;
    int32_t y;
    int32_t packedPoint;
    if (request->firstValue != 0) {
        x = 0;
        y = 0; /* 0x1980A3A0 writes both (the original passes its two argument slots) */
        reinterpret_cast<ReadNodePositionFn>(0x1980A3A0u)(Registry(planner), request->firstValue, &x, &y);
        packedPoint = reinterpret_cast<ReadNodeReferenceFn>(0x1980A440u)(Registry(planner), request->firstValue);
    } else {
        packedPoint = request->secondValue;
        x = packedPoint & 0xFFFF;
        y = packedPoint >> 16;
    }

    if (request->key == kQueryKey) {
        void *const object = *reinterpret_cast<void **>(Storage(planner)->parent->unknown1C);
        int32_t answer = 0; /* not initialised in the original; the object's slot 2 is expected to write it */
        reinterpret_cast<QueryPointFn>(VFUNC(object, 2))(object, x, y, 0, &answer);
        /* the result of the search is not used */
        reinterpret_cast<FindRecordByIdFn>(0x1980B890u)(Storage(planner), planner.configuredValue);
        if (answer != 0)
            request->key = kAnsweredKey;
        reinterpret_cast<SetKindSevenChildFn>(0x1980F900u)(Storage(planner), planner.configuredValue, request->key, x, y);
    }

    void *const block = EconomyNew(kJobBytes);
    void *job = nullptr;
    if (block != nullptr)
        job = reinterpret_cast<JobConstructFn>(0x19804040u)(block, request->key, 0, x, y, packedPoint, 0, 1);
    return reinterpret_cast<AddRecordFn>(0x1980B840u)(Storage(planner), job);
}

double CC_THISCALL S4R_EcoPlannerActions_RateRequest(EcoSectorPlanner *self, int32_t code, const EcoPlanRequest *request,
                                                     int32_t unused, int32_t unusedLast)
{
    const double result = EcoPlannerActions::RateRequest(*self, code, request, unused, unusedLast);
    S4R_NO_TAIL_JUMP();
    return result;
}

double CC_THISCALL S4R_EcoPlannerActions_ScoreNode(EcoSectorPlanner *self, int32_t code, int32_t nodeId, int32_t otherNodeId,
                                                   uint32_t flagWord)
{
    const double result = EcoPlannerActions::ScoreNode(*self, code, nodeId, otherNodeId, flagWord);
    S4R_NO_TAIL_JUMP();
    return result;
}

int32_t CC_THISCALL S4R_EcoPlannerActions_QueueRequestJob(EcoSectorPlanner *self, int32_t step, EcoPlanRequest *request)
{
    const int32_t result = EcoPlannerActions::QueueRequestJob(*self, step, request);
    S4R_NO_TAIL_JUMP();
    return result;
}

} /* namespace engine::economyai */
