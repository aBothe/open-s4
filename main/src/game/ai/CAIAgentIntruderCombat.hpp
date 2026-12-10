/* game/ai/CAIAgentIntruderCombat.hpp - CAIAgentIntruderCombat (RTTI name, vtable 0x5F5D58): the intruder combat agent of a
   player's AI. Its constructor (0x505A60, rebuilt) is called by the player's AI constructor (0x512650, original) with the
   name "intruder combat"; its owner (+0x24) is that player's AI object. Its tick (slot 1, 0x505AB0) is not rebuilt yet.
   Load and Save are the base's (slots 3 and 4). Namespace game::ai. */
#ifndef S4R_CAIAGENTINTRUDERCOMBAT_HPP
#define S4R_CAIAGENTINTRUDERCOMBAT_HPP

#include "msvc6.h"
#include "game/ai/CAIAgent.hpp"

namespace game::ai {
class CAIAgentIntruderCombat : public CAIAgent {
public:
    void           *owner;           /* +0x24: the player's AI object; zeroed by the constructor */
    uint32_t        reserved28;      /* +0x28: zeroed by the constructor; not read by the rebuilt code */
};
}

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(offsetof(game::ai::CAIAgentIntruderCombat, owner) == 0x24, "CAIAgentIntruderCombat layout");
static_assert(offsetof(game::ai::CAIAgentIntruderCombat, reserved28) == 0x28, "CAIAgentIntruderCombat layout");
#pragma clang diagnostic pop

/* hook entry points (the rebuilt code of CAIAgentIntruderCombat.cpp; thiscall) */
game::ai::CAIAgentIntruderCombat *CC_THISCALL S4R_CAIAgentIntruderCombat_Ctor(game::ai::CAIAgentIntruderCombat *self);       /* 0x505A60 (ret 0) */
game::ai::CAIAgentIntruderCombat *CC_THISCALL S4R_CAIAgentIntruderCombat_DeletingDtor(game::ai::CAIAgentIntruderCombat *self, uint32_t flags); /* 0x505A80 (slot 0, ret 4) */
void CC_THISCALL S4R_CAIAgentIntruderCombat_DtorBody(game::ai::CAIAgentIntruderCombat *self);                                       /* 0x505AA0 (ret 0) */

#endif
