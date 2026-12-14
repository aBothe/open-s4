/**
 * @file CAIAgentRecruitment.cpp
 * @brief CAIAgentRecruitment (namespace game::ai)
 * @details
 *   the deleting destructor 0x5066C0 and the body 0x5066E0 (jump to the base body 0x5030F0). The tick (slot 1, 0x5066F0) is still original.
 */

/*
 * CAIAgentRecruitment.cpp - CAIAgentRecruitment (CAIAgentRecruitment.hpp), the recruitment agent (vtable 0x5F5D88). Rebuilt:
 * the deleting destructor (0x5066C0) and the body (0x5066E0). The constructor and the tick are original.
 */
#include "s4.h"
#include "game/ai/CAIAgent.hpp"
#include "game/ai/CAIAgentRecruitment.hpp"

using game::ai::CAIAgentRecruitment;

/* 0x5066E0 (ret 0): the body. The original jumps to the base body (0x5030F0). */
void CC_THISCALL S4R_CAIAgentRecruitment_DtorBody(CAIAgentRecruitment *self)
{
    S4R_CAIAgent_DtorBody(self);
}

/* 0x5066C0 (ret 4): the deleting destructor (slot 0): the body, then the free (0x5AFEF6) when the flag's bit 0 is set. */
CAIAgentRecruitment *CC_THISCALL S4R_CAIAgentRecruitment_DeletingDtor(CAIAgentRecruitment *self, uint32_t flags)
{
    S4R_CAIAgentRecruitment_DtorBody(self);
    if (flags & 1)
        game_delete(self);
    return self;
}
