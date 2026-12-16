/* game/ai/CAIAgentPioneers.hpp - CAIAgentPioneers (vtable 0x5F5D70; the RTTI name "Pioneers" is in the exe): the pioneer agent
   of a player's AI. It keeps a cached target cell (x, y and the time it was set) and sends the pioneers of the owner to a free
   cell near it: a cell of the owner's territory found by walking the neighbour table from the cache, or a refresh of the cache
   from the owner's position.
   Rebuilt: the deleting destructor (slot 0, 0x505F40), its body (0x505F60, a jump to the base body 0x5030F0) and the tick
   (slot 1, 0x5061A0). Load and Save are the base's (slots 3 and 4). The constructor is original (it stores the vtable at 0x505F21; not analysed here).
   The helpers the tick calls stay original: the refresh 0x506010, the neighbour walk 0x434140, the owner's list calls 0x514910
   and 0x514870 and the create 0x5085F0.
   The fields +0x24 to +0x30 are read and written by the tick; +0x08 (the base's reserved08[0]) is the value the tick returns when the
   owner's player record has no count. Namespace game::ai. */
#ifndef S4R_CAIAGENTPIONEERS_HPP
#define S4R_CAIAGENTPIONEERS_HPP

#include "msvc6.h"
#include "game/ai/agents/CAIAgent.hpp"

namespace game::ai::sectors {
class CAINormalSectorAI;
}

namespace game::ai::agents {
class CAIAgentPioneers : public CAIAgent {
public:
    sectors::CAINormalSectorAI *owner;        /* +0x24: the sector AI the agent belongs to; 0 until 0x513260 or 0x511850 sets it */
    int32_t   cacheX;       /* +0x28: the cached target cell x (kept while the stamp is recent) */
    int32_t   cacheY;       /* +0x2C: the cached target cell y */
    uint32_t  cacheStamp;   /* +0x30: the game time the cache was set; 0 when it is not set */

    /* the functions; the hook thunks S4R_CAIAgentPioneers_* below call these */
    void DtorBody();  /* 0x505F60 (ret 0) */
    CAIAgentPioneers *DeletingDtor(uint32_t flags);  /* 0x505F40 (slot 0, ret 4) */
    uint32_t Tick(uint32_t arg1, uint32_t arg2);  /* 0x5061A0 (slot 1, ret 8) */
};
}

static_assert(offsetof(game::ai::agents::CAIAgentPioneers, owner) == 0x24, "CAIAgentPioneers layout");
static_assert(offsetof(game::ai::agents::CAIAgentPioneers, cacheX) == 0x28, "CAIAgentPioneers layout");
static_assert(offsetof(game::ai::agents::CAIAgentPioneers, cacheY) == 0x2C, "CAIAgentPioneers layout");
static_assert(offsetof(game::ai::agents::CAIAgentPioneers, cacheStamp) == 0x30, "CAIAgentPioneers layout");
static_assert(sizeof(game::ai::agents::CAIAgentPioneers) == 0x34, "CAIAgentPioneers layout");

/* hook entry points (the rebuilt code of CAIAgentPioneers.cpp; thiscall) */
game::ai::agents::CAIAgentPioneers *CC_THISCALL S4R_CAIAgentPioneers_DeletingDtor(game::ai::agents::CAIAgentPioneers *self, uint32_t flags); /* 0x505F40 (slot 0, ret 4) */
void CC_THISCALL S4R_CAIAgentPioneers_DtorBody(game::ai::agents::CAIAgentPioneers *self);                                              /* 0x505F60 (ret 0) */
uint32_t CC_THISCALL S4R_CAIAgentPioneers_Tick(game::ai::agents::CAIAgentPioneers *self, uint32_t arg1, uint32_t arg2);              /* 0x5061A0 (slot 1, ret 8) */

#endif
