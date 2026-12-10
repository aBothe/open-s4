/* game/CSystemEventHandler.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CSYSTEMEVENTHANDLER_HPP
#define S4R_CSYSTEMEVENTHANDLER_HPP

#include "msvc6.h"

/* CSystemEventHandler.cpp. The object made at start-up (game_new(4), g_pSystemEventHandler) and registered
 * with the event engine. Its class name is a guess: no RTTI of its own was found, the vtable 0x5DC640 is
 * not in the RTTI list. Only the vptr is stored, the object has no fields of its own. */
namespace game::simulation {
class CSystemEventHandler {
public:
    const void *vptr; /* +0x00: vtable 0x5DC640 */
};
static_assert(sizeof(CSystemEventHandler) == 4, "CSystemEventHandler is the 4-byte object of game_new(4)");
}

#define VTBL_CSystemEventHandler ((const void *)0x005DC640)

/* 0x4E9F00: stores the vtable, returns the object (THISCALL, no arguments on the stack) */
void *CC_THISCALL S4R_CSystemEventHandler_ctor(game::simulation::CSystemEventHandler *self);

#endif
