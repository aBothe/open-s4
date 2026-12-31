/* MapCheckStartDistance.hpp - the per-player start checks of the map check (0x420480): for every player p = 1 .. SlotCount
 * a spiral of cells around the player's start cell, and when no record or start kind of the player is used, the distance of
 * the start to the nearest other start. From 0x4217AF to 0x421DDB of the listing. */
#pragma once

#include "mapcheck/MapCheckState.hpp"

namespace editor {
namespace mapcheck {

/* 0x4217AF to 0x421DDB (a block of 0x420480; no calling convention of its own): for each player p, the spiral of up to 70 cells
 * (1 cell when the player has a record of its kind or the start kind 3) around the start cell (column SlotSecondValue, row
 * SlotThirdValue). A cell is refused when it has a flag in CellInfo byte 2 or in the cell flags, or when its ground kind or owner
 * does not fit the start kind; the first refused cell is reported (0x1B3) and the spiral ends. If nothing is refused and the
 * player has neither a record nor the start kind 3, the nearest start of another player (squared distance, whole square root)
 * below 50 is reported (0x1B3). */
void CheckPlayerStartDistances(MapCheckState &state);

} // namespace mapcheck
} // namespace editor
