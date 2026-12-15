/**
 * @file CAIAgentEvaluation.cpp
 * @brief CAIAgentEvaluation
 * @details
 *   `src/game/ai/CAIAgentEvaluation.cpp` (with `CAIAgentEvaluation.hpp`)
 *   the player evaluation agent (vtable 0x5F5C54), the sub-object of the AI manager at +0x5C (0x2C bytes: index +0x24, entries +0x28, 0x58 bytes per player). Rebuilt: the constructor (0x505440, called by the rebuilt CAIMain constructor), the deleting destructor (0x505470), the body (0x505490) and the tick (slot 1, 0x5054A0: the next player, the per-player evaluation, and "Evaluating player %i" in the second sync trace ring 0x65D58C). Load and Save are the base's (slots 3 and 4). Original, the boundary: the per-player evaluation 0x50A4E0 (called with the entry and the player). Checked (2026-12-10): checkrets (0 mismatches of 1158 hooks); the Romans 1 seed trace identical with the family's 13 hooks left out (7 of 7 lines); the mutation of the tick (the per-player call left out) changed no seed line, so the seed does not see the evaluation; in game, Romans 1 with a temporary hit log (removed again): the constructor once, the tick 6 times in about 5 s; the destructor body and the deleting destructor were not reached.
 */

/*
 * CAIAgentEvaluation.cpp - CAIAgentEvaluation (CAIAgentEvaluation.hpp), the player evaluation agent (vtable 0x5F5C54),
 * the sub-object of the AI manager. Rebuilt: the constructor (0x505440), the deleting destructor (0x505470), the body
 * (0x505490, a jump to the base body) and the tick (slot 1, 0x5054A0). The per-player evaluation 0x50A4E0 stays original.
 * Load and Save are the base's (CAIAgent.cpp).
 */
#include "s4.h"
#include "game/ai/agents/CAIAgent.hpp"
#include "game/ai/agents/CAIAgentEvaluation.hpp"
#include "util/CTraceRing.hpp"

using game::ai::agents::CAIAgent;
using game::ai::agents::CAIAgentEvaluation;

#define AI_VTABLE_CAIAGENTEVALUATION ((const void *)0x005F5C54)
#define AI_EVAL_NAME                 ((const char *)0x0065E734)   /* 'player evaluation' */
#define AI_EVAL_TRACE_FORMAT         ((const char *)0x0065E748)   /* 'Evaluating player %i' */

#define g_evalPlayerLast  GAME_VAR(int, 0x008076D0)              /* the last player of the cycle (the save writes the same count) */

/* 0x50A4E0 (ret 4, thiscall: this = the player's entry, one argument: the player index): the per-player evaluation, not rebuilt */
#define FUN_0050A4E0_EvaluatePlayer ((void (CC_THISCALL *)(void *, uint32_t))0x0050A4E0)

namespace game::ai::agents {
/* 0x505440 (ret 4): the constructor (thiscall; the argument is the entries array). The base's constructor stores the
   base vtable first, so this one stores its own vtable after it (the original's order). The index starts at 1. */
CAIAgentEvaluation *CAIAgentEvaluation::Ctor(void *entries)
{
    S4R_CAIAgent_Ctor(this, AI_EVAL_NAME);
    this->vtable = AI_VTABLE_CAIAGENTEVALUATION;
    this->entries = static_cast<uint8_t *>(entries);
    this->index = 1;
    return this;
}
} /* namespace game::ai::agents */

CAIAgentEvaluation *CC_THISCALL S4R_CAIAgentEvaluation_Ctor(CAIAgentEvaluation *self, void *entries)
{
    return self->Ctor(entries);
}

namespace game::ai::agents {
/* 0x505490 (ret 0): the body. The original jumps to the base body (0x5030F0), which sets the base vtable and leaves the
   scheduler's list; the same call here. */
void CAIAgentEvaluation::DtorBody()
{
    S4R_CAIAgent_DtorBody(this);
}
} /* namespace game::ai::agents */

void CC_THISCALL S4R_CAIAgentEvaluation_DtorBody(CAIAgentEvaluation *self)
{
    self->DtorBody();
}

namespace game::ai::agents {
/* 0x505470 (ret 4): the deleting destructor (slot 0): the body, then the free (0x5AFEF6) when the flag's bit 0 is set. */
CAIAgentEvaluation *CAIAgentEvaluation::DeletingDtor(uint32_t flags)
{
    DtorBody();
    if (flags & 1)
        game_delete(this);
    return this;
}
} /* namespace game::ai::agents */

CAIAgentEvaluation *CC_THISCALL S4R_CAIAgentEvaluation_DeletingDtor(CAIAgentEvaluation *self, uint32_t flags)
{
    return self->DeletingDtor(flags);
}

namespace game::ai::agents {
/* 0x5054A0 (ret 8): slot 1, the tick. The index moves to the next player (wrapping to 1 past the last player), the
   entry of that player is evaluated (0x50A4E0), and "Evaluating player %i" is written to the second trace ring when
   it is on. Returns 0. The two stack arguments are not read by the original. */
uint32_t CAIAgentEvaluation::Tick(uint32_t arg1, uint32_t arg2)
{
    (void)arg1;
    (void)arg2;
    int next = static_cast<int>(this->index) + 1;
    this->index = static_cast<uint32_t>(next);
    if (next > g_evalPlayerLast)
        this->index = 1;
    /* the entry of the player: entries + 0x58 * index (the original computes it as base + 11 * index * 8) */
    FUN_0050A4E0_EvaluatePlayer(this->entries + 0x58 * this->index, this->index);

    if (util::STraceEntry *e = util::CTraceRing::Evaluation().Next()) {
        e->format = AI_EVAL_TRACE_FORMAT;
        e->a = this->index;
    }
    return 0;
}
} /* namespace game::ai::agents */

uint32_t CC_THISCALL S4R_CAIAgentEvaluation_Tick(CAIAgentEvaluation *self, uint32_t arg1, uint32_t arg2)
{
    return self->Tick(arg1, arg2);
}
