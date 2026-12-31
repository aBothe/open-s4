/* PlacementPairLoop.hpp - the pair loop of 0x4182F0 (the placement of the selected tool) that the key groups share:
 * for each (dx, dy) pair of the stroke it runs the random walk (0x418854 to 0x4188C4), the point and its bounds
 * (0x4188CC to 0x418917), the key path of the group for the cell, and then the shared tail (PlacementTail.hpp). The
 * listing of the loop is at 0x41881F to 0x418917; the same code as PlaceMapTool.cpp, which keeps its own copy. */
#pragma once

#include <stdint.h>

#include "placement/PlacementFrame.hpp"

namespace editor {
namespace placement {

/* the key path of one stroke point: cell is y * width + x, pointX and pointY the point. It changes the frame (the release
 * flag, the clear marker) and the map; the tail runs after it. */
using PointKeyPath = void (*)(PlacementFrame &frame, int32_t cell, int32_t pointX, int32_t pointY);

/* runs the pair loop and the tail for the frame that BeginPlacement returned; every key path of a group goes through it */
void RunPairLoop(PlacementFrame &frame, PointKeyPath keyPath);

} // namespace placement
} // namespace editor
