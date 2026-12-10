/* game/ai/CAIAgentAttack.hpp - CAIAgentAttack (RTTI name, vtable 0x5F5A94): the attack agent of a player's AI. It is
   built by the player's AI constructor (0x512650, original) with the name "attack"; its owner (+0x24) is that player's AI
   object. Its tick (slot 1) is a state machine over the states 0 to 3 (the attack checks, original tick 0x504020, not yet
   rebuilt); the save and load (slots 4 and 3) write its own fields after the base's part. Namespace game::ai. */
#ifndef S4R_CAIAGENTATTACK_HPP
#define S4R_CAIAGENTATTACK_HPP

#include "msvc6.h"
#include "game/ai/CAIAgent.hpp"

namespace game::ai {
class CAIAgentAttack : public CAIAgent {
public:
    void           *owner;           /* +0x24: the player's AI object (its player index at owner->+4->+0xC, its list at owner+0x5C); zeroed by the constructor */
    uint32_t        state;           /* +0x28: the state of the tick's switch (0 to 3); the save and load write it as the index (0 to 3) */
    uint32_t        step;            /* +0x2C: a step counter of the strength check (compared with 14 in the check); saved */
    uint32_t        strengthNeeded;  /* +0x30: the strength the attack needs (scaled by the owner's table in the check); saved */
    uint32_t        nextTime;        /* +0x34: the game tick (g_aiTickValue) from which the next check runs; set by Init */
    uint32_t        chance;          /* +0x38: the chance threshold of the random draw (0x51E at Init, grows by 0x51E up to 0x28F5); saved */
    uint32_t        targetPlayer;    /* +0x3C: the player the attack is aimed at (0 when none); cleared by Reset; saved */
    uint32_t        targetB;         /* +0x40: a second target value (the other argument of the target lookup); cleared by Reset; saved */
    uint32_t        field44;         /* +0x44: a value cleared by Reset and saved; its use is not yet known */
    uint32_t        countLo;         /* +0x48: the low word of the count (countLo + countHi * 0x10000); cleared by Reset; saved */
    uint32_t        countHi;         /* +0x4C: the high word of the count; cleared by Reset; saved */
};
}

/* the base is public data, so the offsets are checked with offsetof on purpose (as CAIAgentEvaluation does) */
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(offsetof(game::ai::CAIAgentAttack, owner) == 0x24, "CAIAgentAttack layout");
static_assert(offsetof(game::ai::CAIAgentAttack, state) == 0x28, "CAIAgentAttack layout");
static_assert(offsetof(game::ai::CAIAgentAttack, step) == 0x2C, "CAIAgentAttack layout");
static_assert(offsetof(game::ai::CAIAgentAttack, strengthNeeded) == 0x30, "CAIAgentAttack layout");
static_assert(offsetof(game::ai::CAIAgentAttack, nextTime) == 0x34, "CAIAgentAttack layout");
static_assert(offsetof(game::ai::CAIAgentAttack, chance) == 0x38, "CAIAgentAttack layout");
static_assert(offsetof(game::ai::CAIAgentAttack, targetPlayer) == 0x3C, "CAIAgentAttack layout");
static_assert(offsetof(game::ai::CAIAgentAttack, targetB) == 0x40, "CAIAgentAttack layout");
static_assert(offsetof(game::ai::CAIAgentAttack, field44) == 0x44, "CAIAgentAttack layout");
static_assert(offsetof(game::ai::CAIAgentAttack, countLo) == 0x48, "CAIAgentAttack layout");
static_assert(offsetof(game::ai::CAIAgentAttack, countHi) == 0x4C, "CAIAgentAttack layout");
#pragma clang diagnostic pop

/* hook entry points (the rebuilt code of CAIAgentAttack.cpp; thiscall unless noted) */
game::ai::CAIAgentAttack *CC_THISCALL S4R_CAIAgentAttack_Ctor(game::ai::CAIAgentAttack *self);       /* 0x503540 (ret 0) */
game::ai::CAIAgentAttack *CC_THISCALL S4R_CAIAgentAttack_DeletingDtor(game::ai::CAIAgentAttack *self, uint32_t flags); /* 0x5035A0 (slot 0, ret 4) */
void CC_THISCALL S4R_CAIAgentAttack_DtorBody(game::ai::CAIAgentAttack *self);                        /* 0x5035C0 (ret 0) */
void CC_THISCALL S4R_CAIAgentAttack_Init(game::ai::CAIAgentAttack *self);                            /* 0x5037D0 (ret 0) */
void CC_THISCALL S4R_CAIAgentAttack_Reset(game::ai::CAIAgentAttack *self);                           /* 0x503820 (ret 0) */
void CC_STDCALL S4R_CAIAgentAttack_Load(game::ai::CAIAgentAttack *self, void *stream);               /* 0x5035D0 (slot 3, ret 8) */
void CC_STDCALL S4R_CAIAgentAttack_Save(game::ai::CAIAgentAttack *self, void *stream);               /* 0x503680 (slot 4, ret 8) */

#endif
