/*
 * EcoSectorStorage_KeyScans.cpp - the key rewrite, the key counts and the nearest point scans of EcoSectorStorage (EconomyAI.dll,
 * 0x1980CF30, 0x1980DBC0, 0x1980DC50, 0x1980DC90, 0x1980DCF0, 0x1980DFE0). Each body follows the listing branch by branch. The
 * record list is read through EcoNodeList::FindByIndex (rebuilt, called directly) or its head/next links; the evaluator is the
 * object of parent->evaluatorObject, called through its vtable slots. Calls to 0x1980DB90 (a count of kind 2 records by key54,
 * not ported here) go to its original address.
 */
#include "msvc6.h"
#include "engine/economyai/support/EconomyMemory.hpp"
#include "engine/economyai/sector/EcoSectorParent.hpp"
#include "engine/economyai/sector/EcoSectorRecord.hpp"
#include "engine/economyai/sector/EcoSectorStorage.hpp"
#include "engine/economyai/nodes/EcoNodeList.hpp"

namespace engine::economyai {

namespace {

/* the record kinds the scans compare (the numbers are the record's kind) */
constexpr int32_t kKindTwo = 2;
constexpr int32_t kKindSix = 6;
constexpr int32_t kKindNine = 9;

/* 0x1980DB90 (thiscall, one argument: key54; ret 4; returns the count of kind 2 records with that key54, not excluded): the
 * count that EcoSectorStorage::StatusCode compares. Open, not ported here: called by its address. */
using CountKind2ByKey54Fn = int32_t(CC_THISCALL *)(void *self, int32_t key54);

/* Slot 17 of the evaluator's vtable (VFUNC index 17 = the original offset +0x44), stdcall with the evaluator as its first
 * argument and the record's key30 as the second; the result is eax (signed compares). */
using EvaluatorSlotSeventeenFn = int32_t(CC_STDCALL *)(void *evaluator, int32_t key30);

/* Slot 39 of the evaluator's vtable (VFUNC index 39 = the original offset +0x9C), stdcall with the evaluator as its first argument
 * and the code as the second; the result is eax. */
using EvaluatorSlotThirtyNineFn = int32_t(CC_STDCALL *)(void *evaluator, int32_t code);

/* Slot 40 of the evaluator's vtable (VFUNC index 40 = the original offset +0xA0), stdcall with the evaluator, the kind and the out
 * block; the callee writes the block's begin and end. */
using EvaluatorSlotFortyFn = void(CC_STDCALL *)(void *evaluator, int32_t kind, EcoSectorStorage::EvaluatorPointList *pointList);

} /* namespace */

/* 0x1980CF30 (thiscall, three arguments: the key2C to find, the new key2C, the new key30; ret 0xC): each kind 2 record that is not
 * excluded and whose key2C is the first argument takes the second and third arguments as key2C and key30. */
void EcoSectorStorage::ReplaceKind2Keys(int32_t key2C, int32_t newKey2C, int32_t newKey30)
{
    for (int32_t index = 0; index < records->count; ++index) {
        EcoSectorRecord *record = reinterpret_cast<EcoSectorRecord *>(records->FindByIndex(index));
        if (record->subKind == EcoSectorRecord::kExcludedSubKind || record->kind != kKindTwo)
            continue;
        if (record->key2C == key2C) {
            record->key2C = newKey2C;
            record->key30 = newKey30;
        }
    }
}

/* 0x1980DC50 (thiscall, one argument: key54; ret 4; returns the count): the kind 2 records that are not excluded, whose key54 is the
 * argument and whose key30 is 3. */
int32_t EcoSectorStorage::CountKind2ByKey54WhenKey30IsThree(int32_t key54)
{
    int32_t count = 0;
    EcoSectorRecord *record = reinterpret_cast<EcoSectorRecord *>(records->head);
    while (record != nullptr) {
        if (record->subKind != EcoSectorRecord::kExcludedSubKind && record->kind == kKindTwo && record->key54 == key54 &&
            record->key30 == 3)
            ++count;
        record = reinterpret_cast<EcoSectorRecord *>(record->listNode.next);
    }
    return count;
}

/* 0x1980DC90 (thiscall, three arguments: key30, then the out pointers x and y; ret 0xC): the first kind 9 record that is not excluded
 * and whose key30 is the argument gives its packedPoint44 to the outs: x the low 16 bits (zero extended), y the high 16 bits
 * (arithmetic shift). No record: the outs are not written. */
void EcoSectorStorage::FindKind9PointByKey30(int32_t key30, int32_t *x, int32_t *y)
{
    for (int32_t index = 0; index < records->count; ++index) {
        EcoSectorRecord *record = reinterpret_cast<EcoSectorRecord *>(records->FindByIndex(index));
        if (record->subKind == EcoSectorRecord::kExcludedSubKind || record->kind != kKindNine)
            continue;
        if (record->key30 == key30) {
            *x = static_cast<int32_t>(record->packedPoint44 & 0xFFFFu);
            *y = static_cast<int32_t>(record->packedPoint44) >> 16;
            return;
        }
    }
}

/* 0x1980DBC0 (thiscall, three arguments: key2C, threshold, addKind2Count; ret 0xC; returns the count): the count starts at
 * CountKind2ByKey54WhenKey30IsThree(key2C) when addKind2Count is not 0. Then each kind 9 record that is not excluded, has key2C = the
 * first argument, value38 > 1 and key34 != 1 adds 1 when threshold is not 0 and the evaluator's slot 17 for its key30 is above
 * threshold (signed). */
int32_t EcoSectorStorage::CountKind9AboveEvaluatorValue(int32_t key2C, int32_t threshold, int32_t addKind2Count)
{
    int32_t count = 0;
    if (addKind2Count != 0)
        count = CountKind2ByKey54WhenKey30IsThree(key2C);

    for (int32_t index = 0; index < records->count; ++index) {
        EcoSectorRecord *record = reinterpret_cast<EcoSectorRecord *>(records->FindByIndex(index));
        if (record->subKind == EcoSectorRecord::kExcludedSubKind || record->kind != kKindNine || record->key2C != key2C)
            continue;
        if (record->value38 <= 1 || record->key34 == 1 || threshold == 0)
            continue;
        void *evaluator = parent->evaluatorObject;
        const int32_t evaluatorValue = reinterpret_cast<EvaluatorSlotSeventeenFn>(
            reinterpret_cast<uintptr_t>(VFUNC(evaluator, 17)))(evaluator, record->key30);
        if (evaluatorValue > threshold)
            ++count;
    }
    return count;
}

/* 0x1980DCF0 (thiscall, two arguments: x, then y; ret 8; returns the packed point): the point of the kind 6 record's array nearest to
 * (x, y), as the Manhattan sum when dx and dy have different signs, else the larger of |dx| and |dy|. The first point with the least
 * distance wins (the start is 100, the distance must be below it; a point at distance 0 can win). The result is (y << 16) + x of
 * that point, 0 when no point was taken. The kind 6 record is read without a null check, as the original does. */
int32_t EcoSectorStorage::NearestKind6Point(int32_t x, int32_t y)
{
    EcoSectorRecord *kindSixRecord = FindRecordByKind(kKindSix);
    int32_t bestDistance = 100;
    int32_t bestX = 0;
    int32_t bestY = 0;

    const uint32_t *points = kindSixRecord->pointsBegin;
    if (points != nullptr) {
        const int32_t pointCount = static_cast<int32_t>(kindSixRecord->pointsEnd - kindSixRecord->pointsBegin);
        for (int32_t index = 0; static_cast<uint32_t>(index) < static_cast<uint32_t>(pointCount); ++index) {
            const uint32_t packedPoint = points[index];
            const int32_t pointX = static_cast<int32_t>(packedPoint & 0xFFFFu);
            const int32_t pointY = static_cast<int32_t>(packedPoint) >> 16;
            const int32_t deltaX = pointX - x;
            const int32_t deltaY = pointY - y;

            const int32_t absoluteDeltaX = (deltaX ^ (deltaX >> 31)) - (deltaX >> 31);
            const int32_t absoluteDeltaY = (deltaY ^ (deltaY >> 31)) - (deltaY >> 31);
            int32_t distance = 0;
            if ((deltaX ^ deltaY) < 0)
                distance = absoluteDeltaX + absoluteDeltaY;
            else
                distance = absoluteDeltaX < absoluteDeltaY ? absoluteDeltaY : absoluteDeltaX;

            if (distance < bestDistance) {
                bestDistance = distance;
                bestX = pointX;
                bestY = pointY;
            }
        }
    }
    return static_cast<int32_t>(static_cast<uint32_t>(bestY) << 16) + bestX;
}

/* 0x1980DFE0 (thiscall, no arguments; ret 0; returns 0x29 or 0x2A): the evaluator's slot 39 for 0x29 above 2 gives 0x2A; else 0x29 when
 * the kind 2 records with key54 = 3 are fewer than 2; else 0x2A when those with key54 = 4 are at least 2. The meaning of the two codes
 * is not known. */
int32_t EcoSectorStorage::StatusCode()
{
    constexpr int32_t kStatusCodeA = 0x29;
    constexpr int32_t kStatusCodeB = 0x2A;
    void *evaluator = parent->evaluatorObject;
    const int32_t evaluatorValue = reinterpret_cast<EvaluatorSlotThirtyNineFn>(
        reinterpret_cast<uintptr_t>(VFUNC(evaluator, 39)))(evaluator, kStatusCodeA);
    if (evaluatorValue > 2)
        return kStatusCodeB;

    const int32_t countKeyThree = reinterpret_cast<CountKind2ByKey54Fn>(0x1980DB90u)(this, 3);
    if (countKeyThree < 2)
        return kStatusCodeA;

    const int32_t countKeyFour = reinterpret_cast<CountKind2ByKey54Fn>(0x1980DB90u)(this, 4);
    return countKeyFour >= 2 ? kStatusCodeB : kStatusCodeA;
}

/* 0x1980D9B0 (thiscall, two arguments: kind, then the out pairs; ret 8; returns the count): see EcoSectorStorage.hpp. The loop
 * over the evaluator's points comes first, then the loop over the records; the cursor of the records starts after the points'
 * terminator. */
int32_t EcoSectorStorage::CollectKeyedPairs(int32_t kind, int32_t *pairs)
{
    EvaluatorPointList pointList{};
    pointList.kindByte = static_cast<uint8_t>(kind);
    void *evaluator = parent->evaluatorObject;
    reinterpret_cast<EvaluatorSlotFortyFn>(reinterpret_cast<uintptr_t>(VFUNC(evaluator, 40)))(evaluator, kind, &pointList);

    pairs[0] = 0;
    int32_t count = 0;
    if (pointList.begin != nullptr) {
        const int32_t pointCount = static_cast<int32_t>(pointList.end - pointList.begin);
        for (int32_t index = 0; static_cast<uint32_t>(index) < static_cast<uint32_t>(pointCount); ++index) {
            pairs[2 * index] = static_cast<int32_t>(pointList.begin[index]);
            pairs[2 * index + 1] = 3;
            pairs[2 * index + 2] = 0;
        }
        count = pointCount;
    }

    int32_t *cursor = pairs + 2 * count + 2;
    for (int32_t index = 0; index < records->count; ++index) {
        EcoSectorRecord *record = reinterpret_cast<EcoSectorRecord *>(records->FindByIndex(index));
        if (record->subKind == EcoSectorRecord::kExcludedSubKind || record->kind != kKindNine || record->value38 != 1 ||
            record->key2C != kind)
            continue;
        cursor[-2] = record->key30;
        cursor[-1] = 1;
        cursor[0] = 0;
        cursor += 2;
        ++count;
    }

    EconomyDelete(pointList.begin);
    return count;
}

/* hook thunks: the calling convention and the stack cleanup of each original; S4R_NO_TAIL_JUMP keeps the ret visible */
int32_t CC_THISCALL S4R_EcoSectorStorage_CollectKeyedPairs(EcoSectorStorage *self, int32_t kind, int32_t *pairs)
{
    const int32_t result = self->CollectKeyedPairs(kind, pairs);
    S4R_NO_TAIL_JUMP();
    return result;
}

void CC_THISCALL S4R_EcoSectorStorage_ReplaceKind2Keys(EcoSectorStorage *self, int32_t key2C, int32_t newKey2C, int32_t newKey30)
{
    self->ReplaceKind2Keys(key2C, newKey2C, newKey30);
    S4R_NO_TAIL_JUMP();
}

int32_t CC_THISCALL S4R_EcoSectorStorage_CountKind2ByKey54WhenKey30IsThree(EcoSectorStorage *self, int32_t key54)
{
    const int32_t result = self->CountKind2ByKey54WhenKey30IsThree(key54);
    S4R_NO_TAIL_JUMP();
    return result;
}

void CC_THISCALL S4R_EcoSectorStorage_FindKind9PointByKey30(EcoSectorStorage *self, int32_t key30, int32_t *x, int32_t *y)
{
    self->FindKind9PointByKey30(key30, x, y);
    S4R_NO_TAIL_JUMP();
}

int32_t CC_THISCALL S4R_EcoSectorStorage_CountKind9AboveEvaluatorValue(EcoSectorStorage *self, int32_t key2C, int32_t threshold,
                                                                       int32_t addKind2Count)
{
    const int32_t result = self->CountKind9AboveEvaluatorValue(key2C, threshold, addKind2Count);
    S4R_NO_TAIL_JUMP();
    return result;
}

int32_t CC_THISCALL S4R_EcoSectorStorage_NearestKind6Point(EcoSectorStorage *self, int32_t x, int32_t y)
{
    const int32_t result = self->NearestKind6Point(x, y);
    S4R_NO_TAIL_JUMP();
    return result;
}

int32_t CC_THISCALL S4R_EcoSectorStorage_StatusCode(EcoSectorStorage *self)
{
    const int32_t result = self->StatusCode();
    S4R_NO_TAIL_JUMP();
    return result;
}

} /* namespace engine::economyai */
