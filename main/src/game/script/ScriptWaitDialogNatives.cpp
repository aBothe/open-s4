/* game/script/ScriptWaitDialogNatives.cpp - the Lua native of ScriptWaitDialogNatives.hpp (0x4849F0).
   The original wraps the send in an SEH frame (handler 0x5B4A99). Its only cleanup is the trivial destructor of the stack
   CEvn_Event (the vtable store before the call to 0x55C970), which the inline class does not need, so the frame is not reproduced. */
#include "msvc6.h"
#include "engine/IEventEngine.hpp"
#include "game/script/CGameScriptManager.hpp"
#include "game/script/ScriptIntArgument.hpp"
#include "game/script/ScriptWaitDialogNatives.hpp"

namespace game::script {

/* 0x4849F0 (cdecl, no arguments; plain ret; Lua C function). Listing: the holder is CGameScriptManager::OfGameRun()->lua (+0x0C),
   ReadIntArgument selects it and reads argument 1 (LuaCheckArg 0x47F840 thiscall, lua_tonumber 0x5A3A50 of lua_getparam 0x5A35A0,
   _ftol 0x5B043E). Then CEvn_Event(0x273, 0, 0) is sent (event kWaitOpen; its extra word is set by the inline constructor), and the
   value goes to 0x55C970 (cdecl, one argument, ret 0), which sets the countdown of the wait dialog. */
void CC_CDECL S4R_LuaOpenWaitDialog(void)
{
    SLuaHolder *holder = CGameScriptManager::OfGameRun()->lua;
    const int32_t seconds = ReadIntArgument(holder, 1);
    engine::CEvn_Event ev(0x273, 0, 0);
    engine::IEventEngine::Current()->SendAMessage(ev);
    ((void (CC_CDECL *)(int32_t))0x0055C970)(seconds); /* countdown setter (guess: SetWaitCountdown), called by address */
    S4R_NO_TAIL_JUMP();
}

} // namespace game::script
