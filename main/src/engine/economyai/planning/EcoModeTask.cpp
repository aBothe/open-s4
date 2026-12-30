/*
 * EcoModeTask.cpp - EcoModeTask of EconomyAI.dll. Names are guesses (see the header). The destructor 0x19806050 only stores
 * the base vtable.
 */
#include "msvc6.h"
#include "engine/economyai/records/EcoProductionTable.hpp"
#include "engine/economyai/planning/EcoModeTask.hpp"
#include "engine/economyai/sector/EcoSectorStorage.hpp"
#include "engine/economyai/sector/EcoSectorParent.hpp"
#include "engine/economyai/sector/EcoStoragePointScoring.hpp"

namespace engine::economyai {

/* 0x19805F90 (thiscall, five arguments; ret 0x14; returns this):
 *   call 0x19802C90; +0x3C = fifth; +0x44 = +0x48 = fourth; +0x30 = second; +0x54 = mode; +0x10 = +0x14 = 2; +0x34 = 0;
 *   +0x38 = 1; +0x2C = first; +0x59, +0x40, +0x64, +0x65 = 0; vptr 0x198161C4; then the mode minus 0xE (unsigned) picks the
 *   limits: 0 and 1 -> 0x18; 2 and 4 -> 0xB; 3 -> 9; other -> 0; +0x50 = 0 in every case. */
EcoModeTask::EcoModeTask(int32_t firstArgument, int32_t secondArgument, int32_t mode, int32_t fourthArgument,
                         int32_t fifthArgument)
{
    this->fifthArgument = fifthArgument;
    this->fourthArgument = fourthArgument;
    fourthArgumentCopy = fourthArgument;
    this->secondArgument = secondArgument;
    this->mode = mode;
    kind = 2;
    subKind = 2;
    unmappedWordAt34 = 0;
    stepCounter = 1;
    this->firstArgument = firstArgument;
    byteAt59 = 0;
    productionValue = 0;
    isCollected = 0;
    isCounted = 0;

    const uint32_t modeIndex = static_cast<uint32_t>(mode) - 0xEu;
    int32_t limit = 0;
    if (modeIndex <= 4u) {
        switch (modeIndex) {
        case 0u:
        case 1u:
            limit = 0x18;
            break;
        case 2u:
        case 4u:
            limit = 0xB;
            break;
        case 3u:
            limit = 9;
            break;
        }
    }
    limitAt50 = 0;
    limitAt4C = limit;
}

/* 0x198068D0 (thiscall, no arguments; ret 0; returns al):
 *   if +0x30 == 1 return 1; else al = evaluator slot 76 (0x130) (firstArgument); if al is 0, +0x14 = 3; return al. */
bool EcoModeTask::IsReadyToStart()
{
    if (secondArgument == 1)
        return true;
    const uint8_t accepted = owner->parent->evaluatorObject->Slot76(static_cast<uint32_t>(firstArgument));
    if (accepted == 0)
        subKind = kExcludedSubKind;
    return accepted != 0;
}

/* 0x19806900 (thiscall, no arguments; ret 0; returns al):
 *   if +0x5C is 1 or 2: +0x20 = 0; +0x59 = 0; +0x68 -= 1; return (+0x68 < 1). Otherwise +0x68 = 5; return 0. */
bool EcoModeTask::TryStart()
{
    if (stateAt5C == 1 || stateAt5C == 2) {
        storedValue = 0;
        byteAt59 = 0;
        counterAt68 = counterAt68 - 1;
        return counterAt68 < 1;
    }
    counterAt68 = 5;
    return false;
}

/* 0x19806BC0 (thiscall, no arguments; ret 0; returns al):
 *   count = owner 0x1980EAC0 (mode, fourthArgument, 0, 1); if count >= 3 return 1. Otherwise the evaluator's slot 26 (0x68,
 *   stdcall) is called with firstArgument, +0x14 = 3 and return 0. */
bool EcoModeTask::CheckModeThreshold()
{
    const int32_t count = EcoStoragePointScoring::ScorePoint(*owner, mode, fourthArgument, 0, 1);
    if (count >= 3)
        return true;
    owner->parent->evaluatorObject->Slot26(static_cast<uint32_t>(firstArgument));
    subKind = kExcludedSubKind;
    return false;
}

/* 0x19806930 (thiscall, no arguments; ret 0; returns eax). The row of the production table for (kind, mode) (index
 * kind * 83 + mode into RowIndexTable) gives a record with the two dwords unknown30 and unknown34. For the modes 1 and 4..6 the
 * result is unknown30 + 2 * (distance * unknown34), where distance is that of the packed points at +0x44 and +0x48 (x low,
 * y high): the sum of the absolute differences when their signs differ, else the larger one. Other modes give unknown30. */
int32_t EcoModeTask::StateProductionValue() const
{
    const int32_t state = mode;
    const int32_t row = EcoProductionTable::RowIndexTable()[owner->kind * EcoProductionTable::kProductIdCount + state];
    const EcoProductionRecord &record = EcoProductionTable::Record(row);
    const bool distanceStates = state == 1 || (state > 3 && state <= 6);
    if (!distanceStates)
        return record.unknown30;

    const int32_t dx = (fourthArgumentCopy & 0xFFFF) - (fourthArgument & 0xFFFF);
    const int32_t dy = (fourthArgumentCopy >> 16) - (fourthArgument >> 16);
    const int32_t absoluteX = dx < 0 ? -dx : dx;
    const int32_t absoluteY = dy < 0 ? -dy : dy;
    const int32_t distance = (dx ^ dy) < 0 ? absoluteX + absoluteY : (absoluteX > absoluteY ? absoluteX : absoluteY);
    return static_cast<int32_t>(static_cast<uint32_t>(record.unknown30)
                                + 2u * static_cast<uint32_t>(distance) * static_cast<uint32_t>(record.unknown34));
}

} /* namespace engine::economyai */
