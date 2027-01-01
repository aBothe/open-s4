/**
 * @file CAIAgent.cpp
 * @brief CAIAgent
 * @details
 *   `src/game/ai/agents/CAIAgent.cpp` (with `CAIAgent.hpp`; the stream is `io::stream::CMemStream`)
 *   the base class of the AI agent family (RTTI vtable 0x5F5990). Its constructor (0x5030A0) takes the name, its
 *   destructor body (0x5030F0) leaves the scheduler's list, its slot 2 (0x501B50) is a no-op, and its save (slot 4,
 *   0x503160) and load (slot 3, 0x503110) write the agent's part. The vtable is the compiler's: no exe vtable is written.
 *   The hook thunks at the bottom call the members qualified. The stream tags are those of the original.
 */

#include "msvc6.h"
#include "msvc6_heap.h"
#include "io/stream/CMemStream.hpp"
#include "game/ai/agents/CAIAgent.hpp"
#include "game/ai/agents/CAIScheduler.hpp"

using game::ai::agents::CAIAgent;
using game::ai::agents::CAIScheduler;

/* the tags of an agent's part (the save and load of the original: the same order, the same values) */
#define AI_AGENT_TAG_BEGIN  0xA59F0100u   /* before the one-value index */
#define AI_AGENT_TAG_KEY    0xA59F0102u   /* before the sort key */
#define AI_AGENT_TAG_END    0xA59F0101u   /* the end of the part */

namespace game::ai::agents {

/* 0x5030A0 (ret 4): the constructor with the name (a string of the caller). The fields are cleared, the name is stored. */
CAIAgent::CAIAgent(const char *agentName)
{
    key1 = 0;
    reserved08[0] = 0;
    reserved08[1] = 0;
    key2 = 0;
    parent = nullptr;
    prev = nullptr;
    next = nullptr;
    name = agentName;
}

/* 0x5030F0 (ret 0): the destructor body. The compiler stores the base vptr first; then the agent leaves the scheduler's
   list when it is on one (Detach, 0x5032E0). */
CAIAgent::~CAIAgent()
{
    if (parent)
        parent->Detach(this);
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
        parent->SetKey(this, key);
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

namespace {

/* the common layout of the derived agents: the owner follows the base */
struct OwnedAgent : CAIAgent {
    void *owner;            /* +0x24 */
};
static_assert(sizeof(CAIAgent) == 0x24, "CAIAgent size");

}

/* 0x504630 (thiscall, one stack argument; ret 4): the owner setter. The owner dword follows the base (sizeof(CAIAgent) == 0x24),
   which is the +0x24 field of every derived agent (CAIAgentEvalDefence::owner, CAIAgentAttack::owner, ...). */
void CAIAgent::SetOwner(void *owner)
{
    static_cast<OwnedAgent *>(this)->owner = owner;
}

} /* namespace game::ai::agents */

/* hook entry points: thin thunks; the members are called qualified (no virtual dispatch) */
CAIAgent *CC_THISCALL S4R_CAIAgent_DeletingDtor(CAIAgent *self, uint32_t flags)
{
    self->CAIAgent::~CAIAgent();
    if (flags & 1)
        game_delete(self);
    return self;
}
void CC_THISCALL S4R_CAIAgent_DtorBody(CAIAgent *self)
{
    self->CAIAgent::~CAIAgent();
    S4R_NO_TAIL_JUMP();
}
void CC_THISCALL S4R_CAIAgent_Virtual2(CAIAgent *self, uint32_t arg)
{
    self->CAIAgent::Virtual2(arg);
    S4R_NO_TAIL_JUMP();
}
void CC_STDCALL S4R_CAIAgent_Load(CAIAgent *self, io::stream::CMemStream *stream) { self->CAIAgent::Load(*stream); }
void CC_STDCALL S4R_CAIAgent_Save(CAIAgent *self, io::stream::CMemStream *stream) { self->CAIAgent::Save(*stream); }
void CC_THISCALL S4R_CAIAgent_SetOwner(CAIAgent *self, void *owner)
{
    self->SetOwner(owner);
    S4R_NO_TAIL_JUMP();
}
