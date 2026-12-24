/* game/script/ScriptEventNatives.cpp - the event senders of ScriptEventNatives.hpp (0x481CF0, 0x481D70, 0x486AE0, 0x486B60, 0x486D00, 0x4871E0).
   The original wraps the send in an SEH frame (handler 0x5B4A39 / 0x5B4A59). Its only cleanup is the trivial destructor of the
   stack CEvn_Event, which the inline class does not need, so the frame is not reproduced. The event's extra word is the first
   dword of the child at +0x18 of the event engine, which is what the inline constructor of CEvn_Event stores. */
#include "msvc6.h"
#include "engine/IEventEngine.hpp"
#include "game/script/CGameScriptManager.hpp"
#include "game/script/ScriptIntArgument.hpp"
#include "game/script/ScriptEventNatives.hpp"

namespace game::script {

/* 0x481CF0 (cdecl, no arguments; plain ret): event 0x6C with wParam 0 and lParam 0, sent to the engine without a null test
   (as the original does: a missing engine crashes in both). */
void CC_CDECL S4R_SendEvent6C(void)
{
    engine::CEvn_Event ev(0x6C, 0, 0);
    engine::IEventEngine::Current()->SendAMessage(ev);
    S4R_NO_TAIL_JUMP();
}

/* 0x481D70 (cdecl, plain ret; Lua C function): argument 1 is read with the holder of the script manager (0x7792A0 +0x0C).
   The event 0xB is sent with it as wParam when it is 1..0x90 (a signed compare in the original, jle and jge). */
void CC_CDECL S4R_LuaSendEvent11(void)
{
    SLuaHolder *holder = CGameScriptManager::OfGameRun()->lua;
    const int32_t value = ReadIntArgument(holder, 1);
    if (value > 0 && value < 0x91) {
        engine::CEvn_Event ev(0x0B, static_cast<unsigned>(value), 0);
        engine::IEventEngine::Current()->SendAMessage(ev);
    }
    S4R_NO_TAIL_JUMP();
}

/* 0x486AE0 (cdecl, no arguments; plain ret): event 0x37 (wParam 1, lParam 0), sent only when the event engine exists (its null test
   comes before the event is built). */
void CC_CDECL S4R_SendEvent37(void)
{
    if (engine::IEventEngine::Current() != nullptr) {
        engine::CEvn_Event ev(0x37, 1, 0);
        engine::IEventEngine::Current()->SendAMessage(ev);
    }
    S4R_NO_TAIL_JUMP();
}

/* 0x486B60 (cdecl, no arguments; plain ret): event 0x17 (wParam 0, lParam 0), sent only when the event engine exists. */
void CC_CDECL S4R_SendEvent17(void)
{
    if (engine::IEventEngine::Current() != nullptr) {
        engine::CEvn_Event ev(0x17, 0, 0);
        engine::IEventEngine::Current()->SendAMessage(ev);
    }
    S4R_NO_TAIL_JUMP();
}

/* 0x486D00 (cdecl, no arguments; plain ret): event 0x26E (wParam 0x10001, lParam 0), sent without a null test. */
void CC_CDECL S4R_SendEvent26E(void)
{
    engine::CEvn_Event ev(0x26E, 0x10001, 0);
    engine::IEventEngine::Current()->SendAMessage(ev);
    S4R_NO_TAIL_JUMP();
}

/* 0x4871E0 (cdecl, plain ret; Lua C function): argument 1 (ReadIntArgument: LuaCheckArg, lua_tonumber, _ftol) is sent as the lParam of
   the event 0x12 (wParam 0) when it is 1..0x63 (signed compare, jle and jge in the original). */
void CC_CDECL S4R_LuaSendEvent12(void)
{
    SLuaHolder *holder = CGameScriptManager::OfGameRun()->lua;
    const int32_t value = ReadIntArgument(holder, 1);
    if (value > 0 && value < 0x64) {
        engine::CEvn_Event ev(0x12, 0, static_cast<unsigned>(value));
        engine::IEventEngine::Current()->SendAMessage(ev);
    }
    S4R_NO_TAIL_JUMP();
}

} // namespace game::script
