/*
 * EcoStoragePointScoring.cpp - 0x1980E8B0, 0x1980EAC0 and 0x198141B0 of EconomyAI.dll (see the header). The exception
 * frame of 0x1980E8B0 is not reproduced. Original calls left, by address: 0x19809C00, 0x1980B900, 0x19813FF0,
 * 0x19810FF0, 0x198108F0.
 */
#include <stdint.h>
#include "msvc6.h"
#include "engine/economyai/records/EcoAllocatedRecord.hpp"
#include "engine/economyai/records/EcoProductionTable.hpp"
#include "engine/economyai/records/EcoRateRecord.hpp"
#include "engine/economyai/sector/EcoSectorStorage.hpp"
#include "engine/economyai/sector/EcoStoragePointScoring.hpp"
#include "engine/economyai/support/EconomyMemory.hpp"

namespace engine::economyai {

namespace {

/* 0x19809C00 (stdcall: product, kind; ret 8) */
using SearchKeyOfProductFn = int32_t(CC_STDCALL *)(int32_t productId, int32_t kind);
/* 0x1980B900 (thiscall: key2C; ret 4) */
using FindKind5Fn = EcoSectorRecord *(CC_THISCALL *)(EcoSectorStorage *storage, int32_t key2C);
/* 0x19813FF0 (thiscall: index; ret 4) */
using NodeAtPositionFn = EcoRateRecord *(CC_THISCALL *)(const EcoAllocatedRecord *list, int32_t index);
/* 0x19810FF0 (thiscall: flags; ret 4): the scalar deleting destructor of EcoRecord */
using DestructRecordFn = void(CC_THISCALL *)(EcoRecord *record, int32_t flags);
/* 0x198108F0 (thiscall on the vector: position, count, value; ret 0xC): insert of the vector of EcoRecord */
using InsertRecordsFn = void(CC_THISCALL *)(msvc6::Vector<EcoRecord> *vector, EcoRecord *position, uint32_t count,
                                            const EcoRecord *value);

/* a point closer than this to a node adds to the score of the codes 1, 4, 6 and 7 */
constexpr int32_t kNearDistance = 0x14;
/* the score of the code 5 when the manager's slot 57 accepts the point */
constexpr int32_t kAcceptedScore = 0x3E8;

/* the list of target nodes of a kind 5 record: its field at +0x54 */
EcoAllocatedRecord *TargetsOf(const EcoSectorRecord *record)
{
    return reinterpret_cast<EcoAllocatedRecord *>(static_cast<uintptr_t>(record->key54));
}

int32_t Magnitude(int32_t value)
{
    return value < 0 ? static_cast<int32_t>(0u - static_cast<uint32_t>(value)) : value;
}

/* from (x, y) to the middle of the node's cell, in sixteenths: the sum of the parts when their signs differ, else the
 * larger part */
int32_t DistanceToNode(const EcoRateRecord *node, int32_t x, int32_t y)
{
    const int32_t dx = static_cast<int32_t>((static_cast<uint32_t>(node->firstValue) << 4) - static_cast<uint32_t>(x) + 8u);
    const int32_t dy = static_cast<int32_t>((static_cast<uint32_t>(node->secondValue) << 4) - static_cast<uint32_t>(y) + 8u);
    const int32_t absoluteX = Magnitude(dx);
    const int32_t absoluteY = Magnitude(dy);
    if ((dx ^ dy) < 0)
        return static_cast<int32_t>(static_cast<uint32_t>(absoluteX) + static_cast<uint32_t>(absoluteY));
    return absoluteX < absoluteY ? absoluteY : absoluteX;
}

int32_t Product(int32_t left, int32_t right)
{
    return static_cast<int32_t>(static_cast<uint32_t>(left) * static_cast<uint32_t>(right));
}

int32_t Sum(int32_t left, int32_t right)
{
    return static_cast<int32_t>(static_cast<uint32_t>(left) + static_cast<uint32_t>(right));
}

/* codes 1, 4, 6, 7: the sum over the near target nodes, or the manager's slot 44 when that is 0 */
int32_t ScoreNearTargets(EcoSectorStorage &storage, int32_t product, int32_t x, int32_t y)
{
    int32_t total = 0;
    const EcoSectorRecord *const record = reinterpret_cast<FindKind5Fn>(0x1980B900u)(&storage, product);
    if (record != nullptr) {
        for (int32_t index = 0; index < static_cast<int32_t>(TargetsOf(record)->zeroedFieldA); ++index) {
            /* no null test, as in the original */
            const EcoRateRecord *const node = reinterpret_cast<NodeAtPositionFn>(0x19813FF0u)(TargetsOf(record), index);
            const int32_t distance = DistanceToNode(node, x, y);
            if (distance < kNearDistance) {
                const int32_t value = static_cast<int32_t>(static_cast<uint32_t>(node->thirdValue) * 20u
                                                           - static_cast<uint32_t>(distance));
                if (value > 0)
                    total = Sum(total, value);
            }
        }
        if (total != 0)
            return total;
    }
    return static_cast<int32_t>(storage.parent->evaluatorObject->Slot44(
        static_cast<uint32_t>(product), static_cast<uint32_t>(x / 16), static_cast<uint32_t>(y / 16)));
}

/* codes 11, 35, 36, 38: ten times the weight of the LAST node, less its distance when that is above the limit of the
 * code's row */
int32_t ScoreLastTarget(EcoSectorStorage &storage, int32_t code, int32_t product, int32_t x, int32_t y)
{
    const EcoSectorRecord *const record = reinterpret_cast<FindKind5Fn>(0x1980B900u)(&storage, product);
    if (record == nullptr)
        return 0;
    int32_t value = 0;
    for (int32_t index = 0; index < static_cast<int32_t>(TargetsOf(record)->zeroedFieldA); ++index) {
        const EcoRateRecord *const node = reinterpret_cast<NodeAtPositionFn>(0x19813FF0u)(TargetsOf(record), index);
        const int32_t distance = DistanceToNode(node, x, y);
        value = Product(node->thirdValue, 10);
        const int32_t row = EcoProductionTable::RowIndexTable()[code + storage.kind * EcoProductionTable::kProductIdCount];
        if (distance > EcoProductionTable::Record(row).unknown08)
            value = static_cast<int32_t>(static_cast<uint32_t>(value) - static_cast<uint32_t>(distance));
        /* bug of the original kept: it tracks the largest value in a local but returns the value of the last node */
    }
    return value;
}

/* codes 14 to 18: the sum of the manager's slot 59 around the point, at the offsets of slot 75 */
int32_t ScoreSurroundings(EcoSectorStorage &storage, int32_t product, int32_t x, int32_t y)
{
    const int32_t offsetCount = storage.parent->evaluatorObject->Slot74(3);
    int32_t total = 0;
    for (int32_t index = 0; index < offsetCount; ++index) {
        int32_t offsetX = 0; /* the original leaves both uninitialised; slot 75 writes them */
        int32_t offsetY = 0;
        storage.parent->evaluatorObject->Slot75(static_cast<uint32_t>(index), &offsetX, &offsetY);
        total = Sum(total, static_cast<int32_t>(storage.parent->evaluatorObject->Slot59(
                               product, static_cast<uint32_t>(Sum(offsetX, x)), static_cast<uint32_t>(Sum(offsetY, y)))));
    }
    return total;
}

} /* namespace */

/* 0x1980EAC0 (thiscall, four arguments; ret 0x10) */
int32_t EcoStoragePointScoring::ScorePoint(EcoSectorStorage &storage, int32_t code, int32_t packedPoint, int32_t unused,
                                           int32_t scale)
{
    static_cast<void>(unused);
    const int32_t product = reinterpret_cast<SearchKeyOfProductFn>(0x19809C00u)(code, storage.kind);
    if (product == -1)
        return 0;

    int32_t x = packedPoint & 0xFFFF;
    int32_t y = packedPoint >> 16;
    if (scale != 1) {
        const int32_t half = scale / 2;
        x = Sum(Product(x, scale), half);
        /* bug of the original kept: y is computed from the scaled x, not from y */
        y = Sum(Product(x, scale), half);
    }

    switch (code) {
    case 1:
    case 4:
    case 6:
    case 7:
        return ScoreNearTargets(storage, product, x, y);
    case 5:
        return storage.parent->evaluatorObject->Slot57(static_cast<uint32_t>(x), static_cast<uint32_t>(y)) ? kAcceptedScore : 0;
    case 11:
    case 35:
    case 36:
    case 38:
        return ScoreLastTarget(storage, code, product, x, y);
    case 14:
    case 15:
    case 16:
    case 17:
    case 18:
        return ScoreSurroundings(storage, product, x, y);
    default:
        return 0;
    }
}

/* 0x1980E8B0 (thiscall, six arguments; ret 0x18). The original also builds and destroys an unused local vector (it frees a
 * null block at the end). */
int32_t EcoStoragePointScoring::CollectScoredRecords(EcoSectorStorage &storage, int32_t code, const EcoRecord *sources,
                                                     int32_t unused, msvc6::Vector<EcoRecord> *output, int32_t count,
                                                     int32_t unusedLast)
{
    static_cast<void>(unused);
    static_cast<void>(unusedLast);
    int32_t score = 0;

    /* erase(begin, end) of the output: nothing to move down, then the elements are destroyed */
    EcoRecord *const first = output->first;
    EcoRecord *const oldLast = output->last;
    for (EcoRecord *record = first; record != oldLast; ++record)
        reinterpret_cast<DestructRecordFn>(0x19810FF0u)(record, 0);
    output->last = first;

    if (count > 0) {
        const EcoRecord *source = sources;
        int32_t remaining = count;
        do {
            switch (code) {
            case 1:
            case 4:
            case 6:
            case 7:
            case 14:
            case 15:
            case 16:
            case 17:
            case 18: {
                const int32_t packedPoint = static_cast<int32_t>(
                    (static_cast<uint32_t>(source->head[1]) << 16) + static_cast<uint32_t>(source->head[0]));
                score = ScorePoint(storage, code, packedPoint, 0, 0x10);
                break;
            }
            default:
                break;
            }
            /* a code outside the list leaves the score at 0 */
            if (score > 0)
                reinterpret_cast<InsertRecordsFn>(0x198108F0u)(output, output->last, 1, source);
            ++source;
        } while (--remaining != 0);
    }

    const int32_t size = output->first != nullptr ? static_cast<int32_t>(output->last - output->first) : 0;
    EconomyDelete(nullptr);
    return size;
}

/* 0x198141B0 (thiscall, no arguments; ret 0; eax 0) */
int32_t EcoStoragePointScoring::ReleaseEntries(msvc6::Vector<EcoIndexPair> &entries)
{
    EconomyDelete(entries.first);
    entries.first = nullptr;
    entries.last = nullptr;
    entries.end = nullptr;
    return 0;
}

int32_t CC_THISCALL S4R_EcoStoragePointScoring_CollectScoredRecords(EcoSectorStorage *self, int32_t code,
                                                                    const EcoRecord *sources, int32_t unused,
                                                                    msvc6::Vector<EcoRecord> *output, int32_t count,
                                                                    int32_t unusedLast)
{
    const int32_t result =
        EcoStoragePointScoring::CollectScoredRecords(*self, code, sources, unused, output, count, unusedLast);
    S4R_NO_TAIL_JUMP();
    return result;
}

int32_t CC_THISCALL S4R_EcoStoragePointScoring_ScorePoint(EcoSectorStorage *self, int32_t code, int32_t packedPoint,
                                                          int32_t unused, int32_t scale)
{
    const int32_t result = EcoStoragePointScoring::ScorePoint(*self, code, packedPoint, unused, scale);
    S4R_NO_TAIL_JUMP();
    return result;
}

int32_t CC_THISCALL S4R_EcoStoragePointScoring_ReleaseEntries(msvc6::Vector<EcoIndexPair> *self)
{
    const int32_t result = EcoStoragePointScoring::ReleaseEntries(*self);
    S4R_NO_TAIL_JUMP();
    return result;
}

} /* namespace engine::economyai */
