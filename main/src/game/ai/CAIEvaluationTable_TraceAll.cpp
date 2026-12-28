/**
 * @file CAIEvaluationTable_TraceAll.cpp
 * @brief CAIEvaluationTable::TraceAllTotals (0x50AAD0)
 * @details
 *   0x50AAD0 (thiscall, no arguments; ret 0): the highest player (0x8076D0) is read once. For each player p from 1 to it:
 *   S4R_AILog with the game's string at 0x6829C4 (one argument), S4R_AILog ("Player %i evaluation...", p), then the
 *   entry p's TraceTotals (0x50A550). The entry of p is at this + 0x58 * p.
 */
#include "engine/ExeImage.hpp"
#include "game/ai/CAIEvaluationTable.hpp"
#include "game/ai/AILog.hpp"
#include "game/PlayerTeams.hpp"

namespace game::ai {

/* 0x50AAD0 (thiscall, no arguments; ret 0) */
void CAIEvaluationTable::TraceAllTotals() const
{
    const int32_t highestPlayer = game::PlayerTeams::HighestPlayer();
    for (int32_t player = 1; player <= highestPlayer; ++player) {
        S4R_AILog(reinterpret_cast<const char *>(EXE_ADDRESS(0x006829C4)));
        S4R_AILog("Player %i evaluation...", player);
        entries[player].TraceTotals();
    }
}

/* 0x50AAD0 (thiscall, no arguments; ret 0): the hook entry */
void CC_THISCALL S4R_CAIEvaluationTable_TraceAllTotals_50AAD0(const CAIEvaluationTable *self)
{
    self->TraceAllTotals();
    S4R_NO_TAIL_JUMP();
}

} /* namespace game::ai */
