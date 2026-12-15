/*
 * CAIEvaluationTable.cpp - the per-player evaluation records of the AI; see CAIEvaluationTable.hpp.
 */
#include "s4.h"
#include "game/ai/CAIEvaluationTable.hpp"

#define g_aiPlayerCount  GAME_VAR(int, 0x008076D0)  /* the number of players; the loop runs 1..count */

/* 0x50A4E0 (ret 4, thiscall: the player's entry, the player index): the evaluation of one player, not rebuilt */
#define FUN_0050A4E0_EvaluatePlayer ((void (CC_THISCALL *)(game::ai::CAIEvaluationTable::Entry *, int))0x0050A4E0)

namespace game::ai {

/* 0x50A490 */
void CAIEvaluationTable::Entry::Reset()
{
    for (uint32_t &value : values)
        value = 0;
}

/* 0x50AA80 */
void CAIEvaluationTable::Reset()
{
    for (Entry &entry : entries)
        entry.Reset();
}

/* 0x50AAA0 */
void CAIEvaluationTable::EvaluateAll()
{
    Reset();
    int count = g_aiPlayerCount;
    for (int player = 1; player <= count; player++)
        FUN_0050A4E0_EvaluatePlayer(&entries[player], player);
}

void CC_THISCALL S4R_CAIEvaluationTable_EntryReset(CAIEvaluationTable::Entry *self) { self->Reset(); }
void CC_THISCALL S4R_CAIEvaluationTable_Reset(CAIEvaluationTable *self) { self->Reset(); }
void CC_THISCALL S4R_CAIEvaluationTable_EvaluateAll(CAIEvaluationTable *self) { self->EvaluateAll(); }

}
