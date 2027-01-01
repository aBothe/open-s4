/**
 * @file ScriptSettlerKillNatives.cpp
 * @brief Lua script commands that kill settlers in an area (namespace game::script): 0x47FDB0 "KillSelectableSettlers"
 * @details
 *   Six integer arguments are read the usual way (holder select, argument check, truncation), in this order:
 *     1 player (-1 any), 2 type (-1 any), 3 x, 4 y, 5 kind, 6 hideFlag.
 *   Then the tests, all of which lead to the same exit that pushes nothing:
 *     - player is -1, or 1 to 8 (unsigned, minus one) with a team above 0 (0x8076DC);
 *     - type is -1, or 1 to 66 (signed, 0x43 exclusive);
 *     - x and y are both below the map size (0x6829A8, unsigned);
 *     - kind is 1 to 74 (signed, 0x4B exclusive).
 *   The walk NeighbourWalk (0x434140) starts at (x, y) with the end = the word at 0x66E5BE + 4 * kind. For each cell the object
 *   id is the word of the object store (0x681E08, index y * size + x), and the object is the entry of that id in the shared
 *   table (0x738A4C), with no zero test of the id (the original reads the table entry directly). The object is taken when:
 *     - its kind byte is 1 (settler);
 *     - the low nibble of its flags (+0x14) is 2 to 7 (the test of 1 << nibble against 0xFC);
 *     - its type is the type argument, unless it is -1;
 *     - its owner (the high nibble of +0x20) is the player argument, unless it is -1.
 *   For such an object the bit 0x100 of its flags is cleared when hideFlag is 0, then CMapObjectMgr::Current()->Kill(id, 0)
 *   (0x476070) is called with the cell's id.
 */

#include "game/RingStepTable.hpp"
#include "msvc6.h"
#include "game/CPlayerManager.hpp"
#include "game/map/Landscape.hpp"
#include "game/map/NeighbourWalk.hpp"
#include "game/objects/ObjectFlags.hpp"
#include "game/script/CGameScriptManager.hpp"
#include "game/script/ScriptIntArgument.hpp"
#include "game/script/ScriptSettlerKillNatives.hpp"
#include "game/script/SLuaHolder.hpp"
#include "game/simulation/CMapObjectMgr.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/objects/CSettler.hpp"

namespace game::script {

namespace {

/* the Lua holder of the script manager object at 0x7792A0 (its lua member, +0x0C) */
SLuaHolder *CurrentLuaHolder()
{
    return CGameScriptManager::OfGameRun()->lua;
}

/* the walk's end for a kind: the word of the table 0x66E5BE at 4 bytes per kind */
uint32_t WalkEndOfKind(uint32_t kind)
{
    return *reinterpret_cast<const uint16_t *>(::game::RingStepTable::Bytes(0x06u) + 4u * kind);
}

}

/* 0x47FDB0 (cdecl, plain ret; Lua name "KillSelectableSettlers"): see the file header. */
void CC_CDECL S4R_LuaKillSelectableSettlers(void)
{
    SLuaHolder *holder = CurrentLuaHolder();
    const int32_t player = ReadIntArgument(holder, 1);
    const int32_t type = ReadIntArgument(holder, 2);
    const int32_t x = ReadIntArgument(holder, 3);
    const int32_t y = ReadIntArgument(holder, 4);
    const int32_t kind = ReadIntArgument(holder, 5);
    const int32_t hideFlag = ReadIntArgument(holder, 6);

    if (player != -1) {
        if (static_cast<uint32_t>(player) - 1u > 7u) {
            return;
        }
        if (game::CPlayerManager::Team(player) <= 0) {
            return;
        }
    }
    if (type != -1 && (type < 1 || type >= 0x43)) {
        return;
    }

    const uint32_t size = static_cast<uint32_t>(game::map::Landscape::SizeGlobal());
    if (static_cast<uint32_t>(x) >= size || static_cast<uint32_t>(y) >= size) {
        return;
    }
    if (kind < 1 || kind >= 0x4B) {
        return;
    }

    game::map::NeighbourWalk walk = {0, x, y, static_cast<int32_t>(WalkEndOfKind(static_cast<uint32_t>(kind)))};
    int32_t cellX = 0;
    int32_t cellY = 0;
    while (walk.Step(&cellX, &cellY)) {
        const uint32_t cellIndex = static_cast<uint32_t>(cellY) * size + static_cast<uint32_t>(cellX);
        const uint16_t id = game::map::Landscape::Get().ObjectStore()[cellIndex];
        game::simulation::CSettler *obj = game::simulation::CObjectList::Instance().Get<game::simulation::CSettler>(id);
        if (obj == nullptr) {
            continue;
        }
        const uint32_t flags = static_cast<uint32_t>(obj->flags);
        const uint32_t nibble = flags & 0x0Fu;
        if (((1u << nibble) & 0xFCu) == 0) {
            continue;
        }
        if (type != -1 && static_cast<int32_t>(obj->type) != type) {
            continue;
        }
        if (player != -1 && static_cast<int32_t>(obj->Player()) != player) {
            continue;
        }

        if (hideFlag == 0) {
            obj->flags = static_cast<game::simulation::ObjectFlags>(flags & ~0x00000100u);
        }
        game::simulation::CMapObjectMgr::Current()->Kill(id, 0);
    }
}

}
