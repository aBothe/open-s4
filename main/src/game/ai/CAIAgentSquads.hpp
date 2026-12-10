/* game/ai/CAIAgentSquads.hpp - CAIAgentSquads (RTTI name, vtable 0x5F5F48): the squad management agent of a player's AI.
   Its constructor (0x506DD0, rebuilt) is called by the player's AI constructor (0x512650, original) with the name
   "squad management"; its owner (+0x24) is that player's AI object. Its tick (slot 1, 0x506F80) is not rebuilt yet.
   Load and Save are the base's (slots 3 and 4). Namespace game::ai. */
#ifndef S4R_CAIAGENTSQUADS_HPP
#define S4R_CAIAGENTSQUADS_HPP

#include "msvc6.h"
#include "game/ai/CAIAgent.hpp"

namespace game::ai {
class CAIAgentSquads : public CAIAgent {
public:
    void           *owner;           /* +0x24: the player's AI object; zeroed by the constructor */
};
}

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(offsetof(game::ai::CAIAgentSquads, owner) == 0x24, "CAIAgentSquads layout");
#pragma clang diagnostic pop

/* hook entry points (the rebuilt code of CAIAgentSquads.cpp; thiscall) */
game::ai::CAIAgentSquads *CC_THISCALL S4R_CAIAgentSquads_Ctor(game::ai::CAIAgentSquads *self);                                  /* 0x506DD0 (ret 0) */
game::ai::CAIAgentSquads *CC_THISCALL S4R_CAIAgentSquads_DeletingDtor(game::ai::CAIAgentSquads *self, uint32_t flags);        /* 0x506DF0 (slot 0, ret 4) */
void CC_THISCALL S4R_CAIAgentSquads_DtorBody(game::ai::CAIAgentSquads *self);                                                  /* 0x506E10 (ret 0) */

#endif
