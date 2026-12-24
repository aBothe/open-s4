/**
 * @file ScriptGameGetters.cpp
 * @brief the number getters of the scripts (namespace game::script)
 * @details
 *   Each getter is a cdecl Lua C function without arguments. It reads one value, makes the Lua holder of the script
 *   manager current (SLuaHolder::Select), pushes the value with lua_pushnumber and returns the eax the original leaves
 *   there: that is the Lua state pointer, the same as in ScriptFightingStrength.cpp.
 *
 *   0x484070 GetDifficulty, 0x4844A0 LocalPlayer, 0x4844D0 NumberOfPlayers, 0x485F40 Width, 0x485F70 Height,
 *   0x486BE0 GetCurrentZoomFactor (each reads one dword of a global), 0x484130 IsAlmostAllLandExplored (the result of a
 *   virtual call on the object at 0x66063C, slot 14, as a byte), 0x4845C0 Random100 (a linear congruential step on the
 *   random state at +0x4C of the object at 0xA32A04).
 *
 *   Height reads the same global as Width (0x6829A8) in the original. The rebuild keeps that read as it is.
 */

#include "s4.h"
#include "game/script/CGameScriptManager.hpp"
#include "game/script/ScriptHelpers.hpp"
#include "game/script/SLuaHolder.hpp"

#define lua_pushnumber ((void (CC_CDECL *)(double))0x005A3C00)

namespace game::script {

namespace {

/* the Lua holder of the script manager object at 0x7792A0 (its lua member, +0x0C), as ScriptFightingStrength.cpp reads it */
SLuaHolder *CurrentHolder()
{
    return CGameScriptManager::OfGameRun()->lua;
}

/* makes the holder's state current, pushes the value and returns the Lua state pointer (the eax after lua_pushnumber) */
int PushNumber(SLuaHolder *holder, double value)
{
    holder->Select();
    lua_pushnumber(value);
    return (int)(uintptr_t)SLuaHolder::CurrentState();
}

/* the value of the dword at a global, as the original reads it with fild (a signed int, converted to a double) */
int PushDword(uint32_t address)
{
    SLuaHolder *holder = CurrentHolder();
    return PushNumber(holder, (double)GAME_VAR(int32_t, address));
}

}

/* 0x484070 (cdecl, no arguments; plain ret): GetDifficulty. The dword at 0x7B874C (GUESS: the difficulty, the name is the Lua one). */
int CC_CDECL S4R_LuaGetDifficulty(void)
{
    int r = PushDword(0x007B874C);
    /* not a tail call: the eax of the push is the result, as the original leaves it */
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x4844A0 (cdecl, plain ret): LocalPlayer. The dword at 0x7D2080 (the local player, as CInputProcessor reads it). */
int CC_CDECL S4R_LuaLocalPlayer(void)
{
    int r = PushDword(0x007D2080);
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x4844D0 (cdecl, plain ret): NumberOfPlayers. The dword at 0x8076C8 (GUESS: a cached player count). */
int CC_CDECL S4R_LuaNumberOfPlayers(void)
{
    int r = PushDword(0x008076C8);
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x485F40 (cdecl, plain ret): Width. The map width at 0x6829A8. */
int CC_CDECL S4R_LuaWidth(void)
{
    int r = PushDword(0x006829A8);
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x485F70 (cdecl, plain ret): Height. The original reads the same dword as Width (0x6829A8); kept as it is. */
int CC_CDECL S4R_LuaHeight(void)
{
    int r = PushDword(0x006829A8);
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x486BE0 (cdecl, plain ret): GetCurrentZoomFactor. The dword at 0x7B3F9C, read as an int (fild). */
int CC_CDECL S4R_LuaGetCurrentZoomFactor(void)
{
    int r = PushDword(0x007B3F9C);
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x484130 (cdecl, plain ret): IsAlmostAllLandExplored. The object at 0x66063C: virtual slot 14 (offset 0x38), thiscall without
   arguments; its eax is cut to the low byte. The holder is read before that call and selected after it, as the original does. */
int CC_CDECL S4R_LuaIsAlmostAllLandExplored(void)
{
    SLuaHolder *holder = CurrentHolder();
    void *object = GAME_VAR(void *, 0x0066063C);
    using Slot14 = uint32_t(CC_THISCALL *)(void *);
    void *slot = reinterpret_cast<void *const *>(*reinterpret_cast<void *const *>(object))[14];
    uint32_t flag = reinterpret_cast<Slot14>(slot)(object) & 0xFFu;
    int r = PushNumber(holder, (double)(int)flag);
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x4845C0 (cdecl, plain ret): Random100. The random state of the object at 0xA32A04 at +0x4C: the seed (+0x4C) and a call
   counter (+0x50, GUESS). The seed becomes seed * 0x6C078965 + 1, and the value is (new seed >> 16) % 100, unsigned. */
int CC_CDECL S4R_LuaRandom100(void)
{
    uint32_t *state = reinterpret_cast<uint32_t *>(reinterpret_cast<uint8_t *>(GAME_VAR(void *, 0x00A32A04)) + 0x4C);
    state[1] = state[1] + 1u;
    uint32_t seed = state[0] * 0x6C078965u + 1u;
    state[0] = seed;
    int32_t value = (int32_t)((seed >> 16) % 100u);
    SLuaHolder *holder = CurrentHolder();
    int r = PushNumber(holder, (double)value);
    S4R_NO_TAIL_JUMP();
    return r;
}

}
