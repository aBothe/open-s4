/*
 * CAIAgentIntruderCombat.cpp - CAIAgentIntruderCombat (CAIAgentIntruderCombat.hpp), the intruder combat agent (vtable
 * 0x5F5D58). Rebuilt: the constructor (0x505A60), the deleting destructor (0x505A80) and the body (0x505AA0, a jump to
 * the base body). The tick (slot 1, 0x505AB0) is not rebuilt yet. Load and Save are the base's (CAIAgent.cpp).
 */
#include "s4.h"
#include "game/ai/CAIAgent.hpp"
#include "game/ai/CAIAgentIntruderCombat.hpp"

using game::ai::CAIAgent;
using game::ai::CAIAgentIntruderCombat;

#define AI_VTABLE_CAIAGENTINTRUDERCOMBAT ((const void *)0x005F5D58)
#define AI_INTRUDER_NAME                 ((const char *)0x0065E978)   /* 'intruder combat' */

/* 0x505A60 (ret 0): the constructor (thiscall, no arguments). The base constructor stores the base vtable first, so this
   one stores its own vtable next; the owner and the field at +0x28 start at zero. */
CAIAgentIntruderCombat *CC_THISCALL S4R_CAIAgentIntruderCombat_Ctor(CAIAgentIntruderCombat *self)
{
    S4R_CAIAgent_Ctor(self, AI_INTRUDER_NAME);
    self->vtable = AI_VTABLE_CAIAGENTINTRUDERCOMBAT;
    self->owner = nullptr;
    self->reserved28 = 0;
    return self;
}

/* 0x505AA0 (ret 0): the body. The original jumps to the base body (0x5030F0). */
void CC_THISCALL S4R_CAIAgentIntruderCombat_DtorBody(CAIAgentIntruderCombat *self)
{
    S4R_CAIAgent_DtorBody(self);
}

/* 0x505A80 (ret 4): the deleting destructor (slot 0): the body, then the free (0x5AFEF6) when the flag's bit 0 is set. */
CAIAgentIntruderCombat *CC_THISCALL S4R_CAIAgentIntruderCombat_DeletingDtor(CAIAgentIntruderCombat *self, uint32_t flags)
{
    S4R_CAIAgentIntruderCombat_DtorBody(self);
    if (flags & 1)
        game_delete(self);
    return self;
}
