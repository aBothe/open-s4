/* game/ai/CAIAgentRecruitment.hpp - CAIAgentRecruitment (RTTI name, vtable 0x5F5D88): the recruitment agent of a player's AI.
   Its constructor is at 0x5066A0 (original). Rebuilt: the deleting destructor (slot 0, 0x5066C0) and the body (0x5066E0, a jump
   to the base body 0x5030F0). Not rebuilt yet: the tick (slot 1, 0x5066F0, real logic, calls 0x508AF0), Load and Save (the base's).
   Namespace game::ai. */
#ifndef S4R_CAIAGENTRECRUITMENT_HPP
#define S4R_CAIAGENTRECRUITMENT_HPP

#include "msvc6.h"
#include "game/ai/CAIAgent.hpp"

namespace game::ai {
class CAIAgentRecruitment : public CAIAgent {
};
}

/* hook entry points (the rebuilt code of CAIAgentRecruitment.cpp; thiscall) */
game::ai::CAIAgentRecruitment *CC_THISCALL S4R_CAIAgentRecruitment_DeletingDtor(game::ai::CAIAgentRecruitment *self, uint32_t flags); /* 0x5066C0 (slot 0, ret 4) */
void CC_THISCALL S4R_CAIAgentRecruitment_DtorBody(game::ai::CAIAgentRecruitment *self);                                              /* 0x5066E0 (ret 0) */

#endif
