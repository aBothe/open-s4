/*
 * CAIEvaluationTable.cpp - the per-player evaluation records of the AI; see CAIEvaluationTable.hpp.
 */
#include "s4.h"
#include "game/ai/CAIEvaluationTable.hpp"
#include "game/CGameType.hpp"
#include "util/CTraceRing.hpp"

#define g_aiPlayerCount  GAME_VAR(int, 0x008076D0)  /* the number of players; the loop runs 1..count */

/* the parts of the per-player evaluation (0x50A4E0) that stay original: thiscall on the entry, one stack argument (the player), ret 4 */
#define FUN_0050A5C0_Part ((void (CC_THISCALL *)(void *, uint32_t))0x0050A5C0)
#define FUN_0050A690_Part ((void (CC_THISCALL *)(void *, uint32_t))0x0050A690)
#define FUN_0050A9B0_Part ((void (CC_THISCALL *)(void *, uint32_t))0x0050A9B0)
#define AI_EVAL_TICK_FORMAT ((const char *)0x0065ED70)  /* '==> Evaluation: AI_tick %u, seed 0x%08x, counter %u' */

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

/* 0x50A4E0 (ret 4): the tick of the game (0x7D8950) goes into values[0]; one line with the tick, the random seed and the draw
   count (CGameType::Current() +0x2C and +0x30) goes into the second trace ring when it is on; then the three original parts
   0x50A5C0, 0x50A690 and 0x50A9B0 run with this entry and the player. The original reads the game type after the ring write;
   the same order here. */
void CAIEvaluationTable::Entry::Evaluate(uint32_t player)
{
    values[0] = GAME_VAR(uint32_t, 0x007D8950);
    const uint32_t tick = values[0];
    const util::CRandom &random = game::CGameType::Current()->random;
    if (util::STraceEntry *e = util::CTraceRing::Evaluation().Next()) {
        e->format = AI_EVAL_TICK_FORMAT;
        e->a = tick;
        e->b = random.seed;
        e->c = random.counter;
    }
    FUN_0050A5C0_Part(this, player);
    FUN_0050A690_Part(this, player);
    FUN_0050A9B0_Part(this, player);
}

/* 0x50AAA0 */
void CAIEvaluationTable::EvaluateAll()
{
    Reset();
    int count = g_aiPlayerCount;
    for (int player = 1; player <= count; player++)
        entries[player].Evaluate(player);
}

void CC_THISCALL S4R_CAIEvaluationTable_EntryReset(CAIEvaluationTable::Entry *self) { self->Reset(); }
void CC_THISCALL S4R_CAIEvaluationTable_Reset(CAIEvaluationTable *self) { self->Reset(); }
void CC_THISCALL S4R_CAIEvaluationTable_EvaluateAll(CAIEvaluationTable *self) { self->EvaluateAll(); }

/* 0x50A4E0 (thiscall, one argument, ret 4) */
void CC_THISCALL S4R_CAIEvaluationTable_Entry_Evaluate_50A4E0(CAIEvaluationTable::Entry *self, uint32_t player)
{
    self->Evaluate(player);
    S4R_NO_TAIL_JUMP();
}

}
