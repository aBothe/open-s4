/*
 * EcoGoalSlots_Transport.cpp - 0x19803CB0 and 0x19803EC0 of EconomyAI.dll (see EcoGoalSlots.hpp): what the goal slots do for an
 * EcoTransportJob. Not reproduced of 0x19803CB0: its exception frame and its local vector, which stays empty (the call
 * 0x19805190 on it does nothing, and it is deleted as a null pointer).
 */
#include <stdint.h>
#include "msvc6.h"
#include "engine/economyai/planning/EcoGoalSlots.hpp"
#include "engine/economyai/records/EcoProductionTable.hpp"
#include "engine/economyai/records/EcoTransportJob.hpp"
#include "engine/economyai/sector/EcoSectorStorage.hpp"

namespace engine::economyai {

namespace {

/* the request is accepted for this product without looking at the request fields */
constexpr int32_t kAlwaysAcceptedProduct = 0x2E;

/* a job of this building state has no building yet */
constexpr int32_t kNoBuildingState = 1;

/* a job without a building is accepted while fewer buildings than this are accepted */
constexpr int32_t kAcceptedBuildingLimit = 15;

} /* namespace */

/* 0x19803CB0 (thiscall, one argument: the job; ret 4; returns al). */
bool EcoGoalSlots::AcceptTransportJob(EcoTransportJob &job)
{
    Update(0);

    if (requestState == 0) {
        if (job.productId == kAlwaysAcceptedProduct)
            return true;
        if (requestColumn != job.productId || (requestBuildingId != 0 && requestBuildingId != job.buildingId))
            return false;
        if (job.buildingState != kNoBuildingState)
            requestBuildingId = job.buildingId;
        return true;
    }

    if (job.buildingState == kNoBuildingState)
        return acceptedBuildingCount < kAcceptedBuildingLimit;

    if (static_cast<int32_t>(owner->parent->evaluatorObject->Slot17(static_cast<uint32_t>(job.buildingId))) > 1)
        return true;

    if (job.shortfallAsked == 0) {
        /* the row is read without a kind offset in the index table */
        const int32_t wantedKey = EcoProductionTable::Record(EcoProductionTable::RowIndexTable()[job.productId]).unknown24;
        job.shortfallAsked = 1;
        if (wantedKey != 0) {
            const int32_t suppliedArgument =
                EcoProductionTable::Record(EcoProductionTable::RowIndexTable()[job.productId]).unknown2C;
            /* bug of the original kept: an unknown key gives the index 11, whose two counts are the second and third of
             * fiveSlots */
            const int32_t index = FindRecordIndex(wantedKey);
            const int32_t wanted = index < 11 ? records[index].zeroedWordA : fiveSlots[1];
            const int32_t present = index < 11 ? records[index].zeroedWordB : fiveSlots[2];
            if (wanted >= present &&
                static_cast<int32_t>(owner->parent->evaluatorObject->Slot38(static_cast<uint32_t>(suppliedArgument))) <= 0) {
                if (targetBuildingId == 0) {
                    job.shortfallAsked = 0;
                    return false;
                }
                job.shortfallAsked = 1; /* stored a second time, as in the listing */
                owner->parent->evaluatorObject->Slot67(static_cast<uint32_t>(targetBuildingId), static_cast<uint32_t>(wantedKey),
                                                       1);
            }
        }
    }

    return HasRequiredBuildings(job);
}

/* 0x19803EC0 (thiscall, one argument: the job; ret 4; returns al). The switch of the listing on the job's product: byte table
 * 0x19803FCC, jump table 0x19803F98. */
bool EcoGoalSlots::HasRequiredBuildings(const EcoTransportJob &job)
{
    const auto has = [this](int32_t code) { return owner->CountKind2ByKey54WhenKey30IsThree(code) != 0; };
    const auto hasAbove = [this](int32_t code, int32_t threshold) {
        return owner->CountKind9AboveEvaluatorValue(code, threshold, 1) != 0;
    };

    switch (job.productId) {
    case 5:
        return has(9) || hasAbove(0xC, 0);
    case 8:
        return hasAbove(0xC, 0xA) && has(0x16);
    case 9:
    case 12:
        return has(0xB);
    case 10:
        return hasAbove(9, 5) && has(0x16);
    case 16:
        return has(0x18);
    case 19:
        return hasAbove(0x10, 0xF);
    case 20:
        return hasAbove(0x11, 0) && hasAbove(0xF, 0);
    case 21:
        return hasAbove(0x14, 0xF);
    case 22:
        return has(0x14);
    case 24:
        return has(0x16);
    case 43:
        return has(0x13);
    case 44:
        return has(0x2B);
    default:
        return true;
    }
}

/* ---- thunks: original calling convention and ret N ---- */

bool CC_THISCALL S4R_EcoGoalSlots_AcceptTransportJob(EcoGoalSlots *self, EcoTransportJob *job)
{
    const bool result = self->AcceptTransportJob(*job);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_EcoGoalSlots_HasRequiredBuildings(EcoGoalSlots *self, EcoTransportJob *job)
{
    const bool result = self->HasRequiredBuildings(*job);
    S4R_NO_TAIL_JUMP();
    return result;
}

} /* namespace engine::economyai */
