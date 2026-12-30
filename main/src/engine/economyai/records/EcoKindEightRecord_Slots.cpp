/*
 * EcoKindEightRecord_Slots.cpp - slots 2, 3 and 5 of EcoKindEightRecord and its limit helpers 0x19805590, 0x198055D0 and 0x19805930 (see EcoKindEightRecord.hpp). The evaluator is the
 * eco manager of the exe (owner->parent->evaluatorObject). The exception frames of the listing are not reproduced.
 */
#include "msvc6.h"
#include "engine/economyai/support/EconomyMemory.hpp"
#include "engine/economyai/records/EcoKindEightRecord.hpp"
#include "engine/economyai/records/EcoDemandRecord.hpp"
#include "engine/economyai/planning/EcoGoalPlan.hpp"
#include "engine/economyai/planning/EcoGoalSlots.hpp"
#include "engine/economyai/nodes/EcoNodeRegistry.hpp"
#include "engine/economyai/sector/EcoSectorParent.hpp"
#include "engine/economyai/sector/EcoSectorStorage.hpp"
#include "engine/economyai/sector/EcoStorageScoring.hpp"

namespace engine::economyai {

namespace {

/* the arguments of the evaluator's slot 38 (the meaning of the three counts is not known) */
constexpr uint32_t kFirstCountArgument = 2;
constexpr uint32_t kSecondCountArgument = 3;
constexpr uint32_t kThirdCountArgument = 1;
/* the arguments of the evaluator's slot 36 */
constexpr uint32_t kFirstStockArgument = 0x1F;
constexpr uint32_t kSecondStockArgument = 0x12;
/* the largest sum of the two excesses */
constexpr int32_t kLargestExcess = 10;

/* the code whose centre point the demand record takes (0x1980DDC0), the record's second value and the countdown of slot 3 */
constexpr int32_t kCentrePointCode = 0x28;
constexpr int32_t kDemandSecondValue = 9;
constexpr int32_t kStateCountdown = 200;

/* the goal slots: the record of kind 3; the values removed from them; the third value of the goal plan */
constexpr int32_t kGoalSlotsRecordKind = 3;
constexpr int32_t kFirstGoalValue = 0x29;
constexpr int32_t kSecondGoalValue = 0x2A;
constexpr int32_t kGoalPlanThirdValue = -3;

/* the codes whose counts EvaluateLimitTotal sums, and the keys PushCountedLimitToEvaluator counts */
constexpr int32_t kLimitCodeFirst = 0x11;
constexpr int32_t kLimitCodeSecond = 4;
constexpr int32_t kLimitCodeThird = 1;

/* the arguments of the evaluator's calls in EvaluateLimitTotal */
constexpr uint32_t kLimitTotalSlotArgumentFirst = 0x22;
constexpr uint32_t kLimitTotalSlotArgumentSecond = 8;

/* the evaluator's slot arguments in PushCountedLimitToEvaluator */
constexpr uint32_t kCountedLimitSlotArgument = 1;
constexpr int32_t kCountedLimitSlotEightyArgument = 0xC;

/* the bounds of the value PushCountedLimitToEvaluator passes to slot 78 */
constexpr int32_t kCountedLimitMinimum = 5;
constexpr int32_t kCountedLimitMaximum = 0x50;

/* the bounds of the value ClampedCountFromValue returns */
constexpr int32_t kClampedCountMinimum = 5;
constexpr int32_t kClampedCountMaximum = 15;
constexpr int32_t kClampedCountOffset = 20;
constexpr int32_t kClampedCountDivisor = 6;
constexpr int32_t kClampedCountBias = 5;

} /* namespace */

/* 0x19805590 (stdcall, one argument; ret 4; returns eax):
 *   eax = ((value - 20) / 6) + 5, then 5 when below 5 and 15 when above 15 (the listing divides by the magic 0x2AAAAAAB, which
 *   is a signed division by 6 with the sign correction) */
int32_t EcoKindEightRecord::ClampedCountFromValue(int32_t value)
{
    const int32_t scaled = (value - kClampedCountOffset) / kClampedCountDivisor + kClampedCountBias;
    if (scaled < kClampedCountMinimum)
        return kClampedCountMinimum;
    if (scaled > kClampedCountMaximum)
        return kClampedCountMaximum;
    return scaled;
}

/* 0x198055D0 (thiscall, no arguments; ret 0; returns eax):
 *   x = C(0x11) + C(4) + C(1) + 2 (C = 0x1980DB90 on the owner);
 *   r1 = slot36(evaluator, 0x22); edi = r1 + 2 * (5 * x) = r1 + 10 * x; return slot36(evaluator, 8) + edi */
int32_t EcoKindEightRecord::EvaluateLimitTotal()
{
    game::ecosector::IAIEcoManager *const evaluator = owner->parent->evaluatorObject;
    const int32_t firstLimit = owner->CountKind2RecordsByKey54(kLimitCodeFirst);
    const int32_t secondLimit = owner->CountKind2RecordsByKey54(kLimitCodeSecond);
    const int32_t thirdLimit = owner->CountKind2RecordsByKey54(kLimitCodeThird);
    const int32_t x = firstLimit + secondLimit + thirdLimit + 2;
    const int32_t firstSlot = static_cast<int32_t>(evaluator->Slot36(kLimitTotalSlotArgumentFirst));
    const int32_t fiveTimesX = x * 5;
    const int32_t scaledFirst = firstSlot + fiveTimesX * 2;
    const int32_t secondSlot = static_cast<int32_t>(evaluator->Slot36(kLimitTotalSlotArgumentSecond));
    return secondSlot + scaledFirst;
}

/* 0x19805930 (thiscall, no arguments; ret 0; returns eax):
 *   edi = C(0x11) + C(4) + C(1) (C = 0x1980DC50 on the owner); esi = slot38(evaluator, 1);
 *   esi = 7 * edi + 10 at first; if (eax - esi < 10) esi = eax - 10; clamp esi to 5..80;
 *   slot80(evaluator, 0xC); return slot78(evaluator, esi) (eax as it is) */
int32_t EcoKindEightRecord::PushCountedLimitToEvaluator()
{
    const int32_t firstCount = owner->CountKind2ByKey54WhenKey30IsThree(kLimitCodeFirst);
    const int32_t secondCount = owner->CountKind2ByKey54WhenKey30IsThree(kLimitCodeSecond);
    const int32_t thirdCount = owner->CountKind2ByKey54WhenKey30IsThree(kLimitCodeThird);
    const int32_t countSum = firstCount + secondCount + thirdCount;

    game::ecosector::IAIEcoManager *const evaluator = owner->parent->evaluatorObject;
    const int32_t slotOneResult = static_cast<int32_t>(evaluator->Slot38(kCountedLimitSlotArgument));
    int32_t value = countSum * 7 + 10;
    if (slotOneResult - value < 10)
        value = slotOneResult - 10;
    if (value < kCountedLimitMinimum)
        value = kCountedLimitMinimum;
    else if (value > kCountedLimitMaximum)
        value = kCountedLimitMaximum;

    evaluator->Slot80(kCountedLimitSlotEightyArgument);
    return static_cast<int32_t>(evaluator->Slot78(value));
}

/* 0x19805470 (thiscall, no arguments; ret 0; returns al = 1): slot 4 */
bool EcoKindEightRecord::IsReadyToStart()
{
    return true;
}

/* 0x19805280 (thiscall, no arguments; ret 0; returns al): slot 2. */
bool EcoKindEightRecord::Review()
{
    game::ecosector::IAIEcoManager *const evaluator = owner->parent->evaluatorObject;
    const int32_t firstCount = static_cast<int32_t>(evaluator->Slot38(kFirstCountArgument));
    const int32_t secondCount = static_cast<int32_t>(owner->parent->evaluatorObject->Slot38(kSecondCountArgument));
    const int32_t thirdCount = static_cast<int32_t>(owner->parent->evaluatorObject->Slot38(kThirdCountArgument));
    const int32_t limitTotal = EvaluateLimitTotal();
    const int32_t clampedCount = ClampedCountFromValue(limitTotal);
    OrderFirstEligibleBuilding();
    PushCountedLimitToEvaluator();

    shortage = 0;
    state = 0;

    int32_t firstExcess = 0;
    if (clampedCount > firstCount) {
        firstExcess = static_cast<int32_t>(static_cast<uint32_t>(clampedCount) - static_cast<uint32_t>(firstCount));
        if (firstExcess > 0) {
            const uint32_t stock = owner->parent->evaluatorObject->Slot36(kFirstStockArgument);
            if (static_cast<int32_t>(static_cast<uint32_t>(firstExcess) - stock) > 0)
                shortage |= kFirstShortage;
        }
    }

    int32_t secondExcess = 0;
    if (clampedCount > secondCount) {
        secondExcess = static_cast<int32_t>(static_cast<uint32_t>(clampedCount) - static_cast<uint32_t>(secondCount));
        if (secondExcess > 0) {
            owner->parent->evaluatorObject->Slot36(kSecondStockArgument); /* the result is not read */
            shortage |= kSecondShortage;
        }
    }

    int32_t excess = static_cast<int32_t>(static_cast<uint32_t>(firstExcess) + static_cast<uint32_t>(secondExcess));
    if (excess > kLargestExcess)
        excess = kLargestExcess;

    if (thirdCount < static_cast<int32_t>(static_cast<uint32_t>(excess) + static_cast<uint32_t>(limitTotal)) && storedValue == 0) {
        shortage |= kDemandRequested;
        return true;
    }
    return false;
}

/* 0x198053A0 (thiscall, no arguments; ret 0; returns al, always 1): slot 3. A failed allocation passes a null
 * record to AddRecord, as the original does. */
bool EcoKindEightRecord::Execute()
{
    if ((shortage & kDemandRequested) == 0)
        return true;

    const int32_t centrePoint = EcoStorageScoring::CentrePointForCode(*owner, kCentrePointCode);
    value38 = owner->StatusCode();

    void *const block = operator new(sizeof(EcoDemandRecord));
    EcoDemandRecord *const demand =
        block != nullptr ? ::new (block) EcoDemandRecord(id, kDemandSecondValue, value38, centrePoint, 0, 0) : nullptr;
    storedValue = owner->AddRecord(demand);

    subKind = 1;
    state = 0;
    buildingsReadyFlag = 0;
    countdown = kStateCountdown;
    return true;
}

/* 0x19805480 (thiscall, no arguments; ret 0; returns al): slot 5. */
bool EcoKindEightRecord::TryStart()
{
    EcoGoalSlots *const goalSlots = static_cast<EcoGoalSlots *>(owner->FindRecordByKind(kGoalSlotsRecordKind));
    PushCountedLimitToEvaluator();
    ClearReadyFlagForWeakBuildings();

    if (state == 0)
        return false;

    if (state == 1) {
        if (storedValue != 0 && !reinterpret_cast<EcoNodeRegistry *>(owner)->ContainsKindSevenNode()) {
            void *const block = operator new(sizeof(EcoGoalPlan));
            EcoGoalPlan *const plan = block != nullptr ? ::new (block) EcoGoalPlan(id, 0, kGoalPlanThirdValue) : nullptr;
            storedValue = owner->AddRecord(plan);
        }
        return true;
    }

    if (goalSlots->RemoveFromFiveSlots(kFirstGoalValue, 1) || goalSlots->RemoveFromFiveSlots(kSecondGoalValue, 1))
        buildingsReadyFlag = 1;

    if (state == 2) {
        const uint8_t ready = buildingsReadyFlag;
        countdown = static_cast<int32_t>(static_cast<uint32_t>(countdown) - 1u);
        if (ready != 0) {
            storedValue = 0;
            return true;
        }
    }
    return false;
}

} /* namespace engine::economyai */
