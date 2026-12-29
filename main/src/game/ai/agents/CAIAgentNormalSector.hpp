/* game/ai/agents/CAIAgentNormalSector.hpp - the constructor 0x505F10 of the agent at +0xC3C of the normal sector AI (the body is in
   CAIAgentNormalSector.cpp). The object is a CAIAgentPioneers: the original stores the Pioneers vtable 0x5F5D70 there. The name
   'unknown normal sector' is kept from the original; the class is not named otherwise. Namespace game::ai::agents. */
#ifndef S4R_CAIAGENTNORMALSECTOR_HPP
#define S4R_CAIAGENTNORMALSECTOR_HPP

#include "msvc6.h"
#include "game/ai/agents/CAIAgent.hpp"

namespace game::ai::agents {
class CAIAgentPioneers;

/* 0x505F10 (thiscall, no arguments; ret 0; returns this): placement-builds the Pioneers agent at self and zeroes its +0x24 to
   +0x30 words. */
CAIAgentPioneers *CAIAgentNormalSectorConstruct(CAIAgent *self);
}

/* 0x505F10 (thiscall, no arguments; ret 0; returns this): the hook thunk for the exe's callers */
game::ai::agents::CAIAgent *CC_THISCALL S4R_CAIAgentNormalSector_Ctor_505F10(game::ai::agents::CAIAgent *self);

#endif
