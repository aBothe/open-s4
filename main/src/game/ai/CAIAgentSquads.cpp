/*
 * CAIAgentSquads.cpp - CAIAgentSquads (CAIAgentSquads.hpp), the squad management agent (vtable 0x5F5F48). Rebuilt: the
 * constructor (0x506DD0), the deleting destructor (0x506DF0) and the body (0x506E10, a jump to the base body). The tick
 * (slot 1, 0x506F80) is not rebuilt yet. Load and Save are the base's (CAIAgent.cpp).
 */
#include "s4.h"
#include "game/ai/CAIAgent.hpp"
#include "game/ai/CAIAgentSquads.hpp"

using game::ai::CAIAgent;
using game::ai::CAIAgentSquads;

#define AI_VTABLE_CAIAGENTSQUADS ((const void *)0x005F5F48)
#define AI_SQUADS_NAME           ((const char *)0x0065EA50)   /* 'squad management' */

/* 0x506DD0 (ret 0): the constructor (thiscall, no arguments). The base constructor stores the base vtable first, so this
   one stores its own vtable next; the owner starts at zero. */
CAIAgentSquads *CC_THISCALL S4R_CAIAgentSquads_Ctor(CAIAgentSquads *self)
{
    S4R_CAIAgent_Ctor(self, AI_SQUADS_NAME);
    self->vtable = AI_VTABLE_CAIAGENTSQUADS;
    self->owner = nullptr;
    return self;
}

/* 0x506E10 (ret 0): the body. The original jumps to the base body (0x5030F0). */
void CC_THISCALL S4R_CAIAgentSquads_DtorBody(CAIAgentSquads *self)
{
    S4R_CAIAgent_DtorBody(self);
}

/* 0x506DF0 (ret 4): the deleting destructor (slot 0): the body, then the free (0x5AFEF6) when the flag's bit 0 is set. */
CAIAgentSquads *CC_THISCALL S4R_CAIAgentSquads_DeletingDtor(CAIAgentSquads *self, uint32_t flags)
{
    S4R_CAIAgentSquads_DtorBody(self);
    if (flags & 1)
        game_delete(self);
    return self;
}
