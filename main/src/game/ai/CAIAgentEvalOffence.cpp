/*
 * CAIAgentEvalOffence.cpp - CAIAgentEvalOffence (CAIAgentEvalOffence.hpp), the offence evaluation agent (vtable 0x5F73E4).
 * Rebuilt: the deleting destructor (0x512C60), the body (0x512C80, a jump to the base body) and the tick (slot 1,
 * 0x5057C0: calls the owner's offence evaluation 0x512530, original). The constructor is inlined in the player's
 * constructor and is not rebuilt. Load and Save are the base's.
 */
#include "s4.h"
#include "game/ai/CAIAgent.hpp"
#include "game/ai/CAIAgentEvalOffence.hpp"

using game::ai::CAIAgentEvalOffence;

/* 0x512530 (ret 0, thiscall: this = the owner, the player's AI object): the offence evaluation, not rebuilt */
#define FUN_00512530_OffenceEvaluation ((void (CC_THISCALL *)(void *))0x00512530)

/* 0x512C80 (ret 0): the body. The original jumps to the base body (0x5030F0). */
void CC_THISCALL S4R_CAIAgentEvalOffence_DtorBody(CAIAgentEvalOffence *self)
{
    S4R_CAIAgent_DtorBody(self);
}

/* 0x512C60 (ret 4): the deleting destructor (slot 0): the body, then the free (0x5AFEF6) when the flag's bit 0 is set. */
CAIAgentEvalOffence *CC_THISCALL S4R_CAIAgentEvalOffence_DeletingDtor(CAIAgentEvalOffence *self, uint32_t flags)
{
    S4R_CAIAgentEvalOffence_DtorBody(self);
    if (flags & 1)
        game_delete(self);
    return self;
}

/* 0x5057C0 (ret 8): slot 1, the tick. Runs the offence evaluation of the owner (0x512530) and returns 0. The two
   stack arguments are not read by the original. */
uint32_t CC_THISCALL S4R_CAIAgentEvalOffence_Tick(CAIAgentEvalOffence *self, uint32_t arg1, uint32_t arg2)
{
    (void)arg1;
    (void)arg2;
    FUN_00512530_OffenceEvaluation(self->owner);
    return 0;
}
