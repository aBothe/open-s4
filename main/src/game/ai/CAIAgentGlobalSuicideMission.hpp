/* game/ai/CAIAgentGlobalSuicideMission.hpp - CAIAgentGlobalSuicideMission (RTTI name, vtable 0x5F6940): the global suicide
   mission agent of a player's AI. It is a sub-object of the owner (the player's AI object at +0x214 of the owner, built
   inline by the owner's constructor at 0x50CA5D, original, with the name "global suicide"), so its size is not asserted.
   Its owner (+0x24) is the player's AI object. Its tick (slot 1, 0x506A00) is not rebuilt yet. Its Load (slot 3) and Save
   (slot 4) write only the base's part and the tags (no fields of its own). Namespace game::ai. */
#ifndef S4R_CAIAGENTGLOBALSUICIDEMISSION_HPP
#define S4R_CAIAGENTGLOBALSUICIDEMISSION_HPP

#include "msvc6.h"
#include "game/ai/CAIAgent.hpp"

namespace game::ai {
class CAIAgentGlobalSuicideMission : public CAIAgent {
public:
    void           *owner;           /* +0x24: the player's AI object (set by the owner's constructor to 0, then by the owner) */
};
}

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(offsetof(game::ai::CAIAgentGlobalSuicideMission, owner) == 0x24, "CAIAgentGlobalSuicideMission layout");
#pragma clang diagnostic pop

/* hook entry points (the rebuilt code of CAIAgentGlobalSuicideMission.cpp; thiscall unless noted) */
game::ai::CAIAgentGlobalSuicideMission *CC_THISCALL S4R_CAIAgentGlobalSuicideMission_DeletingDtor(game::ai::CAIAgentGlobalSuicideMission *self, uint32_t flags); /* 0x50CAC0 (slot 0, ret 4) */
void CC_THISCALL S4R_CAIAgentGlobalSuicideMission_DtorBody(game::ai::CAIAgentGlobalSuicideMission *self);                                                /* 0x50CAE0 (ret 0) */
void CC_STDCALL S4R_CAIAgentGlobalSuicideMission_Load(game::ai::CAIAgentGlobalSuicideMission *self, void *stream);                                       /* 0x506BE0 (slot 3, ret 8) */
void CC_STDCALL S4R_CAIAgentGlobalSuicideMission_Save(game::ai::CAIAgentGlobalSuicideMission *self, void *stream);                                       /* 0x506C20 (slot 4, ret 8) */

#endif
