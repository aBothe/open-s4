/**
 * @file CAIAgentAttack.cpp
 * @brief CAIAgentAttack
 * @details
 *   `src/game/ai/CAIAgentAttack.cpp` (with `CAIAgentAttack.hpp`)
 *   the attack agent (vtable 0x5F5A94), built by the player's AI constructor 0x512650 (original) with the name "attack"; its owner (+0x24) is the player's AI object. Rebuilt: the constructor (0x503540: the base constructor, then the vtable, the owner and Init; the original's EH frame around the Init call is not reproduced, Init cannot throw), the deleting destructor (0x5035A0), the body (0x5035C0, a jump to the base body), Init (0x5037D0: the state, the step and the strength zeroed, one step of the AI's generator at 0x7D894C for the next time, g_aiTickValue + 0x200 + 0 to 127, and the chance 0x51E), Reset (0x503820), Load (slot 3, 0x5035D0: Init first, as the original, then the tags, the base's part and the ten fields) and Save (slot 4, 0x503680). Rebuilt in milestone 3: the tick (slot 1, 0x504020, in this file: the states 0 to 3, the draws in their original order) and its helpers (see the CAIAgentAttack_Search.cpp and CAIAgentAttack_Nodes.cpp rows). The boundary (original calls, `FUN_` macros): the owner's list iterators 0x514FC0 and 0x514FE0 (SAIOwnerIterator.hpp), 0x513E90 (removes a node from the owner's list), 0x514A30 (a node's packed position), the object table calls 0x508230, 0x508AB0, 0x5083A0, 0x508330, the search 0x51DA40, the trace ring's next entry 0x41EDD0 and the scheduler's SetKey 0x503370 (rebuilt in CAIScheduler.cpp). Milestone 3 checks (2026-12-10, final build): checkrets 0 mismatches of 1228 hooks; Romans 1 for 65 s: 91 of 91 seed lines identical with the 12 attack hooks left out, no exception line. The seed cannot see the attack's draws in any tested mission: the tick's time gate (the game tick must pass P[1] * 840) is 37800 in Mayans 1, 50400 in Vikings 1, 58800 in Dark 01 and 84000 in AO Maya 1, while a 65 s run reaches about tick 900 (Vikings 1 reached 1830 in 130 s); the player's count is 0 in Romans 1, so the tick returns there too. Test-only mutations (temporary, removed again): the time gate and the chance forced, and the next state run at once: FindTarget, SetTarget, AssignAttackers, CheckTarget, CountMode3Nodes and RemoveNodesOfMode ran with no exception line (the mutated runs cannot be compared with the original, so they show no equivalence). Not reached in any run: StartAttack (called from 0x5136E0, outside the family), ProcessNodes, NotifyMode3Nodes, FindNodeNear. Earlier checks (2026-12-10): checkrets (0 mismatches of 1181 hooks); the Romans 1 seed trace identical with the 23 family hooks left out (7 of 7 lines); a mutation of Init (the next time 0) changed no seed line, so the seed does not reach the tick (its first check waits for the game tick to pass 512 or more; the seed runs 70 ticks). In game (temporary hit log, removed again): Romans 1 runs Attack's constructor, Init and Reset once each; the save runs Attack's Save twice; the rebuilt save loads in the rebuilt game (Attack's and GlobalSuicideMission's Load run, no failure line, the mission shows; `loadtest.ps1 -Save saveatk`) and in the original (`-Original`, the mission shows). Not run: the destructors and the body (no object is deleted), a mutation of Load or Save.
 */

/*
 * CAIAgentAttack.cpp - CAIAgentAttack (CAIAgentAttack.hpp), the attack agent of a player's AI (vtable 0x5F5A94).
 * Rebuilt: the constructor (0x503540), the deleting destructor (0x5035A0), the body (0x5035C0, a jump to the base body),
 * Init (0x5037D0: the random start time and chance), Reset (0x503820: the target and the count), Load (slot 3,
 * 0x5035D0), Save (slot 4, 0x503680) and the tick (slot 1, 0x504020, at the end of this file). The helpers are in
 * CAIAgentAttack_Search.cpp (targets) and CAIAgentAttack_Nodes.cpp (the owner's node lists). The base's Load and Save
 * are called inside (CAIAgent.cpp).
 */
#include "s4.h"
#include "game/ai/AIConstants.hpp"
#include "game/ai/AIStreamCalls.hpp"
#include "game/ai/agents/CAIAgent.hpp"
#include "game/ai/agents/CAIAgentAttack.hpp"
#include "game/ai/SAIOwnerNode.hpp"

using game::ai::agents::CAIAgent;
using game::ai::agents::CAIAgentAttack;
using game::ai::stream::StreamReadDword;
using game::ai::stream::StreamReadIndex;
using game::ai::stream::StreamReadDwordExpect;
using game::ai::stream::StreamWriteDword;
using game::ai::stream::StreamWriteTag;

#define AI_VTABLE_CAIAGENTATTACK ((const void *)0x005F5A94)
#define AI_ATTACK_NAME           ((const char *)0x0065E560)   /* 'attack' */

/* the tags of the attack part, after the base's part (the original's values) */
#define AI_ATTACK_TAG_BEGIN  0xA59F4000u   /* before the one-value index (the state) */
#define AI_ATTACK_TAG_FIELDS 0xA59F4002u   /* before the nine counters and the ten dwords of the fields */
#define AI_ATTACK_TAG_END    0xA59F4001u   /* the end of the part */

namespace game::ai::agents {
/* 0x503540 (ret 0): the constructor (thiscall, no arguments; the original's EH frame for the Init call is not
   reproduced: Init cannot throw). The base constructor stores the base vtable first, so this one stores its own
   vtable next (the vptr rule), then the owner and the start values. */
CAIAgentAttack *CAIAgentAttack::Ctor()
{
    S4R_CAIAgent_Ctor(this, AI_ATTACK_NAME);
    this->vtable = AI_VTABLE_CAIAGENTATTACK;
    this->owner = nullptr;
    Init();
    return this;
}
} /* namespace game::ai::agents */

CAIAgentAttack *CC_THISCALL S4R_CAIAgentAttack_Ctor(CAIAgentAttack *self)
{
    return self->Ctor();
}

namespace game::ai::agents {
/* 0x5035C0 (ret 0): the body. The original jumps to the base body (0x5030F0), which sets the base vtable and leaves
   the scheduler's list; the same call here. */
void CAIAgentAttack::DtorBody()
{
    S4R_CAIAgent_DtorBody(this);
}
} /* namespace game::ai::agents */

void CC_THISCALL S4R_CAIAgentAttack_DtorBody(CAIAgentAttack *self)
{
    self->DtorBody();
}

namespace game::ai::agents {
/* 0x5035A0 (ret 4): the deleting destructor (slot 0): the body, then the free (0x5AFEF6) when the flag's bit 0 is set. */
CAIAgentAttack *CAIAgentAttack::DeletingDtor(uint32_t flags)
{
    DtorBody();
    if (flags & 1)
        game_delete(this);
    return this;
}
} /* namespace game::ai::agents */

CAIAgentAttack *CC_THISCALL S4R_CAIAgentAttack_DeletingDtor(CAIAgentAttack *self, uint32_t flags)
{
    return self->DeletingDtor(flags);
}

namespace game::ai::agents {
/* 0x5037D0 (ret 0, thiscall: this = the agent): Init. The state, the step and the strength start at zero; one draw of
   the AI's generator gives the next time (g_aiTickValue + 0x200 + 0 to 127) and the chance is 0x51E; the reset of the
   target and the count (0x503820) ends it (the original's tail jump). */
void CAIAgentAttack::Init()
{
    this->state = 0;
    this->step = 0;
    this->strengthNeeded = 0;
    const uint32_t draw = AIRandom().Next();
    this->chance = 0x51E;
    this->nextTime = (draw & 0x7F) + 0x200 + AI_GAME_TICK;
    Reset();
}
} /* namespace game::ai::agents */

void CC_THISCALL S4R_CAIAgentAttack_Init(CAIAgentAttack *self)
{
    self->Init();
}

namespace game::ai::agents {
/* 0x503820 (ret 0, thiscall): Reset. The target player, the second target and the field 0x44 and the count are zeroed. */
void CAIAgentAttack::Reset()
{
    this->targetPlayer = 0;
    this->targetB = 0;
    this->field44 = 0;
    this->countLo = 0;
    this->countHi = 0;
}
} /* namespace game::ai::agents */

void CC_THISCALL S4R_CAIAgentAttack_Reset(CAIAgentAttack *self)
{
    self->Reset();
}

namespace game::ai::agents {
/* 0x5035D0 (ret 8): slot 3, the load (stdcall: the agent, the stream). The original first runs Init (0x5037D0), then
   reads the tag 0xA59F4000, the index (1, min 1, max 1), the base's part (0x503110), the tag 0xA59F4002, the state (an
   index from 0 to 3), nine dwords into +0x2C to +0x4C, and the tag 0xA59F4001. */
void CAIAgentAttack::Load(void *stream)
{
    Init();
    StreamReadDwordExpect(stream, AI_ATTACK_TAG_BEGIN);
    StreamReadIndex(stream, 1, 1);
    S4R_CAIAgent_Load(this, stream);
    StreamReadDwordExpect(stream, AI_ATTACK_TAG_FIELDS);
    this->state = StreamReadIndex(stream, 0, 3);
    this->step = StreamReadDword(stream);
    this->strengthNeeded = StreamReadDword(stream);
    this->nextTime = StreamReadDword(stream);
    this->chance = StreamReadDword(stream);
    this->targetPlayer = StreamReadDword(stream);
    this->targetB = StreamReadDword(stream);
    this->field44 = StreamReadDword(stream);
    this->countLo = StreamReadDword(stream);
    this->countHi = StreamReadDword(stream);
    StreamReadDwordExpect(stream, AI_ATTACK_TAG_END);
}
} /* namespace game::ai::agents */

void CC_STDCALL S4R_CAIAgentAttack_Load(CAIAgentAttack *self, void *stream)
{
    self->Load(stream);
}

namespace game::ai::agents {
/* 0x503680 (ret 8): slot 4, the save (stdcall: the agent, the stream). Writes the tag 0xA59F4000, the value 1, the base's
   part (0x503160), the tag 0xA59F4002, the state and the nine fields (ten dwords in all), and the tag 0xA59F4001. */
void CAIAgentAttack::Save(void *stream)
{
    StreamWriteTag(stream, AI_ATTACK_TAG_BEGIN);
    StreamWriteDword(stream, 1);
    S4R_CAIAgent_Save(this, stream);
    StreamWriteTag(stream, AI_ATTACK_TAG_FIELDS);
    StreamWriteDword(stream, this->state);
    StreamWriteDword(stream, this->step);
    StreamWriteDword(stream, this->strengthNeeded);
    StreamWriteDword(stream, this->nextTime);
    StreamWriteDword(stream, this->chance);
    StreamWriteDword(stream, this->targetPlayer);
    StreamWriteDword(stream, this->targetB);
    StreamWriteDword(stream, this->field44);
    StreamWriteDword(stream, this->countLo);
    StreamWriteDword(stream, this->countHi);
    StreamWriteTag(stream, AI_ATTACK_TAG_END);
}
} /* namespace game::ai::agents */

void CC_STDCALL S4R_CAIAgentAttack_Save(CAIAgentAttack *self, void *stream)
{
    self->Save(stream);
}

/* a field of an object at a byte offset (the owner and the player object are not rebuilt types) */
template <typename T>
static T &AttackField(void *base, uint32_t offset)
{
    return *reinterpret_cast<T *>(static_cast<uint8_t *>(base) + offset);
}

/* the player index of an agent: owner+4 is the player object, its +0xC the index (the record table is indexed by it) */
static uint32_t OwnerPlayerIndex(void *owner)
{
    void *player = AttackField<void *>(owner, AI_OWNER_PLAYER);
    return AttackField<uint32_t>(player, AI_OWNER_PLAYER_INDEX);
}

/* the player record of an index (0x805F50 + p * 0x17C): a dword pointer to the record P (see AIConstants.hpp) */
static uint32_t *PlayerRecordOf(uint32_t p)
{
    return *reinterpret_cast<uint32_t **>(static_cast<uintptr_t>(AI_PLAYER_RECORD_TABLE) + p * AI_PLAYER_RECORD_STRIDE);
}

namespace game::ai::agents {
/* 0x504020 (slot 1, ret 8, thiscall; the two stack arguments are not read: the tick reads the game tick itself). The
   state machine of the attack, by the state of the agent:
   - 0 (wait): the record P of the player must have a count above 0; the game tick must be above nextTime and above
     P[1] * 840. Then one draw against the chance: when it is below, the kind is 1 when a second draw is below
     (P[2] << 16) / 100, otherwise 2; the target search (FindTarget with the target player 0 and the kind as the mode) and the
     assignment of the candidates (AssignAttackers, argument kind == 1) start the attack when the kind is 1 or P[0] > 1.
     The chance grows by 0x51E while it is below 0x28F5. The result is 0x200000 or 0x300000 by one more draw.
   - 1: CheckTarget(1) and CountMode3Nodes: above 0 goes to state 3; below 0 stays; 0 removes the mode 3 nodes and inits.
   - 2: CheckTarget(1), ProcessNodes: above 0 stays; otherwise the mode 4 nodes are removed and the agent inits.
   - 3: CheckTarget(1) and NotifyMode3Nodes above 0 goes to state 2; otherwise the mode 3 nodes are removed and it inits.
   - other states: Init. */
uint32_t CAIAgentAttack::Tick(uint32_t now, uint32_t arg2)
{
    (void)now;
    (void)arg2;
    uint32_t p = OwnerPlayerIndex(this->owner);
    uint32_t *rec = PlayerRecordOf(p);
    switch (this->state) {
    case 0: {
        int32_t count = static_cast<int32_t>(rec[AI_PLAYER_REC_COUNT]);
        if (count < 1)
            return 0;
        if (AI_GAME_TICK <= this->nextTime)
            return 0;
        if (AI_GAME_TICK <= rec[AI_PLAYER_REC_TIME] * AI_PLAYER_TIME_FACTOR)
            return 0;
        if (AIRandom().Next() < this->chance) {
            const uint32_t draw = AIRandom().Next();
            uint32_t threshold = (rec[AI_PLAYER_REC_CHANCE] << 16) / 100u;
            uint32_t kind = (draw < threshold) ? 1u : 2u;
            if ((kind == 1 || count > 1) && FindTarget(0, kind) &&
                FUN_00503B00_AssignAttackers(this, kind == 1)) {
                this->state = 1;
                return 0;
            }
        }
        if (this->chance < 0x28F5)
            this->chance += 0x51E;
        return ((AIRandom().Step() >> 4) & 0x100000u) + 0x200000u;
    }
    case 1:
        if (CheckTarget(1)) {
            int32_t r = CountMode3Nodes();
            if (r != 0) {
                if (r < 0)
                    return 0;
                this->state = 3;
                return 0;
            }
        }
        break;
    case 2:
        CheckTarget(1);
        if (ProcessNodes() > 0)
            return 0;
        RemoveNodesOfMode(4);
        Init();
        return 0;
    case 3:
        if (CheckTarget(1) && NotifyMode3Nodes() > 0) {
            this->state = 2;
            return 0;
        }
        break;
    default:
        Init();
        return 0;
    }
    /* the break of states 1 and 3: the mode 3 nodes are removed, then the agent inits */
    RemoveNodesOfMode(3);
    Init();
    return 0;
}
} /* namespace game::ai::agents */

uint32_t CC_THISCALL S4R_CAIAgentAttack_Tick(CAIAgentAttack *self, uint32_t now, uint32_t arg2)
{
    return self->Tick(now, arg2);
}
