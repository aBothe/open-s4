/**
 * @file CGameState.cpp
 * @brief CGameState base virtuals (Run 0x4BCA10, slot 1)
 */

#include "engine/ExeImage.hpp"
#include "s4.h"
#include "StoreVtable.hpp"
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

/* 0x4BCA30 (thiscall, one argument: the flags; ret 4; slot 0): stores the base vtable 0x5D816C, then frees the object when
   bit 0 of the flags is set (game_delete, 0x5AFEF6). Returns this. */
CGameState *CGameState::ScalarDtor(uint32_t flags)
{
    *reinterpret_cast<uint32_t *>(this) = EXE_ADDRESS(0x005D816C);
    if (flags & 1)
        game_delete(this);
    return this;
}

/* 0x4BD2E0 and 0x573960 (thiscall, no arguments; ret 0): the base-part store, the same store as ScalarDtor */
void CGameState::SetVtableOnly()
{
    StoreVtable(this, reinterpret_cast<const void *>(EXE_ADDRESS(0x005D816Cu)));
}

}

/* 0x4BD2E0 and 0x573960 (thiscall, ret 0): hook entry, see SetVtableOnly. */
void CC_THISCALL S4R_CGameState_SetVtableOnly(game::states::CGameState *self)
{
    self->SetVtableOnly();
    S4R_NO_TAIL_JUMP();
}

/* 0x4BCA30 (thiscall, one argument: the flags; ret 4; slot 0): hook entry, see ScalarDtor. */
game::states::CGameState *CC_THISCALL S4R_CGameState_ScalarDtor(game::states::CGameState *self, uint32_t flags)
{
    game::states::CGameState *r = self->ScalarDtor(flags);
    S4R_NO_TAIL_JUMP();
    return r;
}
