/* game/ai/CAIAgentDarkTribeRecruitment.hpp - CAIAgentDarkTribeRecruitment (RTTI name, vtable 0x5F7208): the recruitment agent of
   the Dark Tribe's AI. Its constructor is stored inline in the original function 0x511040 (the vtable store at 0x5110D9), so
   it is not rebuilt. Its deleting destructor (slot 0, 0x511420) and body (0x511440, a jump to the base body) are rebuilt.
   Its tick (slot 1, 0x504640) is not rebuilt yet; Load and Save (slots 3 and 4) are the base's. Namespace game::ai. */
#ifndef S4R_CAIAGENTDARKTRIBERECRUITMENT_HPP
#define S4R_CAIAGENTDARKTRIBERECRUITMENT_HPP

#include "msvc6.h"
#include "game/ai/CAIAgent.hpp"

namespace game::ai {
class CAIAgentDarkTribeRecruitment : public CAIAgent {
};
}

/* hook entry points (CAIAgentDarkTribeRecruitment.cpp; thiscall) */
game::ai::CAIAgentDarkTribeRecruitment *CC_THISCALL S4R_CAIAgentDarkTribeRecruitment_DeletingDtor(game::ai::CAIAgentDarkTribeRecruitment *self, uint32_t flags); /* 0x511420 (slot 0, ret 4) */
void CC_THISCALL S4R_CAIAgentDarkTribeRecruitment_DtorBody(game::ai::CAIAgentDarkTribeRecruitment *self);                  /* 0x511440 (ret 0) */

#endif
