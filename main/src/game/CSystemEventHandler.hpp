/* game/CSystemEventHandler.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CSYSTEMEVENTHANDLER_HPP
#define S4R_CSYSTEMEVENTHANDLER_HPP

#include "msvc6.h"
#include "engine/IEventEngine.hpp"

/* CSystemEventHandler.cpp. The object made at start-up (game_new(4), g_pSystemEventHandler) and registered
 * with the event engine. Its class name is a guess: no RTTI of its own was found, the vtable 0x5DC640 is
 * not in the RTTI list. Only the vptr is stored, the object has no fields of its own. */
namespace game {
class CSystemEventHandler {
public:
    const void *vptr; /* +0x00: vtable 0x5DC640 */
    /* g_pSystemEventHandler (0x7B8EC8): the object made by CGameStateHandler::Init, or NULL */
    static CSystemEventHandler *&Current() { return GAME_VAR(CSystemEventHandler *, EXE_ADDRESS(0x007B8EC8)); }

    /* 0x4E9F10 (thiscall, one argument: the flags, bit 0 = delete; ret 4): slot 1, the scalar deleting destructor; returns this */
    CSystemEventHandler *ScalarDeleting(uint32_t flags);
    /* 0x4EAA00 (thiscall, no argument, ret 0): the destructor body, the vtable store */
    void DestructBody();
};
static_assert(sizeof(CSystemEventHandler) == 4, "CSystemEventHandler is the 4-byte object of game_new(4)");
}

#define VTBL_CSystemEventHandler ((const void *)EXE_ADDRESS(0x005DC640))

/* 0x4E9F00: stores the vtable, returns the object (THISCALL, no arguments on the stack) */
void *CC_THISCALL S4R_CSystemEventHandler_ctor(game::CSystemEventHandler *self);
/* 0x4E9F30 (slot 0; CSystemEventHandler_OnEvent.cpp): the switch on the event's type. Not thiscall: two stack arguments,
 * the handler and the event, ret 8 (EventEngine.dll 0x184014C0 pushes them) */
uint32_t CC_STDCALL S4R_CSystemEventHandler_OnEvent(game::CSystemEventHandler *self, const engine::CEvn_Event *event);
/* 0x4E9F10 (slot 1) and 0x4EAA00 (the destructor body) */
game::CSystemEventHandler *CC_THISCALL S4R_CSystemEventHandler_ScalarDeleting(game::CSystemEventHandler *self, uint32_t flags);
void CC_THISCALL S4R_CSystemEventHandler_DestructBody(game::CSystemEventHandler *self);

#endif
