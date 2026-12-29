/* game/ai/CAIAgentMovingHome.hpp - CAIAgentMovingHome (RTTI name, vtable 0x5F739C): the moving-home agent of a player's AI.
   Its constructor is inline in the owner's constructor (0x512650, original), so it is not rebuilt and its size is not asserted.
   Rebuilt: the deleting destructor (slot 0, 0x512BD0) and the body (0x512BF0, a jump to the base body 0x5030F0).
   Not rebuilt yet: the tick (slot 1, 0x506580, a real tick: it reads the owner's record at +0x24, calls 0x508140, 0x5082E0,
   0x514760, 0x513E90 and the slots 8, 0x14 and 0x20 of objects), Load and Save (the base's, slots 3 and 4).
   Namespace game::ai. */
#ifndef S4R_CAIAGENTMOVINGHOME_HPP
#define S4R_CAIAGENTMOVINGHOME_HPP

#include "msvc6.h"
#include "game/ai/agents/CAIAgent.hpp"

namespace game::ai::sectors {
class CAINormalSectorAI;
}

namespace game::ai::agents {
class CAIAgentMovingHome final : public CAIAgent {
public:
    /* the constructor is the exe's (not rebuilt): only the base constructor is named here */
    explicit CAIAgentMovingHome(const char *agentName) : CAIAgent(agentName), owner(nullptr) {}
    ~CAIAgentMovingHome() override;
    sectors::CAINormalSectorAI *owner;  /* +0x24: the sector AI the agent belongs to; 0 until 0x513260 or 0x511850 sets it */


    /* the functions; the hook thunks S4R_CAIAgentMovingHome_* below call these */
    uint32_t Tick(uint32_t now, uint32_t budget) override;  /* 0x506580 (slot 1, ret 8) */
};
}

/* hook entry points (the rebuilt code of CAIAgentMovingHome.cpp; thiscall) */
game::ai::agents::CAIAgentMovingHome *CC_THISCALL S4R_CAIAgentMovingHome_DeletingDtor(game::ai::agents::CAIAgentMovingHome *self, uint32_t flags); /* 0x512BD0 (slot 0, ret 4) */
void CC_THISCALL S4R_CAIAgentMovingHome_DtorBody(game::ai::agents::CAIAgentMovingHome *self);                                              /* 0x512BF0 (ret 0) */
uint32_t CC_THISCALL S4R_CAIAgentMovingHome_Tick(game::ai::agents::CAIAgentMovingHome *self, uint32_t now, uint32_t budget);              /* 0x506580 (slot 1, ret 8) */

static_assert(offsetof(game::ai::agents::CAIAgentMovingHome, owner) == 0x24, "CAIAgentMovingHome layout");

#endif
