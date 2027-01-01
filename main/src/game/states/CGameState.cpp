/**
 * @file CGameState.cpp
 * @brief CGameState base virtuals (Run 0x4BCA10, slot 1)
 */

#include "msvc6.h"
#include "msvc6_heap.h"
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

namespace game::states {

/* 0x4BCA30 (thiscall, one argument: the flags; ret 4; slot 0): the base part of the deleting destructor (the compiled
   destructor of the state does the work); frees the object when bit 0 of the flags is set (game_delete, 0x5AFEF6). Returns this. */
CGameState *CGameState::ScalarDtor(uint32_t flags)
{
    this->game::states::CGameState::~CGameState();
    if (flags & 1)
        game_delete(this);
    return this;
}

}

/* 0x4BCA30 (thiscall, one argument: the flags; ret 4; slot 0): hook entry, see ScalarDtor. */
game::states::CGameState *CC_THISCALL S4R_CGameState_ScalarDtor(game::states::CGameState *self, uint32_t flags)
{
    game::states::CGameState *r = self->ScalarDtor(flags);
    S4R_NO_TAIL_JUMP();
    return r;
}
