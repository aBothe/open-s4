/*
 * EcoStorageScoring.cpp - 0x1980B370, 0x1980DDC0, 0x1980D700 and 0x1980D880 of EconomyAI.dll. Their exception frames (cleanup
 * of local vectors and of new blocks) are not reproduced.
 */
#include <stdint.h>
#include "msvc6.h"
#include "msvc6_vector.h"
#include "util/Ftol.hpp"
#include "engine/economyai/planning/EcoModeTask.hpp"
#include "engine/economyai/records/EcoKindEightRecord.hpp"
#include "engine/economyai/records/EcoProductionTable.hpp"
#include "engine/economyai/records/EcoTransportJob.hpp"
#include "engine/economyai/sector/EcoCellEntryVector.hpp"
#include "engine/economyai/sector/EcoKindSlot.hpp"
#include "engine/economyai/sector/EcoSectorRecord.hpp"
#include "engine/economyai/sector/EcoSectorStorage.hpp"
#include "engine/economyai/sector/EcoStorageScoring.hpp"
#include "engine/economyai/support/EconomyMemory.hpp"

namespace engine::economyai {

namespace {

/* 0x19816280: the float 1.0, the share of a slot whose parents have no weight */
const float kFullShare = 1.0f;

/* the row of the production table that the index table names for (kind, productId); the kind is not range checked */
const EcoProductionRecord &RowOfProduct(int32_t kind, int32_t productId)
{
    return EcoProductionTable::Record(
        EcoProductionTable::RowIndexTable()[kind * EcoProductionTable::kProductIdCount + productId]);
}

/* The x87 chain of 0x1980D700:
 *   fld [1.0]; if parentSum > 0 (signed): fstp st0; fild parentWeight; fidiv parentSum
 *   fild weight; fmul st(1); call _ftol; fstp st0 */
int32_t ShareOfWeight(int32_t weight, int32_t parentWeight, int32_t parentSum)
{
    int32_t result;
    __asm__ volatile("flds  %[one]\n\t"
                     "cmpl  $0, %[sum]\n\t"
                     "jle   1f\n\t"
                     "fstp  %%st(0)\n\t"
                     "fildl %[parent]\n\t"
                     "fidivl %[sum]\n\t"
                     "1:\n\t"
                     "fildl %[weight]\n\t"
                     "fmul  %%st(1), %%st\n\t"
                     "calll *%[ftol]\n\t"
                     "fstp  %%st(0)\n\t"
                     "movl  %%eax, %[result]\n\t"
                     : [result] "=m"(result)
                     : [one] "m"(kFullShare), [sum] "m"(parentSum), [parent] "m"(parentWeight), [weight] "m"(weight),
                       [ftol] "m"(kFtol)
                     : "eax", "ecx", "edx", "st", "st(1)", "st(2)", "cc", "memory");
    return result;
}

} /* namespace */

/* 0x1980B370 (thiscall; ret 0; returns 0). */
int32_t EcoStorageScoring::AddProductRecords(EcoSectorStorage &storage)
{
    msvc6::Vector<uint32_t> objects;
    objects.alloc = 0; /* the listing takes this byte from the stack; nothing reads it */
    objects.first = nullptr;
    objects.last = nullptr;
    objects.end = nullptr;
    /* one pair of stack words for every slot 13 call, as the listing (there uninitialised before the first) */
    uint32_t x = 0;
    int32_t y = 0;

    for (int32_t row = 1; EcoProductionTable::Record(row).productId != 0; ++row) {
        const EcoProductionRecord &product = EcoProductionTable::Record(row);
        objects.last = objects.first; /* erase(begin, end) */
        storage.parent->evaluatorObject->Slot40(static_cast<uint32_t>(product.productId), &objects);

        for (uint32_t i = 0; objects.first != nullptr && i < static_cast<uint32_t>(objects.last - objects.first); ++i) {
            storage.parent->evaluatorObject->Slot13(objects.first[i], &x, &y);
            const int32_t point = static_cast<int32_t>((static_cast<uint32_t>(y) << 16) + x);

            int32_t state;
            if (static_cast<int32_t>(storage.parent->evaluatorObject->Slot17(objects.first[i])) < 100) {
                state = 2;
                void *const block = operator new(sizeof(EcoTransportJob));
                EcoTransportJob *const job =
                    block != nullptr ? ::new (block) EcoTransportJob(product.productId, 0, static_cast<int32_t>(x) / 16, y / 16,
                                                                     point, static_cast<int32_t>(objects.first[i]), state)
                                     : nullptr;
                storage.AddRecord(job);
            } else {
                state = 3;
            }

            if (RowOfProduct(storage.kind, product.productId).unknown38 != 0) {
                void *const block = operator new(sizeof(EcoModeTask));
                EcoModeTask *const task =
                    block != nullptr
                        ? ::new (block) EcoModeTask(static_cast<int32_t>(objects.first[i]), state, product.productId, point, 0)
                        : nullptr;
                storage.AddRecord(task);
            }

            const int32_t productId = product.productId;
            if (productId == 0x28 || productId == 0x29 || productId == 0x2A) {
                if (static_cast<int32_t>(storage.parent->evaluatorObject->Slot17(objects.first[i])) < 100 ||
                    static_cast<int32_t>(storage.parent->evaluatorObject->Slot23(objects.first[i])) > 0) {
                    EcoSectorRecord *record = storage.FindRecordByKind(8);
                    if (record != nullptr)
                        static_cast<EcoKindEightRecord *>(record)->buildingsReadyFlag = 0;
                }
            }
        }
    }

    EconomyDelete(objects.first);
    return 0;
}

/* 0x1980DDC0 (thiscall; ret 4; returns eax). */
int32_t EcoStorageScoring::CentrePointForCode(EcoSectorStorage &storage, int32_t code)
{
    int32_t result = 0;
    int32_t pairCount = 0;
    int32_t sumX = 0;
    int32_t sumY = 0;
    msvc6::Vector<uint32_t> objects;
    objects.alloc = 0;
    objects.first = nullptr;
    objects.last = nullptr;
    objects.end = nullptr;

    /* (key, flag) pairs, ended by a 0 key: 0xA0 bytes of the frame */
    int32_t pairs[40] = {};
    /* the point of a pair; the listing leaves these uninitialised */
    int32_t x = 0;
    int32_t y = 0;

    /* adds the points of the first two pairs: flag 1 is a kind 9 record, any other an object of the evaluator */
    const auto addPairPoints = [&]() {
        const int32_t *pair = pairs;
        do {
            if (pairCount >= 2)
                break;
            if (pair[1] != 1)
                storage.parent->evaluatorObject->Slot13(static_cast<uint32_t>(pair[0]), reinterpret_cast<uint32_t *>(&x), &y);
            else
                storage.FindKind9PointByKey30(pair[0], &x, &y);
            pair += 2;
            sumY += y;
            sumX += x;
            ++pairCount;
        } while (pair[0] != 0);
    };
    const auto takeMean = [&]() {
        result = static_cast<int32_t>((static_cast<uint32_t>(sumY / pairCount) << 16) +
                                      static_cast<uint32_t>(sumX / pairCount));
    };

    if (code == 0x15) {
        if (storage.CollectKeyedPairs(0x14, pairs) != 0 && pairs[0] != 0) {
            addPairPoints();
            if (pairCount > 0)
                takeMean();
        }
    } else if (code > 0x27 && code <= 0x2A &&
               (storage.kind >= 0 && (storage.kind <= 2 || storage.kind == 4))) {
        if (storage.CollectKeyedPairs(3, pairs) != 0 && pairs[0] != 0)
            addPairPoints();
        if (pairCount > 0) {
            takeMean();
        } else {
            storage.parent->evaluatorObject->Slot40(0x2E, &objects);
            if (objects.first != nullptr && (objects.last - objects.first) != 0) {
                uint32_t objectX = 0;
                int32_t objectY = 0;
                storage.parent->evaluatorObject->Slot13(objects.first[0], &objectX, &objectY);
                result = static_cast<int32_t>((static_cast<uint32_t>(objectY) << 16) + objectX);
            }
        }
    }

    EconomyDelete(objects.first);
    return result;
}

/* 0x1980D700 (thiscall; ret 0x10; returns eax). The slots are a binary heap: the parent of i is (i - 1) / 2. */
int32_t EcoStorageScoring::ChooseSlot(EcoSectorStorage &storage, EcoKindSlot *slots, int32_t defaultResult, int32_t matchKey,
                                      int32_t *total)
{
    int32_t largestShortfall = 0;
    int32_t result = defaultResult;
    int32_t shortfall = 0; /* kept from one slot to the next, as the original */

    for (int32_t i = 6; i >= 0; --i) {
        EcoKindSlot &slot = slots[i];
        if (slot.key == 0)
            continue;

        if (slot.pairIndex == 7) {
            slot.weightY = slot.weightX;
        } else {
            const EcoKindSlot &parent = slots[(i - 1) / 2];
            const EcoKindSlot &pairParent = slots[(static_cast<int32_t>(slot.pairIndex) - 1) / 2];
            slot.weightY = 0;
            const int32_t parentSum = static_cast<int32_t>(pairParent.weightX + parent.weightX);
            slot.weightY = static_cast<uint32_t>(ShareOfWeight(static_cast<int32_t>(slot.weightX),
                                                               static_cast<int32_t>(parent.weightX), parentSum));
        }
        if (slot.weightX == 0 && slot.pairIndex == 7)
            return i;

        if (i < 3) {
            for (int32_t child = 1; child < 3; ++child) {
                const EcoKindSlot &childSlot = slots[2 * i + child];
                if (childSlot.key == 0)
                    continue;
                const int32_t childShare = static_cast<int32_t>(childSlot.weightY);
                if (childShare < static_cast<int32_t>(slot.weightY)) {
                    slot.weightY = static_cast<uint32_t>(childShare);
                    shortfall = static_cast<int32_t>(slot.weightX - childSlot.weightY);
                }
                if (shortfall > largestShortfall) {
                    largestShortfall = shortfall;
                    result = child + i * 2;
                    shortfall = 0;
                }
            }
        }

        if (matchKey != 0 && matchKey == RowOfProduct(storage.kind, static_cast<int32_t>(slot.key)).matchKey)
            *total = static_cast<int32_t>(static_cast<uint32_t>(*total) + slot.weightY);
    }
    return result;
}

/* 0x1980D880 (thiscall; ret 4; returns eax). */
int32_t EcoStorageScoring::TotalForKey(EcoSectorStorage &storage, int32_t key)
{
    uint32_t total = 0;
    EcoCellEntryVector cells;
    cells.begin = nullptr;
    cells.end = nullptr;
    cells.capacityEnd = nullptr;

    const int32_t productId = EcoProductionTable::FindNthProductIdByMatchKey(key, 0, storage.kind);
    storage.CollectKindSlotCells(productId, &cells, static_cast<uint32_t>(key), &total);
    EconomyDelete(cells.begin);
    return static_cast<int32_t>(total);
}

/* ---- thunks: original calling convention and ret N ---- */

int32_t CC_THISCALL S4R_EcoStorageScoring_AddProductRecords(EcoSectorStorage *storage)
{
    const int32_t result = EcoStorageScoring::AddProductRecords(*storage);
    S4R_NO_TAIL_JUMP();
    return result;
}

int32_t CC_THISCALL S4R_EcoStorageScoring_CentrePointForCode(EcoSectorStorage *storage, int32_t code)
{
    const int32_t result = EcoStorageScoring::CentrePointForCode(*storage, code);
    S4R_NO_TAIL_JUMP();
    return result;
}

int32_t CC_THISCALL S4R_EcoStorageScoring_ChooseSlot(EcoSectorStorage *storage, EcoKindSlot *slots, int32_t defaultResult,
                                                     int32_t matchKey, int32_t *total)
{
    const int32_t result = EcoStorageScoring::ChooseSlot(*storage, slots, defaultResult, matchKey, total);
    S4R_NO_TAIL_JUMP();
    return result;
}

int32_t CC_THISCALL S4R_EcoStorageScoring_TotalForKey(EcoSectorStorage *storage, int32_t key)
{
    const int32_t result = EcoStorageScoring::TotalForKey(*storage, key);
    S4R_NO_TAIL_JUMP();
    return result;
}

} /* namespace engine::economyai */
