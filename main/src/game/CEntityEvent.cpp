/**
 * @file CEntityEvent.cpp
 * @brief CEntityEvent (game/CEntityEvent.hpp, vtable 0x5C2524): the getter at slot 0
 */

#include "s4.h"
#include "game/CEntityEvent.hpp"

namespace game::simulation {

/* 0x40D8A0 (thiscall, no arguments; ret 0; vtable slot 0): the global at 0x62C724 */
int32_t CEntityEvent::ReturnGlobal62C724()
{
    return GAME_VAR(int32_t, 0x0062C724);
}

} /* namespace game::simulation */

int32_t CC_THISCALL S4R_CEntityEvent_ReturnGlobal62C724(game::simulation::CEntityEvent *self)
{
    const int32_t result = self->ReturnGlobal62C724();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x4723C0 (thiscall, one argument: the flags; ret 4): the scalar deleting destructor. The vtable is stored, then bit 0 of the flags
   frees the block with operator delete (0x5AFEF6, cdecl). */
game::simulation::CEntityEvent *game::simulation::CEntityEvent::DeletingDestructor(unsigned flags)
{
    vtbl = reinterpret_cast<void *>(static_cast<uintptr_t>(0x005C2524u));
    if ((flags & 1u) != 0)
        ((void (CC_CDECL *)(void *))0x005AFEF6u)(this);
    return this;
}

game::simulation::CEntityEvent *CC_THISCALL S4R_CEntityEvent_DeletingDestructor(game::simulation::CEntityEvent *self, unsigned flags)
{
    game::simulation::CEntityEvent *r = self->DeletingDestructor(flags);
    S4R_NO_TAIL_JUMP();
    return r;
}

namespace game::simulation {

/* 0x41A220 (thiscall, no arguments; ret 0): the constructor body, the store of the vtable only */
void CEntityEvent::SetVtableOnly()
{
    vtbl = reinterpret_cast<void *>(static_cast<uintptr_t>(0x005C2524u));
}

} /* namespace game::simulation */

void CC_THISCALL S4R_CEntityEvent_SetVtableOnly(game::simulation::CEntityEvent *self)
{
    self->SetVtableOnly();
    S4R_NO_TAIL_JUMP();
}
