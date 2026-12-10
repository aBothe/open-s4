/*
 * CAIAgentDarkTribeDarkGardeners.cpp - CAIAgentDarkTribeDarkGardeners (CAIAgentDarkTribeDarkGardeners.hpp), the dark
 * gardeners agent of the Dark Tribe's AI (vtable 0x5F7238). Rebuilt: the deleting destructor (0x5113C0) and the body
 * (0x5113E0). The constructor is inline in 0x511040 (original), so it is not rebuilt.
 */
#include "s4.h"
#include "game/ai/CAIAgent.hpp"
#include "game/ai/CAIAgentDarkTribeDarkGardeners.hpp"

using game::ai::CAIAgent;
using game::ai::CAIAgentDarkTribeDarkGardeners;

/* 0x5113E0 (ret 0): the body. The original jumps to the base body (0x5030F0); the same call here. */
void CC_THISCALL S4R_CAIAgentDarkTribeDarkGardeners_DtorBody(CAIAgentDarkTribeDarkGardeners *self)
{
    S4R_CAIAgent_DtorBody(self);
}

/* 0x5113C0 (ret 4): the deleting destructor (slot 0): the body, then the free (0x5AFEF6) when the flag's bit 0 is set. */
CAIAgentDarkTribeDarkGardeners *CC_THISCALL S4R_CAIAgentDarkTribeDarkGardeners_DeletingDtor(CAIAgentDarkTribeDarkGardeners *self, uint32_t flags)
{
    S4R_CAIAgentDarkTribeDarkGardeners_DtorBody(self);
    if (flags & 1)
        game_delete(self);
    return self;
}
