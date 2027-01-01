/**
 * @file CAIAgentEvalOffence.cpp
 * @brief CAIAgentEvalOffence
 * @details
 *   `src/game/ai/CAIAgentEvalOffence.cpp` (with `CAIAgentEvalOffence.hpp`)
 *   the offence evaluation agent (vtable 0x5F73E4), embedded in the player's AI object. Its constructor is inlined in the player's constructor (0x5127xx, original: the vtable store and the owner store are there), so it is not rebuilt and the object's size is not asserted. Fields: owner +0x24. Rebuilt: the deleting destructor (0x512C60), the body (0x512C80) and the tick (slot 1, 0x5057C0: the owner's offence evaluation). Load and Save are the base's (slots 3 and 4). Original, the boundary: the inline constructor and the offence evaluation 0x512530 (called). Checked (2026-12-10): checkrets (0 mismatches of 1158 hooks); the Romans 1 seed trace identical with the family's hooks left out (7 of 7 lines); in game (temporary hit log, removed again): the tick ran; the destructor body and the deleting destructor were not reached.
 */

/*
 * CAIAgentEvalOffence.cpp - CAIAgentEvalOffence (CAIAgentEvalOffence.hpp), the offence evaluation agent (vtable 0x5F73E4).
 * Rebuilt: the deleting destructor (0x512C60), the body (0x512C80, a jump to the base body) and the tick (slot 1,
 * 0x5057C0: calls the owner's offence evaluation 0x512530, original). The constructor is inlined in the player's
 * constructor and is not rebuilt. Load and Save are the base's.
 */
#include "msvc6.h"
#include "msvc6_heap.h"
#include "game/net/CNetGame.hpp"
#include "game/ai/agents/CAIAgent.hpp"
#include "game/ai/sectors/CAINormalSectorAI.hpp"
#include "game/ai/agents/CAIAgentEvalOffence.hpp"

using game::ai::agents::CAIAgentEvalOffence;

/* 0x512530 (ret 0, thiscall: this = the owner, the player's AI object): the offence evaluation, not rebuilt */

namespace game::ai::agents {
/* 0x512C80 (ret 0): the body. The original jumps to the base body (0x5030F0). */
void CAIAgentEvalOffence::DtorBody()
{
    S4R_CAIAgent_DtorBody(this);
}
} /* namespace game::ai::agents */

void CC_THISCALL S4R_CAIAgentEvalOffence_DtorBody(CAIAgentEvalOffence *self)
{
    self->DtorBody();
}

namespace game::ai::agents {
/* 0x512C60 (ret 4): the deleting destructor (slot 0): the body, then the free (0x5AFEF6) when the flag's bit 0 is set. */
CAIAgentEvalOffence *CAIAgentEvalOffence::DeletingDtor(uint32_t flags)
{
    DtorBody();
    if (flags & 1)
        game_delete(this);
    return this;
}
} /* namespace game::ai::agents */

CAIAgentEvalOffence *CC_THISCALL S4R_CAIAgentEvalOffence_DeletingDtor(CAIAgentEvalOffence *self, uint32_t flags)
{
    return self->DeletingDtor(flags);
}

namespace game::ai::agents {
/* 0x5057C0 (ret 8): slot 1, the tick. Runs the offence evaluation of the owner (0x512530) and returns 0. The two
   stack arguments are not read by the original. */
uint32_t CAIAgentEvalOffence::Tick(uint32_t now, uint32_t budget)
{
    (void)now;
    (void)budget;
    this->owner->CollectSectorObjects();
    return 0;
}
} /* namespace game::ai::agents */

uint32_t CC_THISCALL S4R_CAIAgentEvalOffence_Tick(CAIAgentEvalOffence *self, uint32_t now, uint32_t budget)
{
    const uint32_t result = self->Tick(now, budget);
    S4R_NO_TAIL_JUMP();
    return result;
}
