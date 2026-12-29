/**
 * @file ScriptDebugOlNatives.cpp
 * @brief The Lua script command "ol" (namespace game::script; the function at 0x4819F0, library not identified)
 * @details
 *   Two integer arguments are read: the player (1 when it is 0) and the mode. The walks are described in the header.
 *   The data used, all by address (names are guesses from their use):
 *     - 0x681CF0: pointer to the cell flag bytes (index y * map size + x); bit 8 marks a flagged cell.
 *     - 0x681DFC: pointer to the cell word table (same index); the word is an entry number.
 *     - 0x9040F8: table of 20-byte entries; the low nibble of the entry's first dword is compared with the player.
 *     - 0x5F916C: pointer to a global object whose virtual slot 7 is called with (x, y, player) (thiscall, three arguments).
 *     - 0x425D50: thiscall on the object at 0x6E4F80 with (x, y, -1) (ret 0xC, not rebuilt; called by address).
 */

#include "game/map/CTilingState.hpp"
#include "s4.h"
#include "game/CPlayerManager.hpp"
#include "game/buildings/CBuildingLists.hpp"
#include "game/map/Landscape.hpp"
#include "game/map/CTiling.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/script/CGameScriptManager.hpp"
#include "WrapperTrace.hpp"
#include "game/script/ScriptDebugOlNatives.hpp"
#include "game/script/ScriptIntArgument.hpp"
#include "game/script/SLuaHolder.hpp"
#include "game/simulation/CObjectList.hpp"

namespace game::script {

namespace {

/* the Lua holder of the script manager object at 0x7792A0 (its lua member, +0x0C) */
SLuaHolder *CurrentLuaHolder()
{
    return CGameScriptManager::OfGameRun()->lua;
}

/* the cell flag byte at index (the table pointer at 0x681CF0) */
uint8_t CellFlagByte(uint32_t index)
{
    return game::map::Landscape::Get().CellFlags()[index];
}

/* the cell word at index (the table pointer at 0x681DFC) */
uint16_t CellWord(uint32_t index)
{
    return game::map::Landscape::Get().TileIds()[index];
}

/* the low nibble of the first dword of the entry of an id (20-byte entries at 0x9040F8) */
uint32_t EntryNibble(uint32_t id)
{
    return *reinterpret_cast<const uint32_t *>(::game::map::CTilingState::Instance().records + 20u * id) & 0x0Fu;
}

/* virtual slot 7 of the global object at 0x5F916C (CTiling::ChangeCellOwner, 0x522B40; the only body of the slot, rebuilt),
   thiscall with (x, y, player); the player's bits are passed on unchanged */
static void CallTilingChangeCellOwner(game::map::CTiling *tiling, int32_t x, int32_t y, int32_t player)
{
    S4R_COUNT_WRAPPER(CTiling_ChangeCellOwner);
    if (S4R_WRAPPER_VIRTUAL(CTiling_ChangeCellOwner))
        reinterpret_cast<void (CC_THISCALL *)(void *, int32_t, int32_t, int32_t)>(VFUNC(tiling, 7))(tiling, x, y, player);
    else
        tiling->ChangeCellOwner(x, y, static_cast<uint32_t>(player));
}

void CallCellSlot(int32_t x, int32_t y, int32_t player)
{
    CallTilingChangeCellOwner(game::map::CTiling::Current(), x, y, player);
}

/* 0x425D50 (thiscall on the object at 0x6E4F80, three stack arguments (x, y, -1); ret 0xC) */
void CallSite425D50(int32_t x, int32_t y)
{
    S4R_CBuildingLists_FindManakopterSite425D50(&game::buildings::CBuildingLists::Instance(), x, y, -1);
}

}

/* 0x4819F0 (cdecl, plain ret; Lua name "ol"): see the header. */
void CC_CDECL S4R_LuaOl(void)
{
    SLuaHolder *holder = CurrentLuaHolder();
    int32_t player = ReadIntArgument(holder, 1);
    if (player == 0) {
        player = 1;
    }
    const int32_t mode = ReadIntArgument(holder, 2);

    if (mode == 0) {
        const int32_t lastId = game::simulation::CObjectList::LastId();
        for (int32_t id = 1; id <= lastId; ++id) {
            game::simulation::ObjectBase *obj = game::simulation::CObjectList::Instance()[static_cast<uint32_t>(id)];
            if (obj == nullptr || static_cast<uint8_t>(obj->kind) != 8u) {
                continue;
            }
            if ((static_cast<uint32_t>(obj->flags) & 0x0Fu) != 0x0Cu) {
                continue;
            }
            if (static_cast<int32_t>(obj->Player()) == player) {
                continue;
            }
            reinterpret_cast<void (CC_THISCALL *)(void *, int32_t)>(VFUNC(obj, 8))(obj, 10000);
        }
    }

    if (static_cast<uint32_t>(player) - 1u > 7u || game::CPlayerManager::Team(player) <= 0) {
        return;
    }

    const int32_t size = game::map::Landscape::SizeGlobal();
    const int32_t limit = size - 2;
    if (limit <= 2) {
        return;
    }

    for (int32_t y = 2; y < limit; ++y) {
        for (int32_t x = 2; x < limit; ++x) {
            const uint32_t index = static_cast<uint32_t>(y) * static_cast<uint32_t>(size) + static_cast<uint32_t>(x);
            if (mode > 1) {
                if (EntryNibble(CellWord(index)) == 0) {
                    CallCellSlot(x, y, player);
                }
                continue;
            }
            if ((CellFlagByte(index) & 0x08u) != 0) {
                if (mode != 0) {
                    continue;
                }
                if (EntryNibble(CellWord(index)) == static_cast<uint32_t>(player)) {
                    continue;
                }
                CallSite425D50(x, y);
            }
            CallCellSlot(x, y, player);
        }
    }
}

}
