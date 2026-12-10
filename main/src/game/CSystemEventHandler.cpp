/* CSystemEventHandler.cpp - the system event handler object (CSystemEventHandler.hpp) */
#include "s4.h"
#include "game/CSystemEventHandler.hpp"

/* 0x4E9F00 - the constructor: vptr = 0x5DC640 (the vtable keeps its original code), returns this */
void *CC_THISCALL S4R_CSystemEventHandler_ctor(game::simulation::CSystemEventHandler *self)
{
    self->vptr = VTBL_CSystemEventHandler;
    return self;
}
