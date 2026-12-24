/* game/script/ScriptEventNatives.cpp - the two event senders of ScriptEventNatives.hpp.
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

} // namespace game::script
