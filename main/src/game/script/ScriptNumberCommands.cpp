/**
 * @file ScriptNumberCommands.cpp
 * @brief the number commands of the scripts (namespace game::script), see ScriptNumberCommands.hpp
 * @details
 *   Each is a cdecl Lua C function. The argument reads are the original's: SLuaHolder::Select, S4R_LuaCheckArg, then
 *   lua_tonumber(lua_getparam(i)) and _ftol (a truncation). A number is pushed with lua_pushnumber; the eax the original
 *   leaves at the ret is the Lua state pointer after that push, as in ScriptGameGetters.cpp, and the rebuild returns the
 *   same value. 0x4B72F0 is the rebuilt S4R_PlayerMana. The callees 0x50EB40, 0x51DF30, 0x4B7760, 0x4B77A0 and 0x4B7940 are not
 *   rebuilt; they are called through casts with the original argument order.
 *   Not ported here: 0x484500 (float compares with a random roll). The other commands of this batch (0x484AB0 .. 0x487440)
 *   are in ScriptNumberCommandsRest.cpp, except 0x48CF00 (a supply map copy, not a script command) and 0x484500.
 */

#include "engine/ExeImage.hpp"
#include "s4.h"
#include "game/info/CPlayerInfo.hpp"
#include "lua/LuaCore.hpp"
#include "game/map/Landscape.hpp"
#include "game/map/CFogging.hpp"
#include "game/script/ScriptNumberCommands.hpp"
#include "game/script/CGameScriptManager.hpp"
#include "game/script/ScriptHelpers.hpp"
#include "game/script/SLuaHolder.hpp"
#include "game/script/CGameScriptManager.hpp"
#include "game/ai/AIMapCells.hpp"
#include "game/ai/CAIResourceMap.hpp"
#include "game/CPlayerManager.hpp"
#include "game/CGameClock.hpp"
#include "game/statistics/CStatistic.hpp"

#define lua_getparam     lua::Lua2C
#define lua_tonumber     lua::GetNumber
#define lua_tostring     lua::GetString
#define lua_pushnumber   lua::PushNumber

namespace game::script {

namespace {

/* the Lua holder of the script manager object at 0x7792A0 (its lua member, +0x0C) */
SLuaHolder *CurrentHolder()
{
    return CGameScriptManager::OfGameRun()->lua;
}

/* the argument `index` as an int: the holder is selected, the argument checked, then tonumber and _ftol (a truncation) */
int IntArg(SLuaHolder *holder, int index)
{
    holder->Select();
    S4R_LuaCheckArg(holder, index);
    return (int)lua_tonumber(lua_getparam(index));
}

/* selects the holder, pushes the value and returns the Lua state pointer (the eax after lua_pushnumber) */
int PushNumber(SLuaHolder *holder, double value)
{
    holder->Select();
    lua_pushnumber(value);
    return (int)(uintptr_t)SLuaHolder::CurrentState();
}

/* the map width (0x6829A8) and the ring limit of the ring commands: the cell (x, y) is on the map and ring is 1..0x4A */
bool RingArgsInRange(int x, int y, int ring)
{
    const uint32_t width = static_cast<uint32_t>(game::map::Landscape::Get().Size());
    return (uint32_t)y < width && (uint32_t)x < width && ring > 0 && ring < 0x4B;
}

/* the player table of 0x8076DC (one dword per player, 1..8): a player with a positive entry */
bool PlayerEntryPositive(int player)
{
    return (uint32_t)(player - 1) <= 7u && game::CPlayerManager::Team(player) > 0;
}

/* the first byte of the player record at 0x7D1B64 (144 bytes per player, indexed by the player number) */
uint8_t PlayerRecordFirstByte(int player)
{
    return GAME_VAR(uint8_t, EXE_ADDRESS(0x007D1B64u) + (uint32_t)player * 144u);
}

/* the value set by the script command 0x485190 (0x79F3A4), a count of the statistics (see CPlayerStatisticLegend.cpp) */
int32_t &HiddenPlayerCount() { return GAME_VAR(int32_t, EXE_ADDRESS(0x0079F3A4)); }

}

/* 0x483E90 (cdecl, arg1; plain ret): the value 0x50EB40(arg1) for arg1 in 1..255 (signed), else 0; pushed as a number */
int CC_CDECL S4R_LuaGet50EB40(void)
{
    SLuaHolder *holder = CurrentHolder();
    const int player = IntArg(holder, 1);
    int value = 0;
    if (player >= 1 && player <= 0xFF)
        value = game::ai::CAIResourceMap::CountAtOrAbove(player);
    return PushNumber(holder, (double)value);
}

/* 0x484170 (cdecl, arg1; plain ret): the dword at 0x7D19B4 + 48 * arg1 (no range check in the original), pushed */
int CC_CDECL S4R_LuaGetRecord48(void)
{
    SLuaHolder *holder = CurrentHolder();
    const int index = IntArg(holder, 1);
    const int32_t value = game::info::CPlayerInfo::Record(index).race;
    return PushNumber(holder, (double)value);
}

/* 0x4841C0 (cdecl, args x, y, ring; plain ret): RingAllFlag4(x, y, ring) as a byte when x and y are on the map and the
   ring is 1..0x4A; else 0. The result is pushed. */
int CC_CDECL S4R_LuaRingAllFlag4(void)
{
    SLuaHolder *holder = CurrentHolder();
    const int x = IntArg(holder, 1);
    const int y = IntArg(holder, 2);
    const int ring = IntArg(holder, 3);
    int value = 0;
    if (RingArgsInRange(x, y, ring))
        value = (int)(S4R_AIMapCell_RingAllFlag4_51E070(x, y, (uint32_t)ring) & 0xFFu);
    return PushNumber(holder, (double)value);
}

/* 0x4842A0 (cdecl, args x, y, ring; plain ret): as 0x4841C0 with RingFreeOfFlag4 (0x51DFE0) */
int CC_CDECL S4R_LuaRingFreeOfFlag4(void)
{
    SLuaHolder *holder = CurrentHolder();
    const int x = IntArg(holder, 1);
    const int y = IntArg(holder, 2);
    const int ring = IntArg(holder, 3);
    int value = 0;
    if (RingArgsInRange(x, y, ring))
        value = (int)(S4R_AIMapCell_RingFreeOfFlag4_51DFE0(x, y, (uint32_t)ring) & 0xFFu);
    return PushNumber(holder, (double)value);
}

/* 0x484380 (cdecl, args player, x, y, ring; plain ret): 0x51DF30(x, y, ring, player) as a byte when the player is 1..8
   with a positive entry and x, y and ring are on the map; else 0. The callee is not rebuilt (the name is not known). */
int CC_CDECL S4R_LuaGet51DF30(void)
{
    SLuaHolder *holder = CurrentHolder();
    const int player = IntArg(holder, 1);
    const int x = IntArg(holder, 2);
    const int y = IntArg(holder, 3);
    const int ring = IntArg(holder, 4);
    int value = 0;
    if (PlayerEntryPositive(player) && RingArgsInRange(x, y, ring))
        value = (int)(S4R_AIMapCell_NoForeignOwnerOnHighKind_51DF30(x, y, (uint32_t)ring, (uint32_t)player) & 0xFFu);
    return PushNumber(holder, (double)value);
}

/* 0x484630 (cdecl, arg1; plain ret): the object at 0x66063C, its virtual slot 11 (offset 0x2C) with the argument: the low
   byte of the argument's value is replaced by (value != 0), the upper bytes stay as the original's eax has them.
   The call is thiscall (the object in ecx, the argument pushed, the callee pops). Its eax is the result. */
int CC_CDECL S4R_LuaSetFlagSlot11(void)
{
    SLuaHolder *holder = CurrentHolder();
    holder->Select();
    S4R_LuaCheckArg(holder, 1);
    const int value = (int)lua_tonumber(lua_getparam(1));

    game::map::CFogging *const object = game::map::CFogging::Current();
    const uint32_t flag = ((uint32_t)value & 0xFFFFFF00u) | (value != 0 ? 1u : 0u);
    using Slot11 = int(CC_THISCALL *)(game::map::CFogging *, uint32_t);
    void **vtable = reinterpret_cast<void **>(object->vtable);
    return reinterpret_cast<Slot11>(vtable[11])(object, flag);
}

/* 0x484C60 (cdecl, no arguments; plain ret): the int at +0x20 of the object at 0xA32A04, read unsigned, times the float at
   0x5D6548 (0.071), truncated, divided by 60 (signed); pushed. */
int CC_CDECL S4R_LuaScaledQuotient60(void)
{
    SLuaHolder *holder = CurrentHolder();
    holder->Select();
    const int32_t raw = game::CGameClock::Instance().GetTick();
    const double scaled = (double)(uint32_t)raw * (double)::game::script::SecondsPerTick();
    const int32_t truncated = (int32_t)scaled;
    const int32_t quotient = truncated / 60;
    return PushNumber(holder, (double)quotient);
}

/* 0x484F00 (cdecl, arg1; plain ret): the player's flag: 1 by default; for a player 1..8 with a positive entry in 0x8076DC,
   (the byte at 0x7D1B64 + 144 * player, minus 1) & 1. Pushed. */
int CC_CDECL S4R_LuaPlayerFlag144(void)
{
    SLuaHolder *holder = CurrentHolder();
    const int player = IntArg(holder, 1);
    int32_t value = 1;
    if (PlayerEntryPositive(player)) {
        const uint8_t record = PlayerRecordFirstByte(player);
        value = (int32_t)((uint8_t)(record - 1u) & 1u);
    }
    return PushNumber(holder, (double)value);
}

/* 0x485190 (cdecl, arg1; plain ret; eax is the value): the value is stored at 0x79F3A4 when it is below the dword at 0x7D207C
   or above 0. Nothing else. */
int CC_CDECL S4R_LuaSetValue79F3A4(void)
{
    SLuaHolder *holder = CurrentHolder();
    const int value = IntArg(holder, 1);
    if (value < game::CPlayerManager::NumPlayers() || value > 0)
        HiddenPlayerCount() = value;
    return value;
}

/* 0x4851D0 (cdecl, two arguments; plain ret; eax is the result of CheckVictory): the two arguments are Lua strings */
int CC_CDECL S4R_LuaCheckVictory(void)
{
    SLuaHolder *holder = CurrentHolder();
    holder->Select();
    S4R_LuaCheckArg(holder, 1);
    const char *a = lua_tostring(lua_getparam(1));
    holder->Select();
    S4R_LuaCheckArg(holder, 2);
    const char *b = lua_tostring(lua_getparam(2));
    return S4R_CGameScriptManager_CheckVictory(a, b) ? 1 : 0;
}

/* 0x485D80 (cdecl, arg1; plain ret): 0x4B72F0(player) for a player 1..8 with a positive entry, else 0; pushed */
int CC_CDECL S4R_LuaGet4B72F0(void)
{
    SLuaHolder *holder = CurrentHolder();
    const int player = IntArg(holder, 1);
    int value = 0;
    if (PlayerEntryPositive(player))
        value = S4R_PlayerMana(player);
    return PushNumber(holder, (double)value);
}

/* 0x485E00 (cdecl, two arguments; plain ret; eax is the value of arg2 unless the call is made): 0x4B7760(arg1, arg2) when
   arg1 - 1 is below the dword at 0x7D207C (unsigned) and arg2 > 0 */
int CC_CDECL S4R_LuaCall4B7760(void)
{
    SLuaHolder *holder = CurrentHolder();
    const int first = IntArg(holder, 1);
    const int second = IntArg(holder, 2);
    int result = second;
    if ((uint32_t)(first - 1) < static_cast<uint32_t>(game::CPlayerManager::NumPlayers()) && second > 0)
        result = static_cast<int>(game::statistics::CStatistic::AddMana(static_cast<uint32_t>(first), static_cast<uint32_t>(second)));
    return result;
}

/* 0x485E80 (cdecl, two arguments; plain ret): as 0x485E00 with 0x4B77A0 */
int CC_CDECL S4R_LuaCall4B77A0(void)
{
    SLuaHolder *holder = CurrentHolder();
    const int first = IntArg(holder, 1);
    const int second = IntArg(holder, 2);
    int result = second;
    if ((uint32_t)(first - 1) < static_cast<uint32_t>(game::CPlayerManager::NumPlayers()) && second > 0)
        result = static_cast<int>(game::statistics::CStatistic::SubtractMana(static_cast<uint32_t>(first), static_cast<uint32_t>(second)));
    return result;
}

/* 0x4B7940 (cdecl, one player argument): a bare ret in this build, so the eax of its caller still holds the player */
#define ScriptPlayerNumber ((void (CC_CDECL *)(int))EXE_ADDRESS(0x004B7940))

/* 0x485F00 (cdecl, arg1; plain ret; eax stays the player): 0x4B7940(arg1) */
int CC_CDECL S4R_LuaCall4B7940(void)
{
    SLuaHolder *holder = CurrentHolder();
    holder->Select();
    S4R_LuaCheckArg(holder, 1);
    const int player = (int)lua_tonumber(lua_getparam(1));
    ScriptPlayerNumber(player);
    return player;
}

}
