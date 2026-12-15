/* game/ai/CAIAgentGeologists.hpp - CAIAgentGeologists (vtable 0x5F73CC; the RTTI names "Geologists" and "GeologistRole" are in the exe):
   the geologist agent of a player's AI, which sends its geologists to the mountain cells of the owner's territory.
   Rebuilt: the tick (slot 1, 0x505810). Not rebuilt yet: the constructor, the deleting destructor (slot 0, 0x512C30) and the
   owner-side helpers the tick calls (0x514910, 0x514870, 0x5055D0, 0x505620, 0x5085F0), which are kept as calls to the originals.
   Namespace game::ai. */
#ifndef S4R_CAIAGENTGEOLOGISTS_HPP
#define S4R_CAIAGENTGEOLOGISTS_HPP

#include "msvc6.h"
#include "game/ai/agents/CAIAgent.hpp"

namespace game::ai::agents {
class CAIAgentGeologists : public CAIAgent {
public:

    /* the functions; the hook thunks S4R_CAIAgentGeologists_* below call these */
    uint32_t Tick(uint32_t arg1, uint32_t arg2);  /* 0x505810 (slot 1, ret 8) */
};
}

/* hook entry point (the rebuilt code of CAIAgentGeologists.cpp; thiscall) */
uint32_t CC_THISCALL S4R_CAIAgentGeologists_Tick(game::ai::agents::CAIAgentGeologists *self, uint32_t arg1, uint32_t arg2); /* 0x505810 (slot 1, ret 8) */

#endif
