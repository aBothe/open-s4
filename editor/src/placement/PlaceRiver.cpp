/* PlaceRiver.cpp - 0x4182F0 for the river keys 0xD3 to 0xD6 (see PlaceRiver.hpp). The setup and the tail are the shared
 * ones; the setup sets the trace flag and radius 1 for these keys (PlacementSetup.cpp). */

#include "placement/PlaceRiver.hpp"

#include <stdint.h>

#include "placement/PlacementFrame.hpp"
#include "placement/PlacementPairLoop.hpp"
#include "placement/PlacementRiverKeys.hpp"
#include "placement/PlacementSetup.hpp"

namespace editor {
namespace placement {

namespace {

/* the keys that PlaceRiver handles: the river ground types 0x60 to 0x63 */
bool IsRiverKey(int32_t toolKey) {
    return toolKey >= 0xD3 && toolKey <= 0xD6;
}

} // namespace

/* 0x4182F0 for the river keys (see PlaceRiver.hpp) */
int32_t CC_CDECL PlaceRiver(int32_t mapX, int32_t mapY, int32_t toolKey, int32_t stateByteB, int32_t stateDword,
                            int32_t stateByteA, int32_t controlFlag, int32_t leftButtonFlag, int32_t shiftFlag) {
    if (!IsRiverKey(toolKey)) {
        return 0;
    }
    PlacementFrame frame = BeginPlacement(mapX, mapY, toolKey, stateByteB, stateDword, stateByteA, controlFlag,
                                          leftButtonFlag, shiftFlag);
    RunPairLoop(frame, PlaceRiverKey);
    return -1;
}

} // namespace placement
} // namespace editor
