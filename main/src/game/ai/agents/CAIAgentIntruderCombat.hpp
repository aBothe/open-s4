/* game/ai/CAIAgentIntruderCombat.hpp - CAIAgentIntruderCombat (RTTI name, vtable 0x5F5D58): the intruder combat agent of a
   player's AI. Its constructor (0x505A60, rebuilt) is called by the player's AI constructor (0x512650, original) with the
   name "intruder combat"; its owner (+0x24) is that player's AI object. Its tick (slot 1, 0x505AB0) walks the owner's
   intruder task force (+0x964); the helpers 0x505BE0, 0x505C70 and 0x505CA0 are rebuilt too
   (CAIAgentIntruderCombat.cpp). Load and Save are the base's (slots 3 and 4). Namespace game::ai. */
#ifndef S4R_CAIAGENTINTRUDERCOMBAT_HPP
#define S4R_CAIAGENTINTRUDERCOMBAT_HPP

#include "msvc6.h"
#include "game/ai/agents/CAIAgent.hpp"

namespace game::ai::sectors {
class CAINormalSectorAI;
}

namespace game::ai::agents {
class CAIAgentIntruderCombat : public CAIAgent {
public:
    sectors::CAINormalSectorAI *owner;           /* +0x24: the sector AI the agent belongs to; 0 until 0x513260 or 0x511850 sets it */
    uint32_t        kindIndex;       /* +0x28: the index (0 to 5) of the kind the next scan uses (NextScan, 0x505C70); zeroed by the constructor */

    /* the rebuilt members; the hook thunks S4R_CAIAgentIntruderCombat_* below call these */
    CAIAgentIntruderCombat *Ctor();  /* 0x505A60 (ret 0) */
    void DtorBody();  /* 0x505AA0 (ret 0) */
    CAIAgentIntruderCombat *DeletingDtor(uint32_t flags);  /* 0x505A80 (slot 0, ret 4) */
    void SendToFreePlace(uint32_t id);  /* 0x505BE0 (ret 4) */
    uint32_t NextScan();  /* 0x505C70 (ret 0) */
    uint32_t ScanKind(uint32_t kind);  /* 0x505CA0 (ret 4) */
    uint32_t Tick(uint32_t now, uint32_t budget);  /* 0x505AB0 (slot 1, ret 8: returns 0) */
};
}

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(offsetof(game::ai::agents::CAIAgentIntruderCombat, owner) == 0x24, "CAIAgentIntruderCombat layout");
static_assert(offsetof(game::ai::agents::CAIAgentIntruderCombat, kindIndex) == 0x28, "CAIAgentIntruderCombat layout");
#pragma clang diagnostic pop

/* hook entry points (the rebuilt code of CAIAgentIntruderCombat.cpp; thiscall) */
game::ai::agents::CAIAgentIntruderCombat *CC_THISCALL S4R_CAIAgentIntruderCombat_Ctor(game::ai::agents::CAIAgentIntruderCombat *self);       /* 0x505A60 (ret 0) */
game::ai::agents::CAIAgentIntruderCombat *CC_THISCALL S4R_CAIAgentIntruderCombat_DeletingDtor(game::ai::agents::CAIAgentIntruderCombat *self, uint32_t flags); /* 0x505A80 (slot 0, ret 4) */
void CC_THISCALL S4R_CAIAgentIntruderCombat_DtorBody(game::ai::agents::CAIAgentIntruderCombat *self);                                       /* 0x505AA0 (ret 0) */
uint32_t CC_THISCALL S4R_CAIAgentIntruderCombat_Tick(game::ai::agents::CAIAgentIntruderCombat *self, uint32_t now, uint32_t budget);       /* 0x505AB0 (slot 1, ret 8: returns 0) */
void CC_THISCALL S4R_CAIAgentIntruderCombat_SendToFreePlace(game::ai::agents::CAIAgentIntruderCombat *self, uint32_t id);                  /* 0x505BE0 (ret 4) */
uint32_t CC_THISCALL S4R_CAIAgentIntruderCombat_NextScan(game::ai::agents::CAIAgentIntruderCombat *self);                                 /* 0x505C70 (ret 0) */
uint32_t CC_THISCALL S4R_CAIAgentIntruderCombat_ScanKind(game::ai::agents::CAIAgentIntruderCombat *self, uint32_t kind);                   /* 0x505CA0 (ret 4) */
/* 0x509A40 (the scan iterator's init, defined in CAIAgentIntruderCombat.cpp with the struct SAIIntruderIterator (SAIIntruderIterator.hpp); thiscall, three stack
   arguments, ret 0xC; returns the iterator in eax). The iterator is a void pointer here. */
void *CC_THISCALL S4R_SAIIntruderIterator_Init(void *iter, uint32_t playerId, uint32_t kind, uint32_t value);

#endif
