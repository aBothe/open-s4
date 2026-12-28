/*
 * EcoSectorStorage_WindowCells.cpp - EcoSectorStorage::CollectWindowCellsAroundKind6Points (0x1980EFE0, EconomyAI.dll), the
 * window scan around the packed points of the kind 6 record. Name is a guess from the listing. The listing's callees are
 * called as follows: FindRecordByKind, EcoAllocatedRecord::Construct and EcoRateRecord::Construct are rebuilt members and
 * are called directly; the evaluator's slots are virtual calls through VFUNC (stdcall, the object first); 0x19813EF0,
 * 0x19813FF0, 0x19810110, 0x19805180, 0x19808F00 and 0x19808F30 are open and called by address; EconomyNew and
 * EconomyDelete are the DLL's operator new and delete. The vector's push_back is inlined here (the listing has no call to
 * an insert helper for it).
 */
#include "msvc6.h"
#include "engine/economyai/support/EconomyMemory.hpp"
#include "engine/economyai/records/EcoAllocatedRecord.hpp"
#include "engine/economyai/sector/EcoPackedCellVector.hpp"
#include "engine/economyai/records/EcoRateRecord.hpp"
#include "engine/economyai/sector/EcoSectorParent.hpp"
#include "engine/economyai/sector/EcoSectorRecord.hpp"
#include "engine/economyai/sector/EcoSectorStorage.hpp"

namespace engine::economyai {

namespace {

constexpr int32_t kKindSix = 6;

/* The window around a packed point: the cells x - 2 .. x + 1 and y - 2 .. y + 1 (the listing's compares with x - 2 and x + 2). */
constexpr int32_t kWindowHalfSize = 2;

/* The allocation size of both the rate list (EcoAllocatedRecord, 0x14 bytes) and a rate record (EcoRateRecord): 0x18 bytes. */
constexpr uint32_t kRateBlockSize = 0x18u;

/* The value EcoAllocatedRecord::Construct stores for the rate list (meaning not known; the listing passes 5). */
constexpr uint32_t kRateListStoredValue = 5u;

/* 0x19813EF0 (thiscall on the rate list, one argument: the rate record or 0; ret 4): appends the record to the list. */
using AppendRateRecordFn = void(CC_THISCALL *)(void *rateList, EcoRateRecord *rateRecord);

/* 0x19813FF0 (thiscall on the rate list, one argument: the index; ret 4; returns the entry at the index, walking the list from
 * its head). */
using RateRecordAtFn = EcoRateRecord *(CC_THISCALL *)(void *rateList, int32_t index);

/* 0x19810110 (thiscall on a vector of dwords, no arguments; ret 0; returns (end - begin) / 4, reading only). */
using VectorDwordSizeFn = int32_t(CC_THISCALL *)(void *vector);

/* 0x19805180 (thiscall on a vector, two arguments: first, last; ret 8). Its body is empty for dword elements. */
using VectorEraseRangeFn = void(CC_THISCALL *)(void *vector, int32_t *first, int32_t *last);

/* 0x19808F00 (stdcall, three arguments: first, last, out; ret 0xC): copies the dwords of [first, last) to out and returns the
 * position after the last copied dword. */
using CopyDwordRangeFn = int32_t *(CC_STDCALL *)(int32_t *first, int32_t *last, int32_t *out);

/* 0x19808F30 (stdcall, three arguments: out, count, source; ret 0xC): writes count copies of the dword at source to out. */
using FillDwordsFn = void(CC_STDCALL *)(int32_t *out, int32_t count, const int32_t *source);

/* Slot 49 of the evaluator (VFUNC index 49 = offset 0xC4), stdcall with the object first: the cell is excluded when the
 * result is not 0. The two offsets are cell * 16 + 8 (the listing passes them so). */
using EvaluatorExcludesCellFn = uint8_t(CC_STDCALL *)(void *evaluator, int32_t xOffset, int32_t yOffset);

/* Slot 59 of the evaluator (VFUNC index 59 = offset 0xEC), stdcall with four arguments: object, code, x, y; returns eax. */
using EvaluatorCodeValueFn = int32_t(CC_STDCALL *)(void *evaluator, int32_t code, int32_t x, int32_t y);

/* Slot 57 of the evaluator (VFUNC index 57 = offset 0xE4), stdcall: object, x, y; the result is read in al. */
using EvaluatorCellByteFn = uint8_t(CC_STDCALL *)(void *evaluator, int32_t x, int32_t y);

/* The inlined push_back of the listing (0x1980F204..0x1980F35A). With free room the cell is written at end and end moves on.
 * Otherwise the vector is rebuilt: its size is S (0x19810110), the new capacity is S + max(S, 1) dwords, the old elements
 * are copied to the new block with the cell after them (0x19808F00, 0x19808F30), the old block is erased (0x19805180) and
 * freed, and begin, end and capacity end point into the new block. */
void AppendCellValue(EcoPackedCellVector *cells, int32_t cell)
{
    if (cells->capacityEnd - cells->end >= 1) {
        *cells->end = cell;
        ++cells->end;
        return;
    }

    const int32_t oldSize = reinterpret_cast<VectorDwordSizeFn>(0x19810110u)(cells);
    /* the listing calls 0x19810110 again for the growth; it reads only, so the same value is used */
    const int32_t growth = oldSize > 1 ? oldSize : 1;
    const int32_t newSize = oldSize + growth;

    int32_t *oldFirst = cells->begin;
    int32_t *oldLast = cells->end;
    int32_t *newFirst = static_cast<int32_t *>(EconomyNew(static_cast<uint32_t>(newSize < 0 ? 0 : newSize) * 4u));

    int32_t *copiedEnd = reinterpret_cast<CopyDwordRangeFn>(0x19808F00u)(oldFirst, oldLast, newFirst);
    reinterpret_cast<FillDwordsFn>(0x19808F30u)(copiedEnd, 1, &cell);
    /* the listing then copies the empty tail [oldLast, end) to copiedEnd + 1: the end has not moved, so nothing is copied */
    reinterpret_cast<VectorEraseRangeFn>(0x19805180u)(cells, oldFirst, oldLast);
    EconomyDelete(oldFirst);

    cells->capacityEnd = newFirst + newSize;
    /* the size is read before begin changes: it is the old size, so the new end is one dword past the copied elements */
    cells->end = newFirst + oldSize + 1;
    cells->begin = newFirst;
}

} /* namespace */

/* 0x1980EFE0 (thiscall, three arguments: two not read, then the out vector (cells); ret 0xC; returns the count of cells).
 *   Order of the listing: record = FindRecordByKind(6); rateList = EcoAllocatedRecord::Construct(5) on a block of 0x18 bytes
 *   (or null when the block is null). Then for each packed point of the kind 6 record (the point array is read through its
 *   begin and end; the loop ends at the first point index that is not below the count): x is the low 16 bits and y the high
 *   16 bits. The sum starts at 0 for each point, as the listing's xor esi, esi is outside the cell loops, and it keeps its
 *   value over the cells of the point: the rate of a cell is the sum of all cells before it in that point's window.
 *   Cells x - 2 .. x + 1 (outer) and y - 2 .. y + 1 (inner) that slot 49 does not exclude add slot 59 with the codes 0x10,
 *   0x30, 0x20, 0x60 and 0x50, and 20 times slot 57 (a byte); each then gets a rate record (x, y, sum) from EconomyNew,
 *   which is appended to rateList even when the allocation failed (then the null is appended).
 *   Then every rate record of rateList, in order, adds its cell (y << 16) + x to cells (AppendCellValue). The rate list is
 *   freed with its deleting destructor (slot 0, flag 1). The result is the count of cells: 0 when begin is null.
 * The original's exception frame (handler 0x198157F6) is not reproduced: its unwind would free the rate list if a call threw.
 * The record is read before its null test, and the rate list is used without a null test, as in the listing: a null record
 * or list faults in the original too. The rates are not read by this function; the evaluator calls are kept for their order. */
int32_t EcoSectorStorage::CollectWindowCellsAroundKind6Points(int32_t unusedFirst, int32_t unusedSecond, EcoPackedCellVector *cells)
{
    (void)unusedFirst;
    (void)unusedSecond;

    EcoSectorRecord *kindSixRecord = FindRecordByKind(kKindSix);
    EcoAllocatedRecord *rateList = nullptr;
    void *rateListBlock = EconomyNew(kRateBlockSize);
    if (rateListBlock != nullptr)
        rateList = reinterpret_cast<EcoAllocatedRecord *>(rateListBlock)->Construct(kRateListStoredValue);

    for (uint32_t pointIndex = 0;; ++pointIndex) {
        const uint32_t *pointsBegin = kindSixRecord->pointsBegin;
        if (pointsBegin == nullptr)
            break;
        const uint32_t pointCount = static_cast<uint32_t>(kindSixRecord->pointsEnd - pointsBegin);
        if (pointIndex >= pointCount)
            break;

        const uint32_t packedPoint = pointsBegin[pointIndex];
        const int32_t pointX = static_cast<int32_t>(packedPoint & 0xFFFFu);
        const int32_t pointY = static_cast<int32_t>(packedPoint) >> 16;

        uint32_t rateSum = 0;
        for (int32_t cellX = pointX - kWindowHalfSize; cellX < pointX + kWindowHalfSize; ++cellX) {
            for (int32_t cellY = pointY - kWindowHalfSize; cellY < pointY + kWindowHalfSize; ++cellY) {
                void *evaluator = parent->evaluatorObject;
                const uint8_t excluded = reinterpret_cast<EvaluatorExcludesCellFn>(
                    reinterpret_cast<uintptr_t>(VFUNC(evaluator, 49)))(evaluator, cellX * 16 + 8, cellY * 16 + 8);
                if (excluded != 0)
                    continue;

                evaluator = parent->evaluatorObject;
                rateSum += static_cast<uint32_t>(reinterpret_cast<EvaluatorCodeValueFn>(
                    reinterpret_cast<uintptr_t>(VFUNC(evaluator, 59)))(evaluator, 0x10, cellX, cellY));
                evaluator = parent->evaluatorObject;
                rateSum += static_cast<uint32_t>(reinterpret_cast<EvaluatorCodeValueFn>(
                    reinterpret_cast<uintptr_t>(VFUNC(evaluator, 59)))(evaluator, 0x30, cellX, cellY));
                evaluator = parent->evaluatorObject;
                rateSum += static_cast<uint32_t>(reinterpret_cast<EvaluatorCodeValueFn>(
                    reinterpret_cast<uintptr_t>(VFUNC(evaluator, 59)))(evaluator, 0x20, cellX, cellY));
                evaluator = parent->evaluatorObject;
                const uint32_t cellByte = reinterpret_cast<EvaluatorCellByteFn>(
                    reinterpret_cast<uintptr_t>(VFUNC(evaluator, 57)))(evaluator, cellX, cellY);
                rateSum += 20u * (cellByte & 0xFFu);
                evaluator = parent->evaluatorObject;
                rateSum += static_cast<uint32_t>(reinterpret_cast<EvaluatorCodeValueFn>(
                    reinterpret_cast<uintptr_t>(VFUNC(evaluator, 59)))(evaluator, 0x60, cellX, cellY));
                evaluator = parent->evaluatorObject;
                rateSum += static_cast<uint32_t>(reinterpret_cast<EvaluatorCodeValueFn>(
                    reinterpret_cast<uintptr_t>(VFUNC(evaluator, 59)))(evaluator, 0x50, cellX, cellY));

                EcoRateRecord *rateRecord = nullptr;
                void *rateRecordBlock = EconomyNew(kRateBlockSize);
                if (rateRecordBlock != nullptr)
                    rateRecord = reinterpret_cast<EcoRateRecord *>(rateRecordBlock)
                                     ->Construct(cellX, cellY, static_cast<int32_t>(rateSum));
                reinterpret_cast<AppendRateRecordFn>(0x19813EF0u)(rateList, rateRecord);
            }
        }
    }

    /* the entries of the rate list: the count is read in each pass, as the listing does */
    for (int32_t entryIndex = 0; entryIndex < static_cast<int32_t>(rateList->zeroedFieldA); ++entryIndex) {
        const EcoRateRecord *entry = reinterpret_cast<RateRecordAtFn>(0x19813FF0u)(rateList, entryIndex);
        const uint32_t cellValue = (static_cast<uint32_t>(entry->secondValue) << 16) + static_cast<uint32_t>(entry->firstValue);
        AppendCellValue(cells, static_cast<int32_t>(cellValue));
    }

    if (rateList != nullptr)
        reinterpret_cast<EcoAllocatedRecord *(CC_THISCALL *)(void *, uint32_t)>(
            reinterpret_cast<uintptr_t>(VFUNC(rateList, 0)))(rateList, 1u);

    if (cells->begin == nullptr)
        return 0;
    return static_cast<int32_t>(cells->end - cells->begin);
}

int32_t CC_THISCALL S4R_EcoSectorStorage_CollectWindowCellsAroundKind6Points(EcoSectorStorage *self, int32_t unusedFirst,
                                                                             int32_t unusedSecond, EcoPackedCellVector *cells)
{
    const int32_t result = self->CollectWindowCellsAroundKind6Points(unusedFirst, unusedSecond, cells);
    S4R_NO_TAIL_JUMP();
    return result;
}

} /* namespace engine::economyai */
