/*
 * EcoGoalPlan_ConstructFromStorage.cpp - 0x198047D0 of EconomyAI.dll, the second constructor of EcoGoalPlan (see EcoGoalPlan.hpp).
 * For the first value -5 it builds a candidate list (EcoAllocatedRecord of 5 entries) from the storage: for each record of kind 5
 * the first node of its list (at key54) with amountD not 0 is copied as an EcoBudgetEstimate whose amountC is scaled by a weight
 * that depends on the record's key2C. The exception frame of the listing is not reproduced.
 */
#include "msvc6.h"
#include "engine/economyai/support/EconomyMemory.hpp"
#include "engine/economyai/planning/EcoGoalPlan.hpp"
#include "engine/economyai/planning/EcoBudgetEstimate.hpp"
#include "engine/economyai/records/EcoAllocatedRecord.hpp"
#include "engine/economyai/nodes/EcoListNode.hpp"
#include "engine/economyai/nodes/EcoNodeList.hpp"
#include "engine/economyai/sector/EcoSectorRecord.hpp"
#include "engine/economyai/sector/EcoSectorStorage.hpp"

namespace engine::economyai {

namespace {

/* the first value that makes the constructor build the candidate list */
constexpr int32_t kCandidateListValue = -5;
/* the capacity of the candidate list */
constexpr uint32_t kCandidateCapacity = 5;
/* the record kind whose lists are read */
constexpr int32_t kListRecordKind = 5;

constexpr uint32_t kCandidateListAllocationSize = 0x18;
constexpr uint32_t kEstimateAllocationSize = 0x20;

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
EcoGoalPlan *EcoGoalPlan::ConstructFromStorage(int32_t firstValue, EcoSectorStorage *storage)
{
    reinterpret_cast<EcoListNode *>(this)->Construct();
    firstArgumentLowByte = static_cast<uint8_t>(firstValue);
    unmappedWordAt34 = 0;
    unmappedWordAt38 = 0;
    unmappedWordAt3C = 0;
    unmappedWordAt44 = 0;
    firstArgumentLowByteCopy = static_cast<uint8_t>(firstValue);
    unmappedWordAt48 = 0;
    unmappedWordAt4C = 0;
    vtable = reinterpret_cast<void *>(0x19816170u);
    initialCode10 = 7;
    initialCode14 = 2;
    thirdArgument = firstValue;
    unmappedWordAt68 = 0;
    secondArgument = 0;
    firstArgument = 0;
    unmappedWordAt6C = 0;

    if (firstValue != kCandidateListValue)
        return this;

    void *const listBlock = EconomyNew(kCandidateListAllocationSize);
    EcoAllocatedRecord *candidates = nullptr;
    if (listBlock != nullptr)
        candidates = static_cast<EcoAllocatedRecord *>(listBlock)->Construct(kCandidateCapacity);
    unmappedWordAt2C = static_cast<int32_t>(reinterpret_cast<uintptr_t>(candidates));

    /* bug of the original kept: the weight is not reset between records, so a record with another key2C takes the previous
     * record's weight (0 before the first match) */
    float weight = 0.0f;
    for (EcoListNode *node = storage->records->First(); node != nullptr; node = node->next) {
        EcoSectorRecord *const record = reinterpret_cast<EcoSectorRecord *>(node);
        if (record->kind != kListRecordKind)
            continue;
        EcoAllocatedRecord *const list = reinterpret_cast<EcoAllocatedRecord *>(record->key54);
        if (static_cast<int32_t>(list->zeroedFieldA) <= 0)
            continue;

        for (int32_t index = 0;;) {
            const EcoBudgetEstimate *const source = reinterpret_cast<const EcoBudgetEstimate *>(
                reinterpret_cast<EcoAllocatedRecord *>(record->key54)->NodeAtPosition(index));
            if (source->amountD != 0) {
                switch (record->key2C) {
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

                void *const block = EconomyNew(kEstimateAllocationSize);
                EcoBudgetEstimate *estimate = nullptr;
                if (block != nullptr) {
                    estimate = static_cast<EcoBudgetEstimate *>(block)->Construct(
                        source->amountA, source->amountB, ScaledAmount(source->amountC, weight), source->amountD, source->countE);
                }
                reinterpret_cast<EcoAllocatedRecord *>(static_cast<uintptr_t>(unmappedWordAt2C))
                    ->InsertByScore(reinterpret_cast<EcoListNode *>(estimate));
                break;
            }
            ++index;
            if (index >= static_cast<int32_t>(reinterpret_cast<EcoAllocatedRecord *>(record->key54)->zeroedFieldA))
                break;
        }
    }
    return this;
}

/* ---- thunk: original calling convention and ret N ---- */

EcoGoalPlan *CC_THISCALL S4R_EcoGoalPlan_ConstructFromStorage(EcoGoalPlan *self, int32_t firstValue, EcoSectorStorage *storage)
{
    EcoGoalPlan *result = self->ConstructFromStorage(firstValue, storage);
    S4R_NO_TAIL_JUMP();
    return result;
}

} /* namespace engine::economyai */
