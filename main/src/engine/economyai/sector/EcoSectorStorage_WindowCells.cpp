/*
 * EcoSectorStorage_WindowCells.cpp - EcoSectorStorage::CollectWindowCellsAroundKind6Points (0x1980EFE0, EconomyAI.dll), the
 * window scan around the packed points of the kind 6 record. Name is a guess from the listing. The listing's callees are
 * called as follows: FindRecordByKind, the constructors of EcoAllocatedRecord and EcoRateRecord and their methods are
 * rebuilt and called directly; the evaluator's slots are the IAIEcoManager's virtuals. The listing inlines the vector's push_back.
 */
#include "msvc6.h"
#include "msvc6_vector.h"
#include "engine/economyai/records/EcoAllocatedRecord.hpp"
#include "engine/economyai/records/EcoRateRecord.hpp"
#include "engine/economyai/sector/EcoSectorParent.hpp"
#include "engine/economyai/sector/EcoSectorRecord.hpp"
#include "engine/economyai/sector/EcoSectorStorage.hpp"
#include "engine/economyai/support/EcoPackedKeyList.hpp"

namespace engine::economyai {

namespace {

constexpr int32_t kKindSix = 6;

/* The window around a packed point: the cells x - 2 .. x + 1 and y - 2 .. y + 1 (the listing's compares with x - 2 and x + 2). */
constexpr int32_t kWindowHalfSize = 2;

/* The value the constructor of EcoAllocatedRecord stores for the rate list (meaning not known; the listing passes 5). */
constexpr uint32_t kRateListStoredValue = 5u;

} /* namespace */

/* 0x1980EFE0 (thiscall, three arguments: two not read, then the out vector (cells); ret 0xC; returns the count of cells).
 *   Order of the listing: record = FindRecordByKind(6); rateList = EcoAllocatedRecord::Construct(5) on a block of 0x18 bytes
 *   (or null when the block is null). Then for each packed point of the kind 6 record (the point array is read through its
 *   begin and end; the loop ends at the first point index that is not below the count): x is the low 16 bits and y the high
 *   16 bits. The sum starts at 0 for each point, as the listing's xor esi, esi is outside the cell loops, and it keeps its
 *   value over the cells of the point: the rate of a cell is the sum of all cells before it in that point's window.
 *   Cells x - 2 .. x + 1 (outer) and y - 2 .. y + 1 (inner) that slot 49 does not exclude add slot 59 with the codes 0x10,
 *   0x30, 0x20, 0x60 and 0x50, and 20 times slot 57 (a byte); each then gets a rate record (x, y, sum) from operator new,
 *   which is appended to rateList even when the allocation failed (then the null is appended).
 *   Then every rate record of rateList, in order, adds its cell (y << 16) + x to cells (PushBack). The rate list is
 *   freed with its deleting destructor (slot 0, flag 1). The result is the count of cells: 0 when begin is null.
 * The original's exception frame (handler 0x198157F6) is not reproduced: its unwind would free the rate list if a call threw.
 * The record is read before its null test, and the rate list is used without a null test, as in the listing: a null record
 * or list faults in the original too. The rates are not read by this function; the evaluator calls are kept for their order. */
int32_t EcoSectorStorage::CollectWindowCellsAroundKind6Points(int32_t unusedFirst, int32_t unusedSecond, msvc6::Vector<int32_t> *cells)
{
    (void)unusedFirst;
    (void)unusedSecond;

    EcoSectorRecord *kindSixRecord = FindRecordByKind(kKindSix);
    EcoAllocatedRecord *rateList = nullptr;
    void *const rateListBlock = operator new(EcoAllocatedRecord::kAllocationSize);
    if (rateListBlock != nullptr)
        rateList = ::new (rateListBlock) EcoAllocatedRecord(kRateListStoredValue);

    for (uint32_t pointIndex = 0;; ++pointIndex) {
        const EcoPackedKeyList *const keyList = static_cast<const EcoPackedKeyList *>(kindSixRecord);
        const uint32_t *const pointsBegin = reinterpret_cast<const uint32_t *>(keyList->begin);
        if (pointsBegin == nullptr)
            break;
        const uint32_t pointCount = static_cast<uint32_t>(keyList->end - keyList->begin);
        if (pointIndex >= pointCount)
            break;

        const uint32_t packedPoint = pointsBegin[pointIndex];
        const int32_t pointX = static_cast<int32_t>(packedPoint & 0xFFFFu);
        const int32_t pointY = static_cast<int32_t>(packedPoint) >> 16;

        uint32_t rateSum = 0;
        for (int32_t cellX = pointX - kWindowHalfSize; cellX < pointX + kWindowHalfSize; ++cellX) {
            for (int32_t cellY = pointY - kWindowHalfSize; cellY < pointY + kWindowHalfSize; ++cellY) {
                if (parent->evaluatorObject->Slot49(cellX * 16 + 8, cellY * 16 + 8))
                    continue;

                rateSum += parent->evaluatorObject->Slot59(0x10, cellX, cellY);
                rateSum += parent->evaluatorObject->Slot59(0x30, cellX, cellY);
                rateSum += parent->evaluatorObject->Slot59(0x20, cellX, cellY);
                rateSum += 20u * static_cast<uint32_t>(parent->evaluatorObject->Slot57(cellX, cellY));
                rateSum += parent->evaluatorObject->Slot59(0x60, cellX, cellY);
                rateSum += parent->evaluatorObject->Slot59(0x50, cellX, cellY);

                EcoRateRecord *rateRecord = nullptr;
                void *const rateRecordBlock = operator new(sizeof(EcoRateRecord));
                if (rateRecordBlock != nullptr)
                    rateRecord = ::new (rateRecordBlock) EcoRateRecord(cellX, cellY, static_cast<int32_t>(rateSum));
                rateList->InsertByScore(rateRecord);
            }
        }
    }

    /* the entries of the rate list: the count is read in each pass, as the listing does */
    for (int32_t entryIndex = 0; entryIndex < static_cast<int32_t>(rateList->zeroedFieldA); ++entryIndex) {
        const EcoRateRecord *entry = static_cast<const EcoRateRecord *>(rateList->NodeAtPosition(entryIndex));
        const uint32_t cellValue = (static_cast<uint32_t>(entry->secondValue) << 16) + static_cast<uint32_t>(entry->firstValue);
        cells->PushBack(static_cast<int32_t>(cellValue)); /* 0x1980F204..0x1980F35A, inlined */
    }

    if (rateList != nullptr)
        delete rateList;

    if (cells->first == nullptr)
        return 0;
    return static_cast<int32_t>(cells->last - cells->first);
}

} /* namespace engine::economyai */
