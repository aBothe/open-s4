/**
 * @file ScriptLuaNatives.cpp
 * @brief four Lua C functions of the scripts (namespace game::script): 0x4806D0, 0x481640, 0x4819B0 and 0x481E90
 * @details
 *   All four start with the same argument reads as the other script natives: the holder of the script manager (0x7792A0, +0x0C)
 *   is selected (0xA340E4), LuaCheckArg (0x47F840) checks each argument, then lua_tonumber / lua_tostring read it. Each returns
 *   the eax the original leaves after its last call (the Lua core reads it as the result count, as the other natives do).
 *   The meanings of the table at 0x794110 and of the flag at 0x628594 are not known; the names are guesses.
 */

#include "game/objects/ObjectBase.hpp"
#include "game/info/CSettlerProductionInfo.hpp"
#include "msvc6.h"
#include "lua/LuaCore.hpp"
#include "game/script/CGameScriptManager.hpp"
#include "game/script/ScriptHelpers.hpp"
#include "game/script/ScriptLuaNatives.hpp"
#include "game/script/SLuaHolder.hpp"
#include "game/map/Landscape.hpp"
#include "game/simulation/CObjectList.hpp"
#include "Win32Imports.h"

#define lua_getparam   lua::Lua2C
#define lua_tonumber   lua::GetNumber
#define lua_tostring   lua::GetString
#define lua_pushnumber lua::PushNumber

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
        const ::game::info::CSettlerProductionInfo::Record &entry = ::game::info::CSettlerProductionInfo::Instance().records[i];
        if (entry.kind == key) {
            holder->Select();
            return lua::PushNumberResult((double)entry.value1);
        }
    }
    holder->Select();
    return lua::PushNumberResult(0.0);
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
        const game::simulation::ObjectBase *obj = game::simulation::CObjectList::Instance()[id];
        if (obj != nullptr) {
            const uint8_t kind = static_cast<uint8_t>(obj->kind);
            if (kind == 4 || kind == 2) {
                const uint32_t packed = static_cast<uint32_t>(static_cast<int>(obj->pos));
                if (x == (int32_t)(packed & 0xFFFFu) && y == (static_cast<int32_t>(packed) >> 16)) {
                    holder->Select();
                    return lua::PushNumberResult((double)obj->health);
                }
            }
        }
    }
    holder->Select();
    return lua::PushNumberResult(-1.0);
}

/* the debug flag byte at 0x628594 (0 or 1), set by the Lua command below */
static uint8_t &DebugFlagByte()
{
    static uint8_t flag = 1;
    return flag;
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
    DebugFlagByte() = flag;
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
        out = winapi::kernel32::OutputDebugStringA(text);
        out = winapi::kernel32::OutputDebugStringA("\n");
    }
    return out;
}

}
