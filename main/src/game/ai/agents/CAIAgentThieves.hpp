/* game/ai/CAIAgentThieves.hpp - CAIAgentThieves (RTTI name, vtable 0x5F736C): the thieves agent of a player's AI. Its
   constructor is inline in the owner's constructor (0x512910, original), so it is not rebuilt and its size is not asserted.
   Its owner (+0x24) is the player's AI object. Its tick (slot 1, 0x506440) is a stub that returns 0 (BUGS.md 109), rebuilt as the stub. Load and
   Save are the base's (slots 3 and 4). Namespace game::ai. */
#ifndef S4R_CAIAGENTTHIEVES_HPP
#define S4R_CAIAGENTTHIEVES_HPP

#include "msvc6.h"
#include "game/ai/agents/CAIAgent.hpp"

namespace game::ai::sectors {
class CAINormalSectorAI;
}

namespace game::ai::agents {
class CAIAgentThieves final : public CAIAgent {
public:
    /* the constructor is the exe's (not rebuilt): only the base constructor is named here */
    explicit CAIAgentThieves(const char *agentName) : CAIAgent(agentName), owner(nullptr) {}
    ~CAIAgentThieves() override;
    sectors::CAINormalSectorAI *owner;           /* +0x24: the sector AI the agent belongs to; 0 until 0x513260 or 0x511850 sets it */

    /* the functions; the hook thunks S4R_CAIAgentThieves_* below call these */
    uint32_t Tick(uint32_t now, uint32_t budget) override;  /* 0x506440 (slot 1, ret 8: returns 0) */
};
}

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(offsetof(game::ai::agents::CAIAgentThieves, owner) == 0x24, "CAIAgentThieves layout");
#pragma clang diagnostic pop

/* hook entry points (the rebuilt code of CAIAgentThieves.cpp; thiscall) */
game::ai::agents::CAIAgentThieves *CC_THISCALL S4R_CAIAgentThieves_DeletingDtor(game::ai::agents::CAIAgentThieves *self, uint32_t flags); /* 0x512C90 (slot 0, ret 4) */
void CC_THISCALL S4R_CAIAgentThieves_DtorBody(game::ai::agents::CAIAgentThieves *self);                                              /* 0x512CB0 (ret 0) */

uint32_t CC_THISCALL S4R_CAIAgentThieves_Tick(game::ai::agents::CAIAgentThieves *self, uint32_t now, uint32_t budget);  /* 0x506440 (slot 1, ret 8: returns 0) */

#endif
