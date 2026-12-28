/**
 * @file ScriptTutorialNatives.cpp
 * @brief three Lua script commands about the tutorial (namespace game::script): 0x486F80, 0x487010 (with its copy 0x487090)
 *        and 0x487290
 * @details
 *   All of them select the holder of the script manager (0x7792A0, +0x0C) before each argument check and read, as the other
 *   natives do (ScriptIntArgument.hpp). The commands are cdecl with a plain ret: nothing is pushed, as in ScriptPlayerNatives.cpp.
 *
 *   0x486F80: CTutorial's flag reset (0x4BC700: not rebuilt, called by its address) runs first. Then every Lua argument that exists
 *   is read, and its flag is cleared (CTutorial::ClearFlag) when the number is 1 to 0xB8A (the original's signed compare skips 0).
 *   The GUI is resized at the end (CTutorial::ResetGuiSize, 0x4BC020).
 *   0x487010: the same loop without the reset, with the range 0 to 0xB8A (the original's signed compare skips only negative numbers).
 *   0x487090: the same body as 0x487010; its ClearFlag call goes to the copy at 0x4BC840, which holds the same code as 0x4BC800.
 *   0x487290: both arguments are read; when both are below the map width (unsigned compares, the width from Landscape::Size, the
 *   global at 0x6829A8), CTutorial::SetHandle(first, second) runs (thiscall on the global object at 0x7B3F98).
 */

#include "s4.h"
#include "engine/ForBuild.hpp"
#include "lua/LuaCore.hpp"
#include "game/CTutorial.hpp"
#include "game/map/Landscape.hpp"
#include "game/script/CGameScriptManager.hpp"
#include "game/script/ScriptIntArgument.hpp"
#include "game/script/ScriptTutorialNatives.hpp"
#include "game/script/SLuaHolder.hpp"
#include "game/TutorialFlagsInit.hpp"

namespace game::script {

namespace {

/* the Lua holder of the script manager object at 0x7792A0 (its lua member, +0x0C) */
SLuaHolder *CurrentLuaHolder()
{
    return CGameScriptManager::OfGameRun()->lua;
}

/* the number of flags of the tutorial's flag table (0x7B4120): a flag is changed only below this (0xB8B in 2.50.1516, 0xB61 in 2.50.1508) */
int32_t TutorialFlagCount()
{
    return engine::ForBuild<int32_t>(0xB8B, 0xB61);
}

/* the loop of 0x486F80 (lowest 1) and of 0x487010 / 0x487090 (lowest 0): every argument that exists is read in turn (the test
   lua_getparam(index) != 0 comes first, after the holder is selected), and its flag is cleared when lowest <= n < 0xB8B */
void ClearArgumentFlags(SLuaHolder *holder, int32_t lowest)
{
    for (int index = 1;; ++index) {
        holder->Select();
        if (lua::Lua2C(index) == 0) {
            break;
        }
        const int32_t flag = ReadIntArgument(holder, index);
        if (flag >= lowest && flag < TutorialFlagCount()) {
            CTutorial::ClearFlag(static_cast<uint32_t>(flag));
        }
    }
}

}

/* 0x486F80 (cdecl, plain ret): the reset, the flag clears of the arguments from 1, then ResetGuiSize. The reset is called by its address:
   0x4BC700 is not rebuilt (it sets the state words and the flag bits of the tutorial). */
void CC_CDECL S4R_LuaTutorialResetClear(void)
{
    SLuaHolder *holder = CurrentLuaHolder();
    S4R_TutorialFlagsInit_4BC700();
    ClearArgumentFlags(holder, 1);
    CTutorial::ResetGuiSize();
}

/* 0x487010 and 0x487090 (cdecl, plain ret): the flag clears of the arguments from 0, then ResetGuiSize. 0x487090 has the same body
   with the ClearFlag copy at 0x4BC840. */
void CC_CDECL S4R_LuaTutorialClearFlags(void)
{
    SLuaHolder *holder = CurrentLuaHolder();
    ClearArgumentFlags(holder, 0);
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
