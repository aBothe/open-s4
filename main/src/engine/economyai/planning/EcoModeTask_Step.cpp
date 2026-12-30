/*
 * EcoModeTask_Step.cpp - 0x19806600 (slot 3 of the vtable 0x198161C4) and 0x198069F0 of EconomyAI.dll. The exception frame of
 * 0x19806600 (it frees a half built record) is not reproduced.
 */
#include <stdint.h>
#include "msvc6.h"
#include "engine/economyai/planning/EcoGoalSlots.hpp"
#include "engine/economyai/planning/EcoModeTask.hpp"
#include "engine/economyai/records/EcoDemandRecord.hpp"
#include "engine/economyai/records/EcoProductionTable.hpp"
#include "engine/economyai/sector/EcoSectorRecord.hpp"
#include "engine/economyai/sector/EcoSectorStorage.hpp"
#include "engine/economyai/support/EcoCodeSet.hpp"
#include "engine/economyai/support/EconomyMemory.hpp"

namespace engine::economyai {

namespace {

/* the code a mode asks the goal record (kind 3) for, 0 when the mode asks for none (byte table 0x198068A0) */
int32_t GoalCodeOfMode(int32_t mode)
{
    switch (mode) {
    case 1:
    case 7:
        return 2;
    case 10:
    case 12:
        return 5;
    case 22:
        return 0x18;
    case 35:
    case 37:
    case 39:
        return 0x2B;
    case 43:
        return 0x2C;
    default:
        return 0;
    }
}

/* evaluator slot 70 with the message 0x13A4: what is wanted and where (slots 33 and 32, read in this order) */
void SendNeedMessage(game::ecosector::IAIEcoManager &evaluator, int32_t wanted, int32_t mode)
{
    const uint32_t high = static_cast<uint32_t>(evaluator.Slot33());
    const uint32_t wordParameter = (static_cast<uint32_t>(wanted) << 16) + static_cast<uint32_t>(mode);
    const uint32_t fourth = static_cast<uint32_t>(evaluator.Slot32());
    evaluator.Slot70(0x13A4, wordParameter, (high << 16) + 5, fourth, 0);
}

} /* namespace */

/* 0x19806600 (thiscall, no arguments; ret 0; returns al): switch on mode - 1. */
bool EcoModeTask::Step()
{
    switch (mode) {
    case 4:
    case 6:
        owner->parent->evaluatorObject->Slot26(static_cast<uint32_t>(firstArgument));
        stateCode14 = 3;
        return true;
    case 14:
    case 15:
    case 16:
    case 17:
    case 18:
        return stateAt60 != 2;
    default:
        break;
    }

    const int32_t goalCode = GoalCodeOfMode(mode);
    if (goalCode == 0)
        return true;

    stateAt5C = 0;
    EcoDemandRecord *demand = static_cast<EcoDemandRecord *>(EconomyNew(0x70));
    if (demand != nullptr)
        demand = demand->Construct(recordId, 9, goalCode, fourthArgument, 0, 0);
    recordIdAt20 = owner->AddRecord(reinterpret_cast<EcoSectorRecord *>(demand));
    reinterpret_cast<EcoGoalSlots *>(owner->FindRecordByKind(3))->StoreInFirstFreeTenSlot(goalCode);
    unmappedByteAt59 = 1;
    stateCode14 = 1;
    return true;
}

/* 0x198069F0 (thiscall, no arguments; ret 0; returns al): false after a message when one of the two codes at +0x18 and +0x1C of
 * the mode's production row is short for a task whose second argument is 3. Otherwise, when fewer than 3 of limitAt4C are
 * counted, messages for the codes 0xB, 0x18 and 9 that slot 36 counts, and true. */
bool EcoModeTask::CheckSupply()
{
    for (int32_t i = 0; i < 2; ++i) {
        const int32_t row = EcoProductionTable::RowIndexTable()[mode + owner->kind * EcoProductionTable::kProductIdCount];
        const int32_t code = i == 0 ? EcoProductionTable::Record(row).unknown18 : EcoProductionTable::Record(row).unknown1C;
        if (IsListedCode(code) && secondArgument == 3 &&
            static_cast<int32_t>(owner->parent->evaluatorObject->Slot14(static_cast<uint32_t>(firstArgument),
                                                                        static_cast<uint32_t>(code))) < 3) {
            SendNeedMessage(*owner->parent->evaluatorObject, code, mode);
            return false;
        }
    }

    if (secondArgument != 3 || limitAt4C == 0)
        return true;
    if (static_cast<int32_t>(owner->parent->evaluatorObject->Slot14(static_cast<uint32_t>(firstArgument),
                                                                    static_cast<uint32_t>(limitAt4C))) >= 3)
        return true;

    static const int32_t kNeededCodes[3] = {0xB, 0x18, 9};
    for (int32_t i = 0; i < 3; ++i) {
        if (static_cast<int32_t>(owner->parent->evaluatorObject->Slot36(static_cast<uint32_t>(kNeededCodes[i]))) > 0)
            SendNeedMessage(*owner->parent->evaluatorObject, kNeededCodes[i], mode);
    }
    return true;
}

/* ---- thunks: original calling convention and ret N ---- */

bool CC_THISCALL S4R_EcoModeTask_Step(EcoModeTask *self)
{
    const bool result = self->Step();
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_EcoModeTask_CheckSupply(EcoModeTask *self)
{
    const bool result = self->CheckSupply();
    S4R_NO_TAIL_JUMP();
    return result;
}

} /* namespace engine::economyai */
