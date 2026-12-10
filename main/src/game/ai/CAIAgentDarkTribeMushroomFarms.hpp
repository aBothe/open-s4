/* game/ai/CAIAgentDarkTribeMushroomFarms.hpp - CAIAgentDarkTribeMushroomFarms (RTTI name, vtable 0x5F7220): the mushroom farms
   agent of the Dark Tribe's AI. Its constructor is stored inline in the original function 0x511040 (the vtable store at
   0x5110B9), so it is not rebuilt. Its deleting destructor (slot 0, 0x5113F0) and body (0x511410, a jump to the base body)
   are rebuilt. Its tick (slot 1, 0x505130) is not rebuilt yet; Load and Save (slots 3 and 4) are the base's.
   Namespace game::ai. */
#ifndef S4R_CAIAGENTDARKTRIBEMUSHROOMFARMS_HPP
#define S4R_CAIAGENTDARKTRIBEMUSHROOMFARMS_HPP

#include "msvc6.h"
#include "game/ai/CAIAgent.hpp"

namespace game::ai {
class CAIAgentDarkTribeMushroomFarms : public CAIAgent {
};
}

/* hook entry points (CAIAgentDarkTribeMushroomFarms.cpp; thiscall) */
game::ai::CAIAgentDarkTribeMushroomFarms *CC_THISCALL S4R_CAIAgentDarkTribeMushroomFarms_DeletingDtor(game::ai::CAIAgentDarkTribeMushroomFarms *self, uint32_t flags); /* 0x5113F0 (slot 0, ret 4) */
void CC_THISCALL S4R_CAIAgentDarkTribeMushroomFarms_DtorBody(game::ai::CAIAgentDarkTribeMushroomFarms *self);                  /* 0x511410 (ret 0) */

#endif
