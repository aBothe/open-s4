/**
 * @file CGameState.cpp
 * @brief CGameState base virtuals (Run 0x4BCA10, slot 1)
 */

#include "s4.h"
#include "game/states/CGameState.hpp"

/* 0x4BCA10 (thiscall, no arguments; ret; slot 1): the base state does nothing and returns false. */
bool CC_THISCALL S4R_CGameState_Run(game::states::CGameState *self)
{
    const bool result = self->game::states::CGameState::Run();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x4BCA20 (thiscall, one argument: the event; ret 4; slot 2): the base state ignores the event and returns false. */
bool CC_THISCALL S4R_CGameState_HandleEvent(game::states::CGameState *self, const engine::CEvn_Event *ev)
{
    const bool result = self->game::states::CGameState::HandleEvent(ev);
    S4R_NO_TAIL_JUMP();
    return result;
}
