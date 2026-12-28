/* game/ai/CAIAgentAttack.hpp - CAIAgentAttack (RTTI name, vtable 0x5F5A94): the attack agent of a player's AI. It is
   built by the player's AI constructor (0x512650, original) with the name "attack"; its owner (+0x24) is that player's AI
   object. Its tick (slot 1, 0x504020, rebuilt) is a state machine over the states 0 to 3: 0 waits for a target (the
   draws of the chance and the kind, then the target search and the assignment of the candidates), 1 starts the attack
   (StartAttack), 2 processes the attack's nodes (ProcessNodes) and 3 notifies them (NotifyMode3Nodes). The helpers of the
   tick are rebuilt too (0x503730 to 0x503EE0). The save and load (slots 4 and 3) write its own fields after the base's
   part. Namespace game::ai. */
#ifndef S4R_CAIAGENTATTACK_HPP
#define S4R_CAIAGENTATTACK_HPP

#include "msvc6.h"

namespace game::ai::taskforce {
class CAITaskForce;
}
#include "game/ai/agents/CAIAgent.hpp"

namespace io::stream {
class CMemStream;
}

namespace game::ai::sectors {
class CAINormalSectorAI;
}

namespace game::ai::agents {
class CAIAgentAttack : public CAIAgent {
public:
    sectors::CAINormalSectorAI *owner;           /* +0x24: the sector AI the agent belongs to; 0 until 0x513260 or 0x511850 sets it */
    uint32_t        state;           /* +0x28: the state of the tick's switch (0 to 3); the save and load write it as the index (0 to 3) */
    uint32_t        step;            /* +0x2C: a step counter of the strength check (compared with 15 in the check); saved */
    uint32_t        strengthNeeded;  /* +0x30: the strength the attack needs (scaled by the owner's table in the check); saved */
    uint32_t        nextTime;        /* +0x34: the game tick (g_aiTickValue) from which the next check runs; set by Init */
    uint32_t        chance;          /* +0x38: the chance threshold of the random draw (0x51E at Init, grows by 0x51E up to 0x28F5); saved */
    uint32_t        targetPlayer;    /* +0x3C: the player the attack is aimed at (0 when none); cleared by Reset; saved */
    uint32_t        targetB;         /* +0x40: the count of the target (0x508230 of it, the second value of the target); cleared by Reset; saved */
    uint32_t        targetOwnerPlayer; /* +0x44: the player that owns the target (0x5083A0 of it); cleared by Reset and saved */
    uint32_t        countLo;         /* +0x48: the low word of the count (countLo + countHi * 0x10000); cleared by Reset; saved */
    uint32_t        countHi;         /* +0x4C: the high word of the count; cleared by Reset; saved */

    /* the rebuilt members; the hook thunks S4R_CAIAgentAttack_* below call these */
    CAIAgentAttack *Ctor();  /* 0x503540 (ret 0) */
    void DtorBody();  /* 0x5035C0 (ret 0) */
    CAIAgentAttack *DeletingDtor(uint32_t flags);  /* 0x5035A0 (slot 0, ret 4) */
    void Init();  /* 0x5037D0 (ret 0) */
    void Reset();  /* 0x503820 (ret 0) */
    void Load(io::stream::CMemStream &stream);  /* 0x5035D0 (slot 3, ret 8) */
    void Save(io::stream::CMemStream &stream);  /* 0x503680 (slot 4, ret 8) */
    uint32_t Tick(uint32_t now, uint32_t budget);  /* 0x504020 (slot 1, ret 8) */
    uint8_t AssignAttackers(uint32_t arg);  /* 0x503B00 (ret 4) */
    int32_t CountMode3Nodes();  /* 0x503CF0 (ret 0) */
    void RemoveNodesOfMode(uint32_t mode);  /* 0x503D50 (ret 4) */
    int32_t NotifyMode3Nodes();  /* 0x503DB0 (ret 0) */
    int32_t ProcessNodes();  /* 0x503EE0 (ret 0) */
    void SetCounters(uint32_t step, uint32_t strength);  /* 0x503730 (ret 8) */
    uint8_t StartAttack(uint32_t kind, uint32_t arg);  /* 0x503750 (ret 8) */
    uint8_t SetTarget(uint32_t id);  /* 0x503840 (ret 4) */
    uint8_t FindTarget(uint32_t targetPlayerId, uint32_t mode);  /* 0x5038E0 (ret 8) */
    uint8_t CheckTarget(uint8_t flag);  /* 0x503A90 (ret 4) */
    void ResetCountUnlessSectorRecordNear();  /* 0x5038A0 (thiscall, no argument; ret 0) */
};
}

/* the base is public data, so the offsets are checked with offsetof on purpose (as CAIAgentEvaluation does) */
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(offsetof(game::ai::agents::CAIAgentAttack, owner) == 0x24, "CAIAgentAttack layout");
static_assert(offsetof(game::ai::agents::CAIAgentAttack, state) == 0x28, "CAIAgentAttack layout");
static_assert(offsetof(game::ai::agents::CAIAgentAttack, step) == 0x2C, "CAIAgentAttack layout");
static_assert(offsetof(game::ai::agents::CAIAgentAttack, strengthNeeded) == 0x30, "CAIAgentAttack layout");
static_assert(offsetof(game::ai::agents::CAIAgentAttack, nextTime) == 0x34, "CAIAgentAttack layout");
static_assert(offsetof(game::ai::agents::CAIAgentAttack, chance) == 0x38, "CAIAgentAttack layout");
static_assert(offsetof(game::ai::agents::CAIAgentAttack, targetPlayer) == 0x3C, "CAIAgentAttack layout");
static_assert(offsetof(game::ai::agents::CAIAgentAttack, targetB) == 0x40, "CAIAgentAttack layout");
static_assert(offsetof(game::ai::agents::CAIAgentAttack, targetOwnerPlayer) == 0x44, "CAIAgentAttack layout");
static_assert(offsetof(game::ai::agents::CAIAgentAttack, countLo) == 0x48, "CAIAgentAttack layout");
static_assert(offsetof(game::ai::agents::CAIAgentAttack, countHi) == 0x4C, "CAIAgentAttack layout");
#pragma clang diagnostic pop

/* hook entry points: CAIAgentAttack.cpp (lifecycle and the tick), CAIAgentAttack_Search.cpp (the target helpers) and
   CAIAgentAttack_Nodes.cpp (the node list helpers). Thiscall unless noted. */
game::ai::agents::CAIAgentAttack *CC_THISCALL S4R_CAIAgentAttack_Ctor(game::ai::agents::CAIAgentAttack *self);       /* 0x503540 (ret 0) */
game::ai::agents::CAIAgentAttack *CC_THISCALL S4R_CAIAgentAttack_DeletingDtor(game::ai::agents::CAIAgentAttack *self, uint32_t flags); /* 0x5035A0 (slot 0, ret 4) */
void CC_THISCALL S4R_CAIAgentAttack_DtorBody(game::ai::agents::CAIAgentAttack *self);                        /* 0x5035C0 (ret 0) */
void CC_THISCALL S4R_CAIAgentAttack_Init(game::ai::agents::CAIAgentAttack *self);                            /* 0x5037D0 (ret 0) */
void CC_THISCALL S4R_CAIAgentAttack_Reset(game::ai::agents::CAIAgentAttack *self);                           /* 0x503820 (ret 0) */
void CC_STDCALL S4R_CAIAgentAttack_Load(game::ai::agents::CAIAgentAttack *self, io::stream::CMemStream *stream);               /* 0x5035D0 (slot 3, ret 8) */
void CC_STDCALL S4R_CAIAgentAttack_Save(game::ai::agents::CAIAgentAttack *self, io::stream::CMemStream *stream);               /* 0x503680 (slot 4, ret 8) */
uint32_t CC_THISCALL S4R_CAIAgentAttack_Tick(game::ai::agents::CAIAgentAttack *self, uint32_t now, uint32_t budget); /* 0x504020 (slot 1, ret 8) */

/* CAIAgentAttack_Search.cpp */
void CC_THISCALL S4R_CAIAgentAttack_SetCounters(game::ai::agents::CAIAgentAttack *self, uint32_t step, uint32_t strength); /* 0x503730 (ret 8) */
uint8_t CC_THISCALL S4R_CAIAgentAttack_StartAttack(game::ai::agents::CAIAgentAttack *self, uint32_t kind, uint32_t arg);  /* 0x503750 (ret 8) */
uint8_t CC_THISCALL S4R_CAIAgentAttack_SetTarget(game::ai::agents::CAIAgentAttack *self, uint32_t id);                    /* 0x503840 (ret 4) */
uint8_t CC_THISCALL S4R_CAIAgentAttack_FindTarget(game::ai::agents::CAIAgentAttack *self, uint32_t targetPlayerId, uint32_t mode); /* 0x5038E0 (ret 8) */
uint8_t CC_THISCALL S4R_CAIAgentAttack_CheckTarget(game::ai::agents::CAIAgentAttack *self, uint8_t flag);                 /* 0x503A90 (ret 4) */
void CC_THISCALL S4R_CAIAgentAttack_ResetCountUnlessSectorRecordNear(game::ai::agents::CAIAgentAttack *self); /* 0x5038A0 (thiscall, no argument; ret 0) */

/* CAIAgentAttack_Nodes.cpp */
uint8_t CC_THISCALL S4R_CAIAgentAttack_AssignAttackers(game::ai::agents::CAIAgentAttack *self, uint32_t arg);            /* 0x503B00 (ret 4) */
int32_t CC_THISCALL S4R_CAIAgentAttack_CountMode3Nodes(game::ai::agents::CAIAgentAttack *self);                           /* 0x503CF0 (ret 0) */
void CC_THISCALL S4R_CAIAgentAttack_RemoveNodesOfMode(game::ai::agents::CAIAgentAttack *self, uint32_t mode);             /* 0x503D50 (ret 4) */
int32_t CC_THISCALL S4R_CAIAgentAttack_NotifyMode3Nodes(game::ai::agents::CAIAgentAttack *self);                          /* 0x503DB0 (ret 0) */
uint8_t CC_STDCALL S4R_CAIAgentAttack_FindNodeNear(game::ai::taskforce::CAITaskForce *node, uint32_t range, int32_t *out);                     /* 0x503E60 (stdcall, ret 0xC) */
int32_t CC_THISCALL S4R_CAIAgentAttack_ProcessNodes(game::ai::agents::CAIAgentAttack *self);                              /* 0x503EE0 (ret 0) */

#endif
