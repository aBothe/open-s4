/**
 * @file CAITaskForceSquad_NotSix.cpp
 * @brief CAITaskForceEx::CallNotSixFlag (0x516250, thiscall, no arguments; ret 0; namespace game::ai::taskforce).
 */
#include "msvc6.h"
#include "game/ai/taskforce/CAITaskForceSquad.hpp"

namespace game::ai::taskforce {


/* 0x516250 (thiscall, no arguments; ret 0): CallNotSixFlag. The flag is 1 when the dword at +0x04 is not 6, else 0. */
void CAITaskForceEx::CallNotSixFlag()
{
    PostMemberPlacements(static_cast<uint32_t>(listIndex) != 6u ? 1u : 0u);
}

} /* namespace game::ai::taskforce */

void CC_THISCALL S4R_CAITaskForceSquad_CallNotSixFlag(game::ai::taskforce::CAITaskForceEx *self)
{
    self->CallNotSixFlag();
    S4R_NO_TAIL_JUMP();
}
