/**
 * @file CFerryShip_NeighbourPath.cpp
 * @brief CFerryShip::FindPathToFreeNeighbourCell (0x465C90): the helper of PickNearbyCell that tests the neighbour cells of a
 *        search cell for an object and asks the path search whether the object can reach them.
 *
 * Only this helper is in this file. The helpers it calls (AStarTiling::FindPath 0x518730, util::PointAcceptedForKind 0x46C1F0)
 * are rebuilt and called through their hook entries.
 */
#include "game/CellOffsetTable.hpp"
#include "game/RingStepTable.hpp"
#include "game/objects/CFerryShip.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/objects/ObjectKind.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/map/Landscape.hpp"
#include "game/map/MapPosition.hpp"
#include "game/astar/AStarTiling.hpp"
#include "util/PointAcceptedForKind.hpp"
#include "engine/CellKind.hpp"

namespace game::simulation {

namespace {

/* the word count of the neighbour offsets at 0x66E5E6 (the list has count + 1 pairs) */
inline const uint16_t &NeighbourOffsetCountWord() { return *reinterpret_cast<const uint16_t *>(::game::RingStepTable::Bytes(0x2Eu)); }
/* the dx and dy bytes of pair k: the table at 0x66E6EC, four bytes per pair */
inline const int8_t &NeighbourOffsetDx(uint32_t k) { return ::game::CellOffsetTable::Spiral()[4u * k]; }
inline const int8_t &NeighbourOffsetDy(uint32_t k) { return ::game::CellOffsetTable::Spiral()[4u * k + 1u]; }

}

/* 0x465C90 (stdcall, three stack arguments: the object id, the pointers to x and y; ret 0xC; the answer is al). The original
   does not read ecx, so the thiscall cast of its caller (PickNearbyCell) is not needed. The neighbour offsets are the count + 1
   pairs at 0x66E5E6 (the count is the word there): dx is the byte at 0x66E6EC + 4k, dy the byte at 0x66E6ED + 4k. Each candidate
   (*x + dx, *y + dy) must lie in the map (both coordinates unsigned below the width), have a terrain kind above Shore (8), and:
   - a settler (kind 1): no cell flag bit 0 and a zero cell word;
   - any other kind: util::PointAcceptedForKind(x, y, the object's type) and then the same cell tests.
   The path search AStarTiling::FindPath runs from the object's position to the candidate, with flags 0 for a settler and 2 for
   other kinds, and must succeed. The first candidate that passes stores its x and y through the pointers and returns 1.
   The name is a guess from its use in PickNearbyCell. The out-buffer of the path search is 0x48 bytes: the original's frame
   reserves that much above the local. */
uint8_t CC_STDCALL CFerryShip::FindPathToFreeNeighbourCell(uint32_t id, int32_t *x, int32_t *y)
{
    ObjectBase *const object = CObjectList::Instance()[id];
    if (object == nullptr) {
        return 0;
    }
    const auto landscape = game::map::Landscape::Get();
    const uint32_t width = static_cast<uint32_t>(landscape.Size());
    const uint32_t start = static_cast<uint32_t>(static_cast<int>(object->pos));
    const uint32_t offsetCount = NeighbourOffsetCountWord();
    const bool isSettler = object->kind == ObjectKind::Settler;
    uint8_t pathResult[0x48];

    for (uint32_t k = 0; k <= offsetCount; ++k) {
        const int8_t dx = NeighbourOffsetDx(k);
        const int8_t dy = NeighbourOffsetDy(k);
        const int32_t candidateX = *x + dx;
        const int32_t candidateY = *y + dy;
        if (static_cast<uint32_t>(candidateX) >= width || static_cast<uint32_t>(candidateY) >= width) {
            continue;
        }
        const uint32_t cell = static_cast<uint32_t>(candidateY) * width + static_cast<uint32_t>(candidateX);
        if (!engine::IsLandKind(landscape.KindAt(cell))) {
            continue;
        }
        if (!isSettler && !util::PointAcceptedForKind(static_cast<uint32_t>(candidateX), static_cast<uint32_t>(candidateY),
                                                       object->type)) {
            continue;
        }
        if (landscape.CellWords()[cell] != 0 || (landscape.CellFlags()[cell] & 1u) != 0) {
            continue;
        }
        const uint32_t goal = (static_cast<uint32_t>(candidateY) << 16) + static_cast<uint32_t>(candidateX);
        const unsigned flags = isSettler ? 0u : 2u;
        if (S4R_AStarTiling_FindPath(start, goal, pathResult, flags) != 0) {
            *x = candidateX;
            *y = candidateY;
            return 1;
        }
    }
    return 0;
}

} /* namespace game::simulation */

/* the hook entry (stdcall, three stack arguments; ret 0xC). The answer is in al; the rebuild also zeroes the upper bits of eax,
   which no caller reads. */
uint32_t CC_STDCALL S4R_CFerryShip_FindPathToFreeNeighbourCell(uint32_t id, int32_t *x, int32_t *y)
{
    const uint8_t found = game::simulation::CFerryShip::FindPathToFreeNeighbourCell(id, x, y);
    S4R_NO_TAIL_JUMP();
    return found;
}
