/* game/ai/CAIAgentDarkTribeSquadManager.hpp - CAIAgentDarkTribeSquadManager (RTTI name, vtable 0x5F71C0): the squad manager agent
   of the Dark Tribe's AI. Its constructor is stored inline in the original function 0x511040 (the vtable store at 0x51113C), so
   it is not rebuilt. Its deleting destructor (slot 0, 0x5114C0) and body (0x5114E0, a jump to the base body) are rebuilt.
   Its tick (slot 1, 0x504B80) is not rebuilt yet; Load and Save (slots 3 and 4) are the base's. Namespace game::ai. */
#ifndef S4R_CAIAGENTDARKTRIBESQUADMANAGER_HPP
#define S4R_CAIAGENTDARKTRIBESQUADMANAGER_HPP

#include "msvc6.h"
#include "game/ai/CAIAgent.hpp"

namespace game::ai {
class CAIAgentDarkTribeSquadManager : public CAIAgent {
};
}

/* hook entry points (CAIAgentDarkTribeSquadManager.cpp; thiscall) */
game::ai::CAIAgentDarkTribeSquadManager *CC_THISCALL S4R_CAIAgentDarkTribeSquadManager_DeletingDtor(game::ai::CAIAgentDarkTribeSquadManager *self, uint32_t flags); /* 0x5114C0 (slot 0, ret 4) */
void CC_THISCALL S4R_CAIAgentDarkTribeSquadManager_DtorBody(game::ai::CAIAgentDarkTribeSquadManager *self);                                              /* 0x5114E0 (ret 0) */

#endif
