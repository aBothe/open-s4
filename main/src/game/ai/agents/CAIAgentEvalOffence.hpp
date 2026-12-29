/* game/ai/CAIAgentEvalOffence.hpp - CAIAgentEvalOffence (RTTI name, vtable 0x5F73E4): the offence evaluation agent of a
   player's AI object. Its constructor is inlined in the player's constructor (0x5127xx, not rebuilt: the vtable store
   and the owner store are in that function), so the object's size is the creator's and is not asserted here. Its
   layout: the CAIAgent part, then the owner (+0x24, the argument the creator passes). Its tick (slot 1) runs the offence
   evaluation of the owner (0x512530, original); Load and Save are the base's (slots 3 and 4). Namespace game::ai. */
#ifndef S4R_CAIAGENTEVALOFFENCE_HPP
#define S4R_CAIAGENTEVALOFFENCE_HPP

#include "msvc6.h"
#include "game/ai/agents/CAIAgent.hpp"

namespace game::ai::sectors {
class CAINormalSectorAI;
}

namespace game::ai::agents {
class CAIAgentEvalOffence final : public CAIAgent {
public:
    /* the constructor is the exe's (not rebuilt): only the base constructor is named here */
    explicit CAIAgentEvalOffence(const char *agentName) : CAIAgent(agentName), owner(nullptr) {}
    sectors::CAINormalSectorAI *owner;           /* +0x24: the sector AI the agent belongs to; 0 until 0x513260 or 0x511850 sets it */

    /* the rebuilt members; the hook thunks S4R_CAIAgentEvalOffence_* below call these */
    void DtorBody();  /* 0x512C80 (ret 0) */
    CAIAgentEvalOffence *DeletingDtor(uint32_t flags);  /* 0x512C60 (slot 0, ret 4) */
    uint32_t Tick(uint32_t now, uint32_t budget) override;  /* 0x5057C0 (slot 1, ret 8) */
};
}

/* the base is public data, so the offset is checked with offsetof on purpose (as CAIScheduler does) */
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(offsetof(game::ai::agents::CAIAgentEvalOffence, owner) == 0x24, "CAIAgentEvalOffence layout");
#pragma clang diagnostic pop

/* hook entry points (the rebuilt code of CAIAgentEvalOffence.cpp; thiscall unless noted) */
game::ai::agents::CAIAgentEvalOffence *CC_THISCALL S4R_CAIAgentEvalOffence_DeletingDtor(game::ai::agents::CAIAgentEvalOffence *self, uint32_t flags); /* 0x512C60 (slot 0, ret 4) */
void CC_THISCALL S4R_CAIAgentEvalOffence_DtorBody(game::ai::agents::CAIAgentEvalOffence *self);                                  /* 0x512C80 (ret 0) */
uint32_t CC_THISCALL S4R_CAIAgentEvalOffence_Tick(game::ai::agents::CAIAgentEvalOffence *self, uint32_t now, uint32_t budget);    /* 0x5057C0 (slot 1, ret 8) */

#endif
