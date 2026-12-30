/*
 * EcoGoalPlan_Review.cpp - 0x19804B10 of EconomyAI.dll, slot 2 of EcoGoalPlan. The exception frame of the original is not
 * reproduced.
 */
#include <stdint.h>
#include "msvc6.h"
#include "engine/economyai/planning/EcoBudgetEstimate.hpp"
#include "engine/economyai/planning/EcoGoalPlan.hpp"
#include "engine/economyai/records/EcoAllocatedRecord.hpp"
#include "engine/economyai/sector/EcoSectorParent.hpp"
#include "engine/economyai/sector/EcoSectorStorage.hpp"
#include "engine/economyai/support/EcoPackedKeyList.hpp"

namespace engine::economyai {

namespace {

/* the capacity of the candidate list */
constexpr uint32_t kCandidateCapacity = 5;

/* the distance of two packed points' differences */
int32_t PackedPointDistance(int32_t dx, int32_t dy)
{
    const int32_t absoluteX = dx < 0 ? -dx : dx;
    const int32_t absoluteY = dy < 0 ? -dy : dy;
    if ((dx ^ dy) < 0)
        return absoluteX + absoluteY;
    return absoluteX > absoluteY ? absoluteX : absoluteY;
}

/* The estimates of one vector (the begin and the end are read once; nothing in the loop changes them). Each entry whose point
 * is within threshold + 0x28 of the storage's point gets an EcoBudgetEstimate that is inserted into the candidate list. The
 * estimate is null when the allocation fails, and that null is inserted as well. */
void AddEstimatesOfVector(EcoGoalPlan &plan, const EcoPointEntryVector &vector)
{
    if (vector.begin == nullptr)
        return;
    const int32_t count = static_cast<int32_t>(vector.end - vector.begin);
    const EcoPointEntry *const begin = vector.begin;
    for (uint32_t index = 0; index < static_cast<uint32_t>(count); ++index) {
        const EcoPointEntry *const entry = begin + index;
        const int32_t x = entry->x;
        const int32_t y = entry->y;
        const int32_t point = plan.owner->NearestKind6Point(x, y);
        /* a packed point: x in the low 16 bits, y in the high 16 bits (the listing's shl 16 and add) */
        const int32_t cell = static_cast<int32_t>((static_cast<uint32_t>(y) << 16) + static_cast<uint32_t>(x));
        const int32_t dx = (cell & 0xFFFF) - (point & 0xFFFF);
        const int32_t dy = (cell >> 16) - (point >> 16);
        const int32_t distance = PackedPointDistance(dx, dy);
        if (distance > plan.threshold + 0x28)
            continue;
        void *const block = operator new(sizeof(EcoBudgetEstimate));
        EcoBudgetEstimate *const estimate =
            block != nullptr ? ::new (block) EcoBudgetEstimate(x, y, entry->value, point, distance) : nullptr;
        plan.candidates->InsertByScore(estimate);
    }
}

} /* namespace */

/* 0x19804B10 (thiscall, no arguments; ret 0; returns al). */
bool EcoGoalPlan::Review()
{
    EcoPackedKeyList *const keyList = static_cast<EcoPackedKeyList *>(owner->FindRecordByKind(6));
    game::ecosector::IAIEcoManager *const evaluator = owner->parent->evaluatorObject;

    /* The listing's first test: when the second or the first vector has entries, the estimate section runs. */
    if (!secondVector.IsNonEmpty() && !firstVector.IsNonEmpty()) {
        /* dispatch on thirdArgument (the jump table 0x19804F3C: case 0 push 2, case 2 push 1, case 3 push 5, case 4 push 6;
         * case 1 and the others take the default path) */
        const uint32_t stateIndex = static_cast<uint32_t>(thirdArgument + 6);
        uint32_t pushValue = 0;
        bool pushPath = true;
        switch (stateIndex) {
        case 0:
            pushValue = 2;
            break;
        case 2:
            pushValue = 1;
            break;
        case 3:
            pushValue = 5;
            break;
        case 4:
            pushValue = 6;
            break;
        default:
            pushPath = false;
            break;
        }
        if (pushPath) {
            useSecondVector = 1;
            evaluator->Slot63(pushValue, &secondVector);
            return false;
        }
        useSecondVector = 0;
        const int32_t result = static_cast<int32_t>(evaluator->Slot47(static_cast<uint32_t>(thirdArgument), &firstVector));
        if (result == 0)
            subKind = kExcludedSubKind;
        return false;
    }

    /* L4C80: the estimate section */
    if (candidates == nullptr) {
        void *const block = operator new(EcoAllocatedRecord::kAllocationSize);
        candidates = block != nullptr ? ::new (block) EcoAllocatedRecord(kCandidateCapacity) : nullptr;
    }
    AddEstimatesOfVector(*this, useSecondVector != 0 ? secondVector : firstVector);

    /* exit (L4EF4): a candidate list with a non-zero zeroedFieldA asks the kind 6 record, else the threshold grows */
    if (candidates->zeroedFieldA != 0)
        return keyList->IsNotBlockedBy(this);
    threshold += 0x32;
    return false;
}

} /* namespace engine::economyai */
