/*
 * EcoKindFourRecord_AdvanceState.cpp - EcoKindFourRecord::AdvanceState (0x19805CD0), vtable 0x198161AC slot 5. The name is a guess:
 * the function steps the state key30 through 1..4 and reads the kind 3 record of the owner, which the original calls as an
 * EcoGoalSlots object (0x19803590 on that record). The jump table of the listing (0x19805DDC) maps key30 - 1 to the four cases.
 */
#include <stdint.h>
#include "msvc6.h"
#include "engine/economyai/records/EcoKindFourRecord.hpp"
#include "engine/economyai/sector/EcoSectorStorage.hpp"
#include "engine/economyai/planning/EcoGoalSlots.hpp"

namespace engine::economyai {

namespace {

/* the owner's kind of the record that is an EcoGoalSlots object (guess: the scans of kind 3 are the goal slots) */
constexpr int32_t kGoalSlotsRecordKind = 3;

/* the value that the goal slots are asked for (0x19803590 with clearSlot 1) */
constexpr int32_t kGoalSlotsValue = 0x2E;

} /* namespace */

/* 0x19805CD0 (thiscall, no arguments; ret 0; returns al):
 *   goalSlots = owner.FindRecordByKind(3)  (0x1980B8B0; always called first)
 *   switch (key30) with the jump table of 0x19805DDC:
 *     1: value38 == 1 -> key30 = 2; value38 == 2 -> key30 = 1; storedValue = 0; return true
 *     2: value38 == 1 -> key30 = 3; value38 == 2 -> key30 = 1; storedValue = 0; return true
 *     3: if goalSlots.RemoveFromFiveSlots(0x2E, 1) then value38 = 1;
 *        value38 == 2 -> key30 = 1; value38 == 1 -> key30 = 4; storedValue = 0; return true
 *     4: if goalSlots.RemoveFromFiveSlots(0x2E, 1) then value38 = 1;
 *        value38 == 1 or 2 -> key30 = 1; storedValue = 0; return true
 *   default (no case returned): if storedValue != 0 and owner.FindRecordById(storedValue) == NULL, value38 = 1; return false. */
bool EcoKindFourRecord::AdvanceState()
{
    EcoSectorRecord *goalSlotsRecord = owner->FindRecordByKind(kGoalSlotsRecordKind);

    switch (key30) {
    case 1:
        if (value38 == 1) {
            key30 = 2;
            storedValue = 0;
            return true;
        }
        if (value38 == 2) {
            key30 = 1;
            storedValue = 0;
            return true;
        }
        break;
    case 2:
        if (value38 == 1) {
            storedValue = 0;
            key30 = 3;
            return true;
        }
        if (value38 == 2) {
            storedValue = 0;
            key30 = 1;
            return true;
        }
        break;
    case 3:
        if (reinterpret_cast<EcoGoalSlots *>(goalSlotsRecord)->RemoveFromFiveSlots(kGoalSlotsValue, 1))
            value38 = 1;
        if (value38 == 2) {
            storedValue = 0;
            key30 = 1;
            return true;
        }
        if (value38 == 1) {
            storedValue = 0;
            key30 = 4;
            return true;
        }
        break;
    case 4:
        if (reinterpret_cast<EcoGoalSlots *>(goalSlotsRecord)->RemoveFromFiveSlots(kGoalSlotsValue, 1))
            value38 = 1;
        if (value38 == 1 || value38 == 2) {
            storedValue = 0;
            key30 = 1;
            return true;
        }
        break;
    default:
        break;
    }

    if (storedValue != 0 && owner->FindRecordById(storedValue) == nullptr)
        value38 = 1;
    return false;
}

bool CC_THISCALL S4R_EcoKindFourRecord_AdvanceState(EcoKindFourRecord *self)
{
    const bool result = self->AdvanceState();
    S4R_NO_TAIL_JUMP();
    return result;
}

} /* namespace engine::economyai */
