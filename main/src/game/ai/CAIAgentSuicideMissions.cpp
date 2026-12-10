/*
 * CAIAgentSuicideMissions.cpp - CAIAgentSuicideMissions (CAIAgentSuicideMissions.hpp), the suicide missions agent (vtable
 * 0x5F7384). Rebuilt: the deleting destructor (0x512BA0) and the body (0x512BC0, a jump to the base body). The constructor
 * is inline in the owner's constructor (original); the tick (slot 1, 0x5064D0) is not rebuilt yet.
 */
#include "s4.h"
#include "game/ai/CAIAgent.hpp"
#include "game/ai/CAIAgentSuicideMissions.hpp"

using game::ai::CAIAgentSuicideMissions;

/* 0x512BC0 (ret 0): the body. The original jumps to the base body (0x5030F0). */
void CC_THISCALL S4R_CAIAgentSuicideMissions_DtorBody(CAIAgentSuicideMissions *self)
{
    S4R_CAIAgent_DtorBody(self);
}

/* 0x512BA0 (ret 4): the deleting destructor (slot 0): the body, then the free (0x5AFEF6) when the flag's bit 0 is set. */
CAIAgentSuicideMissions *CC_THISCALL S4R_CAIAgentSuicideMissions_DeletingDtor(CAIAgentSuicideMissions *self, uint32_t flags)
{
    S4R_CAIAgentSuicideMissions_DtorBody(self);
    if (flags & 1)
        game_delete(self);
    return self;
}
