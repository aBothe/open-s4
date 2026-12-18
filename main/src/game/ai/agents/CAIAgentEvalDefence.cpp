/**
 * @file CAIAgentEvalDefence.cpp
 * @brief CAIAgentEvalDefence
 * @details
 *   `src/game/ai/CAIAgentEvalDefence.cpp` (with `CAIAgentEvalDefence.hpp`)
 *   the defence evaluation agent (vtable 0x5F5D40), embedded in the player's AI object (the player's constructor at 0x5127xx is original). Fields: owner +0x24 (the player's AI object: the this of the defence body 0x5123B0), value +0x28 (carried by Load and Save). Rebuilt: the constructor (0x5056C0), the deleting destructor (0x5056E0), the body (0x505700), the tick (slot 1, 0x505710: the owner's defence evaluation), Load (slot 3, 0x505720: tags 0xA59F5000, 0xA59F5002 and 0xA59F5001, the index, the base's part, the value) and Save (slot 4, 0x505770). Original, the boundary: the defence evaluation 0x5123B0 (called); the setter 0x5057D0 (SetOwner) is rebuilt too, not traced by the runs above. Checked (2026-12-10): checkrets (0 mismatches of 1158 hooks); the Romans 1 seed trace identical with the family's hooks left out (7 of 7 lines); in game (temporary hit log, removed again): the constructor once, the tick in the seed run, Save twice on one object 1 ms apart in the quick save (the cause, the player's save calling it twice, was not traced), Load once in the load run. Save and load: the rebuilt save loads in the rebuilt game (`savetest.ps1 -Name saveev`, `loadtest.ps1 -Save saveev`: loading save, HITLOG Load, a normal exit with no failure line), the rebuilt save loads in the original (`loadtest.ps1 -Save saveev -Original`: the mission screen shows), and the original's save loads in the rebuilt game (`saveorig`: the Load ran, a normal exit). Not run: a mutation of Load or Save, the deleting destructor and the body (no object was deleted).
 */

/*
 * CAIAgentEvalDefence.cpp - CAIAgentEvalDefence (CAIAgentEvalDefence.hpp), the defence evaluation agent (vtable 0x5F5D40).
 * Rebuilt: the constructor (0x5056C0), the deleting destructor (0x5056E0), the body (0x505700, a jump to the base body),
 * the tick (slot 1, 0x505710: calls the owner's defence evaluation 0x5123B0, original), Load (slot 3, 0x505720) and
 * Save (slot 4, 0x505770). The base's Load and Save are called inside them (CAIAgent.cpp).
 */
#include "s4.h"
#include "io/stream/CMemStream.hpp"
#include "game/ai/agents/CAIAgent.hpp"
#include "game/ai/sectors/CAINormalSectorAI.hpp"
#include "game/ai/agents/CAIAgentEvalDefence.hpp"

using game::ai::agents::CAIAgent;
using game::ai::agents::CAIAgentEvalDefence;

#define AI_VTABLE_CAIAGENTEVALDEFENCE ((const void *)0x005F5D40)
#define AI_EVALDEF_NAME               ((const char *)0x0065E93C)   /* 'defence evaluation' */

/* the tags of the defence part, after the base's part (the original's values) */
#define AI_EVALDEF_TAG_BEGIN   0xA59F5000u   /* before the one-value index */
#define AI_EVALDEF_TAG_VALUE   0xA59F5002u   /* before the value */
#define AI_EVALDEF_TAG_END     0xA59F5001u   /* the end of the part */

/* 0x5123B0 (ret 0, thiscall: this = the owner, the player's AI object): the defence evaluation, not rebuilt */
#define FUN_005123B0_DefenceEvaluation ((void (CC_THISCALL *)(void *))0x005123B0)

namespace game::ai::agents {
/* 0x5056C0 (ret 0): the constructor (thiscall, no arguments). The base constructor stores the base vtable first, so this
   one stores its own vtable after it (the original's order). The owner and the value start at zero. */
CAIAgentEvalDefence *CAIAgentEvalDefence::Ctor()
{
    S4R_CAIAgent_Ctor(this, AI_EVALDEF_NAME);
    this->vtable = AI_VTABLE_CAIAGENTEVALDEFENCE;
    this->owner = nullptr;
    this->value = 0;
    return this;
}
} /* namespace game::ai::agents */

CAIAgentEvalDefence *CC_THISCALL S4R_CAIAgentEvalDefence_Ctor(CAIAgentEvalDefence *self)
{
    return self->Ctor();
}

namespace game::ai::agents {
/* 0x505700 (ret 0): the body. The original jumps to the base body (0x5030F0). */
void CAIAgentEvalDefence::DtorBody()
{
    S4R_CAIAgent_DtorBody(this);
}
} /* namespace game::ai::agents */

void CC_THISCALL S4R_CAIAgentEvalDefence_DtorBody(CAIAgentEvalDefence *self)
{
    self->DtorBody();
}

namespace game::ai::agents {
/* 0x5056E0 (ret 4): the deleting destructor (slot 0): the body, then the free (0x5AFEF6) when the flag's bit 0 is set. */
CAIAgentEvalDefence *CAIAgentEvalDefence::DeletingDtor(uint32_t flags)
{
    DtorBody();
    if (flags & 1)
        game_delete(this);
    return this;
}
} /* namespace game::ai::agents */

CAIAgentEvalDefence *CC_THISCALL S4R_CAIAgentEvalDefence_DeletingDtor(CAIAgentEvalDefence *self, uint32_t flags)
{
    return self->DeletingDtor(flags);
}

namespace game::ai::agents {
/* 0x505710 (ret 8): slot 1, the tick. Runs the defence evaluation of the owner (0x5123B0) and returns 0. The two
   stack arguments are not read by the original. */
uint32_t CAIAgentEvalDefence::Tick(uint32_t arg1, uint32_t arg2)
{
    (void)arg1;
    (void)arg2;
    FUN_005123B0_DefenceEvaluation(this->owner);
    return 0;
}
} /* namespace game::ai::agents */

uint32_t CC_THISCALL S4R_CAIAgentEvalDefence_Tick(CAIAgentEvalDefence *self, uint32_t arg1, uint32_t arg2)
{
    return self->Tick(arg1, arg2);
}

namespace game::ai::agents {
/* 0x505720 (ret 8): slot 3, the load (stdcall: the agent, the stream). The tag 0xA59F5000, the index (1, min 1, max 1),
   the base's part (0x503110), the tag 0xA59F5002, the value (into +0x28), the tag 0xA59F5001. */
void CAIAgentEvalDefence::Load(io::stream::CMemStream &stream)
{
    stream.ReadDwordExpect(AI_EVALDEF_TAG_BEGIN);
    stream.ReadIndex(1, 1);
    CAIAgent::Load(stream);
    stream.ReadDwordExpect(AI_EVALDEF_TAG_VALUE);
    stream >> this->value;
    stream.ReadDwordExpect(AI_EVALDEF_TAG_END);
}
} /* namespace game::ai::agents */

void CC_STDCALL S4R_CAIAgentEvalDefence_Load(CAIAgentEvalDefence *self, io::stream::CMemStream *stream)
{
    self->Load(*stream);
}

namespace game::ai::agents {
/* 0x505770 (ret 8): slot 4, the save (stdcall: the agent, the stream). The tag 0xA59F5000, the index 1, the base's part
   (0x503160), the tag 0xA59F5002, the value, the tag 0xA59F5001. */
void CAIAgentEvalDefence::Save(io::stream::CMemStream &stream)
{
    stream.WriteTag(AI_EVALDEF_TAG_BEGIN);
    stream << 1;
    CAIAgent::Save(stream);
    stream.WriteTag(AI_EVALDEF_TAG_VALUE);
    stream << this->value;
    stream.WriteTag(AI_EVALDEF_TAG_END);
}
} /* namespace game::ai::agents */

void CC_STDCALL S4R_CAIAgentEvalDefence_Save(CAIAgentEvalDefence *self, io::stream::CMemStream *stream)
{
    self->Save(*stream);
}

namespace game::ai::agents {
/* 0x5057D0 (thiscall, one argument; ret 4): sets the owner (+0x24). */
void CAIAgentEvalDefence::SetOwner(sectors::CAINormalSectorAI *newOwner)
{
    this->owner = newOwner;
}
} /* namespace game::ai::agents */

void CC_THISCALL S4R_CAIAgentEvalDefence_SetOwner(CAIAgentEvalDefence *self, game::ai::sectors::CAINormalSectorAI *owner)
{
    self->SetOwner(owner);
    S4R_NO_TAIL_JUMP();
}
