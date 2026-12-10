/* game/ai/CAIAgentDarkTribeAttack.hpp - CAIAgentDarkTribeAttack (RTTI name, vtable 0x5F58A4): the attack agent of the Dark
   Tribe's AI. Its constructor (0x501B00, rebuilt) is called by the function 0x511040 (original, its only caller)
   with the name "dark attack"; its owner (+0x24) is the player's AI object. Its vtable: slot 0 the deleting destructor
   (0x501B70), slot 1 the tick (0x502BC0, not rebuilt yet), slot 2 the base's no-op, slots 3 and 4 its own Load (0x501BA0)
   and Save (0x501C50), which use the tags 0xA59F1000 to 0xA59F1002. Init (0x501CE0) is rebuilt. Namespace game::ai.

   The field names come from Init, Load and Save (the tick is not rebuilt yet, so the meanings are guesses from the stores). */
#ifndef S4R_CAIAGENTDARKTRIBEATTACK_HPP
#define S4R_CAIAGENTDARKTRIBEATTACK_HPP

#include "msvc6.h"
#include "game/ai/CAIAgent.hpp"

namespace game::ai {
class CAIAgentDarkTribeAttack : public CAIAgent {
public:
    void           *owner;           /* +0x24: the player's AI object (its player index at owner->+4->+0xC); zeroed by the constructor */
    uint32_t        kind;            /* +0x28: 0 at Init; Load and Save write it as an index from 0 to 7 */
    uint32_t        valueA;          /* +0x2C: 0 at Init; saved (a count or a strength; not named by the lifecycle) */
    uint32_t        valueB;          /* +0x30: -1 at Init; saved */
    uint32_t        valueC;          /* +0x34: not set by Init; saved */
    uint32_t        valueD;          /* +0x38: not set by Init; saved */
    uint32_t        nextTime;        /* +0x3C: the game tick of the next check: at Init the tick + the record's +0x58 * 840 + a draw (0 without an owner); saved from version 2 on */
    uint32_t        valueE;          /* +0x40: 0 at Init; saved */
};
}

/* the base is public data, so the offsets are checked with offsetof on purpose (as CAIAgentAttack does) */
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(offsetof(game::ai::CAIAgentDarkTribeAttack, owner) == 0x24, "CAIAgentDarkTribeAttack layout");
static_assert(offsetof(game::ai::CAIAgentDarkTribeAttack, kind) == 0x28, "CAIAgentDarkTribeAttack layout");
static_assert(offsetof(game::ai::CAIAgentDarkTribeAttack, valueA) == 0x2C, "CAIAgentDarkTribeAttack layout");
static_assert(offsetof(game::ai::CAIAgentDarkTribeAttack, valueB) == 0x30, "CAIAgentDarkTribeAttack layout");
static_assert(offsetof(game::ai::CAIAgentDarkTribeAttack, valueC) == 0x34, "CAIAgentDarkTribeAttack layout");
static_assert(offsetof(game::ai::CAIAgentDarkTribeAttack, valueD) == 0x38, "CAIAgentDarkTribeAttack layout");
static_assert(offsetof(game::ai::CAIAgentDarkTribeAttack, nextTime) == 0x3C, "CAIAgentDarkTribeAttack layout");
static_assert(offsetof(game::ai::CAIAgentDarkTribeAttack, valueE) == 0x40, "CAIAgentDarkTribeAttack layout");
#pragma clang diagnostic pop

/* hook entry points (CAIAgentDarkTribeAttack.cpp; thiscall unless noted) */
game::ai::CAIAgentDarkTribeAttack *CC_THISCALL S4R_CAIAgentDarkTribeAttack_Ctor(game::ai::CAIAgentDarkTribeAttack *self);        /* 0x501B00 (ret 0) */
game::ai::CAIAgentDarkTribeAttack *CC_THISCALL S4R_CAIAgentDarkTribeAttack_DeletingDtor(game::ai::CAIAgentDarkTribeAttack *self, uint32_t flags); /* 0x501B70 (slot 0, ret 4) */
void CC_THISCALL S4R_CAIAgentDarkTribeAttack_DtorBody(game::ai::CAIAgentDarkTribeAttack *self);                                  /* 0x501B90 (ret 0) */
void CC_STDCALL S4R_CAIAgentDarkTribeAttack_Load(game::ai::CAIAgentDarkTribeAttack *self, void *stream);                         /* 0x501BA0 (slot 3, ret 8) */
void CC_STDCALL S4R_CAIAgentDarkTribeAttack_Save(game::ai::CAIAgentDarkTribeAttack *self, void *stream);                         /* 0x501C50 (slot 4, ret 8) */
void CC_THISCALL S4R_CAIAgentDarkTribeAttack_Init(game::ai::CAIAgentDarkTribeAttack *self);                                      /* 0x501CE0 (ret 0) */

#endif
