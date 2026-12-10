/*
 * CAIAgentThieves.cpp - CAIAgentThieves (CAIAgentThieves.hpp), the thieves agent (vtable 0x5F736C). Rebuilt: the deleting
 * destructor (0x512C90) and the body (0x512CB0, a jump to the base body). The constructor is inline in the owner's
 * constructor (original); the tick (slot 1, 0x506440) is not rebuilt yet.
 */
#include "s4.h"
#include "game/ai/CAIAgent.hpp"
#include "game/ai/CAIAgentThieves.hpp"

using game::ai::CAIAgentThieves;

/* 0x512CB0 (ret 0): the body. The original jumps to the base body (0x5030F0). */
void CC_THISCALL S4R_CAIAgentThieves_DtorBody(CAIAgentThieves *self)
{
    S4R_CAIAgent_DtorBody(self);
}

/* 0x512C90 (ret 4): the deleting destructor (slot 0): the body, then the free (0x5AFEF6) when the flag's bit 0 is set. */
CAIAgentThieves *CC_THISCALL S4R_CAIAgentThieves_DeletingDtor(CAIAgentThieves *self, uint32_t flags)
{
    S4R_CAIAgentThieves_DtorBody(self);
    if (flags & 1)
        game_delete(self);
    return self;
}
