/* game/ai/CAIAgentDarkTribeShamans.hpp - CAIAgentDarkTribeShamans (RTTI name, vtable 0x5F71F0): the shamans agent of the Dark
   Tribe's AI. Its constructor is stored inline in the original function 0x511040 (the vtable store at 0x5110F9), so it is
   not rebuilt. Its deleting destructor (slot 0, 0x511450) and body (0x511470, a jump to the base body) are rebuilt. Its tick
   (slot 1, 0x504E10) is rebuilt too. Load and Save (slots 3 and 4) are the base's. Namespace game::ai. */
#ifndef S4R_CAIAGENTDARKTRIBESHAMANS_HPP
#define S4R_CAIAGENTDARKTRIBESHAMANS_HPP

#include "msvc6.h"
#include "game/ai/agents/CAIAgent.hpp"

namespace game::ai::sectors {
class CAIDarkTribeSectorAI;
}

namespace game::ai::darktribe {
class CAIAgentDarkTribeShamans final : public agents::CAIAgent {
public:
    /* the constructor is the exe's (not rebuilt): only the base constructor is named here */
    explicit CAIAgentDarkTribeShamans(const char *agentName) : CAIAgent(agentName), owner(nullptr) {}
    ~CAIAgentDarkTribeShamans() override;
    sectors::CAIDarkTribeSectorAI *owner;           /* +0x24: the sector AI the agent belongs to; 0 until 0x513260 or 0x511850 sets it */

    /* the logic of the hook entry points below (the S4R_* thunks call these members); the comments hold the original address */
    uint32_t Tick(uint32_t time, uint32_t budget) override;  /* 0x504E10 (slot 1, ret 8) */
};
}

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(offsetof(game::ai::darktribe::CAIAgentDarkTribeShamans, owner) == 0x24, "CAIAgentDarkTribeShamans layout");
#pragma clang diagnostic pop

/* hook entry points (CAIAgentDarkTribeShamans.cpp; thiscall) */
game::ai::darktribe::CAIAgentDarkTribeShamans *CC_THISCALL S4R_CAIAgentDarkTribeShamans_DeletingDtor(game::ai::darktribe::CAIAgentDarkTribeShamans *self, uint32_t flags); /* 0x511450 (slot 0, ret 4) */
void CC_THISCALL S4R_CAIAgentDarkTribeShamans_DtorBody(game::ai::darktribe::CAIAgentDarkTribeShamans *self);                                           /* 0x511470 (ret 0) */
uint32_t CC_THISCALL S4R_CAIAgentDarkTribeShamans_Tick(game::ai::darktribe::CAIAgentDarkTribeShamans *self, uint32_t time, uint32_t budget); /* 0x504E10 (slot 1, ret 8) */

#endif
