/* game/CSystemEventHandler.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CSYSTEMEVENTHANDLER_HPP
#define S4R_CSYSTEMEVENTHANDLER_HPP

#include "msvc6.h"

/* CSystemEventHandler.cpp. The object made at start-up (game_new(4), g_pSystemEventHandler) and registered
 * with the event engine. Its class name is a guess: no RTTI of its own was found, the vtable 0x5DC640 is
 * not in the RTTI list. Only the vptr is stored, the object has no fields of its own. */
namespace game {
class CSystemEventHandler {
public:
    const void *vptr; /* +0x00: vtable 0x5DC640 */
    /* g_pSystemEventHandler (0x7B8EC8): the object made by CGameStateHandler::Init, or NULL */
    static CSystemEventHandler *&Current() { return GAME_VAR(CSystemEventHandler *, 0x007B8EC8); }

    /* 0x4E9F10 (thiscall, one argument: the flags, bit 0 = delete; ret 4): slot 1, the scalar deleting destructor; returns this */
    CSystemEventHandler *ScalarDeleting(uint32_t flags);
    /* 0x4EAA00 (thiscall, no argument, ret 0): the destructor body, the vtable store */
    void DestructBody();
};
static_assert(sizeof(CSystemEventHandler) == 4, "CSystemEventHandler is the 4-byte object of game_new(4)");
}

#define VTBL_CSystemEventHandler ((const void *)0x005DC640)

/* 0x4E9F00: stores the vtable, returns the object (THISCALL, no arguments on the stack) */
void *CC_THISCALL S4R_CSystemEventHandler_ctor(game::CSystemEventHandler *self);
/* 0x4E9F10 (slot 1) and 0x4EAA00 (the destructor body). Slot 0 (0x4E9F30) stays original: its calling convention is
 * two stack arguments, ret 8, ECX unused (EventEngine.dll 0x184014C0 pushes the event, then the listener object), so it is not
 * thiscall. It is a message switch on the event's type (0x77 cases, byte table 0x4EA988, jump table 0x4EA954) with an EH frame
 * (FuncInfo 0x616E20, try states 1-8, catch CBBFileException at 0x4EA48E). Not ported: the file block (states 1-8) and the
 * dialog and Autoreport cases are not proven yet. */
game::CSystemEventHandler *CC_THISCALL S4R_CSystemEventHandler_ScalarDeleting(game::CSystemEventHandler *self, uint32_t flags);
void CC_THISCALL S4R_CSystemEventHandler_DestructBody(game::CSystemEventHandler *self);

#endif
