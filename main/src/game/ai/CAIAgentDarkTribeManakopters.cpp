/**
 * @file CAIAgentDarkTribeManakopters.cpp
 * @brief CAIAgentDarkTribeManakopters
 * @details
 *   `src/game/ai/CAIAgentDarkTribeManakopters.cpp` (with `CAIAgentDarkTribeManakopters.hpp`)
 *   the Dark Tribe's manakopters agent (vtable 0x5F71D8). Constructor inline in 0x511040 (store at 0x511119). Rebuilt: the deleting destructor (0x511490), the body (0x5114B0) and the tick (slot 1, 0x511480: the original stub `mov eax, 1; ret 8`, rebuilt as the same stub; BUGS.md 113). Load and Save are the base's. Checked: build, checkrets, the seed check (84 of 84), in game: dark02 (the stub is called).
 */

/*
 * CAIAgentDarkTribeManakopters.cpp - CAIAgentDarkTribeManakopters (CAIAgentDarkTribeManakopters.hpp), the manakopters agent
 * of the Dark Tribe's AI (vtable 0x5F71D8). Rebuilt: the deleting destructor (0x511490), the body (0x5114B0) and the tick
 * (slot 1, 0x511480). The constructor is inline in 0x511040 (original), so it is not rebuilt.
 *
 * The original tick at 0x511480 is a stub: "mov eax, 1; ret 8" (the bytes after it are padding). The rebuilt stub returns 1 as
 * well, so the agent does nothing and returns 1 (unlike the thieves' tick, which returns 0; see BUGS.md).
 */
#include "s4.h"
#include "game/ai/CAIAgent.hpp"
#include "game/ai/CAIAgentDarkTribeManakopters.hpp"

using game::ai::CAIAgent;
using game::ai::CAIAgentDarkTribeManakopters;

/* 0x5114B0 (ret 0): the body. The original jumps to the base body (0x5030F0); the same call here. */
void CC_THISCALL S4R_CAIAgentDarkTribeManakopters_DtorBody(CAIAgentDarkTribeManakopters *self)
{
    S4R_CAIAgent_DtorBody(self);
}

/* 0x511490 (ret 4): the deleting destructor (slot 0): the body, then the free (0x5AFEF6) when the flag's bit 0 is set. */
CAIAgentDarkTribeManakopters *CC_THISCALL S4R_CAIAgentDarkTribeManakopters_DeletingDtor(CAIAgentDarkTribeManakopters *self, uint32_t flags)
{
    S4R_CAIAgentDarkTribeManakopters_DtorBody(self);
    if (flags & 1)
        game_delete(self);
    return self;
}

/* 0x511480 (slot 1, ret 8, thiscall): the original stub, mov eax, 1; ret 8. The arguments are not read. */
uint32_t CC_THISCALL S4R_CAIAgentDarkTribeManakopters_Tick(CAIAgentDarkTribeManakopters *self, uint32_t arg1, uint32_t arg2)
{
    (void)self;
    (void)arg1;
    (void)arg2;
    return 1;
}
