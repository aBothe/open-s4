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

#include "engine/ExeImage.hpp"
#include "engine/ForBuild.hpp"
#include "s4.h"
#include "game/map/Landscape.hpp"
#include "lua/LuaCore.hpp"
#include "game/script/CGameScriptManager.hpp"
#include "game/script/ScriptHelpers.hpp"
#include "game/script/SLuaHolder.hpp"
#include "game/CPlayerManager.hpp"
#include "game/PlayerTeams.hpp"
#include "game/CPlayerGameData.hpp"
#include "game/CGameSettings.hpp"
#include "game/statistics/CStatistic.hpp"
#include "game/map/CFogging.hpp"
#include "game/map/CTiling.hpp"
#include "WrapperTrace.hpp"
#include "resources/CSoundManager.hpp"
#include "engine/IGuiEngine.hpp"
#include "game/script/ScriptIntArgument.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/simulation/CMapObjectMgr.hpp"
#include "game/ai/CAIMain.hpp"
#include "game/states/CStateGame.hpp"


#define lua_pushnumber lua::PushNumber
#define lua_getparam   lua::Lua2C
#define lua_tonumber   lua::GetNumber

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

/* a signed int value pushed as a Lua number (the same conversion as PushDword) */
int PushInt32(int32_t value)
{
    SLuaHolder *holder = CurrentHolder();
    return PushNumber(holder, (double)value);
}

}

/* 0x484070 (cdecl, no arguments; plain ret): GetDifficulty. The dword at 0x7B874C (GUESS: the difficulty, the name is the Lua one). */
int CC_CDECL S4R_LuaGetDifficulty(void)
{
    int r = PushNumber(CurrentHolder(), static_cast<double>(game::CGameSettings::ChosenAILevel()));
    /* not a tail call: the eax of the push is the result, as the original leaves it */
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x4844A0 (cdecl, plain ret): LocalPlayer. The dword at 0x7D2080 (the local player, as CInputProcessor reads it). */
int CC_CDECL S4R_LuaLocalPlayer(void)
{
    int r = PushDword(EXE_ADDRESS(0x007D2080));
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x4844D0 (cdecl, plain ret): NumberOfPlayers. The dword at 0x8076C8 (GUESS: a cached player count). */
int CC_CDECL S4R_LuaNumberOfPlayers(void)
{
    int r = PushInt32(game::PlayerTeams::SetPlayerCount());
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x485F40 (cdecl, plain ret): Width. The map width at 0x6829A8. */
int CC_CDECL S4R_LuaWidth(void)
{
    int r = PushInt32(game::map::Landscape::SizeGlobal());
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x485F70 (cdecl, plain ret): Height. The original reads the same dword as Width (0x6829A8); kept as it is. */
int CC_CDECL S4R_LuaHeight(void)
{
    int r = PushInt32(game::map::Landscape::SizeGlobal());
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x486BE0 (cdecl, plain ret): GetCurrentZoomFactor. The dword at 0x7B3F9C, read as an int (fild). */
int CC_CDECL S4R_LuaGetCurrentZoomFactor(void)
{
    int r = PushDword(EXE_ADDRESS(0x007B3F9C));
    S4R_NO_TAIL_JUMP();
    return r;
}

/* vtable slot 14 of the fog object (CFogging::SectorRowsDone, 0x51A450; the only body of the slot, rebuilt). The original's
   eax is setge al (a bool), so the low byte the caller keeps is the bool; the rebuilt call returns 0 or 1. */
static uint32_t CallFogSectorRowsDone(game::map::CFogging *fog)
{
    S4R_COUNT_WRAPPER(CFogging_SectorRowsDone);
    if (S4R_WRAPPER_VIRTUAL(CFogging_SectorRowsDone))
        return reinterpret_cast<uint32_t (CC_THISCALL *)(void *)>(VFUNC(fog, 14))(fog);
    return fog->SectorRowsDone() ? 1u : 0u;
}

/* 0x484130 (cdecl, plain ret): IsAlmostAllLandExplored. The object at 0x66063C: virtual slot 14 (offset 0x38), thiscall without
   arguments; its eax is cut to the low byte. The holder is read before that call and selected after it, as the original does. */
int CC_CDECL S4R_LuaIsAlmostAllLandExplored(void)
{
    SLuaHolder *holder = CurrentHolder();
    game::map::CFogging *const object = game::map::CFogging::Current();
    uint32_t flag = CallFogSectorRowsDone(object) & 0xFFu;
    int r = PushNumber(holder, (double)(int)flag);
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x4845C0 (cdecl, plain ret): Random100. The random state of the object at 0xA32A04 at +0x4C: the seed (+0x4C) and a call
   counter (+0x50, GUESS). The seed becomes seed * 0x6C078965 + 1, and the value is (new seed >> 16) % 100, unsigned. */
int CC_CDECL S4R_LuaRandom100(void)
{
    uint32_t *state = reinterpret_cast<uint32_t *>(reinterpret_cast<uint8_t *>(static_cast<void *>(game::states::game::CStateGame::Current())) + 0x4C);
    state[1] = state[1] + 1u;
    uint32_t seed = state[0] * 0x6C078965u + 1u;
    state[0] = seed;
    int32_t value = (int32_t)((seed >> 16) % 100u);
    SLuaHolder *holder = CurrentHolder();
    int r = PushNumber(holder, (double)value);
    S4R_NO_TAIL_JUMP();
    return r;
}

namespace {

/* the integer argument `index` of the current Lua C function: the holder is selected and the argument checked first
   (LuaCheckArg, 0x47F840), then read with lua_getparam and lua_tonumber and truncated (the original's _ftol) */
int ReadIntArg(SLuaHolder *holder, int index)
{
    holder->Select();
    S4R_LuaCheckArg(holder, index);
    return (int)lua_tonumber(lua_getparam(index));
}

/* a player 1..8 that has a team (the team table 0x8076DC); the range test is unsigned, as in the original */
bool ValidPlayerWithTeam(int player)
{
    return (uint32_t)(player - 1) <= 7u && game::CPlayerManager::Team(player) > 0;
}

}

/* 0x4865E0 (cdecl, one argument; ret 0): PlayGuiSound of the argument when it is below 0x6D (unsigned compare). The sound
   object is the global at 0xA32A20 (CSoundManager::Current). */
void CC_CDECL S4R_LuaPlayGuiSound(void)
{
    SLuaHolder *holder = CurrentHolder();
    int id = ReadIntArg(holder, 1);
    if ((uint32_t)id < 0x6Du)
        resources::CSoundManager::Current()->PlayGuiSound((unsigned)id);
    S4R_NO_TAIL_JUMP();
}

/* vtable slot 13 of the tiling object (CTiling::ReturnGlobalDifference, 0x522F10; the only body of the slot, rebuilt) */
static int32_t CallTilingReturnGlobalDifference(game::map::CTiling *tiling)
{
    S4R_COUNT_WRAPPER(CTiling_ReturnGlobalDifference);
    if (S4R_WRAPPER_VIRTUAL(CTiling_ReturnGlobalDifference))
        return ((int32_t (CC_THISCALL *)(void *))VFUNC(tiling, 13))(tiling);
    return S4R_CTiling_ReturnGlobalDifference(tiling);
}

/* 0x486720 (cdecl, one argument; plain ret): for a valid player, (StrengthBase(player) * 100) divided by the value of the
   virtual slot 13 (offset 0x34) of the tiling object at 0x5F916C, as a double; 0 for an invalid player. The name is a guess:
   a percent of a map quantity. The division is done in double (the original uses x87 fdivr; the rounding may differ). */
int CC_CDECL S4R_LuaStrengthPercent(void)
{
    SLuaHolder *holder = CurrentHolder();
    int player = ReadIntArg(holder, 1);
    double value = 0.0;
    if (ValidPlayerWithTeam(player)) {
        int32_t scaled = (int32_t)(S4R_CStatistic_StrengthBase(&game::statistics::CStatistic::Instance(), (uint32_t)player) * 100u);
        int32_t total = CallTilingReturnGlobalDifference(game::map::CTiling::Current());
        value = (double)scaled / (double)total;
    }
    int r = PushNumber(holder, value);
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x4867E0 (cdecl, one argument; plain ret): the statistic value B of a valid player (S4R_StatValueB), else 0. */
int CC_CDECL S4R_LuaStatValueB(void)
{
    SLuaHolder *holder = CurrentHolder();
    int player = ReadIntArg(holder, 1);
    int32_t value = 0;
    if (ValidPlayerWithTeam(player))
        value = S4R_StatValueB(player);
    int r = PushNumber(holder, (double)value);
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x486860 (cdecl, one argument; plain ret): the first dword of the eight-byte block at +0x78 of the player's game data
   (CPlayerGameData, the record at 0x7D1B60 + 0x90 * player). 0 for an invalid player. The name is a guess. */
int CC_CDECL S4R_LuaStatBlock78(void)
{
    SLuaHolder *holder = CurrentHolder();
    int player = ReadIntArg(holder, 1);
    int32_t value = 0;
    if (ValidPlayerWithTeam(player))
        value = *reinterpret_cast<const int32_t *>(game::CPlayerManager::GameData(player).block78);
    int r = PushNumber(holder, (double)value);
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x4868E0 (cdecl, one argument; plain ret): the dword at +0x7C of the player's game data (the second dword of block78). */
int CC_CDECL S4R_LuaStatBlock7C(void)
{
    SLuaHolder *holder = CurrentHolder();
    int player = ReadIntArg(holder, 1);
    int32_t value = 0;
    if (ValidPlayerWithTeam(player))
        value = *reinterpret_cast<const int32_t *>(game::CPlayerManager::GameData(player).block78 + 4);
    int r = PushNumber(holder, (double)value);
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x486960 (cdecl, two arguments: player and index; plain ret): the value of CStatistic::CodedSlotWordTable (player, index) for a valid
   player and an index 0..7, else 0. The name is a guess. */
int CC_CDECL S4R_LuaStatValueC(void)
{
    SLuaHolder *holder = CurrentHolder();
    int player = ReadIntArg(holder, 1);
    int index = ReadIntArg(holder, 2);
    int32_t value = 0;
    if (ValidPlayerWithTeam(player) && index >= 0 && index < 8)
        value = (int32_t)game::statistics::CStatistic::CodedSlotWordTable((uint32_t)player, (uint32_t)index);
    int r = PushNumber(holder, (double)value);
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x486A20 (cdecl, one argument; plain ret): the statistic's PlayerKind1ByAttackerTotal of a valid player, else 0. */
int CC_CDECL S4R_LuaKind1ByAttackerTotal(void)
{
    SLuaHolder *holder = CurrentHolder();
    int player = ReadIntArg(holder, 1);
    int32_t value = 0;
    if (ValidPlayerWithTeam(player))
        value = (int32_t)S4R_CStatistic_Kind1ByAttackerTotal(&game::statistics::CStatistic::Instance(), (uint32_t)player);
    int r = PushNumber(holder, (double)value);
    S4R_NO_TAIL_JUMP();
    return r;
}

/* vtable slot 10 of the fog object (CFogging::SetLifted, 0x51A3A0; the only body of the slot, rebuilt): called directly */
static void CallFogSetLifted(game::map::CFogging *fog, game::map::CFogging::FogLift lift)
{
    S4R_COUNT_WRAPPER(CFogging_SetLifted);
    if (S4R_WRAPPER_VIRTUAL(CFogging_SetLifted))
        ((void (CC_THISCALL *)(void *, uint32_t))VFUNC(fog, 10))(fog, static_cast<uint32_t>(lift));
    else
        fog->SetLifted(lift);
}

/* 0x486AA0 (cdecl, one argument; ret 0): virtual slot 10 (offset 0x28) of the fog object (0x66063C), thiscall with one stack
   argument: FogLift::On when the argument is 1. The original tests it with sete al and pushes the whole eax, with the upper
   24 bits of the argument; the callee reads the low byte only, so the rebuild drops them. The name is a guess. */
void CC_CDECL S4R_LuaSetFogFlag(void)
{
    SLuaHolder *holder = CurrentHolder();
    int value = ReadIntArg(holder, 1);
    game::map::CFogging *const fog = game::map::CFogging::Current();
    CallFogSetLifted(fog, value == 1 ? game::map::CFogging::FogLift::On : game::map::CFogging::FogLift::Off);
}

/* 0x486EF0 (cdecl, two arguments: dialog and control; ret 0): IGuiEngine::SelectControl(x, y, true) when x is in 0..0x4D and y
   in 1..0xB8A (1..0xB60 in 2.50.1508). The engine object is the global at 0xA32A0C. */
void CC_CDECL S4R_LuaSelectControl(void)
{
    SLuaHolder *holder = CurrentHolder();
    int x = ReadIntArg(holder, 1);
    int y = ReadIntArg(holder, 2);
    if (x >= 0 && x < 0x4E && y > 0 && y < engine::ForBuild<int32_t>(0xB8B, 0xB61))
        engine::IGuiEngine::Current()->SelectControl(x, y, true);
    S4R_NO_TAIL_JUMP();
}

/* 0x47FD60 (cdecl, one argument; ret 0): the object of the id (argument 1, truncated like _ftol) is released through
   CMapObjectMgr::ReleaseId (0x455550) when it is a settler (kind byte +0x0A is 1); nothing for an empty id or another kind.
   The name is a guess. */
void CC_CDECL S4R_LuaReleaseSettler(void)
{
    SLuaHolder *holder = CurrentHolder();
    int32_t id = ReadIntArgument(holder, 1);
    const game::simulation::ObjectBase *obj = game::simulation::CObjectList::Instance()[(uint32_t)id];
    if (obj != nullptr && obj->kind == game::simulation::ObjectKind::Settler)
        game::simulation::CMapObjectMgr::ReleaseId(id);
    S4R_NO_TAIL_JUMP();
}

/* 0x480010 (cdecl, two arguments: the player and the kind; ret 0): pushes the counter of the kind for the player
   (CAIMain::PlayerKindCount, 0x508EE0) as a number when the player is 1 to the player count (signed compare, 0x7D207C);
   pushes 0 otherwise. The kind is not range-checked, as in the original. The name is a guess. */
void CC_CDECL S4R_LuaPlayerKindCount(void)
{
    SLuaHolder *holder = CurrentHolder();
    int32_t player = ReadIntArgument(holder, 1);
    int32_t kind = ReadIntArgument(holder, 2);
    if (player >= 1 && player < game::CPlayerManager::NumPlayers() + 1)
        PushNumber(holder, (double)(int32_t)game::ai::CAIMain::PlayerKindCount((uint32_t)player, (uint32_t)kind));
    else
        PushNumber(holder, 0.0);
    S4R_NO_TAIL_JUMP();
}

}
