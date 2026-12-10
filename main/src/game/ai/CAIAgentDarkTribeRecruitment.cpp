/*
 * CAIAgentDarkTribeRecruitment.cpp - CAIAgentDarkTribeRecruitment (CAIAgentDarkTribeRecruitment.hpp), the recruitment agent
 * of the Dark Tribe's AI (vtable 0x5F7208). Rebuilt: the deleting destructor (0x511420) and the body (0x511440). The
 * constructor is inline in 0x511040 (original), so it is not rebuilt.
 */
#include "s4.h"
#include "game/ai/CAIAgent.hpp"
#include "game/ai/CAIAgentDarkTribeRecruitment.hpp"

using game::ai::CAIAgentDarkTribeRecruitment;

/* 0x511440 (ret 0): the body. The original jumps to the base body (0x5030F0); the same call here. */
void CC_THISCALL S4R_CAIAgentDarkTribeRecruitment_DtorBody(CAIAgentDarkTribeRecruitment *self)
{
    S4R_CAIAgent_DtorBody(self);
}

/* 0x511420 (ret 4): the deleting destructor (slot 0): the body, then the free (0x5AFEF6) when the flag's bit 0 is set. */
CAIAgentDarkTribeRecruitment *CC_THISCALL S4R_CAIAgentDarkTribeRecruitment_DeletingDtor(CAIAgentDarkTribeRecruitment *self, uint32_t flags)
{
    S4R_CAIAgentDarkTribeRecruitment_DtorBody(self);
    if (flags & 1)
        game_delete(self);
    return self;
}
