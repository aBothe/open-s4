/*
 * EcoTransportJob_Step.cpp - 0x198040E0 of EconomyAI.dll, slot 2 of the vtable 0x19816140 (see EcoTransportJob.hpp). The
 * exception frame of the listing (it frees the new mode task while that is constructed) is not reproduced.
 */
#include <stdint.h>
#include "msvc6.h"
#include "engine/economyai/planning/EcoGoalSlots.hpp"
#include "engine/economyai/planning/EcoModeTask.hpp"
#include "engine/economyai/records/EcoProductionTable.hpp"
#include "engine/economyai/records/EcoTransportJob.hpp"
#include "engine/economyai/sector/EcoSectorRecord.hpp"
#include "engine/economyai/sector/EcoSectorStorage.hpp"
#include "engine/economyai/support/EconomyMemory.hpp"

namespace engine::economyai {

namespace {

constexpr int32_t kGoalSlotsKind = 3;
constexpr uint32_t kModeTaskBytes = 0x70u;
constexpr int32_t kNoBuildingState = 1;
constexpr int32_t kCountdownSteps = 10;

/* the values of the step at +0x38 (jump table 0x198042D8, step - 1); the steps 3, 6 and 7 only return true */
enum TransportStep : int32_t {
    kTransportStepBegin = 1,
    kTransportStepWait = 2,
    kTransportStepDone = 3,
    kTransportStepUntilRefused = 4,
    kTransportStepUntilAccepted = 5,
    kTransportStepDone6 = 6,
    kTransportStepDone7 = 7,
};

} /* namespace */

/* 0x198040E0 (thiscall, no arguments; ret 0; returns al). */
bool EcoTransportJob::Step()
{
    /* not checked for null */
    EcoGoalSlots *const goalSlots = reinterpret_cast<EcoGoalSlots *>(owner->FindRecordByKind(kGoalSlotsKind));

    if (buildingState != kNoBuildingState) {
        if (owner->parent->evaluatorObject->Slot76(static_cast<uint32_t>(buildingId)) == 0) {
            subKind = EcoSectorRecord::kExcludedSubKind;
            return false;
        }
        if (step == kTransportStepUntilAccepted || step == kTransportStepUntilRefused)
            step = static_cast<uint8_t>(owner->parent->evaluatorObject->Slot20(static_cast<uint32_t>(buildingId))) != 0
                       ? kTransportStepUntilRefused
                       : kTransportStepUntilAccepted;
    }

    if (modeTaskChecked == 0) {
        buildingId = id;
        buildingState = kNoBuildingState;
        step = kTransportStepBegin;
        const int32_t row =
            EcoProductionTable::RowIndexTable()[owner->kind * EcoProductionTable::kProductIdCount + productId];
        if (EcoProductionTable::Record(row).unknown38 != 0) {
            EcoModeTask *task = static_cast<EcoModeTask *>(EconomyNew(kModeTaskBytes));
            if (task != nullptr)
                task = task->Construct(buildingId, 1, productId, static_cast<int32_t>(packedPoint), 0);
            owner->AddRecord(reinterpret_cast<EcoSectorRecord *>(task));
        }
        modeTaskChecked = 1;
    }

    switch (step) {
    case kTransportStepBegin: {
        goalSlots->RemoveFromTenSlots(productId);
        const int32_t point = static_cast<int32_t>(packedPoint);
        if (!owner->parent->evaluatorObject->Slot9(static_cast<uint32_t>(productId), static_cast<uint32_t>(point & 0xFFFF),
                                                   static_cast<uint32_t>(point >> 16)))
            break;
        countdown = kCountdownSteps;
        return goalSlots->AcceptTransportJob(*this);
    }
    case kTransportStepWait:
        if (--countdown != 0)
            return false;
        break;
    case kTransportStepUntilRefused:
        return !goalSlots->AcceptTransportJob(*this);
    case kTransportStepUntilAccepted:
        return goalSlots->AcceptTransportJob(*this);
    case kTransportStepDone:
    case kTransportStepDone6:
    case kTransportStepDone7:
        return true;
    default:
        return false;
    }

    /* the job is given up */
    subKind = EcoSectorRecord::kExcludedSubKind;
    goalSlots->StoreInFirstFreeFiveSlot(productId);
    EcoSectorRecord *const record = owner->FindKind2ByKeys2CAnd30(buildingId, buildingState);
    if (record != nullptr)
        record->subKind = EcoSectorRecord::kExcludedSubKind;
    return false;
}

bool CC_THISCALL S4R_EcoTransportJob_Step(EcoTransportJob *self)
{
    const bool result = self->Step();
    S4R_NO_TAIL_JUMP();
    return result;
}

} /* namespace engine::economyai */
