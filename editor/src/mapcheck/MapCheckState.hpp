/* MapCheckState.hpp - everything the map check (0x420480) keeps in its frame while it runs: the report, the two region grids,
 * the counters and the number of problems found so far (the local at E0 + 0x14, incremented after each problem block). */
#pragma once

#include <stdint.h>

#include "mapcheck/MapCheckRegionGrids.hpp"
#include "mapcheck/MapCheckReport.hpp"
#include "mapcheck/MapCheckWords.hpp"
#include "msvc6_string.h"

namespace editor {
namespace mapcheck {

class MapCheckState {
public:
    MapCheckState(msvc6::MsvcString *text, int32_t mode) : Report(text, mode) {}

    MapCheckReport Report;
    MapCheckRegionGrids Grids;
    MapCheckWords Words;

    /* the number of problem blocks so far (the original's problem count, local [esp + 0x14]); it is the result of 0x420480 */
    int32_t ProblemCount = 0;

    /* the problem blocks of the per-player summary (local [esp + 0x10], 0x422883 to 0x423DBC). Only the closing header uses it
     * (when above 0); it is not part of the result. The original never sets it on the path that skips 0x4220BB (bit 0 of
     * 0x457188 clear) and reads it uninitialised there; it starts at 0 here. */
    int32_t SectionProblemCount = 0;

    /* values that the blocks of 0x420480 hand on to later blocks (E0-relative locals of the listing) */
    /* the region count of the first grid (E0 + 0x3C, stored before the header, read at 0x420B63) */
    int32_t FirstGridRegionCount = 0;
    /* the number of players whose first value is 3 (E0 + 0x28 after 0x420CBE) */
    int32_t PlayersWithValueThree = 0;
    /* the index of the last record of the record list whose variant byte is 0x32 or 0x33 (E0 + 0x24 after 0x420DE6) */
    int32_t LastStartRecordIndex = 0;
};

} // namespace mapcheck
} // namespace editor
