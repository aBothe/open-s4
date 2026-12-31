/* MapCheckSlotCells.hpp - the checks of 0x420480 on the start cell of the last start record, on the cells of the slots and on
 * the records of the slots (0x420EA7 to 0x42129E of the listing). */
#pragma once

#include "mapcheck/MapCheckState.hpp"

namespace editor {
namespace mapcheck {

/* 0x420EA7 to 0x420FE4: walks the 1250 cells of the spiral around the start record (the last one with variant 0x32 or 0x33);
 * when a cell is inside the map and has no bit 0x40 in byte 2 of its ground cell, the start is open. With exactly one
 * player whose first value is 3 an open start is a problem (0x334). */
void CheckStartCellWalk(MapCheckState &state);

/* 0x420FE8 to 0x42129A: the second byte of cell (1, 0) against the mode (0x1A9); the first byte of the cells of column 1 (the
 * first nonzero one is reported, 0x1DD); the records of kind 1 and the tool values of each slot (the first slot that differs
 * from slot 1 is reported, 0x1AB). */
void CheckSlotCellsAndRecords(MapCheckState &state);

} // namespace mapcheck
} // namespace editor
