/*
 * CAIAgentNormalSector.cpp - the constructor 0x505F10 of an agent of the normal-sector family (thiscall, no arguments;
 * ret 0; returns this). The class name is a guess: the original gives the base the name 'unknown normal sector'
 * (0x65E9A8). Its vtable is 0x5F5D70, the vtable of CAIAgentPioneers, so the object is built as a CAIAgentPioneers
 * (the owner is not settled). Called from 0x5128A5 (the sector AI's construction; the caller keeps its own exception frame,
 * not reproduced here).
 */
#include "s4.h"
#include "game/ai/agents/CAIAgent.hpp"
#include "game/ai/agents/CAIAgentPioneers.hpp"
#include "game/ai/agents/CAIAgentNormalSector.hpp"

using game::ai::agents::CAIAgent;
using game::ai::agents::CAIAgentPioneers;

namespace game::ai::agents {

namespace {
const char *const kNormalSectorName = "unknown normal sector";   /* 'unknown normal sector' */
constexpr int kTailFieldCount = 4;                      /* four dwords after the base, zeroed by the constructor */
} /* namespace */

/* 0x505F10 (thiscall, no arguments; ret 0; returns this): the base constructor with the name above (the agent's own
 * constructor), then the four dwords after the base (+0x24 to +0x30) set to zero; their names are not known. */
CAIAgentPioneers *CAIAgentNormalSectorConstruct(CAIAgent *self)
{
    CAIAgentPioneers *agent = ::new (static_cast<void *>(self)) CAIAgentPioneers(kNormalSectorName);

    uint32_t *tail = reinterpret_cast<uint32_t *>(reinterpret_cast<uint8_t *>(agent) + sizeof(CAIAgent));
    for (int i = 0; i < kTailFieldCount; ++i)
        tail[i] = 0;
    return agent;
}

} /* namespace game::ai::agents */

/* 0x505F10 (thiscall, no arguments; ret 0; returns this): the hook thunk */
game::ai::agents::CAIAgent *CC_THISCALL S4R_CAIAgentNormalSector_Ctor_505F10(game::ai::agents::CAIAgent *self)
{
    game::ai::agents::CAIAgentNormalSectorConstruct(self);
    S4R_NO_TAIL_JUMP();
    return self;
}
