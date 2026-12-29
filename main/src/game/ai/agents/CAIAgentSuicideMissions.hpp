/* game/ai/CAIAgentSuicideMissions.hpp - CAIAgentSuicideMissions (RTTI name, vtable 0x5F7384): the suicide missions agent of
   a player's AI. Its constructor is inline in the owner's constructor (0x5128DB, original), so it is not rebuilt and its
   size is not asserted. Its owner (+0x24) is the player's AI object. Its tick (slot 1, 0x5064D0) is rebuilt; its owner-side and node calls stay original.
   Load and Save are the base's (slots 3 and 4). Namespace game::ai. */
#ifndef S4R_CAIAGENTSUICIDEMISSIONS_HPP
#define S4R_CAIAGENTSUICIDEMISSIONS_HPP

#include "msvc6.h"
#include "game/ai/agents/CAIAgent.hpp"

namespace game::ai::sectors {
class CAINormalSectorAI;
}

namespace game::ai::agents {
class CAIAgentSuicideMissions final : public CAIAgent {
public:
    /* the constructor is the exe's (not rebuilt): only the base constructor is named here */
    explicit CAIAgentSuicideMissions(const char *agentName) : CAIAgent(agentName), owner(nullptr) {}
    ~CAIAgentSuicideMissions() override;
    sectors::CAINormalSectorAI *owner;           /* +0x24: the sector AI the agent belongs to; 0 until 0x513260 or 0x511850 sets it */

    /* the functions; the hook thunks S4R_CAIAgentSuicideMissions_* below call these */
    uint32_t Tick(uint32_t now, uint32_t budget) override;  /* 0x5064D0 (slot 1, ret 8) */
};
}

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(offsetof(game::ai::agents::CAIAgentSuicideMissions, owner) == 0x24, "CAIAgentSuicideMissions layout");
#pragma clang diagnostic pop

/* hook entry points (the rebuilt code of CAIAgentSuicideMissions.cpp; thiscall) */
game::ai::agents::CAIAgentSuicideMissions *CC_THISCALL S4R_CAIAgentSuicideMissions_DeletingDtor(game::ai::agents::CAIAgentSuicideMissions *self, uint32_t flags); /* 0x512BA0 (slot 0, ret 4) */
void CC_THISCALL S4R_CAIAgentSuicideMissions_DtorBody(game::ai::agents::CAIAgentSuicideMissions *self);                                                  /* 0x512BC0 (ret 0) */

uint32_t CC_THISCALL S4R_CAIAgentSuicideMissions_Tick(game::ai::agents::CAIAgentSuicideMissions *self, uint32_t now, uint32_t budget);  /* 0x5064D0 (slot 1, ret 8) */

#endif
