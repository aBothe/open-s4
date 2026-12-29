/* game/ai/CAIAgentGardeners.hpp - CAIAgentGardeners (RTTI name, vtable 0x5F73B4): the gardeners agent of a player's AI.
   Its constructor is inline in the owner's constructor (0x512650, original; the store of the vtable 0x5F73B4 is at 0x512861,
   after the call of the agent base 0x5030A0 with the name "gardeners"), so it is not rebuilt and its size is not asserted. Its tick (slot 1, 0x505800) is a stub that returns 0
   (the same shape as CAIAgentThieves, BUGS.md 109). Load and Save are the base's (slots 3 and 4, 0x503110 and 0x503160).
   Rebuilt: the deleting destructor (slot 0, 0x512C00), the body (0x512C20, a jump to the base body 0x5030F0), and the tick stub.
   Namespace game::ai. */
#ifndef S4R_CAIAGENTGARDENERS_HPP
#define S4R_CAIAGENTGARDENERS_HPP

#include "msvc6.h"
#include "game/ai/agents/CAIAgent.hpp"

namespace game::ai::sectors {
class CAINormalSectorAI;
}

namespace game::ai::agents {
class CAIAgentGardeners final : public CAIAgent {
public:
    /* the constructor is the exe's (not rebuilt): only the base constructor is named here */
    explicit CAIAgentGardeners(const char *agentName) : CAIAgent(agentName), owner(nullptr) {}
    ~CAIAgentGardeners() override;
    sectors::CAINormalSectorAI *owner;  /* +0x24: the agent's owner (zeroed by the constructor) */
    /* the functions; the hook thunks S4R_CAIAgentGardeners_* below call these */
    uint32_t Tick(uint32_t now, uint32_t budget) override;     /* 0x505800 (slot 1, ret 8: returns 0) */
};
}

/* hook entry points (the rebuilt code of CAIAgentGardeners.cpp; thiscall) */
game::ai::agents::CAIAgentGardeners *CC_THISCALL S4R_CAIAgentGardeners_DeletingDtor(game::ai::agents::CAIAgentGardeners *self, uint32_t flags); /* 0x512C00 (slot 0, ret 4) */
void CC_THISCALL S4R_CAIAgentGardeners_DtorBody(game::ai::agents::CAIAgentGardeners *self);                                              /* 0x512C20 (ret 0) */
uint32_t CC_THISCALL S4R_CAIAgentGardeners_Tick(game::ai::agents::CAIAgentGardeners *self, uint32_t now, uint32_t budget);              /* 0x505800 (slot 1, ret 8: returns 0) */

#endif
