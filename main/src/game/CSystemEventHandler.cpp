/**
 * @file CSystemEventHandler.cpp
 * @brief CSystemEventHandler (= CGameStateEventHandle)
 * @details
 *   extended: the scalar deleting destructor 0x4E9F10 (slot 1) and the body 0x4EAA00. Partly rebuilt: slot 0 (0x4E9F30) is EH-framed and stays original.
 *
 *   the 4-byte system event handler made at start-up (vtable 0x5DC640; the class name is a guess): its constructor (0x4E9F00)
 */

/* CSystemEventHandler.cpp - the system event handler object (CSystemEventHandler.hpp) */
#include "s4.h"
#include "game/CSystemEventHandler.hpp"

/* 0x4E9F00 - the constructor: vptr = 0x5DC640 (the vtable keeps its original code), returns this */
void *CC_THISCALL S4R_CSystemEventHandler_ctor(game::simulation::CSystemEventHandler *self)
{
    self->vptr = VTBL_CSystemEventHandler;
    return self;
}

namespace game::simulation {

/* 0x4EAA00 (thiscall, ret 0): the destructor body, which stores the vtable again */
void CSystemEventHandler::DestructBody()
{
    vptr = VTBL_CSystemEventHandler;
}

/* 0x4E9F10 (thiscall, ret 4): the scalar deleting destructor; bit 0 of the flags deletes the object; returns this */
CSystemEventHandler *CSystemEventHandler::ScalarDeleting(uint32_t flags)
{
    DestructBody();
    if (flags & 1)
        game_delete(this);
    return this;
}

} /* namespace game::simulation */

/* 0x4E9F10 (slot 1) */
game::simulation::CSystemEventHandler *CC_THISCALL S4R_CSystemEventHandler_ScalarDeleting(game::simulation::CSystemEventHandler *self, uint32_t flags)
{
    return self->ScalarDeleting(flags);
}

/* 0x4EAA00 */
void CC_THISCALL S4R_CSystemEventHandler_DestructBody(game::simulation::CSystemEventHandler *self)
{
    self->DestructBody();
}
