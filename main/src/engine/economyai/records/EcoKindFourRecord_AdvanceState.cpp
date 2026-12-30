/*
 * EcoKindFourRecord_AdvanceState.cpp - 0x19805CD0, slot 5 of EcoKindFourRecord. The function steps the state through 1..4 and
 * reads the kind 3 record of the owner (an EcoGoalSlots object, 0x19803590 on it). The jump table of the listing (0x19805DDC)
 * maps state - 1 to the four cases.
 */
#include <stdint.h>
#include "msvc6.h"
#include "engine/economyai/records/EcoKindFourRecord.hpp"
#include "engine/economyai/sector/EcoSectorStorage.hpp"
#include "engine/economyai/planning/EcoGoalSlots.hpp"

namespace engine::economyai {

namespace {

/* the record kind of EcoGoalSlots */
constexpr int32_t kGoalSlotsRecordKind = 3;

/* the value that the goal slots are asked for (0x19803590 with clearSlot 1) */
constexpr int32_t kGoalSlotsValue = 0x2E;

} /* namespace */

/* 0x19805CD0 (thiscall, no arguments; ret 0; returns al):
 *   goalSlots = owner.FindRecordByKind(3)  (0x1980B8B0; always called first)
 *   switch (state) with the jump table of 0x19805DDC:
 *     1: value38 == 1 -> state = 2; value38 == 2 -> state = 1; storedValue = 0; return true
 *     2: value38 == 1 -> state = 3; value38 == 2 -> state = 1; storedValue = 0; return true
 *     3: if goalSlots.RemoveFromFiveSlots(0x2E, 1) then value38 = 1;
 *        value38 == 2 -> state = 1; value38 == 1 -> state = 4; storedValue = 0; return true
 *     4: if goalSlots.RemoveFromFiveSlots(0x2E, 1) then value38 = 1;
 *        value38 == 1 or 2 -> state = 1; storedValue = 0; return true
 *   default (no case returned): if storedValue != 0 and owner.FindRecordById(storedValue) == NULL, value38 = 1; return false. */
bool EcoKindFourRecord::TryStart()
{
    EcoSectorRecord *goalSlotsRecord = owner->FindRecordByKind(kGoalSlotsRecordKind);

    switch (state) {
    case 1:
        if (value38 == 1) {
            state = 2;
            storedValue = 0;
            return true;
        }
        if (value38 == 2) {
            state = 1;
            storedValue = 0;
            return true;
        }
        break;
    case 2:
        if (value38 == 1) {
            storedValue = 0;
            state = 3;
            return true;
        }
        if (value38 == 2) {
            storedValue = 0;
            state = 1;
            return true;
        }
        break;
    case 3:
        if (static_cast<EcoGoalSlots *>(goalSlotsRecord)->RemoveFromFiveSlots(kGoalSlotsValue, 1))
            value38 = 1;
        if (value38 == 2) {
            storedValue = 0;
            state = 1;
            return true;
        }
        if (value38 == 1) {
            storedValue = 0;
            state = 4;
            return true;
        }
        break;
    case 4:
        if (static_cast<EcoGoalSlots *>(goalSlotsRecord)->RemoveFromFiveSlots(kGoalSlotsValue, 1))
            value38 = 1;
        if (value38 == 1 || value38 == 2) {
            storedValue = 0;
            state = 1;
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

} /* namespace engine::economyai */
