/**
 * @file CObjectList_BuildingSectorKey.cpp
 * @brief CObjectList::BuildingSectorKeyOrZero (0x508A30)
 * @details
 *   0x508A30 (cdecl, one argument: the id; ret 0; eax result):
 *     obj = table[id]; if obj is null or obj->kind != 8: return 0
 *     point = building->point4C (+0x4C); cell = (point >> 16) * CellStride() + (point & 0xFFFF)
 *     tile = TerritoryIndex()[cell]; return the low word of the dword at 0x9040FC + 20 * tile (TileRecord::Sector)
 */
#include "game/simulation/CObjectList.hpp"
#include "game/objects/CBuilding.hpp"
#include "game/map/CellIndex.hpp"
#include "game/map/Landscape.hpp"
#include "game/map/TileRecord.hpp"

namespace game::simulation {

/* 0x508A30 (cdecl, one argument: the id; ret 0; eax result) */
uint32_t CObjectList::BuildingSectorKeyOrZero(uint32_t id)
{
    const ObjectBase *object = Instance()[id];
    if (object == nullptr || object->kind != ObjectKind::Building)
        return 0;
    const int32_t point = static_cast<const CBuilding *>(object)->point4C;
    const uint32_t x = static_cast<uint32_t>(point) & 0xFFFFu;
    const int32_t y = point >> 16;
    const uint32_t cell = static_cast<uint32_t>(y) * map::CellStride() + x;
    const uint16_t tile = map::Landscape::Get().TerritoryIndex()[cell];
    return map::TileRecord::At(tile).Sector();
}

} /* namespace game::simulation */

/* 0x508A30 (cdecl, plain ret): the hook entry */
uint32_t CC_CDECL S4R_CObjectList_BuildingSectorKeyOrZero(uint32_t id)
{
    const uint32_t result = game::simulation::CObjectList::BuildingSectorKeyOrZero(id);
    S4R_NO_TAIL_JUMP();
    return result;
}
