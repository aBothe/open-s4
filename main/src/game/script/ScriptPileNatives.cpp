/**
 * @file ScriptPileNatives.cpp
 * @brief two Lua script commands about the piles of an area (namespace game::script): GetAmountInArea 0x485800, Delete 0x485A50
 * @details
 *   Both start with the holder of the script manager (0x7792A0, +0x0C) and read their integer arguments in order (LuaCheckArg,
 *   lua_tonumber, _ftol), then scan a ring of cells around a centre cell. The ring is the table of signed (dx, dy) steps at
 *   0x66E6ED (CellOffsetTable); the last step of a ring of radius r is the word at 0x66E5BE + 4 * r, and the scan takes the
 *   steps 0..last inclusive. A step is used when its cell lies inside the map (both coordinates below the map size, unsigned).
 *   The cell's object id is the word of the object store (0x6829A4); the object is taken from the object table (0x738A4C) and
 *   must be a pile (kind 0x10).
 *
 *   GetAmountInArea (0x485800) takes five arguments: the player (-1 for any; 1..8 with a team above 0 is required), the pile kind
 *   (-1 for any; 1..0x2A), the centre x and y (both below the map size) and the radius (1..0x4A). The tile word of the cell
 *   (0x681DFC) gives the tile record; the owner nibble of the record must be the player (unless the player is -1). The pile's
 *   kind (virtual slot 15, GetPileKind) must be the kind (unless it is -1). The sum of the amount bytes (virtual slot 10,
 *   GetAmountByte) is pushed as a number, 0 when a check of the arguments fails.
 *
 *   Delete (0x485A50) takes four arguments: the centre x and y (both below the map size), the radius (1..0x4A) and the pile kind
 *   (-1 or 1..0x2A). For each pile of the ring of the kind (slot 15 compared with the argument, also when it is -1 as the original
 *   does), CPile::TakeAmount runs with the amount byte minus the claimed byte at +0x46. No result is pushed.
 *
 *   The registered Lua names are "GetAmountInArea" and "Delete" (registration table at 0x62FB7C); the C++ names follow them.
 *   Checked against the disassembly to the last ret of each function; not run in the game.
 */

#include "engine/ExeImage.hpp"
#include "s4.h"
#include "lua/LuaCore.hpp"
#include "game/CellOffsetTable.hpp"
#include "game/CPlayerManager.hpp"
#include "game/map/Landscape.hpp"
#include "game/map/TileRecord.hpp"
#include "game/objects/CPile.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/objects/ObjectKind.hpp"
#include "game/script/CGameScriptManager.hpp"
#include "game/script/ScriptIntArgument.hpp"
#include "game/script/ScriptPileNatives.hpp"
#include "game/script/SLuaHolder.hpp"

namespace game::script {

namespace {

/* the object table: one pointer per id, id 0 is none (the original's table 0x738A4C) */
const uint32_t kObjectTable = EXE_ADDRESS(0x00738A4C);
/* the arguments of the original that mean "any" (the pile kind, the player) */
constexpr int32_t kAnyValue = -1;
/* the highest pile kind and the largest radius (exclusive bounds of the original's compares) */
constexpr int32_t kKindLimit = 0x2B;
constexpr int32_t kRadiusLimit = 0x4B;

/* the Lua holder of the script manager object at 0x7792A0 (its lua member, +0x0C) */
SLuaHolder *CurrentLuaHolder()
{
    return CGameScriptManager::OfGameRun()->lua;
}

game::simulation::ObjectBase *ObjectOfId(uint32_t id)
{
    return reinterpret_cast<game::simulation::ObjectBase *const *>(kObjectTable)[id];
}

/* the cell of step `step` of the ring around (x, y), when it is inside the map; false otherwise */
bool RingCell(uint32_t step, int32_t x, int32_t y, uint32_t size, uint32_t &cell)
{
    const int8_t *steps = game::CellOffsetTable::Steps();
    const int32_t dx = steps[4 * static_cast<int32_t>(step) - 1];
    const int32_t dy = steps[4 * static_cast<int32_t>(step)];
    const uint32_t cx = static_cast<uint32_t>(x) + static_cast<uint32_t>(dx);
    const uint32_t cy = static_cast<uint32_t>(y) + static_cast<uint32_t>(dy);
    if (cx >= size || cy >= size) {
        return false;
    }
    cell = cy * size + cx;
    return true;
}

/* the amount byte (+0x45, GetAmountByte) and the kind (+0x44, GetPileKind) of an object of kind Pile, which is a CPile */
uint32_t PileAmountByte(game::simulation::ObjectBase *obj)
{
    return static_cast<game::simulation::CPile *>(obj)->GetAmountByte();
}

uint32_t PileKindOf(game::simulation::ObjectBase *obj)
{
    return static_cast<game::simulation::CPile *>(obj)->GetPileKind();
}

/* the sum of the amount bytes of the piles of the ring (GetAmountInArea, after its argument checks) */
int32_t SumAmountInRing(int32_t player, int32_t kind, int32_t x, int32_t y, int32_t radius)
{
    const uint32_t size = static_cast<uint32_t>(game::map::Landscape::Get().Size());
    const uint32_t last = game::CellOffsetTable::LastStepOfRing(static_cast<uint32_t>(radius));
    int32_t sum = 0;
    for (uint32_t step = 0; step <= last; ++step) {
        uint32_t cell = 0;
        if (!RingCell(step, x, y, size, cell)) {
            continue;
        }
        game::simulation::ObjectBase *obj = ObjectOfId(game::map::Landscape::Get().ObjectStore()[cell]);
        if (obj == nullptr || obj->kind != game::simulation::ObjectKind::Pile) {
            continue;
        }
        if (player != kAnyValue) {
            const uint32_t owner = game::map::TileRecord::At(game::map::Landscape::Get().TileIds()[cell]).OwningPlayer();
            if (owner != static_cast<uint32_t>(player)) {
                continue;
            }
        }
        if (kind != kAnyValue && PileKindOf(obj) != static_cast<uint32_t>(kind)) {
            continue;
        }
        sum = static_cast<int32_t>(static_cast<uint32_t>(sum) + PileAmountByte(obj));
    }
    return sum;
}

/* the piles of the ring that take the claimed amount out (Delete, after its argument checks) */
void TakeAmountInRing(int32_t x, int32_t y, int32_t radius, int32_t kind)
{
    const uint32_t size = static_cast<uint32_t>(game::map::Landscape::Get().Size());
    const uint32_t last = game::CellOffsetTable::LastStepOfRing(static_cast<uint32_t>(radius));
    for (uint32_t step = 0; step <= last; ++step) {
        uint32_t cell = 0;
        if (!RingCell(step, x, y, size, cell)) {
            continue;
        }
        game::simulation::ObjectBase *obj = ObjectOfId(game::map::Landscape::Get().ObjectStore()[cell]);
        if (obj == nullptr || obj->kind != game::simulation::ObjectKind::Pile) {
            continue;
        }
        if (PileKindOf(obj) != static_cast<uint32_t>(kind)) {
            continue;
        }
        auto *pile = static_cast<game::simulation::CPile *>(obj);
        const int32_t claimed = static_cast<int32_t>(pile->claimedItemCount);
        const int32_t available = static_cast<int32_t>(PileAmountByte(obj)) - claimed;
        pile->TakeAmount(available);
    }
}

}

/* 0x485800 (cdecl, plain ret, five Lua arguments; the number is pushed): GetAmountInArea. See the file header. The argument reads
   come first, as the original reads them all before any check. */
void CC_CDECL S4R_LuaGetAmountInArea(void)
{
    SLuaHolder *holder = CurrentLuaHolder();
    const int32_t player = ReadIntArgument(holder, 1);
    const int32_t kind = ReadIntArgument(holder, 2);
    const int32_t x = ReadIntArgument(holder, 3);
    const int32_t y = ReadIntArgument(holder, 4);
    const int32_t radius = ReadIntArgument(holder, 5);

    int32_t sum = 0;
    const uint32_t size = static_cast<uint32_t>(game::map::Landscape::Get().Size());
    const bool playerOk = player == kAnyValue
        || (static_cast<uint32_t>(player) - 1u <= 7u && game::CPlayerManager::Team(player) > 0);
    const bool kindOk = kind == kAnyValue || (kind > 0 && kind < kKindLimit);
    const bool cellOk = static_cast<uint32_t>(x) < size && static_cast<uint32_t>(y) < size;
    const bool radiusOk = radius > 0 && radius < kRadiusLimit;
    if (playerOk && kindOk && cellOk && radiusOk) {
        sum = SumAmountInRing(player, kind, x, y, radius);
    }
    holder->Select();
    lua::PushNumber(static_cast<double>(sum));
}

/* 0x485A50 (cdecl, plain ret, four Lua arguments; no result): Delete. See the file header. */
void CC_CDECL S4R_LuaDeletePileAmounts(void)
{
    SLuaHolder *holder = CurrentLuaHolder();
    const int32_t x = ReadIntArgument(holder, 1);
    const int32_t y = ReadIntArgument(holder, 2);
    const int32_t radius = ReadIntArgument(holder, 3);
    const int32_t kind = ReadIntArgument(holder, 4);

    const uint32_t size = static_cast<uint32_t>(game::map::Landscape::Get().Size());
    const bool kindOk = kind == kAnyValue || (kind > 0 && kind < kKindLimit);
    const bool cellOk = static_cast<uint32_t>(x) < size && static_cast<uint32_t>(y) < size;
    const bool radiusOk = radius > 0 && radius < kRadiusLimit;
    if (kindOk && cellOk && radiusOk) {
        TakeAmountInRing(x, y, radius, kind);
    }
}

}
