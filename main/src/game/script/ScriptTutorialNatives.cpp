/**
 * @file ScriptTutorialNatives.cpp
 * @brief three Lua script commands about the tutorial (namespace game::script): 0x486F80, 0x487010 (with its copy 0x487090)
 *        and 0x487290
 * @details
 *   All of them select the holder of the script manager (0x7792A0, +0x0C) before each argument check and read, as the other
 *   natives do (ScriptIntArgument.hpp). The commands are cdecl with a plain ret: nothing is pushed, as in ScriptPlayerNatives.cpp.
 *
 *   0x486F80 (DisableExcept): CTutorial::LockAllControls runs first. Then every Lua argument that exists
 *   is read, and that control is unlocked (CTutorial::UnlockControl) when the number is 1 to 0xB8A (the original's signed compare skips 0).
 *   The GUI is resized at the end (CTutorial::ResetGuiSize, 0x4BC020).
 *   0x487010 (EnableControls): the same loop without the reset, with the range 0 to 0xB8A (the original's signed compare skips only negative numbers).
 *   0x487090 (DisableControls): the same body as 0x487010, so it unlocks too (bug of the original kept); its call goes to the
 *   copy at 0x4BC840, which holds the same code as 0x4BC800.
 *   0x487290: both arguments are read; when both are below the map width (unsigned compares, the width from Landscape::Size, the
 *   global at 0x6829A8), CTutorial::SetHandle(first, second) runs (thiscall on the global object at 0x7B3F98).
 */

#include "msvc6.h"
#include "lua/LuaCore.hpp"
#include "game/CTutorial.hpp"
#include "game/map/Landscape.hpp"
#include "game/script/CGameScriptManager.hpp"
#include "game/script/ScriptIntArgument.hpp"
#include "game/script/ScriptTutorialNatives.hpp"
#include "game/script/SLuaHolder.hpp"

namespace game::script {

namespace {

/* the Lua holder of the script manager object at 0x7792A0 (its lua member, +0x0C) */
SLuaHolder *CurrentLuaHolder()
{
    return CGameScriptManager::OfGameRun()->lua;
}

/* the loop of 0x486F80 (lowest 1) and of 0x487010 / 0x487090 (lowest 0): every argument that exists is read in turn (the test
   lua_getparam(index) != 0 comes first, after the holder is selected), and that control is unlocked when lowest <= n < kControlCount */
void UnlockArgumentControls(SLuaHolder *holder, int32_t lowest)
{
    for (int index = 1;; ++index) {
        holder->Select();
        if (lua::Lua2C(index) == 0) {
            break;
        }
        const int32_t control = ReadIntArgument(holder, index);
        if (control >= lowest && control < static_cast<int32_t>(CTutorial::kControlCount)) {
            CTutorial::UnlockControl(static_cast<uint32_t>(control));
        }
    }
}

}

/* 0x486F80 (cdecl, plain ret): locks all controls, unlocks those of the arguments from 1, then ResetGuiSize */
void CC_CDECL S4R_LuaTutorialResetClear(void)
{
    SLuaHolder *holder = CurrentLuaHolder();
    CTutorial::LockAllControls();
    UnlockArgumentControls(holder, 1);
    CTutorial::ResetGuiSize();
}

/* 0x487010 and 0x487090 (cdecl, plain ret): unlocks the controls of the arguments from 0, then ResetGuiSize */
void CC_CDECL S4R_LuaTutorialClearFlags(void)
{
    SLuaHolder *holder = CurrentLuaHolder();
    UnlockArgumentControls(holder, 0);
    CTutorial::ResetGuiSize();
}

/* 0x487290 (cdecl, plain ret, two Lua arguments): the numbers are read in order (check and read of each), then both are compared with
   the map width as unsigned numbers; only when both are below it does SetHandle(first, second) run. */
void CC_CDECL S4R_LuaTutorialSetHandleInMap(void)
{
    SLuaHolder *holder = CurrentLuaHolder();
    const int32_t first = ReadIntArgument(holder, 1);
    const int32_t second = ReadIntArgument(holder, 2);
    const uint32_t width = static_cast<uint32_t>(game::map::Landscape::Get().Size());
    if (static_cast<uint32_t>(first) < width && static_cast<uint32_t>(second) < width) {
        CTutorial::Instance().SetHandle(first, second);
    }
}

}
