/*
 * EcoKindEightRecord_Slots.cpp - the slots 2, 3 and 5 of the vtable 0x19816194 (see EcoKindEightRecord.hpp). The evaluator is the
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

constexpr uint32_t kDemandAllocationSize = 0x70;
constexpr uint32_t kGoalPlanAllocationSize = 0x74;

} /* namespace */

/* 0x19805280 (thiscall, no arguments; ret 0; returns al): vtable 0x19816194 slot 2. */
bool EcoKindEightRecord::CheckShortage()
{
    game::ecosector::IAIEcoManager *const evaluator = owner->parent->evaluatorObject;
    const int32_t firstCount = static_cast<int32_t>(evaluator->Slot38(kFirstCountArgument));
    const int32_t secondCount = static_cast<int32_t>(owner->parent->evaluatorObject->Slot38(kSecondCountArgument));
    const int32_t thirdCount = static_cast<int32_t>(owner->parent->evaluatorObject->Slot38(kThirdCountArgument));
    const int32_t limitTotal = EvaluateLimitTotal();
    const int32_t clampedCount = ClampedCountFromValue(limitTotal);
    OrderFirstEligibleBuilding();
    PushCountedLimitToEvaluator();

    key2C = 0;
    key34 = 0;

    int32_t firstExcess = 0;
    if (clampedCount > firstCount) {
        firstExcess = static_cast<int32_t>(static_cast<uint32_t>(clampedCount) - static_cast<uint32_t>(firstCount));
        if (firstExcess > 0) {
            const uint32_t stock = owner->parent->evaluatorObject->Slot36(kFirstStockArgument);
            if (static_cast<int32_t>(static_cast<uint32_t>(firstExcess) - stock) > 0)
                key2C |= kFirstShortage;
        }
    }

    int32_t secondExcess = 0;
    if (clampedCount > secondCount) {
        secondExcess = static_cast<int32_t>(static_cast<uint32_t>(clampedCount) - static_cast<uint32_t>(secondCount));
        if (secondExcess > 0) {
            owner->parent->evaluatorObject->Slot36(kSecondStockArgument); /* the result is not read */
            key2C |= kSecondShortage;
        }
    }

    int32_t excess = static_cast<int32_t>(static_cast<uint32_t>(firstExcess) + static_cast<uint32_t>(secondExcess));
    if (excess > kLargestExcess)
        excess = kLargestExcess;

    if (thirdCount < static_cast<int32_t>(static_cast<uint32_t>(excess) + static_cast<uint32_t>(limitTotal)) && storedValue == 0) {
        key2C |= kDemandRequested;
        return true;
    }
    return false;
}

/* 0x198053A0 (thiscall, no arguments; ret 0; returns al, always 1): vtable 0x19816194 slot 3. A failed allocation passes a null
 * record to AddRecord, as the original does. */
bool EcoKindEightRecord::AddRequestedDemand()
{
    if ((key2C & kDemandRequested) == 0)
        return true;

    const int32_t centrePoint = EcoStorageScoring::CentrePointForCode(*owner, kCentrePointCode);
    value38 = owner->StatusCode();

    void *const block = EconomyNew(kDemandAllocationSize);
    EcoDemandRecord *demand = nullptr;
    if (block != nullptr)
        demand = static_cast<EcoDemandRecord *>(block)->Construct(id, kDemandSecondValue, value38, centrePoint, 0, 0);
    storedValue = owner->AddRecord(reinterpret_cast<EcoSectorRecord *>(demand));

    subKind = 1;
    key34 = 0;
    BuildingsReadyFlag() = 0;
    key40 = kStateCountdown;
    return true;
}

/* 0x19805480 (thiscall, no arguments; ret 0; returns al): vtable 0x19816194 slot 5. */
bool EcoKindEightRecord::AdvanceState()
{
    EcoGoalSlots *const goalSlots = reinterpret_cast<EcoGoalSlots *>(owner->FindRecordByKind(kGoalSlotsRecordKind));
    PushCountedLimitToEvaluator();
    ClearReadyFlagForWeakBuildings();

    if (key34 == 0)
        return false;

    if (key34 == 1) {
        if (storedValue != 0 && !reinterpret_cast<EcoNodeRegistry *>(owner)->ContainsKindSevenNode()) {
            void *const block = EconomyNew(kGoalPlanAllocationSize);
            EcoGoalPlan *plan = nullptr;
            if (block != nullptr)
                plan = static_cast<EcoGoalPlan *>(block)->Construct(id, 0, kGoalPlanThirdValue);
            storedValue = owner->AddRecord(reinterpret_cast<EcoSectorRecord *>(plan));
        }
        return true;
    }

    if (goalSlots->RemoveFromFiveSlots(kFirstGoalValue, 1) || goalSlots->RemoveFromFiveSlots(kSecondGoalValue, 1))
        BuildingsReadyFlag() = 1;

    if (key34 == 2) {
        const uint8_t ready = BuildingsReadyFlag();
        key40 = static_cast<int32_t>(static_cast<uint32_t>(key40) - 1u);
        if (ready != 0) {
            storedValue = 0;
            return true;
        }
    }
    return false;
}

/* ---- thunks: original calling convention and ret N ---- */

bool CC_THISCALL S4R_EcoKindEightRecord_CheckShortage(EcoKindEightRecord *self)
{
    const bool result = self->CheckShortage();
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_EcoKindEightRecord_AddRequestedDemand(EcoKindEightRecord *self)
{
    const bool result = self->AddRequestedDemand();
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_EcoKindEightRecord_AdvanceState(EcoKindEightRecord *self)
{
    const bool result = self->AdvanceState();
    S4R_NO_TAIL_JUMP();
    return result;
}

} /* namespace engine::economyai */
