/* ClaimNearestFlaggedOwnedAtCell.cpp - game::simulation (the one-cell form of ClaimNearestFlaggedInCellPair.cpp): 0x4BBC30 (cdecl,
   three arguments; ret 0; returns eax: the object or null). The thunk S4R_ClaimNearestFlaggedOwnedAtCell is declared in
   game/simulation/ClaimNearestFlaggedInCellPair.hpp, which GameStart.cpp includes. */
#include "game/map/TileRecord.hpp"
#include "game/map/Landscape.hpp"
#include "game/simulation/ClaimNearestFlaggedInCellPair.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/ecosector/CEcoSector.hpp"
#include "game/ecosector/CEcoSectorManager.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/objects/ObjectKind.hpp"

namespace game::simulation {

/* 0x4BBC30 (cdecl, three arguments: the owner player, the cell x and the cell y; ret 0; returns eax: the object or null). The
   eco sector index of the cell (the high half of the tile record's dword at +4; 0 gives null) selects the sector from the table
   at 0x7798A4. When the sector's owner byte (+0x12) equals the owner, NearestFlagged(1, x, y) gives an id; a found id is removed
   from the sector (CEcoSector::Remove) and the object of the id (table 0x738A4C) is returned when its kind is Settler, else null.
   The name is a guess. */
ObjectBase *ClaimNearestFlaggedOwnedAtCell(uint32_t owner, uint32_t x, uint32_t y)
{
    const game::map::Landscape landscape = game::map::Landscape::Get();
    const uint32_t width = static_cast<uint32_t>(landscape.Size());
    const uint16_t *const cellWords = landscape.TileIds();
    const uint32_t ecoSector = game::map::TileRecord::At(cellWords[width * y + x]).EcoSectorIndex();
    if (ecoSector == 0)
        return nullptr;

    game::ecosector::CEcoSector *const sector = game::ecosector::CEcoSectorManager::SectorSlot(ecoSector);
    if (static_cast<uint32_t>(sector->owner) != owner)
        return nullptr;

    const int32_t found = sector->NearestFlagged(1, static_cast<int32_t>(x), static_cast<int32_t>(y));
    if (found == 0)
        return nullptr;
    sector->Remove(static_cast<unsigned>(found));

    ObjectBase *const object = CObjectList::Instance()[static_cast<uint32_t>(found)];
    if (object != nullptr && object->kind == ObjectKind::Settler)
        return object;
    return nullptr;
}

}

CC_CDECL void *S4R_ClaimNearestFlaggedOwnedAtCell(uint32_t owner, uint32_t x, uint32_t y)
{
    return game::simulation::ClaimNearestFlaggedOwnedAtCell(owner, x, y);
}
