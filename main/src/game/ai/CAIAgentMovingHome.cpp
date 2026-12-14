/**
 * @file CAIAgentMovingHome.cpp
 * @brief CAIAgentMovingHome (namespace game::ai)
 * @details
 *   the deleting destructor 0x512BD0 and the body 0x512BF0 (jump to 0x5030F0). The tick (slot 1, 0x506580) is still original.
 */

/*
 * CAIAgentMovingHome.cpp - CAIAgentMovingHome (CAIAgentMovingHome.hpp), the moving-home agent (vtable 0x5F739C). Rebuilt:
 * the deleting destructor (0x512BD0) and the body (0x512BF0). The constructor and the tick are original.
 */
#include "s4.h"
#include "game/ai/CAIAgent.hpp"
#include "game/ai/CAIAgentMovingHome.hpp"

using game::ai::CAIAgentMovingHome;

/* 0x512BF0 (ret 0): the body. The original jumps to the base body (0x5030F0). */
void CC_THISCALL S4R_CAIAgentMovingHome_DtorBody(CAIAgentMovingHome *self)
{
    S4R_CAIAgent_DtorBody(self);
}

/* 0x512BD0 (ret 4): the deleting destructor (slot 0): the body, then the free (0x5AFEF6) when the flag's bit 0 is set. */
CAIAgentMovingHome *CC_THISCALL S4R_CAIAgentMovingHome_DeletingDtor(CAIAgentMovingHome *self, uint32_t flags)
{
    S4R_CAIAgentMovingHome_DtorBody(self);
    if (flags & 1)
        game_delete(self);
    return self;
}
