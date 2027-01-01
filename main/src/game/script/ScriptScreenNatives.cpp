/**
 * @file ScriptScreenNatives.cpp
 * @brief the Lua script command SetScreenPos (namespace game::script): 0x486060
 * @details
 *   The original reads both integer arguments (LuaCheckArg, lua_tonumber, _ftol), then, when the event engine (0xA32A10) exists,
 *   builds an event 0x13 whose wParam is argument 2 and whose lParam is argument 1, and sends it. The event's extra word is the
 *   first dword of the engine's child (as CEvn_Event's constructor stores it). The SEH frame of the original has no cleanup of its
 *   own, so it is not reproduced. Checked against the disassembly to the last ret; not run in the game.
 */

#include "msvc6.h"
#include "engine/IEventEngine.hpp"
#include "game/script/CGameScriptManager.hpp"
#include "game/script/ScriptIntArgument.hpp"
#include "game/script/ScriptScreenNatives.hpp"
#include "game/script/SLuaHolder.hpp"

namespace game::script {

/* 0x486060 (cdecl, plain ret, two Lua arguments; Lua name "SetScreenPos"): see the file header */
void CC_CDECL S4R_LuaSetScreenPos(void)
{
    SLuaHolder *holder = CGameScriptManager::OfGameRun()->lua;
    const int32_t first = ReadIntArgument(holder, 1);
    const int32_t second = ReadIntArgument(holder, 2);
    if (engine::IEventEngine::Current() != nullptr) {
        engine::CEvn_Event ev(0x13, static_cast<unsigned>(second), static_cast<unsigned>(first));
        engine::IEventEngine::Current()->SendAMessage(ev);
    }
}

}
