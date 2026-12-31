/* MapCheckStartChecks.hpp - the checks of 0x420480 on the start positions, from the region count of the first grid up to the
 * cell walk (0x420B63 to 0x420EA7 of the listing). */
#pragma once

#include "mapcheck/MapCheckState.hpp"

namespace editor {
namespace mapcheck {

/* 0x420B63 to 0x420EA7: the first grid must have regions (0 or more than 0x400 are problems); with exactly one player whose
 * first value is 3 there must be exactly one start record (variant 0x32 or 0x33); more than one such player is a problem.
 * Sets PlayersWithValueThree and LastStartRecordIndex for the cell walk that follows. */
void CheckFirstGridAndStartPositions(MapCheckState &state);

} // namespace mapcheck
} // namespace editor
