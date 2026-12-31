/* MapCheckRecordCounts.hpp - the first part of the map check (0x420480): per player, the header and the two record counts.
 * It runs for every player p = 1 .. SlotCount (0x4206CF to 0x420B5D of the listing). */
#pragma once

#include "mapcheck/MapCheckState.hpp"

namespace editor {
namespace mapcheck {

/* 0x4206CF to 0x420B5D: for each player, the header ("Player N:"), the list 6 counts (per record of 0x44F0C0 with category
 * 1000, written to the object counts) and the list 8 counts (category 400, written to the cell counts). Nothing is a problem
 * here: the counts are only listed (gated by the mode) and stored for the checks that follow. */
void CountToolRecordsForPlayers(MapCheckState &state);

} // namespace mapcheck
} // namespace editor
