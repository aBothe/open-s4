/*
 * EcoGoalPlan_ConstructFromStorage.cpp - 0x198047D0 of EconomyAI.dll, the second constructor of EcoGoalPlan (see EcoGoalPlan.hpp).
 * For the first value -5 it builds a candidate list (EcoAllocatedRecord of 5 entries) from the storage: for each record of kind 5
 * the first node of its list with amountD not 0 is copied as an EcoBudgetEstimate whose amountC is scaled by a weight
 * that depends on the record's argument. The exception frame of the listing is not reproduced.
 */
#include "msvc6.h"
#include "engine/economyai/planning/EcoGoalPlan.hpp"
#include "engine/economyai/planning/EcoBudgetEstimate.hpp"
#include "engine/economyai/records/EcoAllocatedRecord.hpp"
#include "engine/economyai/planning/EcoTaskRecord.hpp"
#include "engine/economyai/nodes/EcoListNode.hpp"
#include "engine/economyai/nodes/EcoNodeList.hpp"
#include "engine/economyai/sector/EcoSectorStorage.hpp"

namespace engine::economyai {

namespace {

/* the first value that makes the constructor build the candidate list */
constexpr int32_t kCandidateListValue = -5;
/* the capacity of the candidate list */
constexpr uint32_t kCandidateCapacity = 5;
/* the record kind whose lists are read */
constexpr int32_t kListRecordKind = 5;

/* 0x1980491E..0x1980492D: fild amount; fmul weight; call _ftol (0x198149B6). _ftol sets the rounding control to truncation and
 * stores a 64-bit integer, of which the low dword is used. */
int32_t ScaledAmount(int32_t amount, float weight)
{
    uint16_t savedControl;
    uint16_t truncatingControl;
    int64_t product;
    __asm__ __volatile__("fildl %[amount]\n\t"
                         "fmuls %[weight]\n\t"
                         "fnstcw %[saved]\n\t"
                         "movw %[saved], %%ax\n\t"
                         "orb $0x0C, %%ah\n\t"
                         "movw %%ax, %[truncating]\n\t"
                         "fldcw %[truncating]\n\t"
                         "fistpll %[product]\n\t"
                         "fldcw %[saved]"
                         : [product] "=m"(product), [saved] "=m"(savedControl), [truncating] "=m"(truncatingControl)
                         : [amount] "m"(amount), [weight] "m"(weight)
                         : "eax");
    return static_cast<int32_t>(product);
}

} /* namespace */

/* 0x198047D0 (thiscall, two arguments; ret 8; returns this). Unlike 0x19804740 it leaves +0x2C (unless the first value is -5),
 * +0x5C and +0x60 as they are. */
EcoGoalPlan::EcoGoalPlan(int32_t firstValue, EcoSectorStorage *storage)
{
    firstVector.allocator = static_cast<uint8_t>(firstValue);
    firstVector.begin = nullptr;
    firstVector.end = nullptr;
    firstVector.capacityEnd = nullptr;
    secondVector.begin = nullptr;
    secondVector.allocator = static_cast<uint8_t>(firstValue);
    secondVector.end = nullptr;
    secondVector.capacityEnd = nullptr;
    kind = 7;
    subKind = 2;
    thirdArgument = firstValue;
    threshold = 0;
    secondArgument = 0;
    storedValue = 0;
    planState = 0;

    if (firstValue != kCandidateListValue)
        return;

    void *const listBlock = operator new(EcoAllocatedRecord::kAllocationSize);
    candidates = listBlock != nullptr ? ::new (listBlock) EcoAllocatedRecord(kCandidateCapacity) : nullptr;

    /* bug of the original kept: the weight is not reset between records, so a record with another argument takes the previous
     * record's weight (0 before the first match) */
    float weight = 0.0f;
    for (EcoListNode *node = storage->records->First(); node != nullptr; node = node->next) {
        EcoSectorRecord *const record = static_cast<EcoSectorRecord *>(node);
        if (record->kind != kListRecordKind)
            continue;
        const EcoTaskRecord *const task = static_cast<const EcoTaskRecord *>(record);
        if (static_cast<int32_t>(task->ownedObject54->zeroedFieldA) <= 0)
            continue;

        for (int32_t index = 0;;) {
            /* bug of the original kept: the items are rate records (0x18 bytes) but are read as estimates, up to +0x1C,
             * past their end */
            const EcoBudgetEstimate *const source =
                reinterpret_cast<const EcoBudgetEstimate *>(task->ownedObject54->NodeAtPosition(index));
            if (source->amountD != 0) {
                switch (task->argument) {
                case 0x10:
                    weight = 4.0f;
                    break;
                case 0x20:
                    weight = 3.0f;
                    break;
                case 0x60:
                case 0x70:
                    weight = 2.0f;
                    break;
                default:
                    break;
                }

                void *const block = operator new(sizeof(EcoBudgetEstimate));
                EcoBudgetEstimate *const estimate =
                    block != nullptr ? ::new (block) EcoBudgetEstimate(source->amountA, source->amountB,
                                                                       ScaledAmount(source->amountC, weight), source->amountD,
                                                                       source->countE)
                                     : nullptr;
                candidates->InsertByScore(estimate);
                break;
            }
            ++index;
            if (index >= static_cast<int32_t>(task->ownedObject54->zeroedFieldA))
                break;
        }
    }
}

} /* namespace engine::economyai */
