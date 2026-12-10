/*
 * CAIAgentDarkTribeAttack.cpp - CAIAgentDarkTribeAttack (CAIAgentDarkTribeAttack.hpp), the attack agent of the Dark Tribe's
 * AI (vtable 0x5F58A4). Rebuilt here: the constructor (0x501B00), the deleting destructor (0x501B70), the body (0x501B90, a
 * jump to the base body), Init (0x501CE0), Load (slot 3, 0x501BA0) and Save (slot 4, 0x501C50). The tick (slot 1, 0x502BC0)
 * and its helpers are not rebuilt yet; the base's no-op (slot 2, 0x501B50) is inherited.
 *
 * The constructor is the one the original calls with the name "dark attack" (0x65E2C8). Its EH frame (0x5BA458) around the
 * Init call is not reproduced: Init cannot throw (the same as CAIAgentAttack's constructor).
 */
#include "s4.h"
#include "game/ai/AIConstants.hpp"
#include "game/ai/AIStreamCalls.hpp"
#include "game/ai/CAIAgent.hpp"
#include "game/ai/CAIAgentDarkTribeAttack.hpp"

using game::ai::CAIAgent;
using game::ai::CAIAgentDarkTribeAttack;
using game::ai::stream::StreamReadDword;
using game::ai::stream::StreamReadIndex;
using game::ai::stream::StreamReadDwordExpect;
using game::ai::stream::StreamWriteDword;
using game::ai::stream::StreamWriteTag;

#define AI_VTABLE_DARKTRIBEATTACK ((const void *)0x005F58A4)
#define AI_DARKTRIBEATTACK_NAME   ((const char *)0x0065E2C8)   /* 'dark attack' */

/* the tags of the attack part, after the base's part (the original's values; Load expects them in this order) */
#define AI_DT_ATTACK_TAG_BEGIN  0xA59F1000u   /* before the version (1 or 2) */
#define AI_DT_ATTACK_TAG_FIELDS 0xA59F1002u   /* before the fields */
#define AI_DT_ATTACK_TAG_END    0xA59F1001u   /* the end of the part */

/* the record of the owner's player (0x805F50 + p * 0x17C): the dword at +0x58 is the factor of the Init time (times 840) */
#define AI_DT_ATTACK_RECORD_FACTOR 0x58

/* a field of an object at a byte offset (the owner and the player object are not rebuilt types here) */
template <typename T>
static T &DarkAttackField(void *base, uint32_t offset)
{
    return *reinterpret_cast<T *>(static_cast<uint8_t *>(base) + offset);
}

/* the player index of an agent: owner+4 is the player object, its +0xC the index */
static uint32_t DarkAttackPlayerIndex(void *owner)
{
    void *player = DarkAttackField<void *>(owner, AI_OWNER_PLAYER);
    return DarkAttackField<uint32_t>(player, AI_OWNER_PLAYER_INDEX);
}

/* 0x501B00 (ret 0): the constructor (thiscall, no arguments). The base constructor stores the base vtable first, so this
   one stores its own vtable next (the vptr rule), then zeroes the owner (the original zeroes it before the vtable; the
   order of the two stores is not observable) and runs Init. */
CAIAgentDarkTribeAttack *CC_THISCALL S4R_CAIAgentDarkTribeAttack_Ctor(CAIAgentDarkTribeAttack *self)
{
    S4R_CAIAgent_Ctor(self, AI_DARKTRIBEATTACK_NAME);
    self->vtable = AI_VTABLE_DARKTRIBEATTACK;
    self->owner = nullptr;
    S4R_CAIAgentDarkTribeAttack_Init(self);
    return self;
}

/* 0x501B90 (ret 0): the body. The original jumps to the base body (0x5030F0); the same call here. */
void CC_THISCALL S4R_CAIAgentDarkTribeAttack_DtorBody(CAIAgentDarkTribeAttack *self)
{
    S4R_CAIAgent_DtorBody(self);
}

/* 0x501B70 (ret 4): the deleting destructor (slot 0): the body, then the free (0x5AFEF6) when the flag's bit 0 is set. */
CAIAgentDarkTribeAttack *CC_THISCALL S4R_CAIAgentDarkTribeAttack_DeletingDtor(CAIAgentDarkTribeAttack *self, uint32_t flags)
{
    S4R_CAIAgentDarkTribeAttack_DtorBody(self);
    if (flags & 1)
        game_delete(self);
    return self;
}

/* 0x501CE0 (ret 0, thiscall): Init. The kind, valueA and valueE start at zero and valueB at -1. Without an owner the
   nextTime is zero. With an owner, the record P of the owner's player (AI_PLAYER_RECORD_TABLE + index * 0x17C) gives the
   factor at P+0x58, and one draw of the AI's generator adds the low byte of its seed's second word (bits 16 to 23) to
   tick + factor * 840 (the tick is AI_GAME_TICK). The valueC and valueD fields are not set here. */
void CC_THISCALL S4R_CAIAgentDarkTribeAttack_Init(CAIAgentDarkTribeAttack *self)
{
    self->kind = 0;
    self->valueA = 0;
    self->valueB = 0xFFFFFFFFu;
    self->valueE = 0;
    void *owner = self->owner;
    if (owner == nullptr) {
        self->nextTime = 0;
        return;
    }
    uint32_t p = DarkAttackPlayerIndex(owner);
    uint32_t *rec = *reinterpret_cast<uint32_t **>(static_cast<uintptr_t>(AI_PLAYER_RECORD_TABLE) + p * AI_PLAYER_RECORD_STRIDE);
    uint32_t factor = DarkAttackField<uint32_t>(rec, AI_DT_ATTACK_RECORD_FACTOR);
    uint32_t *gen = AI_RANDOM_BLOCK;
    gen[1] += 1;                          /* the counter */
    gen[0] = gen[0] * 0x6C078965u + 1;    /* the seed */
    uint32_t draw = (gen[0] >> 16) & 0xFF;
    self->nextTime = AI_GAME_TICK + factor * AI_PLAYER_TIME_FACTOR + draw;
}

/* 0x501BA0 (ret 8): slot 3, the load (stdcall: the agent, the stream). The original first runs Init (0x501CE0), then reads
   the tag 0xA59F1000, the version (1 or 2), the base's part (0x503110), the tag 0xA59F1002, the kind (an index 0 to 7), the
   dwords valueA, valueB, valueC, valueD and valueE, the nextTime only when the version is above 1 (otherwise zero), and the
   tag 0xA59F1001. */
void CC_STDCALL S4R_CAIAgentDarkTribeAttack_Load(CAIAgentDarkTribeAttack *self, void *stream)
{
    S4R_CAIAgentDarkTribeAttack_Init(self);
    StreamReadDwordExpect(stream, AI_DT_ATTACK_TAG_BEGIN);
    uint32_t version = StreamReadIndex(stream, 1, 2);
    S4R_CAIAgent_Load(self, stream);
    StreamReadDwordExpect(stream, AI_DT_ATTACK_TAG_FIELDS);
    self->kind = StreamReadIndex(stream, 0, 7);
    self->valueA = StreamReadDword(stream);
    self->valueB = StreamReadDword(stream);
    self->valueC = StreamReadDword(stream);
    self->valueD = StreamReadDword(stream);
    self->valueE = StreamReadDword(stream);
    if (version > 1)
        self->nextTime = StreamReadDword(stream);
    else
        self->nextTime = 0;
    StreamReadDwordExpect(stream, AI_DT_ATTACK_TAG_END);
}

/* 0x501C50 (ret 8): slot 4, the save (stdcall: the agent, the stream). Writes the tag 0xA59F1000, the version 2, the base's
   part (0x503160), the tag 0xA59F1002, the kind, valueA to valueE, nextTime, and the tag 0xA59F1001. */
void CC_STDCALL S4R_CAIAgentDarkTribeAttack_Save(CAIAgentDarkTribeAttack *self, void *stream)
{
    StreamWriteTag(stream, AI_DT_ATTACK_TAG_BEGIN);
    StreamWriteDword(stream, 2);
    S4R_CAIAgent_Save(self, stream);
    StreamWriteTag(stream, AI_DT_ATTACK_TAG_FIELDS);
    StreamWriteDword(stream, self->kind);
    StreamWriteDword(stream, self->valueA);
    StreamWriteDword(stream, self->valueB);
    StreamWriteDword(stream, self->valueC);
    StreamWriteDword(stream, self->valueD);
    StreamWriteDword(stream, self->valueE);
    StreamWriteDword(stream, self->nextTime);
    StreamWriteTag(stream, AI_DT_ATTACK_TAG_END);
}
