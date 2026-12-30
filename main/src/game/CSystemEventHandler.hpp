/* game/CSystemEventHandler.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CSYSTEMEVENTHANDLER_HPP
#define S4R_CSYSTEMEVENTHANDLER_HPP

#include "engine/IEngineEventHandler.hpp"
#include "msvc6.h"
#include "engine/IEventEngine.hpp"

/* CSystemEventHandler.cpp. The object made at start-up (game_new(4), g_pSystemEventHandler) and registered
 * with the event engine. Its class name is a guess: no RTTI of its own was found, the vtable 0x5DC640 is
 * not in the RTTI list. The object has no fields of its own. */
namespace game {
class CSystemEventHandler final : public engine::IEngineEventHandler {
public:
    /* g_pSystemEventHandler (0x7B8EC8): the object made by CGameStateHandler::Init, or NULL */
    static CSystemEventHandler *&Current() { static CSystemEventHandler *value{}; return value; } /* 0x7B8EC8 */

    /* The constructor (0x4E9F00) only stores the vtable.
       slot 0, 0x4E9F30 (CSystemEventHandler_OnEvent.cpp): the switch on the event's type. Stdcall: the handler and the event
       are stack arguments, ret 8 (the event engine pushes them). */
    uint8_t CC_STDCALL HandleEvent(engine::CEvn_Event &event) override;
    /* slot 1: 0x4E9F10 (thiscall, the flags, bit 0 = delete; ret 4) is the deleting form, 0x4EAA00 (ret 0) the body */
    virtual ~CSystemEventHandler() = default;
};
static_assert(sizeof(CSystemEventHandler) == 4, "CSystemEventHandler is its vptr");
}

/* 0x4E9F00 (thiscall, no arguments on the stack): the constructor; returns the object */
void *CC_THISCALL S4R_CSystemEventHandler_ctor(game::CSystemEventHandler *self);
/* 0x4E9F30 (slot 0) */
uint32_t CC_STDCALL S4R_CSystemEventHandler_OnEvent(game::CSystemEventHandler *self, const engine::CEvn_Event *event);
/* 0x4E9F10 (slot 1) and 0x4EAA00 (the destructor body) */
game::CSystemEventHandler *CC_THISCALL S4R_CSystemEventHandler_ScalarDeleting(game::CSystemEventHandler *self, uint32_t flags);
void CC_THISCALL S4R_CSystemEventHandler_DestructBody(game::CSystemEventHandler *self);

#endif
