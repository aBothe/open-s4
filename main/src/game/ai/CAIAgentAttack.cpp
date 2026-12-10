/*
 * CAIAgentAttack.cpp - CAIAgentAttack (CAIAgentAttack.hpp), the attack agent of a player's AI (vtable 0x5F5A94).
 * Rebuilt in this milestone: the constructor (0x503540), the deleting destructor (0x5035A0), the body (0x5035C0, a jump
 * to the base body), Init (0x5037D0: the random start time and chance), Reset (0x503820: the target and the count), Load
 * (slot 3, 0x5035D0) and Save (slot 4, 0x503680). The tick (slot 1, 0x504020) and its helpers are not rebuilt yet.
 * The base's Load and Save are called inside (CAIAgent.cpp).
 */
#include "s4.h"
#include "game/ai/AIStreamCalls.hpp"
#include "game/ai/CAIAgent.hpp"
#include "game/ai/CAIAgentAttack.hpp"

using game::ai::CAIAgent;
using game::ai::CAIAgentAttack;
using game::ai::stream::StreamReadDword;
using game::ai::stream::StreamReadIndex;
using game::ai::stream::StreamReadDwordExpect;
using game::ai::stream::StreamWriteDword;
using game::ai::stream::StreamWriteTag;

#define AI_VTABLE_CAIAGENTATTACK ((const void *)0x005F5A94)
#define AI_ATTACK_NAME           ((const char *)0x0065E560)   /* 'attack' */

/* the AI's random generator: a pointer (at 0x7D894C) to a block of two dwords, the seed (+0) and the counter (+4).
   The seed steps as seed = seed * 0x6C078965 + 1 after the counter is counted up (Init, 0x5037D0). */
#define g_aiRandom    GAME_VAR(uint32_t *, 0x007D894C)
/* the game tick of the AI (0x7D8950, written by 0x5085E0; CAIMain.cpp uses the same address) */
#define g_aiTickValue GAME_VAR(int, 0x007D8950)

/* the tags of the attack part, after the base's part (the original's values) */
#define AI_ATTACK_TAG_BEGIN  0xA59F4000u   /* before the one-value index (the state) */
#define AI_ATTACK_TAG_FIELDS 0xA59F4002u   /* before the nine counters and the ten dwords of the fields */
#define AI_ATTACK_TAG_END    0xA59F4001u   /* the end of the part */

/* 0x503540 (ret 0): the constructor (thiscall, no arguments; the original's EH frame for the Init call is not
   reproduced: Init cannot throw). The base constructor stores the base vtable first, so this one stores its own
   vtable next (the vptr rule), then the owner and the start values. */
CAIAgentAttack *CC_THISCALL S4R_CAIAgentAttack_Ctor(CAIAgentAttack *self)
{
    S4R_CAIAgent_Ctor(self, AI_ATTACK_NAME);
    self->vtable = AI_VTABLE_CAIAGENTATTACK;
    self->owner = nullptr;
    S4R_CAIAgentAttack_Init(self);
    return self;
}

/* 0x5035C0 (ret 0): the body. The original jumps to the base body (0x5030F0), which sets the base vtable and leaves
   the scheduler's list; the same call here. */
void CC_THISCALL S4R_CAIAgentAttack_DtorBody(CAIAgentAttack *self)
{
    S4R_CAIAgent_DtorBody(self);
}

/* 0x5035A0 (ret 4): the deleting destructor (slot 0): the body, then the free (0x5AFEF6) when the flag's bit 0 is set. */
CAIAgentAttack *CC_THISCALL S4R_CAIAgentAttack_DeletingDtor(CAIAgentAttack *self, uint32_t flags)
{
    S4R_CAIAgentAttack_DtorBody(self);
    if (flags & 1)
        game_delete(self);
    return self;
}

/* 0x5037D0 (ret 0, thiscall: this = the agent): Init. The state, the step and the strength start at zero; one draw of
   the AI's generator gives the next time (g_aiTickValue + 0x200 + 0 to 127) and the chance is 0x51E; the reset of the
   target and the count (0x503820) ends it (the original's tail jump). */
void CC_THISCALL S4R_CAIAgentAttack_Init(CAIAgentAttack *self)
{
    self->state = 0;
    self->step = 0;
    self->strengthNeeded = 0;
    uint32_t *gen = g_aiRandom;
    gen[1] += 1;                          /* the counter */
    gen[0] = gen[0] * 0x6C078965u + 1;    /* the seed */
    self->chance = 0x51E;
    self->nextTime = ((gen[0] >> 16) & 0x7F) + 0x200 + g_aiTickValue;
    S4R_CAIAgentAttack_Reset(self);
}

/* 0x503820 (ret 0, thiscall): Reset. The target player, the second target and the field 0x44 and the count are zeroed. */
void CC_THISCALL S4R_CAIAgentAttack_Reset(CAIAgentAttack *self)
{
    self->targetPlayer = 0;
    self->targetB = 0;
    self->field44 = 0;
    self->countLo = 0;
    self->countHi = 0;
}

/* 0x5035D0 (ret 8): slot 3, the load (stdcall: the agent, the stream). The original first runs Init (0x5037D0), then
   reads the tag 0xA59F4000, the index (1, min 1, max 1), the base's part (0x503110), the tag 0xA59F4002, the state (an
   index from 0 to 3), nine dwords into +0x2C to +0x4C, and the tag 0xA59F4001. */
void CC_STDCALL S4R_CAIAgentAttack_Load(CAIAgentAttack *self, void *stream)
{
    S4R_CAIAgentAttack_Init(self);
    StreamReadDwordExpect(stream, AI_ATTACK_TAG_BEGIN);
    StreamReadIndex(stream, 1, 1);
    S4R_CAIAgent_Load(self, stream);
    StreamReadDwordExpect(stream, AI_ATTACK_TAG_FIELDS);
    self->state = StreamReadIndex(stream, 0, 3);
    self->step = StreamReadDword(stream);
    self->strengthNeeded = StreamReadDword(stream);
    self->nextTime = StreamReadDword(stream);
    self->chance = StreamReadDword(stream);
    self->targetPlayer = StreamReadDword(stream);
    self->targetB = StreamReadDword(stream);
    self->field44 = StreamReadDword(stream);
    self->countLo = StreamReadDword(stream);
    self->countHi = StreamReadDword(stream);
    StreamReadDwordExpect(stream, AI_ATTACK_TAG_END);
}

/* 0x503680 (ret 8): slot 4, the save (stdcall: the agent, the stream). Writes the tag 0xA59F4000, the value 1, the base's
   part (0x503160), the tag 0xA59F4002, the state and the nine fields (ten dwords in all), and the tag 0xA59F4001. */
void CC_STDCALL S4R_CAIAgentAttack_Save(CAIAgentAttack *self, void *stream)
{
    StreamWriteTag(stream, AI_ATTACK_TAG_BEGIN);
    StreamWriteDword(stream, 1);
    S4R_CAIAgent_Save(self, stream);
    StreamWriteTag(stream, AI_ATTACK_TAG_FIELDS);
    StreamWriteDword(stream, self->state);
    StreamWriteDword(stream, self->step);
    StreamWriteDword(stream, self->strengthNeeded);
    StreamWriteDword(stream, self->nextTime);
    StreamWriteDword(stream, self->chance);
    StreamWriteDword(stream, self->targetPlayer);
    StreamWriteDword(stream, self->targetB);
    StreamWriteDword(stream, self->field44);
    StreamWriteDword(stream, self->countLo);
    StreamWriteDword(stream, self->countHi);
    StreamWriteTag(stream, AI_ATTACK_TAG_END);
}
