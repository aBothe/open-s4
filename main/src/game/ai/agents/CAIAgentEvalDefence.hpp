/* game/ai/CAIAgentEvalDefence.hpp - CAIAgentEvalDefence (RTTI name, vtable 0x5F5D40): the defence evaluation agent of a
   player's AI object (embedded in it, built by the player's constructor at 0x5127xx, not rebuilt). Its layout: the CAIAgent
   part, then the owner (+0x24) and the value (+0x28). Its tick (slot 1) runs the defence evaluation of the owner (0x5123B0,
   original); Load and Save add two tags and the value to the base's. Namespace game::ai. */
#ifndef S4R_CAIAGENTEVALDEFENCE_HPP
#define S4R_CAIAGENTEVALDEFENCE_HPP

#include "msvc6.h"
#include "game/ai/agents/CAIAgent.hpp"

namespace io::stream {
class CMemStream;
}

namespace game::ai::sectors {
class CAINormalSectorAI;
}

namespace game::ai::agents {
class CAIAgentEvalDefence : public CAIAgent {
public:
    sectors::CAINormalSectorAI *owner;           /* +0x24: the sector AI the agent belongs to; 0 until 0x513260 or 0x511850 sets it */
    uint32_t        value;           /* +0x28: a value of the evaluation, zero when built; Load reads it after the tag 0xA59F5002 and Save writes it. Its meaning is not known, named after its use */

    /* the rebuilt members; the hook thunks S4R_CAIAgentEvalDefence_* below call these */
    CAIAgentEvalDefence *Ctor();  /* 0x5056C0 (ret 0) */
    void DtorBody();  /* 0x505700 (ret 0) */
    CAIAgentEvalDefence *DeletingDtor(uint32_t flags);  /* 0x5056E0 (slot 0, ret 4) */
    uint32_t Tick(uint32_t now, uint32_t budget);  /* 0x505710 (slot 1, ret 8) */
    void Load(io::stream::CMemStream &stream);  /* 0x505720 (slot 3, ret 8) */
    void Save(io::stream::CMemStream &stream);  /* 0x505770 (slot 4, ret 8) */
    /* 0x5057D0 (thiscall, one argument; ret 4): sets the owner (+0x24). */
    void SetOwner(sectors::CAINormalSectorAI *newOwner);
};
}

/* the base is public data, so the offsets are checked with offsetof on purpose (as CAIScheduler does) */
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(offsetof(game::ai::agents::CAIAgentEvalDefence, owner) == 0x24, "CAIAgentEvalDefence layout");
static_assert(offsetof(game::ai::agents::CAIAgentEvalDefence, value) == 0x28, "CAIAgentEvalDefence layout");
#pragma clang diagnostic pop
static_assert(sizeof(game::ai::agents::CAIAgentEvalDefence) == 0x2C, "CAIAgentEvalDefence layout");

/* hook entry points (the rebuilt code of CAIAgentEvalDefence.cpp; thiscall unless noted) */
game::ai::agents::CAIAgentEvalDefence *CC_THISCALL S4R_CAIAgentEvalDefence_Ctor(game::ai::agents::CAIAgentEvalDefence *self);              /* 0x5056C0 (ret 0) */
game::ai::agents::CAIAgentEvalDefence *CC_THISCALL S4R_CAIAgentEvalDefence_DeletingDtor(game::ai::agents::CAIAgentEvalDefence *self, uint32_t flags); /* 0x5056E0 (slot 0, ret 4) */
void CC_THISCALL S4R_CAIAgentEvalDefence_DtorBody(game::ai::agents::CAIAgentEvalDefence *self);                                  /* 0x505700 (ret 0) */
uint32_t CC_THISCALL S4R_CAIAgentEvalDefence_Tick(game::ai::agents::CAIAgentEvalDefence *self, uint32_t now, uint32_t budget);  /* 0x505710 (slot 1, ret 8) */
void CC_STDCALL S4R_CAIAgentEvalDefence_Load(game::ai::agents::CAIAgentEvalDefence *self, io::stream::CMemStream *stream);                         /* 0x505720 (slot 3, ret 8) */
void CC_STDCALL S4R_CAIAgentEvalDefence_Save(game::ai::agents::CAIAgentEvalDefence *self, io::stream::CMemStream *stream);                         /* 0x505770 (slot 4, ret 8) */
void CC_THISCALL S4R_CAIAgentEvalDefence_SetOwner(game::ai::agents::CAIAgentEvalDefence *self, game::ai::sectors::CAINormalSectorAI *owner); /* 0x5057D0 (ret 4) */

#endif
