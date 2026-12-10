/*
 * CAIAgentTowerOccupation.cpp - CAIAgentTowerOccupation (CAIAgentTowerOccupation.hpp), the tower occupation agent (vtable
 * 0x5F7354). Rebuilt: the deleting destructor (0x512B70) and the body (0x512B90, a jump to the base body). The constructor
 * is inline in the owner's constructor (original); the tick (slot 1, 0x506460) is not rebuilt yet.
 */
#include "s4.h"
#include "game/ai/CAIAgent.hpp"
#include "game/ai/CAIAgentTowerOccupation.hpp"

using game::ai::CAIAgentTowerOccupation;

/* 0x512B90 (ret 0): the body. The original jumps to the base body (0x5030F0). */
void CC_THISCALL S4R_CAIAgentTowerOccupation_DtorBody(CAIAgentTowerOccupation *self)
{
    S4R_CAIAgent_DtorBody(self);
}

/* 0x512B70 (ret 4): the deleting destructor (slot 0): the body, then the free (0x5AFEF6) when the flag's bit 0 is set. */
CAIAgentTowerOccupation *CC_THISCALL S4R_CAIAgentTowerOccupation_DeletingDtor(CAIAgentTowerOccupation *self, uint32_t flags)
{
    S4R_CAIAgentTowerOccupation_DtorBody(self);
    if (flags & 1)
        game_delete(self);
    return self;
}
