/* PlacementSetup.hpp - the setup of 0x4182F0 (the placement of the selected tool): from the prologue to the call of
 * MarkBufferedAtNextIndex at 0x418474, the code before the key dispatch. */
#pragma once

#include <stdint.h>

#include "placement/PlacementFrame.hpp"

namespace editor {
namespace placement {

/* 0x4182F0 to 0x418474 (the setup of a stroke; cdecl in the original, nine stack arguments; the caller pops them).
 * In the original order: ToolFailed = 0; BrushSpiralPattern::Fill(radius, drawTrace) with radius 1 for the keys 0xD3 to
 * 0xD6; the span of the footprint draws; the footprint (0x48DB44) for a stroke with stateDword set whose key is not 1, else
 * the step path buffer (0x48DB78); then the left button cell (LastCellGround, UndoLog Reset) or, on a move with drawTrace
 * set, TraceStepPath from the last point; then the last point is set and UndoLog MarkBufferedAtNextIndex is called.
 * The returned frame has the pair pointer at the first pair, as the pair loop starts there (esi at 0x418479). */
PlacementFrame BeginPlacement(int32_t mapX, int32_t mapY, int32_t toolKey, int32_t stateByteB, int32_t stateDword,
                              int32_t stateByteA, int32_t controlFlag, int32_t leftButtonFlag, int32_t shiftFlag);

} // namespace placement
} // namespace editor
