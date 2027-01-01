/**
 * @file ScriptSettlerAreaNatives.cpp
 * @brief Lua script commands about the settlers in an area (namespace game::script): 0x480210 "SetHealthInArea"
 * @details
 *   SetHealthInArea (0x480210) reads six integer arguments, each with the holder select and the argument check:
 *     1 player (B+0x18), 2 type (B+0x1C), 3 x (edi), 4 y (ebp), 5 kind (ebx), 6 target (B+0x20).
 *   The arguments are read in that order before any test. Then:
 *     - x and y must both be below the map size (0x6829A8, unsigned compares), and the player must be 1 to the player count
 *       (0x7D207C, signed); otherwise the number 0 is pushed and the command ends;
 *     - the walk NeighbourWalk (0x434140) starts at (x, y) with the end = the word at 0x66E5BE + 4 * kind (unsigned word);
 *     - each cell of the walk with a non-zero word in the object store (0x681E08, index y * size + x) gives the id of
 *       CObjectList::KindOneIdOrZero (0x402D70); when that id is non-zero, its object in the shared table (0x738A4C) is taken
 *       when the object is a settler (kind byte 1), has bit 0x02000000 in its flags, its owner (high nibble) is the player and
 *       its type word is the type (or the type is 0x446, which matches any);
 *     - for such a settler, cur = AddHealthCapped(0) (virtual slot 6, returns the health). When target < cur (signed), the
 *       settler's role gets virtual slot 17 (ISelectableSettlerRole::AdjustForGoal) with cur - target; otherwise slot 6 gets
 *       cur - target. Both calls stay virtual, and the second may be negative, as the original passes it.
 *   The command pushes nothing when the walk completes; it pushes lua_pushnumber(0) only on the early exit above.
 */

#include "game/RingStepTable.hpp"
#include "msvc6.h"
#include "game/CPlayerManager.hpp"
#include "game/map/Landscape.hpp"
#include "game/map/NeighbourWalk.hpp"
#include "game/objects/CSettler.hpp"
#include "game/objects/ObjectFlags.hpp"
#include "game/script/CGameScriptManager.hpp"
#include "game/script/ScriptIntArgument.hpp"
#include "game/script/ScriptSettlerAreaNatives.hpp"
#include "game/script/SLuaHolder.hpp"
#include "game/simulation/CObjectList.hpp"
#include "lua/LuaCore.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/roles/ISettlerRole.hpp"

namespace game::script {

namespace {

/* the Lua holder of the script manager object at 0x7792A0 (its lua member, +0x0C) */
SLuaHolder *CurrentLuaHolder()
{
    return CGameScriptManager::OfGameRun()->lua;
}

/* the word table of the walk kinds (0x66E5BE, 4 bytes per kind; the word is the last step of the kind) */
uint32_t WalkEndOfKind(uint32_t kind)
{
    return *reinterpret_cast<const uint16_t *>(::game::RingStepTable::Bytes(0x06u) + 4u * kind);
}

/* virtual slot 6 of an object (the settler's AddHealthCapped, 0x4547B0): returns the value the slot returns (the health) */
uint32_t CallAddHealthCapped(game::simulation::ObjectBase *obj, int32_t amount)
{
    return obj->ApplyHealing(amount);
}

/* virtual slot 17 of the settler's role (ISelectableSettlerRole::AdjustForGoal, 0x452DF0); the result is not read */
void CallRoleSlot17(game::roles::ISettlerRole *role, int32_t value)
{
    (void)role->VirtualAdjustValue(value);
}

/* cur - target with the wrap-around of the original's sub */
int32_t Difference(int32_t a, int32_t b)
{
    return static_cast<int32_t>(static_cast<uint32_t>(a) - static_cast<uint32_t>(b));
}

/* the settler of a walk cell that the commands take, or null. cellIndex is y * size + x. The object store word of the cell gives
   an id (0x402D70 keeps it when the object is a settler, else 0); the object of that id in the shared table (0x738A4C) must be a
   settler (kind byte 1) with bit 0x02000000 in its flags, owned by player (the high nibble of +0x20), and of type (+0x0C) unless
   type is 0x446. */
game::simulation::ObjectBase *SettlerOfCell(uint32_t cellIndex, int32_t player, int32_t type)
{
    const uint16_t cellWord = game::map::Landscape::Get().ObjectStore()[cellIndex];
    if (cellWord == 0) {
        return nullptr;
    }
    const uint32_t settlerId = game::simulation::CObjectList::KindOneIdOrZero(cellWord);
    if (settlerId == 0) {
        return nullptr;
    }
    game::simulation::ObjectBase *obj = game::simulation::CObjectList::Instance()[settlerId];
    if (obj == nullptr || obj->kind != game::simulation::ObjectKind::Settler) {
        return nullptr;
    }
    if ((static_cast<uint32_t>(obj->flags) & 0x02000000u) == 0) {
        return nullptr;
    }
    if (obj->Player() != static_cast<uint32_t>(player)) {
        return nullptr;
    }
    if (type != 0x446 && static_cast<int32_t>(obj->type) != type) {
        return nullptr;
    }
    return obj;
}

/* the checks of the area commands on x, y and the player (0x6829A8 and 0x7D207C): true when they pass */
bool AreaArgumentsValid(int32_t player, int32_t x, int32_t y)
{
    const uint32_t size = static_cast<uint32_t>(game::map::Landscape::SizeGlobal());
    if (static_cast<uint32_t>(x) >= size || static_cast<uint32_t>(y) >= size) {
        return false;
    }
    return player >= 1 && player <= game::CPlayerManager::NumPlayers();
}

}

/* 0x480210 (cdecl, plain ret; Lua name "SetHealthInArea"): see the file header. */
void CC_CDECL S4R_LuaSetHealthInArea(void)
{
    SLuaHolder *holder = CurrentLuaHolder();
    const int32_t player = ReadIntArgument(holder, 1);
    const int32_t type = ReadIntArgument(holder, 2);
    const int32_t x = ReadIntArgument(holder, 3);
    const int32_t y = ReadIntArgument(holder, 4);
    const int32_t kind = ReadIntArgument(holder, 5);
    const int32_t target = ReadIntArgument(holder, 6);

    const uint32_t size = static_cast<uint32_t>(game::map::Landscape::SizeGlobal());
    if (static_cast<uint32_t>(x) >= size || static_cast<uint32_t>(y) >= size) {
        holder->Select();
        lua::PushNumber(0.0);
        return;
    }
    if (player < 1 || player > game::CPlayerManager::NumPlayers()) {
        holder->Select();
        lua::PushNumber(0.0);
        return;
    }

    game::map::NeighbourWalk walk = {0, x, y, static_cast<int32_t>(WalkEndOfKind(static_cast<uint32_t>(kind)))};
    int32_t cellX = 0;
    int32_t cellY = 0;
    while (walk.Step(&cellX, &cellY)) {
        game::simulation::ObjectBase *obj = SettlerOfCell(static_cast<uint32_t>(cellY) * size + static_cast<uint32_t>(cellX), player, type);
        if (obj == nullptr) {
            continue;
        }

        const int32_t cur = static_cast<int32_t>(CallAddHealthCapped(obj, 0));
        if (target < cur) {
            game::roles::ISettlerRole *const role = static_cast<game::simulation::CSettler *>(obj)->role;
            CallRoleSlot17(role, Difference(cur, target));
        } else {
            (void)CallAddHealthCapped(obj, Difference(cur, target));
        }
    }
}

/* 0x480480 (cdecl, plain ret; Lua name "AmountInArea" of the settlers library; five arguments: player, type, x, y, kind).
   The walk of SetHealthInArea (the same kind word and the same tests of SettlerOfCell) counts the matching settlers. The number
   is pushed as a double at the end; the early exit (x, y or the player out of range) pushes 0. */
void CC_CDECL S4R_LuaAmountInArea(void)
{
    SLuaHolder *holder = CurrentLuaHolder();
    const int32_t player = ReadIntArgument(holder, 1);
    const int32_t type = ReadIntArgument(holder, 2);
    const int32_t x = ReadIntArgument(holder, 3);
    const int32_t y = ReadIntArgument(holder, 4);
    const int32_t kind = ReadIntArgument(holder, 5);

    if (!AreaArgumentsValid(player, x, y)) {
        holder->Select();
        lua::PushNumber(0.0);
        return;
    }

    const uint32_t size = static_cast<uint32_t>(game::map::Landscape::SizeGlobal());
    game::map::NeighbourWalk walk = {0, x, y, static_cast<int32_t>(WalkEndOfKind(static_cast<uint32_t>(kind)))};
    int32_t count = 0;
    int32_t cellX = 0;
    int32_t cellY = 0;
    while (walk.Step(&cellX, &cellY)) {
        if (SettlerOfCell(static_cast<uint32_t>(cellY) * size + static_cast<uint32_t>(cellX), player, type) != nullptr) {
            ++count;
        }
    }

    holder->Select();
    lua::PushNumber(static_cast<double>(count));
}

}
