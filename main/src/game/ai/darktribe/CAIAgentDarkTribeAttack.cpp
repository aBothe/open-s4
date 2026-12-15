/**
 * @file CAIAgentDarkTribeAttack.cpp
 * @brief CAIAgentDarkTribeAttack
 * @details
 *   `src/game/ai/CAIAgentDarkTribeAttack.cpp` (with `CAIAgentDarkTribeAttack.hpp`)
 *   the Dark Tribe's attack agent (vtable 0x5F58A4), built by the function 0x511040 (original) with the name "dark attack" (0x65E2C8). Rebuilt: the constructor (0x501B00: base, vtable, owner, Init), the deleting destructor (0x501B70), the body (0x501B90), Init (0x501CE0: the record's factor at +0x58 times 840 and a draw of the generator), Load (slot 3, 0x501BA0: tags 0xA59F1000 to 0xA59F1002, the version 1 or 2, nextTime only from version 2) and Save (slot 4, 0x501C50, version 2). Milestone 3 (the tick, `CAIAgentDarkTribeAttack_Tick.cpp`, and 15 helpers, `CAIAgentDarkTribeAttack_Helpers.cpp`): the tick (slot 1, 0x502BC0: the state machine of the trace strings "DarkAttack %i: ...", states 0 to 7) and the helpers 0x501D50 (HasCountedNode), 0x501D80 (HasKindNode), 0x501DC0 (Locate), 0x501DE0 (NodesReady), 0x501E40 (BucketsReady), 0x501EF0 (OrderMode), 0x501F60 (OrderLinked), 0x501FE0 (OrderNine), 0x502070 (OrderFlagged), 0x5025A0 (CountMode8), 0x502620 (CountFlagged), 0x502680 (FlaggedAreTen), 0x5026D0 (SetFlagByMode), 0x502740 (ClearFlags) and 0x5027A0 (SetCandidate). Still original, called by the tick as calls (not rebuilt: large, they draw from the AI generator and read the world map tables): 0x5020F0 (the targets search), 0x5023F0 (the attack's start, `FUN_005023F0_Original`) and 0x502840 (the attack's check). Owner-side calls kept as calls: 0x508C90 (locate), 0x514FC0 and 0x514FE0 (the list iterator), 0x514760 (the link's state), the attack finder object at 0x65FE28 (slot 0, five arguments). The scheduler's SetKey (0x503370) and the trace (0x4F69B0) are called as before. Bug 115 (the finder's flag) is in the tick. Checked: build, checkrets (1285 hooks, 0 mismatches), the 16 hook entries' bytes equal the image (pefile), each function compared with its disassembly, the seed check on 1-dark-test (all hooks against the 16 attack hooks left out: 34 of 34 trace lines identical, 25 s), the seed check on Romans 1 (7 of 7, 5 s, menu route), 1285 of 1285 installed by the menu route and the map route, random map (the map is drawn). In game, 1-dark-test (`Map\User\1-dark-test.map` with its .edm, `S4REBUILD_MAP=Map\User\1-dark-test.map`, no menu): the attack agent of player 2 is created and its tick runs (record count 2, time 75), but the attack did not start in 25 s: it waits for the game tick to pass the record's time times 840 (63000 AI ticks; the counter was at 302), so the states 1 to 7 and the helpers did not run in game, and the seed check cannot see them. Not run: a long run to that time, save and load. Test switch (not part of the original): `S4REBUILD_ATTACK_GATE_DIV=N` divides both IDLE gates (the next time and the record's time times 840) by N; read once, unset is the original gate. In game (1-dark-test with the updated map, N=100, `S4REBUILD_TICKMS=10`, 30 s): the gate opened at game tick 702 (limit 630), IDLE -> CHECK ran, and the state stayed at CHECK for the rest of the run; no exception line. Not checked: the finder's result after CHECK (not logged). Checked with the switch unset: 1-dark-test 27 of 27 seed lines identical with the tick left out; Romans 1 7 of 7. Test switch (not part of the original): `S4REBUILD_ATTACK_GATE_OFF=1` passes both IDLE time gates at once (read once; unset or any other value is the original gate); the other IDLE checks (the record's count, a counted shaman node) stay. In game (1-dark-test, `S4REBUILD_TICKMS=10`, 8 s): the gate passed at tick 102, the first IDLE tick with a counted node (before it, "no counted node" for about 3.5 s), and the state went IDLE -> CHECK at once; the first CHECK tick reports the finder's result 0 (flag 0, kind 1, position 172,82) and the state stays at CHECK. Checked with the switch unset (old DLL of `f67dba2` against the new one): 51 of 51 seed lines identical, 1-dark-test, 8 s. The state-change lines of this run were read from a temporary log (removed).
 */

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
#include "game/ai/agents/CAIAgent.hpp"
#include "game/ai/darktribe/CAIAgentDarkTribeAttack.hpp"

using game::ai::agents::CAIAgent;
using game::ai::darktribe::CAIAgentDarkTribeAttack;
using game::ai::stream::StreamReadDword;
using game::ai::stream::StreamReadIndex;
using game::ai::stream::StreamReadDwordExpect;
using game::ai::stream::StreamWriteDword;
using game::ai::stream::StreamWriteTag;

namespace game::ai::darktribe {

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
CAIAgentDarkTribeAttack *CAIAgentDarkTribeAttack::Ctor()
{
    S4R_CAIAgent_Ctor(this, AI_DARKTRIBEATTACK_NAME);
    this->vtable = AI_VTABLE_DARKTRIBEATTACK;
    this->owner = nullptr;
    Init();
    return this;
}

/* 0x501B90 (ret 0): the body. The original jumps to the base body (0x5030F0); the same call here. */
void CAIAgentDarkTribeAttack::DtorBody()
{
    S4R_CAIAgent_DtorBody(this);
}

/* 0x501B70 (ret 4): the deleting destructor (slot 0): the body, then the free (0x5AFEF6) when the flag's bit 0 is set. */
CAIAgentDarkTribeAttack *CAIAgentDarkTribeAttack::DeletingDtor(uint32_t flags)
{
    DtorBody();
    if (flags & 1)
        game_delete(this);
    return this;
}

/* 0x501CE0 (ret 0, thiscall): Init. The kind, valueA and valueE start at zero and valueB at -1. Without an owner the
   nextTime is zero. With an owner, the record P of the owner's player (AI_PLAYER_RECORD_TABLE + index * 0x17C) gives the
   factor at P+0x58, and one draw of the AI's generator adds the low byte of its seed's second word (bits 16 to 23) to
   tick + factor * 840 (the tick is AI_GAME_TICK). The valueC and valueD fields are not set here. */
void CAIAgentDarkTribeAttack::Init()
{
    this->state = 0;
    this->valueA = 0;
    this->valueB = 0xFFFFFFFFu;
    this->targets = 0;
    void *owner = this->owner;
    if (owner == nullptr) {
        this->nextTime = 0;
        return;
    }
    uint32_t p = DarkAttackPlayerIndex(owner);
    uint32_t *rec = *reinterpret_cast<uint32_t **>(static_cast<uintptr_t>(AI_PLAYER_RECORD_TABLE) + p * AI_PLAYER_RECORD_STRIDE);
    uint32_t factor = DarkAttackField<uint32_t>(rec, AI_DT_ATTACK_RECORD_FACTOR);
    uint32_t draw = AIRandom().Next() & 0xFF;
    this->nextTime = AI_GAME_TICK + factor * AI_PLAYER_TIME_FACTOR + draw;
}

/* 0x501BA0 (ret 8): slot 3, the load (stdcall: the agent, the stream). The original first runs Init (0x501CE0), then reads
   the tag 0xA59F1000, the version (1 or 2), the base's part (0x503110), the tag 0xA59F1002, the kind (an index 0 to 7), the
   dwords valueA, valueB, valueC, valueD and valueE, the nextTime only when the version is above 1 (otherwise zero), and the
   tag 0xA59F1001. */
void CAIAgentDarkTribeAttack::Load(void *stream)
{
    Init();
    StreamReadDwordExpect(stream, AI_DT_ATTACK_TAG_BEGIN);
    uint32_t version = StreamReadIndex(stream, 1, 2);
    S4R_CAIAgent_Load(this, stream);
    StreamReadDwordExpect(stream, AI_DT_ATTACK_TAG_FIELDS);
    this->state = StreamReadIndex(stream, 0, 7);
    this->valueA = StreamReadDword(stream);
    this->valueB = StreamReadDword(stream);
    this->pos.x = StreamReadDword(stream);
    this->pos.y = StreamReadDword(stream);
    this->targets = StreamReadDword(stream);
    if (version > 1)
        this->nextTime = StreamReadDword(stream);
    else
        this->nextTime = 0;
    StreamReadDwordExpect(stream, AI_DT_ATTACK_TAG_END);
}

/* 0x501C50 (ret 8): slot 4, the save (stdcall: the agent, the stream). Writes the tag 0xA59F1000, the version 2, the base's
   part (0x503160), the tag 0xA59F1002, the kind, valueA to valueE, nextTime, and the tag 0xA59F1001. */
void CAIAgentDarkTribeAttack::Save(void *stream)
{
    StreamWriteTag(stream, AI_DT_ATTACK_TAG_BEGIN);
    StreamWriteDword(stream, 2);
    S4R_CAIAgent_Save(this, stream);
    StreamWriteTag(stream, AI_DT_ATTACK_TAG_FIELDS);
    StreamWriteDword(stream, this->state);
    StreamWriteDword(stream, this->valueA);
    StreamWriteDword(stream, this->valueB);
    StreamWriteDword(stream, this->pos.x);
    StreamWriteDword(stream, this->pos.y);
    StreamWriteDword(stream, this->targets);
    StreamWriteDword(stream, this->nextTime);
    StreamWriteTag(stream, AI_DT_ATTACK_TAG_END);
}

} /* namespace game::ai::darktribe */

/* the hook thunks: the entry points keep their names and calling conventions and call the members */
CAIAgentDarkTribeAttack *CC_THISCALL S4R_CAIAgentDarkTribeAttack_Ctor(CAIAgentDarkTribeAttack *self)
{
    return self->Ctor();
}

void CC_THISCALL S4R_CAIAgentDarkTribeAttack_DtorBody(CAIAgentDarkTribeAttack *self)
{
    self->DtorBody();
}

CAIAgentDarkTribeAttack *CC_THISCALL S4R_CAIAgentDarkTribeAttack_DeletingDtor(CAIAgentDarkTribeAttack *self, uint32_t flags)
{
    return self->DeletingDtor(flags);
}

void CC_THISCALL S4R_CAIAgentDarkTribeAttack_Init(CAIAgentDarkTribeAttack *self)
{
    self->Init();
}

void CC_STDCALL S4R_CAIAgentDarkTribeAttack_Load(CAIAgentDarkTribeAttack *self, void *stream)
{
    self->Load(stream);
}

void CC_STDCALL S4R_CAIAgentDarkTribeAttack_Save(CAIAgentDarkTribeAttack *self, void *stream)
{
    self->Save(stream);
}
