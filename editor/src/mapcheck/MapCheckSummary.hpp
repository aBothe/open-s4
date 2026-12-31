/* MapCheckSummary.hpp - the per-player summary of the map check (0x420480) and its closing lines: from 0x422883 to 0x423DBC of
 * the listing. It reads the object counts and cell counts that MapCheckRecordCounts.cpp wrote. */
#pragma once

#include "mapcheck/MapCheckState.hpp"

namespace editor {
namespace mapcheck {

/* 0x422883 to 0x423DBC: for each player p = 1 .. SlotCount, unless the building list has no record of kind p or the slot's first
 * value is 3 (and not 0xFF), the player's name is loaded and its object and cell counts are checked; each problem line adds 1 to
 * state.SectionProblemCount. Then the two grids are released (0x423CF6, 0x423D01) and the closing lines are written: the header
 * of the problems (when SectionProblemCount is above 0), and the line "no problems" (0x1C2) or "problems found" (0x1BE) by
 * state.ProblemCount. The result of 0x420480 is state.ProblemCount. */
void ReportPlayerSummaries(MapCheckState &state);

} // namespace mapcheck
} // namespace editor
