/* game/ai/CAIAgentDarkTribeMushroomFarms.hpp - CAIAgentDarkTribeMushroomFarms (RTTI name, vtable 0x5F7220): the mushroom farms
   agent of the Dark Tribe's AI. Its constructor is stored inline in the original function 0x511040 (the vtable store at
   0x5110B9), so it is not rebuilt. Its deleting destructor (slot 0, 0x5113F0) and body (0x511410, a jump to the base body)
   are rebuilt. Its tick (slot 1, 0x505130) is rebuilt too. Load and Save (slots 3 and 4) are the base's. Namespace game::ai. */
#ifndef S4R_CAIAGENTDARKTRIBEMUSHROOMFARMS_HPP
#define S4R_CAIAGENTDARKTRIBEMUSHROOMFARMS_HPP

#include "game/ai/config/CAIConfigInt.hpp"
#include "msvc6.h"
#include "game/ai/agents/CAIAgent.hpp"

namespace game::ai::sectors {
class CAIDarkTribeSectorAI;
}

namespace game::ai::darktribe {
class CAIAgentDarkTribeMushroomFarms final : public agents::CAIAgent {
public:
    /* the constructor is the exe's (not rebuilt): only the base constructor is named here */
    explicit CAIAgentDarkTribeMushroomFarms(const char *agentName) : CAIAgent(agentName), owner(nullptr) {}
    ~CAIAgentDarkTribeMushroomFarms() override;
    sectors::CAIDarkTribeSectorAI *owner;           /* +0x24: the sector AI the agent belongs to; 0 until 0x513260 or 0x511850 sets it */

    /* the time setting G (0x7D8960), clamped to 1..0xE10 by the agent's code */
    static int32_t &TimeSetting() { return ::game::ai::config::CAIConfigInt::DTMushroomFarmDelayVar().m_value; }

    /* the logic of the hook entry points below (the S4R_* thunks call these members); the comments hold the original address */
    uint32_t Tick(uint32_t time, uint32_t budget) override;  /* 0x505130 (slot 1, ret 8) */
};
}

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(offsetof(game::ai::darktribe::CAIAgentDarkTribeMushroomFarms, owner) == 0x24, "CAIAgentDarkTribeMushroomFarms layout");
#pragma clang diagnostic pop

/* hook entry points (CAIAgentDarkTribeMushroomFarms.cpp; thiscall) */
game::ai::darktribe::CAIAgentDarkTribeMushroomFarms *CC_THISCALL S4R_CAIAgentDarkTribeMushroomFarms_DeletingDtor(game::ai::darktribe::CAIAgentDarkTribeMushroomFarms *self, uint32_t flags); /* 0x5113F0 (slot 0, ret 4) */
void CC_THISCALL S4R_CAIAgentDarkTribeMushroomFarms_DtorBody(game::ai::darktribe::CAIAgentDarkTribeMushroomFarms *self);                  /* 0x511410 (ret 0) */
uint32_t CC_THISCALL S4R_CAIAgentDarkTribeMushroomFarms_Tick(game::ai::darktribe::CAIAgentDarkTribeMushroomFarms *self, uint32_t time, uint32_t budget); /* 0x505130 (slot 1, ret 8) */

#endif
