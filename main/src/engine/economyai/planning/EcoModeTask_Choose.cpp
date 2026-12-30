/*
 * EcoModeTask_Choose.cpp - 0x19806060 of EconomyAI.dll, slot 2 of EcoModeTask. The body follows the listing branch by branch.
 * The exception frame of the original is not reproduced; the stores to the frame that only keep the frame state are left out,
 * as is the local byte copied from [esp+0xF] that is never read.
 */
#include <stdint.h>
#include "msvc6.h"
#include "engine/economyai/planning/EcoGoalSlots.hpp"
#include "engine/economyai/planning/EcoModeTask.hpp"
#include "engine/economyai/records/EcoProductionRecord.hpp"
#include "engine/economyai/records/EcoProductionTable.hpp"
#include "engine/economyai/sector/EcoEconomyObject.hpp"
#include "engine/economyai/sector/EcoSectorParent.hpp"
#include "engine/economyai/sector/EcoSectorStorage.hpp"

namespace engine::economyai {

namespace {

/* The address of a local as the 32-bit word the listing passes to the storage. */
int32_t AddressAsWord(const void *pointer)
{
    return static_cast<int32_t>(reinterpret_cast<uintptr_t>(pointer));
}

/* The production row of a state for the storage's kind (RowIndexTable[kind * 83 + state]). */
const EcoProductionRecord &ProductionRecordOf(const EcoSectorStorage &storage, int32_t state)
{
    const int32_t row = EcoProductionTable::RowIndexTable()[storage.kind * EcoProductionTable::kProductIdCount + state];
    return EcoProductionTable::Record(row);
}

} /* namespace */

/* 0x19806060 (thiscall, no arguments; ret 0; returns al). */
bool EcoModeTask::Review()
{
    EcoGoalSlots *const goalSlots = static_cast<EcoGoalSlots *>(owner->FindRecordByKind(3));
    game::ecosector::IAIEcoManager *const evaluator = owner->parent->evaluatorObject;
    int32_t local18 = 0;
    int32_t local14 = 0;

    if (secondArgument != 1) {
        if (!evaluator->Slot76(static_cast<uint32_t>(firstArgument))) {
            subKind = kExcludedSubKind;
            return false;
        }
    }

    /* the timer: 60 steps between the checks of the goal slots (the checks that pass keep the counter running) */
    timer -= 1;
    if (timer < 0) {
        bool keepRunning = false;
        if (goalSlots->targetBuildingId == 0)
            keepRunning = true;
        else if (secondArgument == 1)
            keepRunning = true;
        else if (static_cast<uint8_t>(evaluator->Slot21(static_cast<uint32_t>(firstArgument))) != 0)
            keepRunning = true;
        else if (static_cast<int32_t>(evaluator->Slot14(static_cast<uint32_t>(goalSlots->targetBuildingId), 10)) <= 3)
            keepRunning = true;
        else if (static_cast<int32_t>(evaluator->Slot14(static_cast<uint32_t>(goalSlots->targetBuildingId), 20)) <= 3)
            keepRunning = true;
        if (!keepRunning) {
            isCounted = 0;
            timer = 0x3C;
        }
    }

    /* main: the step counter, then the current point and the state's case */
    stepCounter -= 1;
    if (stepCounter > 0)
        return false;
    stepCounter = 1;
    CheckSupply();
    local18 = fourthArgument & 0xFFFF;
    local14 = fourthArgument >> 16;
    productionValue = StateProductionValue();

    /* the case table of the modes 1 to 43 (byte table 0x198065D4) and the case numbers 0 to 10; 11 is the exit */
    static const uint8_t kCaseForStateIndex[43] = {0, 1, 11, 2,  2, 2,  0,  11, 11, 3,  4,  3,  11, 5,  5, 5,
                                                   5, 5, 11, 11, 11, 6, 11, 7,  11, 11, 11, 11, 11, 11, 11, 11,
                                                   11, 11, 8, 4, 9, 11, 9,  11, 11, 11, 10};
    const uint32_t stateIndex = static_cast<uint32_t>(mode - 1);
    if (stateIndex > 0x2A)
        return false;
    const uint8_t caseNumber = kCaseForStateIndex[stateIndex];
    const int32_t state = mode;
    const int32_t key = firstArgument;

    switch (caseNumber) {
    case 0: { /* modes 1 and 7 */
        if (secondArgument == 1)
            return false;
        owner->UpdateBestCell(key, state, AddressAsWord(&local18), AddressAsWord(&local14));
        const int32_t count = owner->CountMatchingCells(state, local18, local14);
        if (state == 7)
            return false;
        local18 = fourthArgument & 0xFFFF;
        local14 = fourthArgument >> 16;
        if (byteAt59 != 0)
            return false;
        if (owner->NearRecordWithinLimit(state, 2, local18, local14, 0x32))
            return false;
        if (count > ProductionRecordOf(*owner, state).unknown0C)
            return false;
        return true;
    }
    case 1: { /* mode 2 */
        if (secondArgument != 3)
            return false;
        const int32_t count = owner->CountMatchingCells(1, local18, local14);
        if (count > ProductionRecordOf(*owner, state).unknown10 && byteAt59 == 0) {
            byteAt59 = 1;
            evaluator->Slot69(static_cast<uint32_t>(key));
        }
        if (count >= ProductionRecordOf(*owner, state).unknown0C)
            return false;
        if (byteAt59 == 0)
            return false;
        byteAt59 = 0;
        evaluator->Slot69(static_cast<uint32_t>(key));
        return false;
    }
    case 2: { /* modes 4, 5 and 6 */
        if (secondArgument == 1)
            return false;
        if (owner->UpdateBestCell(key, state, AddressAsWord(&local18), AddressAsWord(&local14)))
            return false;
        if (secondArgument != 3)
            return false;
        const int32_t classified = owner->ClassifyAtCell(key, state);
        if (classified > ProductionRecordOf(*owner, state).unknown0C)
            return false;
        return true;
    }
    case 3: { /* modes 10 and 12 */
        if (owner->CountForCodeWithinLimit(5))
            return false;
        if (byteAt59 != 0)
            return false;
        if (owner->NearRecordWithinLimit(state, 5, local18, local14, 0x96))
            return false;
        return true;
    }
    case 4: { /* modes 11 and 36 */
        if (secondArgument != 3)
            return false;
        owner->FindBestCellInWindow(key, state, AddressAsWord(&local18), AddressAsWord(&local14), 0);
        return false;
    }
    case 5: { /* modes 14 to 18 */
        stateAt60 = 0;
        if (secondArgument == 3 && !CheckModeThreshold())
            return false;
        if (secondArgument == 1)
            return false;
        if (owner->ClassifyAtCell(key, state) != 0)
            return false;
        stateAt60 = 2;
        return true;
    }
    case 6: { /* mode 22 */
        if (goalSlots->ContainsInTenSlots(0x18))
            return false;
        if (byteAt59 != 0)
            return false;
        return owner->CountKind2RecordsByKey54(0x18) < 1;
    }
    case 7: { /* mode 24 */
        if (secondArgument != 3)
            return false;
        if (byteAt59 != 0)
            return false;
        evaluator->Slot68(static_cast<uint32_t>(key), 0x1D, 2);
        byteAt59 = 1;
        return false;
    }
    case 8: { /* mode 35: the window search, then the checks of case 9 */
        if (secondArgument == 3)
            owner->FindBestCellInWindow(key, state, AddressAsWord(&local18), AddressAsWord(&local14), 0);
        if (goalSlots->ContainsInTenSlots(0x2B))
            return false;
        if (secondArgument == 1)
            return false;
        if (byteAt59 != 0)
            return false;
        return owner->CountKind2RecordsByKey54(0x2B) < 1;
    }
    case 9: { /* modes 37 and 39 */
        if (goalSlots->ContainsInTenSlots(0x2B))
            return false;
        if (secondArgument == 1)
            return false;
        if (byteAt59 != 0)
            return false;
        return owner->CountKind2RecordsByKey54(0x2B) < 1;
    }
    case 10: { /* mode 43 */
        if (goalSlots->ContainsInTenSlots(0x2C))
            return false;
        if (static_cast<EcoEconomyObject *>(owner->economyObject)->CheckCode(9) != 0)
            return false;
        if (secondArgument == 1)
            return false;
        if (byteAt59 != 0)
            return false;
        return owner->CountKind2RecordsByKey54(0x2C) < 1;
    }
    default: /* case 11: the mode has no action */
        return false;
    }
}

} /* namespace engine::economyai */
