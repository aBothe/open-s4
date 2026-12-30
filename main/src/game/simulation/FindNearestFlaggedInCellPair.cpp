/* FindNearestFlaggedInCellPair.cpp - game::simulation (the sibling of ClaimNearestFlaggedInCellPair.cpp): 0x4BBB20 (cdecl, seven
   arguments; ret 0; returns eax: the object or null). The thunk S4R_FindNearestFlaggedInCellPair is declared in
   game/simulation/ClaimNearestFlaggedInCellPair.hpp, which GameStart.cpp includes. */
#include "game/map/TileRecord.hpp"
#include "game/map/Landscape.hpp"
#include "game/simulation/ClaimNearestFlaggedInCellPair.hpp"
#include "game/simulation/NearestObject.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/ecosector/CEcoSector.hpp"
#include "game/ecosector/CEcoSectorManager.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/objects/ObjectKind.hpp"

namespace game::simulation {

/* 0x4BBB20 (cdecl, seven arguments; ret 0; returns eax: the object or null). The name and the argument names are guesses. The
   cells (x, y) and (x2, y2) are looked up in the cell words (0x681DFC, width 0x6829A8); their tile records must have the same low
   half (Sector()), or FindNearestObject(2, 3, player, x, y) answers. Then, in order:
   - mode 0x10 or more: FindNearestObject(4, 5, player, x, y), when it finds an object, returns it;
   - mode 7 or more, or the flag byte clear: FindNearestObject(1, 0x3C, player, x, y), when it finds an object, returns it;
   - the flag is set when the eco sectors (the high halves, EcoSectorIndex) of the two records are equal and the flag byte is
     not zero; otherwise null is returned. An eco sector index of zero gives null too. The eco sector's NearestFlagged(1, x, y)
     gives an id, which is looked up in the object table (0x738A4C): the object is returned when its kind is Settler, else null.
   Unlike ClaimNearestFlaggedInCellPair, the found id is not removed from the sector. */
ObjectBase *FindNearestFlaggedInCellPair(int32_t mode, uint32_t player, uint32_t x, uint32_t y, uint32_t x2, uint32_t y2, uint8_t flag)
{
    const game::map::Landscape landscape = game::map::Landscape::Get();
    const uint32_t width = static_cast<uint32_t>(landscape.Size());
    const uint16_t *const cellWords = landscape.TileIds();
    const game::map::TileRecord &recordA = game::map::TileRecord::At(cellWords[width * y + x]);
    const game::map::TileRecord &recordB = game::map::TileRecord::At(cellWords[width * y2 + x2]);

    if (recordA.Sector() != recordB.Sector())
        return FindNearestObject(2, 3, player, static_cast<int32_t>(x), static_cast<int32_t>(y));

    const uint32_t ecoSector = recordA.EcoSectorIndex();
    const bool sameEcoSector = ecoSector == recordB.EcoSectorIndex();
    const bool claimable = sameEcoSector && flag != 0;

    if (mode >= 0x10) {
        ObjectBase *const found = FindNearestObject(4, 5, player, static_cast<int32_t>(x), static_cast<int32_t>(y));
        if (found != nullptr)
            return found;
    }
    if (mode >= 7 || flag == 0) {
        ObjectBase *const found = FindNearestObject(1, 0x3Cu, player, static_cast<int32_t>(x), static_cast<int32_t>(y));
        if (found != nullptr)
            return found;
    }

    if (!claimable || ecoSector == 0)
        return nullptr;
    const int32_t id = game::ecosector::CEcoSectorManager::SectorSlot(ecoSector)->NearestFlagged(1, static_cast<int32_t>(x),
                                                                                                 static_cast<int32_t>(y));
    if (id == 0)
        return nullptr;

    ObjectBase *const object = CObjectList::Instance()[static_cast<uint32_t>(id)];
    if (object != nullptr && object->kind == ObjectKind::Settler)
        return object;
    return nullptr;
}

}

CC_CDECL void *S4R_FindNearestFlaggedInCellPair(int32_t mode, uint32_t player, uint32_t x, uint32_t y, uint32_t x2, uint32_t y2, uint8_t flag)
{
    return game::simulation::FindNearestFlaggedInCellPair(mode, player, x, y, x2, y2, flag);
}
