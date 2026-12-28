/* game/ai/CAIAgentRecruitment.hpp - CAIAgentRecruitment (RTTI name, vtable 0x5F5D88): the recruitment agent of a player's AI.
   Its constructor is at 0x5066A0 (original). Rebuilt: the deleting destructor (slot 0, 0x5066C0), the body (0x5066E0, a jump
   to the base body 0x5030F0) and the tick (slot 1, 0x5066F0: the owner's player record, a candidate count, the game's LCG and a
   switch on the player's value; it posts events through 0x5096E0 with the candidates' predicate 0x5089C0). Load and Save are the
   base's. Namespace game::ai. */
#ifndef S4R_CAIAGENTRECRUITMENT_HPP
#define S4R_CAIAGENTRECRUITMENT_HPP

#include "msvc6.h"
#include "game/ai/agents/CAIAgent.hpp"

namespace game::ai::sectors {
class CAINormalSectorAI;
}

namespace game::ai::agents {
class CAIAgentRecruitment : public CAIAgent {
public:
    sectors::CAINormalSectorAI *owner;  /* +0x24: the sector AI the agent belongs to; 0 until 0x513260 or 0x511850 sets it */
    uint32_t field28;                   /* +0x28: zeroed by the constructor (0x5066A0); its use is not known yet */


    /* the functions; the hook thunks S4R_CAIAgentRecruitment_* below call these */
    CAIAgentRecruitment *Ctor();  /* 0x5066A0 (thiscall, no arguments; ret 0; returns this): the constructor */
    void DtorBody();  /* 0x5066E0 (ret 0) */
    CAIAgentRecruitment *DeletingDtor(uint32_t flags);  /* 0x5066C0 (slot 0, ret 4) */
    uint32_t Tick(uint32_t now, uint32_t budget);  /* 0x5066F0 (slot 1, ret 8) */
};
}

/* hook entry points (the rebuilt code of CAIAgentRecruitment.cpp; thiscall) */
game::ai::agents::CAIAgentRecruitment *CC_THISCALL S4R_CAIAgentRecruitment_Ctor(game::ai::agents::CAIAgentRecruitment *self); /* 0x5066A0 (ret 0) */
game::ai::agents::CAIAgentRecruitment *CC_THISCALL S4R_CAIAgentRecruitment_DeletingDtor(game::ai::agents::CAIAgentRecruitment *self, uint32_t flags); /* 0x5066C0 (slot 0, ret 4) */
void CC_THISCALL S4R_CAIAgentRecruitment_DtorBody(game::ai::agents::CAIAgentRecruitment *self);                                              /* 0x5066E0 (ret 0) */
uint32_t CC_THISCALL S4R_CAIAgentRecruitment_Tick(game::ai::agents::CAIAgentRecruitment *self, uint32_t now, uint32_t budget);              /* 0x5066F0 (slot 1, ret 8) */

static_assert(offsetof(game::ai::agents::CAIAgentRecruitment, owner) == 0x24, "CAIAgentRecruitment layout");
static_assert(offsetof(game::ai::agents::CAIAgentRecruitment, field28) == 0x28, "CAIAgentRecruitment layout");

#endif
