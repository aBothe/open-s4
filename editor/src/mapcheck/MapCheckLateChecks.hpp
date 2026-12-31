/* MapCheckLateChecks.hpp - the later checks of 0x420480 (0x421DDC to 0x422882 of the listing): the building records of each
 * player against the second region grid, the flagged empty strings, the cell and tool value checks, and the checks of the
 * ModeMapTypeB settings (the start value 2 and the victory categories). The per-player summary that follows at 0x422883 is
 * not here.
 *
 * Two problem counters are in use here. The first is MapCheckState::ProblemCount (E0 + 0x14, the one the function returns).
 * The second is E0 + 0x10 of the listing, which the blocks from 0x4220BB on count and the tail at 0x423D06 reads. MapCheckState
 * has no member for it, so the caller owns it and passes it in. The original never zeroes it: its first write is a set to 1
 * at 0x4220BB, and the flagged string block at 0x422011 can skip that write. The caller should start it at 0 (see the header
 * comment of CheckLateSections). */
#pragma once

#include <stdint.h>

#include "mapcheck/MapCheckState.hpp"

namespace editor {
namespace mapcheck {

/* 0x421DDC to 0x422003 (the loop over the players 1 .. SlotCount): a player whose CellSecondByte(player, 0) is 1 is skipped.
 * Each building record of the list (0x48DB00) whose kind is the player, is labelled by the second grid at its cell
 * (y * MapWidth + x); the first such record sets the label, and every later record whose label differs is a problem (0x1B4,
 * formatted with the player). Adds to state.ProblemCount (E0 + 0x14). The second grid must exist (state.Grids.Second). */
void CheckBuildingRegionLabels(MapCheckState &state);

/* 0x422004 to 0x422882: every check after the player loop, and the checks in the order of the listing.
 *   - 0x422004 to 0x422170 (only when the flag bit ModeMapTypeB of 0x457188 is set): the strings at 0x4879E8 and 0x4899F4
 *     that are empty (0x1B1, 0x1B2); the first of them sets secondProblemCount to 1, as the listing does.
 *   - 0x422171 to 0x42262F (always): the tool value checks against the cell info byte 0 for the values 1 to 10 (0x1CB) and
 *     0x7C to 0x88 (0x1CC); no cell info byte 3 above zero (0x1CD); no ground byte 1 in 0x60 to 0x63 (0x1DC).
 *   - 0x422636 to 0x42271E (only with the flag): no player whose CellSecondByte(player, 0) is 2 (0x1CE).
 *   - 0x42271F to 0x422882 (only with the flag): none of the victory categories 1 to 5 holds (0x1CF).
 * The problems of this part count in secondProblemCount (E0 + 0x10), not in state.ProblemCount. The caller starts that
 * counter at 0: the original does not, and the value it reads when the flagged strings are not empty is not defined there
 * (a doubt, see the report of the port). */
void CheckLateSections(MapCheckState &state, int32_t &secondProblemCount);

} // namespace mapcheck
} // namespace editor
