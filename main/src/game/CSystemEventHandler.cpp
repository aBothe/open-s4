/**
 * @file CSystemEventHandler.cpp
 * @brief CSystemEventHandler (= CGameStateEventHandle)
 * @details
 *   The hook entry points of the 4-byte system event handler (the class name is a guess): constructor (0x4E9F00), scalar
 *   deleting destructor (0x4E9F10) and destructor body (0x4EAA00). Slot 0 is in CSystemEventHandler_OnEvent.cpp.
 */

/* CSystemEventHandler.cpp - the system event handler object (CSystemEventHandler.hpp) */
#include "msvc6.h"
#include "msvc6_heap.h"
#include "game/CSystemEventHandler.hpp"

/* 0x4E9F00 - the constructor: the vptr store; returns this */
void *CC_THISCALL S4R_CSystemEventHandler_ctor(game::CSystemEventHandler *self)
{
    void *const result = ::new (self) game::CSystemEventHandler;
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x4E9F10 (slot 1; thiscall, ret 4): bit 0 of the flags deletes the object; returns this */
game::CSystemEventHandler *CC_THISCALL S4R_CSystemEventHandler_ScalarDeleting(game::CSystemEventHandler *self, uint32_t flags)
{
    self->game::CSystemEventHandler::~CSystemEventHandler();
    if (flags & 1)
        game_delete(self);
    S4R_NO_TAIL_JUMP();
    return self;
}

/* 0x4EAA00 (thiscall, ret 0) */
void CC_THISCALL S4R_CSystemEventHandler_DestructBody(game::CSystemEventHandler *self)
{
    self->game::CSystemEventHandler::~CSystemEventHandler();
    S4R_NO_TAIL_JUMP();
}
