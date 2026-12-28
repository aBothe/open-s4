/**
 * @file CAIAgent.cpp
 * @brief CAIAgent
 * @details
 *   `src/game/ai/agents/CAIAgent.cpp` (with `CAIAgent.hpp`; the stream is `io::stream::CMemStream`)
 *   the base class of the AI agent family (vtable 0x5F5990). It is the base itself, not a nameless one: every agent's constructor (the scheduler 0x5031B0, the evaluation 0x505440, the agents 0x5056xx to 0x5128xx) calls its constructor 0x5030A0 with a name, and their destructors end in the body 0x5030F0. Rebuilt: the constructor (0x5030A0: vtable first, the name at +0x20), the deleting destructor (0x5030D0: never reached in the checks, see below), the body (0x5030F0: leaves the scheduler's list), the no-op slot 2 (0x501B50), Load (slot 3, 0x503110: tags 0xA59F0100, 0xA59F0102 and 0xA59F0101, an index, the sort key) and Save (slot 4, 0x503160). Pure slot 1 stays `_purecall` (every agent defines it). Original, the boundary: the subclasses not yet rebuilt (the attack agents are rows below, with their ticks still original; the DarkTribe agents, the economy agents and the others, all overriding slots 0, 1, 3 and 4; the three evaluation agents are rows of their own below) and the scheduler, see its row. Checked (2026-12-10): checkrets (0 mismatches of 1145 hooks); the Romans 1 seed trace identical with the ten new hooks left out (7 of 7 lines). In game, Romans 1 with a temporary hit log: the constructor 17 times, the body 17, Detach 15 (the scheduler's list) and Unlink and InsertSorted about 50 each, Load 14 and SetKey 14 in the load run, Save 28 in the save run; the rebuilt save loads in the rebuilt game (`savetest.ps1 -Name saveai`, `loadtest.ps1 -Save saveai`, the mission shows) and in the original (`loadtest.ps1 -Save saveai -Original`, the mission shows). Not reached in these runs: the no-op slot 2 (0x501B50) and the deleting destructor (0x5030D0, no object of the exact class CAIAgent). Not checked: the bytes of the save's agent part against an original save with the hooks left out (the file sizes were not compared). The temporary log was removed again (the sources were restored before the final build).
 */

/*
 * CAIAgent.cpp - CAIAgent (CAIAgent.hpp), the base of the AI agent family (vtable 0x5F5990). Rebuilt: the constructor
 * (0x5030A0), the deleting destructor (0x5030D0), the destructor body (0x5030F0), the no-op virtual slot 2 (0x501B50),
 * and the save (slot 4, 0x503160) and the load (slot 3, 0x503110) of the agent. The list helpers the agent calls are in
 * CAIScheduler.cpp. The stream tags are those of the original.
 */
#include "engine/ExeImage.hpp"
#include "s4.h"
#include "io/stream/CMemStream.hpp"
#include "game/ai/agents/CAIAgent.hpp"
#include "game/ai/agents/CAIScheduler.hpp"

using game::ai::agents::CAIAgent;
using game::ai::agents::CAIScheduler;

#define AI_VTABLE_CAIAGENT ((const void *)EXE_ADDRESS(0x005F5990))

/* the tags of an agent's part (the save and load of the original: the same order, the same values) */
#define AI_AGENT_TAG_BEGIN  0xA59F0100u   /* before the one-value index */
#define AI_AGENT_TAG_KEY    0xA59F0102u   /* before the sort key */
#define AI_AGENT_TAG_END    0xA59F0101u   /* the end of the part */

namespace game::ai::agents {

/* 0x5030A0 (ret 4): the constructor (thiscall, returns this in eax), with the name (a string of the caller).
   The original stores the name first and clears the links after the vtable; the fields are disjoint, so the vtable
   is stored first here (the vptr rule) and the name last. */
CAIAgent *CAIAgent::Construct(const char *nm)
{
    vtable = AI_VTABLE_CAIAGENT;
    key1 = 0;
    reserved08[0] = 0;
    reserved08[1] = 0;
    key2 = 0;
    parent = nullptr;
    prev = nullptr;
    next = nullptr;
    this->name = nm;
    return this;
}

/* 0x5030F0 (ret 0): the destructor body. Sets the vtable, then leaves the scheduler's list when the agent is on one
   (the parent's Detach, 0x5032E0). The call is the last one, so the barrier keeps the ret 0 (no tail jump). */
void CAIAgent::DtorBody()
{
    vtable = AI_VTABLE_CAIAGENT;
    if (parent)
        S4R_CAIScheduler_Detach(parent, this);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 0 here (no tail jump to Detach) */
}

/* 0x5030D0 (ret 4): the deleting destructor (slot 0 of the base). The body runs, then the object is freed through
   the game's free (0x5AFEF6) when the flag's bit 0 is set. Every agent overrides slot 0, so this one is only reached
   by an object of the exact class CAIAgent (none is traced). 0x512C30 is the same code (it reaches the body through a
   jump at 0x512C50), and it is the slot 0 of CAIAgentGeologists, the slot 6 of CAIAgentGardeners, the slot 12 of
   CAIAgentMovingHome and the slot 18 of CAIAgentSuicideMissions; the same thunk serves it. */
CAIAgent *CAIAgent::DeletingDtor(uint32_t flags)
{
    DtorBody();
    if (flags & 1)
        game_delete(this);
    return this;
}

/* 0x501B50 (ret 4): slot 2 of the base, a no-op with one argument (the original is a bare ret 4). Every agent inherits
   it, none overrides it (the caller and its argument are not traced). */
void CAIAgent::Virtual2(uint32_t arg)
{
    (void)arg;
}

/* 0x503110 (ret 8): slot 3, the load of the agent (stdcall: the agent, the stream). The tags: expect 0xA59F0100, read
   an index of 1 (min 1, max 1, the value not used), expect 0xA59F0102, read the sort key; when the agent is on a list
   and the key is not 0, the list places it again (SetKey); then expect 0xA59F0101. */
void CAIAgent::Load(io::stream::CMemStream &stream)
{
    stream.ReadDwordExpect(AI_AGENT_TAG_BEGIN);
    stream.ReadIndex(1, 1);
    stream.ReadDwordExpect(AI_AGENT_TAG_KEY);
    uint32_t key = stream.ReadDword();
    if (parent && key)
        S4R_CAIScheduler_SetKey(parent, this, key);
    stream.ReadDwordExpect(AI_AGENT_TAG_END);
}

/* 0x503160 (ret 8): slot 4, the save of the agent (stdcall: the agent, the stream). Writes the tag 0xA59F0100, the
   value 1, the tag 0xA59F0102, the sort key (0 when the agent is not on a list) and the tag 0xA59F0101. */
void CAIAgent::Save(io::stream::CMemStream &stream)
{
    stream.WriteTag(AI_AGENT_TAG_BEGIN);
    stream << 1;
    stream.WriteTag(AI_AGENT_TAG_KEY);
    stream << (parent ? key1 : 0);
    stream.WriteTag(AI_AGENT_TAG_END);
}

/* 0x504630 (thiscall, one stack argument; ret 4): the owner setter. The owner dword follows the base (sizeof(CAIAgent) == 0x24),
   which is the +0x24 field of every derived agent (CAIAgentEvalDefence::owner, CAIAgentAttack::owner, ...). */
void CAIAgent::SetOwner(void *owner)
{
    *reinterpret_cast<void **>(reinterpret_cast<uint8_t *>(this) + sizeof(CAIAgent)) = owner;
}

} /* namespace game::ai::agents */

/* hook entry points: thin thunks to the members */
CAIAgent *CC_THISCALL S4R_CAIAgent_Ctor(CAIAgent *self, const char *name) { return self->Construct(name); }
void CC_THISCALL S4R_CAIAgent_SetOwner(CAIAgent *self, void *owner)
{
    self->SetOwner(owner);
    S4R_NO_TAIL_JUMP();
}
CAIAgent *CC_THISCALL S4R_CAIAgent_DeletingDtor(CAIAgent *self, uint32_t flags) { return self->DeletingDtor(flags); }
void CC_THISCALL S4R_CAIAgent_DtorBody(CAIAgent *self) { self->DtorBody(); }
void CC_THISCALL S4R_CAIAgent_Virtual2(CAIAgent *self, uint32_t arg) { self->Virtual2(arg); }
void CC_STDCALL S4R_CAIAgent_Load(CAIAgent *self, io::stream::CMemStream *stream) { self->Load(*stream); }
void CC_STDCALL S4R_CAIAgent_Save(CAIAgent *self, io::stream::CMemStream *stream) { self->Save(*stream); }
