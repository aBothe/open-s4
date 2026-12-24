/**
 * @file ScriptLuaNatives.cpp
 * @brief four Lua C functions of the scripts (namespace game::script): 0x4806D0, 0x481640, 0x4819B0 and 0x481E90
 * @details
 *   All four start with the same argument reads as the other script natives: the holder of the script manager (0x7792A0, +0x0C)
 *   is selected (0xA340E4), LuaCheckArg (0x47F840) checks each argument, then lua_tonumber / lua_tostring read it. Each returns
 *   the eax the original leaves after its last call (the Lua core reads it as the result count, as the other natives do).
 *   The meanings of the table at 0x794110 and of the flag at 0x628594 are not known; the names are guesses.
 */

#include "s4.h"
#include "game/script/CGameScriptManager.hpp"
#include "game/script/ScriptHelpers.hpp"
#include "game/script/ScriptLuaNatives.hpp"
#include "game/script/SLuaHolder.hpp"
#include "game/map/Landscape.hpp"

#define lua_getparam   ((int (CC_CDECL *)(int))0x005A35A0)
#define lua_tonumber   ((double (CC_CDECL *)(int))0x005A3A50)
#define lua_tostring   ((const char *(CC_CDECL *)(int))0x005A3AA0)
#define lua_pushnumber ((int (CC_CDECL *)(double))0x005A3C00)

namespace game::script {

/* the Lua holder of the script manager object at 0x7792A0 (its lua member, +0x0C) */
static SLuaHolder *CurrentLuaHolder()
{
    return CGameScriptManager::OfGameRun()->lua;
}

/* 0x4806D0 (cdecl, one Lua argument, the key; plain ret). The six entries of 24 bytes at 0x794110 hold the key at +0 and an int
   value at +4. The value of the first entry with the key is pushed; 0 when none matches. */
int CC_CDECL S4R_LuaTableValueByKey(void)
{
    SLuaHolder *holder = CurrentLuaHolder();
    holder->Select();
    S4R_LuaCheckArg(holder, 1);
    int key = (int)lua_tonumber(lua_getparam(1));

    for (int i = 0; i < 6; ++i) {
        const int32_t *entry = reinterpret_cast<const int32_t *>(0x00794110u + 24u * (uint32_t)i);
        if (entry[0] == key) {
            holder->Select();
            return lua_pushnumber((double)entry[1]);
        }
    }
    holder->Select();
    return lua_pushnumber(0.0);
}

/* 0x481640 (cdecl, two Lua arguments x then y; plain ret). The cell index is y * W + x (W the int at 0x6829A8); the cell word
   (unsigned 16 bit, table pointer at 0x681E08) is the object id. The object is taken from the table 0x738A4C (one pointer per id).
   It must be kind 2 or 4 (the byte at +0xA), its low word at +0x18 must be x and its high word (signed) y. Then the byte at +0x21
   is pushed; otherwise -1 is pushed. */
int CC_CDECL S4R_LuaCellObjectByte21(void)
{
    SLuaHolder *holder = CurrentLuaHolder();
    holder->Select();
    S4R_LuaCheckArg(holder, 1);
    int32_t x = (int32_t)lua_tonumber(lua_getparam(1));
    holder->Select();
    S4R_LuaCheckArg(holder, 2);
    int32_t y = (int32_t)lua_tonumber(lua_getparam(2));

    const int32_t width = game::map::Landscape::Get().Size();
    const uint16_t id   = game::map::Landscape::Get().CellWords()[width * y + x];
    if (id != 0) {
        const uint8_t *obj = static_cast<const uint8_t *>(reinterpret_cast<void *const *>(0x00738A4Cu)[id]);
        if (obj != nullptr) {
            const uint8_t kind = obj[0x0A];
            if (kind == 4 || kind == 2) {
                const uint32_t packed = *reinterpret_cast<const uint32_t *>(obj + 0x18);
                if (x == (int32_t)(packed & 0xFFFFu) && y == (static_cast<int32_t>(packed) >> 16)) {
                    holder->Select();
                    return lua_pushnumber((double)obj[0x21]);
                }
            }
        }
    }
    holder->Select();
    return lua_pushnumber(-1.0);
}

/* 0x4819B0 (cdecl, one Lua argument; plain ret). The byte at 0x628594 becomes 1 when the argument is not 0, else 0. The eax left
   by the original is the argument with its low byte replaced by that flag (setne al). */
int CC_CDECL S4R_LuaSetDebugFlag(void)
{
    SLuaHolder *holder = CurrentLuaHolder();
    holder->Select();
    S4R_LuaCheckArg(holder, 1);
    int v = (int)lua_tonumber(lua_getparam(1));

    const uint8_t flag = (v != 0) ? 1u : 0u;
    GAME_VAR(uint8_t, 0x00628594u) = flag;
    return (int)(((uint32_t)v & 0xFFFFFF00u) | flag);
}

/* 0x481E90 (cdecl, one Lua argument, a string; plain ret). When the string is not empty it goes to OutputDebugStringA (KERNEL32,
   stdcall, through the IAT slot 0x5C138C), then the text at 0x64EC4C goes there too. The returned eax is that of the last step. */
int CC_CDECL S4R_LuaDebugOutput(void)
{
    SLuaHolder *holder = CurrentLuaHolder();
    holder->Select();
    S4R_LuaCheckArg(holder, 1);
    const char *text = lua_tostring(lua_getparam(1));
    int out = (int)(uintptr_t)text;

    if (text != nullptr && text[0] != '\0') {
        out = ((int (CC_STDCALL *)(const char *))IAT_PTR(0x005C138Cu))(text);
        out = ((int (CC_STDCALL *)(const char *))IAT_PTR(0x005C138Cu))(reinterpret_cast<const char *>(0x0064EC4Cu));
    }
    return out;
}

}
