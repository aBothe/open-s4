/* game/ai/CAIAgentDarkTribeManakopters.hpp - CAIAgentDarkTribeManakopters (RTTI name, vtable 0x5F71D8): the manakopters agent of
   the Dark Tribe's AI. Its constructor is stored inline in the original function 0x511040 (the vtable store at 0x511119), so
   it is not rebuilt. Its deleting destructor (slot 0, 0x511490) and body (0x5114B0, a jump to the base body) are rebuilt. Its
   tick (slot 1, 0x511480) is a stub in the original (mov eax, 1; ret 8) and is rebuilt as the same stub. Load and Save
   (slots 3 and 4) are the base's. Namespace game::ai. */
#ifndef S4R_CAIAGENTDARKTRIBEMANAKOPTERS_HPP
#define S4R_CAIAGENTDARKTRIBEMANAKOPTERS_HPP

#include "msvc6.h"
#include "game/ai/agents/CAIAgent.hpp"

namespace game::ai::darktribe {
class CAIAgentDarkTribeManakopters : public agents::CAIAgent {
public:

    /* the logic of the hook entry points below (the S4R_* thunks call these members); the comments hold the original address */
    void DtorBody();  /* 0x5114B0 (ret 0) */
    CAIAgentDarkTribeManakopters *DeletingDtor(uint32_t flags);  /* 0x511490 (slot 0, ret 4) */
    uint32_t Tick(uint32_t now, uint32_t budget);  /* 0x511480 (slot 1, ret 8, stub) */
};
}

/* hook entry points (CAIAgentDarkTribeManakopters.cpp; thiscall) */
game::ai::darktribe::CAIAgentDarkTribeManakopters *CC_THISCALL S4R_CAIAgentDarkTribeManakopters_DeletingDtor(game::ai::darktribe::CAIAgentDarkTribeManakopters *self, uint32_t flags); /* 0x511490 (slot 0, ret 4) */
void CC_THISCALL S4R_CAIAgentDarkTribeManakopters_DtorBody(game::ai::darktribe::CAIAgentDarkTribeManakopters *self);                                              /* 0x5114B0 (ret 0) */
uint32_t CC_THISCALL S4R_CAIAgentDarkTribeManakopters_Tick(game::ai::darktribe::CAIAgentDarkTribeManakopters *self, uint32_t now, uint32_t budget); /* 0x511480 (slot 1, ret 8, stub) */

#endif
