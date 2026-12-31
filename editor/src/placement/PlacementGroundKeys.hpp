/* PlacementGroundKeys.hpp - the key path of 0x4182F0 (the placement of the selected tool) for the ground keys of the first
 * group: 0xC9 to 0xD2, 0xD8 and 0xDA to 0xE1 (switch A at 0x418942 sends them to 0x419265, the nested switch M at 0x419299
 * gives the ground value of the key). Run once per stroke point by the pair loop (PlacementPairLoop.hpp). */
#pragma once

#include <stdint.h>

#include "placement/PlacementFrame.hpp"

namespace editor {
namespace placement {

/* the key path for one stroke point (cell = y * width + x, pointX = ebp, pointY = edi of the listing) */
void PlaceGroundKey(PlacementFrame &frame, int32_t cell, int32_t pointX, int32_t pointY);

} // namespace placement
} // namespace editor
