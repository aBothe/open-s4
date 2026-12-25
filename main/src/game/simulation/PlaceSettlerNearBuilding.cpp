/* game/simulation/PlaceSettlerNearBuilding.cpp - 0x426C20 (stdcall, two arguments: the building id and k; ret 8).
 *
 * Listing in short (order of the original):
 *   kind = k + 0x1D; cls = byte of the type table (0x72E0B4) at kind
 *   building = object table[id]; role = building->role (+0x58)
 *   when role.TryReservePlace(cls, testOnly 1) is false: return
 *   point = building->point4C: x = low word (unsigned), y = high word (signed)
 *   width = Landscape::Size() (0x6829A8); count = word 0x66E5FA (inclusive upper index)
 *   for i in 0..count: nx = x + dx[i], ny = y + dy[i] (signed bytes at 0x66E6EC + 4i and + 1); when nx and ny are both below
 *     the width (unsigned): cell = ny * width + nx; the first cell with flag bit 0 clear (0x681CF0) and word 0 (0x681E08)
 *     is the place; the loop stops there.
 *   no place: return
 *   settlerId = CSettlers::AddSettler(nx, ny, owner player (+0x20 high nibble), kind, 0); 0: return
 *   settler = object table[settlerId]
 *   role.TryReservePlace(class nibble of settler flags, testOnly 0); the result is not used
 *   settler flags &= ~0x2000
 *   CMapObjectMgr::UnregisterFromLogicUpdate(settler logic update slot (+0x30), settlerId)
 *   CWalking::UnregisterIfListed(settler) (0x526040, cdecl)
 *   cell = settler->CellIndex(); cell word of the cell = 0
 *   settler flags |= 0x8000 (Held)
 *   building virtual slot 29 (settlerId)
 *   building->role virtual slot 19 (building, settlerId)
 * The function returns nothing: the callers (0x426B84 and 0x424A29) do not read eax after the call.
 */
#include "msvc6.h"
#include "game/simulation/PlaceSettlerNearBuilding.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/simulation/CSettlers.hpp"
#include "game/simulation/CMapObjectMgr.hpp"
#include "game/objects/CBuilding.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/objects/ObjectFlags.hpp"
#include "game/objects/TypeByteTable.hpp"
#include "game/roles/IBuildingRole.hpp"
#include "game/roles/buildings/CMilitaryBuildingRole.hpp"
#include "game/map/Landscape.hpp"
#include "game/movement/CWalking.hpp"
#include "game/movement/WalkTables.hpp"

using game::simulation::CBuilding;
using game::simulation::CObjectList;
using game::simulation::CSettlers;
using game::simulation::ObjectBase;
using game::simulation::ObjectFlags;

namespace {

/* the settler kind of the index k is k + 0x1D */
constexpr uint32_t kSettlerKindBase = 0x1Du;

/* the word 0x66E5FA: the count of the neighbour offsets; the offsets are visited for i = 0 .. count (inclusive).
   It is the count word of the search ring 15 (RingOffsetCount(15) of game/ai/AIMapCells.hpp). */
constexpr uintptr_t kNeighbourCountAddress = 0x0066E5FAu;

uint32_t NeighbourCountInclusive()
{
    return GAME_VAR(uint16_t, kNeighbourCountAddress);
}

} /* namespace */

void CC_STDCALL S4R_PlaceSettlerNearBuilding(uint32_t buildingId, uint32_t k)
{
    CBuilding *building = static_cast<CBuilding *>(CObjectList::Instance()[buildingId]);
    const uint32_t kind = k + kSettlerKindBase;
    const int32_t cls = static_cast<int32_t>(game::simulation::TypeByteTable::Entries()[kind]);

    /* the building's role: the military role's place test (testOnly 1) */
    if (!reinterpret_cast<game::roles::buildings::CMilitaryBuildingRole *>(building->role)->TryReservePlace(cls, 1)) {
        return;
    }

    /* the second point of the building: x in the low word (unsigned), y in the high word (signed) */
    const uint32_t point = static_cast<uint32_t>(building->point4C);
    const int32_t x = static_cast<int32_t>(point & 0xFFFFu);
    const int32_t y = static_cast<int16_t>(point >> 16);

    game::map::Landscape landscape = game::map::Landscape::Get();
    const uint32_t width = static_cast<uint32_t>(landscape.Size());
    const uint8_t *flags = landscape.CellFlags();
    const uint16_t *words = landscape.CellWords();
    const int8_t *offsets = game::movement::WalkTables::Spiral();
    const uint32_t count = NeighbourCountInclusive();

    bool found = false;
    int32_t nx = 0;
    int32_t ny = 0;
    for (uint32_t i = 0; i <= count; ++i) {
        const int32_t cx = x + offsets[4 * i];
        const int32_t cy = y + offsets[4 * i + 1];
        if (static_cast<uint32_t>(cx) >= width || static_cast<uint32_t>(cy) >= width) {
            continue;
        }
        const uint32_t cell = static_cast<uint32_t>(cy) * width + static_cast<uint32_t>(cx);
        if ((flags[cell] & 1u) != 0 || words[cell] != 0) {
            continue;
        }
        nx = cx;
        ny = cy;
        found = true;
        break;
    }
    if (!found) {
        return;
    }

    /* the settler: the owner's player, the kind, count 0 */
    const uint32_t settlerId = CSettlers::Instance().AddSettler(static_cast<uint32_t>(nx), static_cast<uint32_t>(ny),
                                                                 building->Player(), kind, 0);
    if (settlerId == 0) {
        return;
    }

    ObjectBase *settler = CObjectList::Instance()[settlerId];
    /* the settler's class nibble: the role's place with testOnly 0 (the result is not read by the original) */
    reinterpret_cast<game::roles::buildings::CMilitaryBuildingRole *>(building->role)
        ->TryReservePlace(static_cast<int32_t>(game::simulation::ClassOf(settler->flags)), 0);

    settler->RemoveFlag(ObjectFlags::SettlerGoal);                   /* 0x2000 of the flags (ch &= 0xDF) */
    game::simulation::CMapObjectMgr::Current()->UnregisterFromLogicUpdate(
        settler->LogicUpdateSlot(), static_cast<int>(settlerId));
    S4R_CWalking_UnregisterIfListed(reinterpret_cast<game::movement::CWalking *>(settler));   /* 0x526040 */

    const uint32_t cell = settler->CellIndex();
    game::map::Landscape::Get().CellWords()[cell] = 0;               /* the object word of the cell */
    settler->AddFlag(ObjectFlags::Held);                              /* 0x8000 */

    /* the building's virtual slot 29 (one argument: the id) */
    reinterpret_cast<void (CC_THISCALL *)(void *, int32_t)>(VFUNC(building, 29))(building, static_cast<int32_t>(settlerId));
    /* the role's virtual slot 19 (the building and the id): CallForwardSlot18 of IBuildingRole */
    building->role->CallForwardSlot18(building, settlerId);
}
