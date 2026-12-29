/* game/ai/CAIAgentDarkTribeDarkGardeners.hpp - CAIAgentDarkTribeDarkGardeners (RTTI name, vtable 0x5F7238): the dark gardeners
   agent of the Dark Tribe's AI. Its constructor is stored inline in the original function 0x511040 (the vtable store at
   0x511099), so it is not rebuilt (no entry to hook). Its deleting destructor (slot 0, 0x5113C0) and body (0x5113E0, a jump
   to the base body) are rebuilt. Its tick (slot 1, 0x504F40) is rebuilt too. Load and Save (slots 3 and 4) are the base's.
   Namespace game::ai. */
#ifndef S4R_CAIAGENTDARKTRIBEDARKGARDENERS_HPP
#define S4R_CAIAGENTDARKTRIBEDARKGARDENERS_HPP

#include "msvc6.h"
#include "game/ai/agents/CAIAgent.hpp"

namespace game::ai::sectors {
class CAIDarkTribeSectorAI;
}

namespace game::ai::darktribe {
class CAIAgentDarkTribeDarkGardeners final : public agents::CAIAgent {
public:
    /* the constructor is the exe's (not rebuilt): only the base constructor is named here */
    explicit CAIAgentDarkTribeDarkGardeners(const char *agentName) : CAIAgent(agentName), owner(nullptr) {}
    ~CAIAgentDarkTribeDarkGardeners() override;
    sectors::CAIDarkTribeSectorAI *owner;           /* +0x24: the sector AI the agent belongs to; 0 until 0x513260 or 0x511850 sets it */

    /* the logic of the hook entry points below (the S4R_* thunks call these members); the comments hold the original address */
    uint32_t Tick(uint32_t time, uint32_t budget) override;  /* 0x504F40 (slot 1, ret 8) */
};
}

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(offsetof(game::ai::darktribe::CAIAgentDarkTribeDarkGardeners, owner) == 0x24, "CAIAgentDarkTribeDarkGardeners layout");
#pragma clang diagnostic pop

/* hook entry points (CAIAgentDarkTribeDarkGardeners.cpp; thiscall) */
game::ai::darktribe::CAIAgentDarkTribeDarkGardeners *CC_THISCALL S4R_CAIAgentDarkTribeDarkGardeners_DeletingDtor(game::ai::darktribe::CAIAgentDarkTribeDarkGardeners *self, uint32_t flags); /* 0x5113C0 (slot 0, ret 4) */
void CC_THISCALL S4R_CAIAgentDarkTribeDarkGardeners_DtorBody(game::ai::darktribe::CAIAgentDarkTribeDarkGardeners *self);                  /* 0x5113E0 (ret 0) */
uint32_t CC_THISCALL S4R_CAIAgentDarkTribeDarkGardeners_Tick(game::ai::darktribe::CAIAgentDarkTribeDarkGardeners *self, uint32_t time, uint32_t budget); /* 0x504F40 (slot 1, ret 8) */

#endif
