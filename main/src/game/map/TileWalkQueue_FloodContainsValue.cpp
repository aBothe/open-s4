/* game/map/TileWalkQueue_FloodContainsValue.cpp - TileWalkQueue::FloodContainsValue, the original at 0x520400 (cdecl, two stack
 * arguments: the tile record index, the value; plain ret). The original's frame is 0x100 bytes: the id set lives in it, and the
 * flood fill appends to it, so the storage is the whole frame, not only the TileIdSet head. Its answer is al (the bool of
 * TileIdSet::Contains); the upper bits of eax are not reproduced, and no caller of 0x520400 is found in the exe.
 */
#include "msvc6.h"
#include "game/CGameSettings.hpp"
#include "game/map/TileWalkQueue.hpp"
#include "game/map/TileIdSet.hpp"
#include "game/map/TileRecord.hpp"

namespace game::map {

bool TileWalkQueue::FloodContainsValue(uint32_t recordIndex, uint32_t value)
{
    alignas(4) uint8_t idSetFrame[0x100];
    TileIdSet *set = reinterpret_cast<TileIdSet *>(idSetFrame);
    set->Reset(0);

    const TileRecord &record = TileRecord::At(recordIndex);
    const uint32_t tableId = (record.Flags() >> 27) & 1u;
    TileWalkQueue::FloodFill(set, tableId, record.RawPosition());
    return set->Contains(value);
}

} // namespace game::map

/* hook entry: 0x520400 (see TileWalkQueue::FloodContainsValue) */
bool CC_CDECL S4R_TileWalkQueue_FloodContainsValue(uint32_t recordIndex, uint32_t value)
{
    const bool result = game::map::TileWalkQueue::FloodContainsValue(recordIndex, value);
    S4R_NO_TAIL_JUMP();
    return result;
}
