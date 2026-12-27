/* game/SlotGrid.hpp - part of the address map of S4_Main.exe, see s4.h
 *
 * Owner class is a GUESS: no RTTI or vtable was found for it. Its only caller in the listing is 0x57DE90
 * (thiscall, one stack argument, ret 4), which appends columns until n of them exist. The layout below is the
 * one 0x57DEC0 reads and writes; the fields at +0x00, +0x0C and anything else are not touched by it.
 */
#ifndef S4R_SLOTGRID_HPP
#define S4R_SLOTGRID_HPP

#include "msvc6.h"

namespace game {

class SlotGrid {
public:
    /* 0x57DEC0 (thiscall on the grid, no stack arguments, ret 0; al = 1). Appends one column: for every row a
     * 0x1C-byte block from game_new, built by the constructor 0x57D4B0, is stored in cells[filledColumns + 8 * row];
     * then filledColumns is incremented. Returns true. */
    bool AppendColumn();

    /* 0x57DE90 (thiscall on the grid, one stack argument: the wanted column count; ret 4; al = 1): appends columns with
     * AppendColumn until filledColumns reaches the count. Nothing happens when enough columns already exist. */
    bool EnsureColumnCount(uint32_t columnCount);

    uint8_t  unknownHead[0x08];  /* +0x00 .. +0x07: not read by AppendColumn */
    int32_t  rowCount;           /* +0x08: rows filled per column (the loop bound, signed) */
    uint8_t  unknown0C[0x04];    /* +0x0C: not read by AppendColumn */
    uint32_t filledColumns;      /* +0x10: columns already filled; the next column index */
    void    *cells[1];           /* +0x14: start of the slot array of pointers; more slots follow (see AppendColumn) */
};

static_assert(offsetof(SlotGrid, rowCount) == 0x08, "SlotGrid::rowCount");
static_assert(offsetof(SlotGrid, filledColumns) == 0x10, "SlotGrid::filledColumns");
static_assert(offsetof(SlotGrid, cells) == 0x14, "SlotGrid::cells");

} /* namespace game */

/* hook thunk: 0x57DEC0 (thiscall, no stack arguments, ret 0) */
bool CC_THISCALL S4R_SlotGrid_AppendColumn(game::SlotGrid *self);

/* hook thunk: 0x57DE90 (thiscall, one stack argument, ret 4) */
bool CC_THISCALL S4R_SlotGrid_EnsureColumnCount(game::SlotGrid *self, uint32_t columnCount);

#endif
