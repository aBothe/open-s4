/* game/script/ScriptIntArgument.hpp - reading an integer argument of a script C function (shared by the script natives of batch 31:
   ScriptTutorialNatives.cpp, ScriptFlyingNatives.cpp and ScriptTeamNatives.cpp). Helpers only; no types. */
#ifndef S4R_GAME_SCRIPT_SCRIPTINTARGUMENT_HPP
#define S4R_GAME_SCRIPT_SCRIPTINTARGUMENT_HPP

#include "msvc6.h"
#include "lua/LuaCore.hpp"
#include "game/script/ScriptHelpers.hpp"
#include "game/script/SLuaHolder.hpp"

namespace game::script {

/* _ftol (0x5B043E): truncation toward zero, as the original's helper does it. The int32 cast is exact in range; outside it the low
   dword of the int64 is taken, as _ftol does (the int64 range is checked first, so the cast is always defined). */
inline int32_t TruncateLikeFtol(double value)
{
    if (value > -2147483648.0 && value < 2147483648.0) {
        return static_cast<int32_t>(value);
    }
    if (value > -9223372036854775808.0 && value < 9223372036854775808.0) {
        return static_cast<int32_t>(static_cast<int64_t>(value));
    }
    return static_cast<int32_t>(0x80000000u);
}

/* the integer argument `index` of the current Lua C function, as the natives read it: the holder is selected (0xA340E4), the
   argument is checked (LuaCheckArg, 0x47F840), then lua_tonumber (0x5A3A50) of lua_getparam (0x5A35A0) is truncated by _ftol */
inline int32_t ReadIntArgument(SLuaHolder *holder, int index)
{
    holder->Select();
    S4R_LuaCheckArg(holder, index);
    return TruncateLikeFtol(lua::ToNumber(lua::GetParam(index)));
}

}

#endif
