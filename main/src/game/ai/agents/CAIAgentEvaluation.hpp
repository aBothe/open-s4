/* game/ai/CAIAgentEvaluation.hpp - CAIAgentEvaluation (RTTI name, vtable 0x5F5C54): the player evaluation agent. It is the
   sub-object of the AI manager (CAIMain at +0x5C, 0x2C bytes: the CAIAgent part, then the two fields below, so the
   fields are CAIMain +0x80 and +0x84). Its tick (slot 1) walks the players 1..count, calling the per-player evaluation
   (0x50A4E0, original) on each entry of the array; Load and Save are the base's (slots 3 and 4). Namespace game::ai. */
#ifndef S4R_CAIAGENTEVALUATION_HPP
#define S4R_CAIAGENTEVALUATION_HPP

#include "msvc6.h"
#include "game/ai/agents/CAIAgent.hpp"

namespace game::ai::agents {
class CAIAgentEvaluation : public CAIAgent {
public:
    uint32_t        index;           /* +0x24: the player the tick evaluates now (1..count; the tick wraps to 1). CAIMain's Start sets it to 1 */
    uint8_t        *entries;         /* +0x28: the array of the per-player entries, 0x58 bytes each, indexed by the player (entry p at entries + 0x58 * p). The constructor's argument (0x7D8978 for the manager's sub-object). The entries' class is not rebuilt */

    /* the rebuilt members; the hook thunks S4R_CAIAgentEvaluation_* below call these */
    CAIAgentEvaluation *Ctor(void *entries);  /* 0x505440 (ret 4) */
    void DtorBody();  /* 0x505490 (ret 0) */
    CAIAgentEvaluation *DeletingDtor(uint32_t flags);  /* 0x505470 (slot 0, ret 4) */
    uint32_t Tick(uint32_t now, uint32_t budget);  /* 0x5054A0 (slot 1, ret 8) */
};
}

/* the base is public data, so the offsets are checked with offsetof on purpose (as CAIScheduler does) */
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(offsetof(game::ai::agents::CAIAgentEvaluation, index) == 0x24, "CAIAgentEvaluation layout");
static_assert(offsetof(game::ai::agents::CAIAgentEvaluation, entries) == 0x28, "CAIAgentEvaluation layout");
#pragma clang diagnostic pop
static_assert(sizeof(game::ai::agents::CAIAgentEvaluation) == 0x2C, "CAIAgentEvaluation layout");

/* hook entry points (the rebuilt code of CAIAgentEvaluation.cpp; thiscall unless noted) */
game::ai::agents::CAIAgentEvaluation *CC_THISCALL S4R_CAIAgentEvaluation_Ctor(game::ai::agents::CAIAgentEvaluation *self, void *entries); /* 0x505440 (ret 4) */
game::ai::agents::CAIAgentEvaluation *CC_THISCALL S4R_CAIAgentEvaluation_DeletingDtor(game::ai::agents::CAIAgentEvaluation *self, uint32_t flags); /* 0x505470 (slot 0, ret 4) */
void CC_THISCALL S4R_CAIAgentEvaluation_DtorBody(game::ai::agents::CAIAgentEvaluation *self);   /* 0x505490 (ret 0) */
uint32_t CC_THISCALL S4R_CAIAgentEvaluation_Tick(game::ai::agents::CAIAgentEvaluation *self, uint32_t now, uint32_t budget); /* 0x5054A0 (slot 1, ret 8) */

#endif
