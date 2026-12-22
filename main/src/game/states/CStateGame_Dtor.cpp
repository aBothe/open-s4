/**
 * @file CStateGame_Dtor.cpp
 * @brief CStateGame: the scalar deleting destructor (0x4C5230, vtable slot 0)
 * @details
 *   The listing: the body (the original's 0x4C5340, called as is), then operator delete (0x5AFEF6) when bit 0 of the
 *   flags is set; returns this. The body has the EH frame of the original and is not rebuilt.
 */

/* CStateGame_Dtor.cpp - CStateGame's scalar deleting destructor */
#include "s4.h"
#include "game/states/CStateGame.hpp"

/* 0x4C5340: the destructor body of the original (thiscall, no argument; ret 0; not rebuilt) */
#define CSTATEGAME_DTOR_BODY ((void (CC_THISCALL *)(void *))0x004C5340)

namespace game::states::game {

/* 0x4c5230 (slot 0; thiscall, one stack argument; ret 4) */
void *CStateGame::DeletingDestructor(uint8_t flags)
{
    CSTATEGAME_DTOR_BODY(this);
    if (flags & 1)
        game_delete(this);
    return this;
}

} /* namespace game::states::game */

/* 0x4c5230 (hook entry) */
void *CC_THISCALL S4R_CStateGame_DeletingDestructor(::game::states::game::CStateGame *self, uint8_t flags)
{
    void *r = self->DeletingDestructor(flags);
    /* not a tail call: a jump at the end would hide this slot's ret 4 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return r;
}
