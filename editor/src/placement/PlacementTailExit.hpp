/* PlacementTailExit.hpp - what the pair loop of 0x4182F0 does after the shared tail (PlacementTail.hpp). */
#pragma once

namespace editor {
namespace placement {

enum class PlacementTailExit {
    ReturnMinusOne,     /* 0x41AD80 or 0x41AB44: the placement returns -1 */
    ContinuePairLoop    /* 0x41AA3C to 0x41881F: a pair is still pending and no tool failed; the next pair is read */
};

} // namespace placement
} // namespace editor
