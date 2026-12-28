/*
 * CAIAgentNormalSector.cpp - the constructor 0x505F10 of an agent of the normal-sector family (thiscall, no arguments;
 * ret 0; returns this). The class name is a guess: the original gives the base the name 'unknown normal sector'
 * (0x65E9A8). Its vtable is 0x5F5D70 (the same table the CAIAgentPioneers header names; the owner is not settled).
 * Called from 0x5128A5 (the sector AI's construction; the caller keeps its own exception frame, not reproduced here).
 */
#include "engine/ExeImage.hpp"
#include "s4.h"
#include "game/ai/agents/CAIAgent.hpp"

namespace game::ai::agents {

namespace {
const uintptr_t kNormalSectorName = EXE_ADDRESS(0x0065E9A8);   /* 'unknown normal sector' */
const uintptr_t kNormalSectorVtable = EXE_ADDRESS(0x005F5D70); /* the vtable of the class (guess, see the header comment) */
constexpr int kTailFieldCount = 4;                      /* four dwords after the base, zeroed by the constructor */
} /* namespace */

/* 0x505F10 (thiscall, no arguments; ret 0; returns this): the base constructor (0x5030A0) with the name above, then the
 * vtable, then the four dwords after the base (+0x24 to +0x30) set to zero; their names are not known. */
CAIAgent *CAIAgentNormalSectorConstruct(CAIAgent *self)
{
    S4R_CAIAgent_Ctor(self, reinterpret_cast<const char *>(kNormalSectorName));
    self->vtable = reinterpret_cast<const void *>(kNormalSectorVtable);

    uint32_t *tail = reinterpret_cast<uint32_t *>(reinterpret_cast<uint8_t *>(self) + sizeof(CAIAgent));
    for (int i = 0; i < kTailFieldCount; ++i)
        tail[i] = 0;
    return self;
}

} /* namespace game::ai::agents */

/* 0x505F10 (thiscall, no arguments; ret 0; returns this): the hook thunk */
game::ai::agents::CAIAgent *CC_THISCALL S4R_CAIAgentNormalSector_Ctor_505F10(game::ai::agents::CAIAgent *self)
{
    game::ai::agents::CAIAgentNormalSectorConstruct(self);
    S4R_NO_TAIL_JUMP();
    return self;
}
