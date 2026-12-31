/* PlacementTail.hpp - the shared tail of 0x4182F0 (the placement of the selected tool), from 0x41AA2C to the final ret.
 * Every key path of the pair loop ends here, and so does the pair loop when no pair is left. */
#pragma once

#include <stdint.h>

#include "placement/PlacementFrame.hpp"
#include "placement/PlacementTailExit.hpp"

namespace editor {
namespace placement {

/* 0x41AA2C to 0x41AB44 (cdecl helper of 0x4182F0; the frame carries the state). In the original order:
 *  1. a pending pair (pairX or pairY nonzero) with no failed tool goes back to the pair loop (0x41AA3C to 0x41881F);
 *  2. with the marker set, Spread (0x41E2E0, cdecl, 3 arguments) on the stroke point; a zero result fails the tool;
 *  3. with the marker or the spread's out value set and no failure: Smooth (0x41F200, cdecl) when stateDword is zero, else
 *     SettleHeights (0x41DF50, cdecl) with three out arguments (the zero result of Smooth fails the tool);
 *  4. with the marker or the pending clear set: zero the W * W bytes at the buffer 0x48DB2C;
 *  5. the undo buffer is released (ObjectEntryLog::ReleaseBuffer) when releaseFlag is set or the tool failed. Returns -1.
 * The original at 0x41AB17 releases only when releaseFlag or the failure is set; otherwise it returns -1 at 0x41AD80. */
PlacementTailExit FinishPlacement(PlacementFrame &frame);

} // namespace placement
} // namespace editor
