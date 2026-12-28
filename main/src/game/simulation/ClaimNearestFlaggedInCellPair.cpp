/**
 * @file ClaimNearestFlaggedInCellPair.cpp
 * @brief game::simulation::ClaimNearestFlaggedInCellPair (0x4BBCB0): cdecl, seven arguments, ret 0.
 * @details The original's argument order: mode, player, x, y, x2, y2, out.
 *   The return value is eax at every exit: the FindNearestObject result (mode 4 hit), the object, or null.
 */
#include "game/map/TileRecord.hpp"
#include "game/simulation/ClaimNearestFlaggedInCellPair.hpp"
#include "game/simulation/NearestObject.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/ecosector/CEcoSector.hpp"
#include "game/ecosector/CEcoSectorManager.hpp"
#include "game/objects/ObjectKind.hpp"
#include "game/map/Landscape.hpp"

namespace game::simulation {

/* 0x4BBCB0 (cdecl, seven arguments; ret 0) */
ObjectBase *ClaimNearestFlaggedInCellPair(int32_t mode, uint32_t player, uint32_t x, uint32_t y, uint32_t x2, uint32_t y2, uint32_t *out)
{
    if (mode == 4) {
        ObjectBase *const nearest = FindNearestObject(1, 0x3Cu, player, static_cast<int32_t>(x), static_cast<int32_t>(y));
        if (nearest != nullptr) {
            *out = 8u;
            return nearest;
        }
    }

    /* the cell words (one uint16 per cell, the row width in cells) of both cells */
    const uint32_t width = static_cast<uint32_t>(game::map::Landscape::Get().Size());
    const uint16_t *const cellWords = game::map::Landscape::Get().TileIds();
    const uint16_t tileIdFirst = cellWords[width * y + x];
    const uint16_t tileIdSecond = cellWords[width * y2 + x2];

    /* the eco sector index of each tile record */
    const uint32_t id1 = game::map::TileRecord::At(tileIdFirst).EcoSectorIndex();
    const uint32_t id2 = game::map::TileRecord::At(tileIdSecond).EcoSectorIndex();
    if (id1 == 0 || id2 != id1)
        return nullptr;

    game::ecosector::CEcoSector *const sector = game::ecosector::CEcoSectorManager::SectorSlot(id1);
    const int32_t found = sector->NearestFlagged(1, static_cast<int32_t>(x), static_cast<int32_t>(y));
    if (found == 0)
        return nullptr;

    ObjectBase *const obj = CObjectList::Instance()[static_cast<uint32_t>(found)];
    sector->Remove(static_cast<unsigned>(found));
    *out = 1u;
    if (obj != nullptr && obj->kind == ObjectKind::Settler)
        return obj;
    return nullptr;
}

}

CC_CDECL void *S4R_ClaimNearestFlaggedInCellPair(int32_t mode, uint32_t player, uint32_t x, uint32_t y, uint32_t x2, uint32_t y2, uint32_t *out)
{
    return game::simulation::ClaimNearestFlaggedInCellPair(mode, player, x, y, x2, y2, out);
}
