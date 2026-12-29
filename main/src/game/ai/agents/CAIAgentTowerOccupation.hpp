/* game/ai/CAIAgentTowerOccupation.hpp - CAIAgentTowerOccupation (RTTI name, vtable 0x5F7354): the tower occupation agent of a
   player's AI. Its constructor is inline in the owner's constructor (0x512935, original), so it is not rebuilt and its size
   is not asserted. Its owner (+0x24) is the player's AI object. Its tick (slot 1, 0x506460) is rebuilt; its owner-side calls stay original. Load and
   Save are the base's (slots 3 and 4). Namespace game::ai. */
#ifndef S4R_CAIAGENTTOWEROCCUPATION_HPP
#define S4R_CAIAGENTTOWEROCCUPATION_HPP

#include "msvc6.h"
#include "game/ai/agents/CAIAgent.hpp"

namespace game::ai::sectors {
class CAINormalSectorAI;
}

namespace game::ai::agents {
class CAIAgentTowerOccupation final : public CAIAgent {
public:
    /* the constructor is the exe's (not rebuilt): only the base constructor is named here */
    explicit CAIAgentTowerOccupation(const char *agentName) : CAIAgent(agentName), owner(nullptr) {}
    ~CAIAgentTowerOccupation() override;
    sectors::CAINormalSectorAI *owner;           /* +0x24: the sector AI the agent belongs to; 0 until 0x513260 or 0x511850 sets it */

    /* the functions; the hook thunks S4R_CAIAgentTowerOccupation_* below call these */
    uint32_t Tick(uint32_t now, uint32_t budget) override;  /* 0x506460 (slot 1, ret 8) */
};
}

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(offsetof(game::ai::agents::CAIAgentTowerOccupation, owner) == 0x24, "CAIAgentTowerOccupation layout");
#pragma clang diagnostic pop

/* hook entry points (the rebuilt code of CAIAgentTowerOccupation.cpp; thiscall) */
game::ai::agents::CAIAgentTowerOccupation *CC_THISCALL S4R_CAIAgentTowerOccupation_DeletingDtor(game::ai::agents::CAIAgentTowerOccupation *self, uint32_t flags); /* 0x512B70 (slot 0, ret 4) */
void CC_THISCALL S4R_CAIAgentTowerOccupation_DtorBody(game::ai::agents::CAIAgentTowerOccupation *self);                                                  /* 0x512B90 (ret 0) */
uint32_t CC_THISCALL S4R_CAIAgentTowerOccupation_Tick(game::ai::agents::CAIAgentTowerOccupation *self, uint32_t now, uint32_t budget);                  /* 0x506460 (slot 1, ret 8) */

#endif
