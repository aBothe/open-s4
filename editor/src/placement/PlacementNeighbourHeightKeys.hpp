/* PlacementNeighbourHeightKeys.hpp - the key path of 0x4182F0 (the placement of the selected tool) for the neighbour height
 * keys 0xE3 to 0xE8: they raise or lower the height of a cell by the difference to its lowest or highest neighbours, then
 * may change the ground type of the cell (switch A at 0x418942 sends them to 0x419585, 0x419841, 0x419A91, 0x419CE5,
 * 0x419F38 and 0x41A192). Run once per stroke point by the pair loop (PlacementPairLoop.hpp). */
#pragma once

#include <stdint.h>

#include "placement/PlacementFrame.hpp"

namespace editor {
namespace placement {

/* the key path for one stroke point (cell = y * width + x, pointX = ebp, pointY = edi of the listing); the key is the
 * frame's tool key. Keys outside 0xE3 to 0xE8 do nothing. */
void PlaceNeighbourHeightKey(PlacementFrame &frame, int32_t cell, int32_t pointX, int32_t pointY);

} // namespace placement
} // namespace editor
