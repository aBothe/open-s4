/* game/ai/CAIAgentSquads.hpp - CAIAgentSquads (RTTI name, vtable 0x5F5F48): the squad management agent of a player's AI.
   Its constructor (0x506DD0, rebuilt) is called by the player's AI constructor (0x512650, original) with the name
   "squad management"; its owner (+0x24) is that player's AI object. Its tick (slot 1, 0x506F80, rebuilt) builds the
   stack tables of SAISquadTable and the lists of SAISquadList (owner+0x108, +0x294, +0x420, +0x5AC, +0x738) and gives
   the orders; its two helpers 0x506E20 (AttachMembers) and 0x506F00 (LinkNodes) are rebuilt too. Load and Save are the
   base's (slots 3 and 4). Namespace game::ai. */
#ifndef S4R_CAIAGENTSQUADS_HPP
#define S4R_CAIAGENTSQUADS_HPP

#include "game/ai/config/CAIConfigInt.hpp"
#include "msvc6.h"
#include "game/ai/agents/CAIAgent.hpp"

namespace game::ai::sectors {
class CAINormalSectorAI;
}

namespace game::ai::agents {
class CAIAgentSquads : public CAIAgent {
public:
    sectors::CAINormalSectorAI *owner;           /* +0x24: the sector AI the agent belongs to; 0 until 0x513260 or 0x511850 sets it */

    /* the globals of the squad limit and the pick (0x7D2918, 0x7D2908, 0x7D2928): the limit is LimitMul() * owner+0xA0 + LimitAdd() */
    static int32_t &LimitMul() { return ::game::ai::config::CAIConfigInt::SquadMinExtraFightersVar().m_value; }
    static int32_t &LimitAdd() { return ::game::ai::config::CAIConfigInt::SquadMinFightersVar().m_value; }
    static int32_t &PickCap() { return ::game::ai::config::CAIConfigInt::SquadMaxRecruitsVar().m_value; }

    /* 0x506E20 (ret 12): the owner's slot (owner+0x20 + 4 * slot) and the node chain of the table at owner+0xC4 + 4 * type-index
       get their members (type, limit: the nodes of that type below the limit, each linked with an entry of the slot's chain
       through 0x514870, the rest through the bucket 0x514CD0). Rebuilt; the name is a guess from its use. */
    void AttachMembers(uint32_t slot, uint32_t typeIndex, uint32_t limit);
    /* 0x506F00 (ret 4): pairs the owner's chain at owner+0xC4 + 4 * slot (nodes with +0x2C clear) with the type 5 nodes of the
       owner's list at +0xCC (also +0x2C clear): each pair is linked (0x514970) and the first gets order 6 (value -1). Rebuilt;
       the name is a guess from its use. */
    void LinkNodes(uint32_t slot);

    /* the rebuilt members; the hook thunks S4R_CAIAgentSquads_* below call these */
    CAIAgentSquads *Ctor();  /* 0x506DD0 (ret 0) */
    void DtorBody();  /* 0x506E10 (ret 0) */
    CAIAgentSquads *DeletingDtor(uint32_t flags);  /* 0x506DF0 (slot 0, ret 4) */
    uint32_t Tick(uint32_t now, uint32_t budget);  /* 0x506F80 (slot 1, ret 8) */
};
}

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(offsetof(game::ai::agents::CAIAgentSquads, owner) == 0x24, "CAIAgentSquads layout");
#pragma clang diagnostic pop

/* hook entry points (the rebuilt code of CAIAgentSquads.cpp; thiscall) */
game::ai::agents::CAIAgentSquads *CC_THISCALL S4R_CAIAgentSquads_Ctor(game::ai::agents::CAIAgentSquads *self);                                  /* 0x506DD0 (ret 0) */
game::ai::agents::CAIAgentSquads *CC_THISCALL S4R_CAIAgentSquads_DeletingDtor(game::ai::agents::CAIAgentSquads *self, uint32_t flags);        /* 0x506DF0 (slot 0, ret 4) */
void CC_THISCALL S4R_CAIAgentSquads_DtorBody(game::ai::agents::CAIAgentSquads *self);                                                  /* 0x506E10 (ret 0) */
uint32_t CC_THISCALL S4R_CAIAgentSquads_Tick(game::ai::agents::CAIAgentSquads *self, uint32_t now, uint32_t budget);                   /* 0x506F80 (slot 1, ret 8) */
void CC_THISCALL S4R_CAIAgentSquads_AttachMembers(game::ai::agents::CAIAgentSquads *self, uint32_t slot, uint32_t typeIndex, uint32_t limit); /* 0x506E20 (ret 12) */
void CC_THISCALL S4R_CAIAgentSquads_LinkNodes(game::ai::agents::CAIAgentSquads *self, uint32_t slot);                                 /* 0x506F00 (ret 4) */

#endif
