/**
 * @file CAITaskForceSquad_NotSix.cpp
 * @brief CAITaskForceSquad::CallNotSixFlag (0x516250, thiscall, no arguments; ret 0; namespace game::ai::taskforce).
 */
#include "s4.h"
#include "game/ai/taskforce/CAITaskForceSquad.hpp"

namespace game::ai::taskforce {

/* the original 0x516150 (thiscall, one stack argument, ret 4), called by address; it is not rebuilt yet */
#define AI_TASKFORCE_SQUAD_ARG1 ((void(CC_THISCALL *)(void *self, uint32_t flag))0x00516150)

/* 0x516250 (thiscall, no arguments; ret 0): CallNotSixFlag. The flag is 1 when the dword at +0x04 is not 6, else 0. */
void CAITaskForceSquad::CallNotSixFlag()
{
    const uint32_t field4 = *reinterpret_cast<const uint32_t *>(reinterpret_cast<const uint8_t *>(this) + 0x04);
    AI_TASKFORCE_SQUAD_ARG1(this, field4 != 6u ? 1u : 0u);
}

} /* namespace game::ai::taskforce */

void CC_THISCALL S4R_CAITaskForceSquad_CallNotSixFlag(game::ai::taskforce::CAITaskForceSquad *self)
{
    self->CallNotSixFlag();
    S4R_NO_TAIL_JUMP();
}
