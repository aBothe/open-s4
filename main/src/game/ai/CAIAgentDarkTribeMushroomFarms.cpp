/*
 * CAIAgentDarkTribeMushroomFarms.cpp - CAIAgentDarkTribeMushroomFarms (CAIAgentDarkTribeMushroomFarms.hpp), the mushroom
 * farms agent of the Dark Tribe's AI (vtable 0x5F7220). Rebuilt: the deleting destructor (0x5113F0) and the body (0x511410).
 * The constructor is inline in 0x511040 (original), so it is not rebuilt.
 */
#include "s4.h"
#include "game/ai/CAIAgent.hpp"
#include "game/ai/CAIAgentDarkTribeMushroomFarms.hpp"

using game::ai::CAIAgentDarkTribeMushroomFarms;

/* 0x511410 (ret 0): the body. The original jumps to the base body (0x5030F0); the same call here. */
void CC_THISCALL S4R_CAIAgentDarkTribeMushroomFarms_DtorBody(CAIAgentDarkTribeMushroomFarms *self)
{
    S4R_CAIAgent_DtorBody(self);
}

/* 0x5113F0 (ret 4): the deleting destructor (slot 0): the body, then the free (0x5AFEF6) when the flag's bit 0 is set. */
CAIAgentDarkTribeMushroomFarms *CC_THISCALL S4R_CAIAgentDarkTribeMushroomFarms_DeletingDtor(CAIAgentDarkTribeMushroomFarms *self, uint32_t flags)
{
    S4R_CAIAgentDarkTribeMushroomFarms_DtorBody(self);
    if (flags & 1)
        game_delete(self);
    return self;
}
