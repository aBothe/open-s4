/* game/ai/CAIAgentDarkTribeShamans.hpp - CAIAgentDarkTribeShamans (RTTI name, vtable 0x5F71F0): the shamans agent of the Dark
   Tribe's AI. Its constructor is stored inline in the original function 0x511040 (the vtable store at 0x5110F9), so it is
   not rebuilt. Its deleting destructor (slot 0, 0x511450) and body (0x511470, a jump to the base body) are rebuilt. Its tick
   (slot 1, 0x504E10) is not rebuilt yet; Load and Save (slots 3 and 4) are the base's. Namespace game::ai. */
#ifndef S4R_CAIAGENTDARKTRIBESHAMANS_HPP
#define S4R_CAIAGENTDARKTRIBESHAMANS_HPP

#include "msvc6.h"
#include "game/ai/CAIAgent.hpp"

namespace game::ai {
class CAIAgentDarkTribeShamans : public CAIAgent {
};
}

/* hook entry points (CAIAgentDarkTribeShamans.cpp; thiscall) */
game::ai::CAIAgentDarkTribeShamans *CC_THISCALL S4R_CAIAgentDarkTribeShamans_DeletingDtor(game::ai::CAIAgentDarkTribeShamans *self, uint32_t flags); /* 0x511450 (slot 0, ret 4) */
void CC_THISCALL S4R_CAIAgentDarkTribeShamans_DtorBody(game::ai::CAIAgentDarkTribeShamans *self);                                           /* 0x511470 (ret 0) */

#endif
