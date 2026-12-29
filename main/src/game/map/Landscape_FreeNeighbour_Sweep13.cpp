/* game/map/Landscape_FreeNeighbour_Sweep13.cpp - 0x416280 (sweep 13), a static query of the landscape (Landscape::FreeCellWithFreeNeighbour).
 *
 * 0x416280 (stdcall, two arguments x, y; ret 8; bool in al). The cell's record is 4 bytes: the kind nibble at +1 (0xF0 mask) and the
 * flags byte at +2 (bit 0x20). A free cell has kind 0 or 0x30 and no bit 0x20. The offsets of 0x66E708 are twelve (dx, dy) pairs of
 * signed bytes; the neighbour index is x + dx + (y + dy) * width, and only an index below the count at 0x6829AC is looked at.
 */
#include "game/CellOffsetTable.hpp"
#include "game/map/LandscapeState.hpp"
#include "game/map/Landscape.hpp"

#include "msvc6.h"

namespace game::map {
namespace {

/* the record of a cell is free: kind nibble 0 or 0x30, flag 0x20 clear */
/* 0x6829AC: the cell count, the limit of the cell indices (the name is a guess from the uses) */
uint32_t CellCountGlobal() { return reinterpret_cast<uint32_t &>(::game::map::LandscapeState::Instance().cellCount); }

bool CellRecordIsFree(const uint8_t *cellBytes, uint32_t cell)
{
    const uint8_t kindNibble = static_cast<uint8_t>(cellBytes[cell * 4 + 1] & 0xF0);
    if (kindNibble != 0x30 && kindNibble != 0) {
        return false;
    }
    return (cellBytes[cell * 4 + 2] & 0x20) == 0;
}

}  // namespace

/* 0x416280 (stdcall, two arguments x, y; ret 8; bool in al) */
bool Landscape::FreeCellWithFreeNeighbour(int32_t x, int32_t y)
{
    const uint32_t width = static_cast<uint32_t>(SizeGlobal());
    const uint32_t centreCell = static_cast<uint32_t>(y) * width + static_cast<uint32_t>(x);
    const uint8_t *cellBytes = Get().Bytes();
    if (!CellRecordIsFree(cellBytes, centreCell)) {
        return false;
    }

    const int8_t *offsets = ::game::CellOffsetTable::Spiral() + 0x1C;
    const uint32_t count = CellCountGlobal();
    for (uint32_t offsetIndex = 0; offsetIndex < 12; ++offsetIndex) {
        const int32_t dx = offsets[offsetIndex * 4];
        const int32_t dy = offsets[offsetIndex * 4 + 1];
        const uint32_t neighbourCell = static_cast<uint32_t>(x + dx) + static_cast<uint32_t>(y + dy) * width;
        if (neighbourCell < count && CellRecordIsFree(cellBytes, neighbourCell)) {
            return true;
        }
    }
    return false;
}

}  // namespace game::map

bool CC_STDCALL S4R_Landscape_FreeCellWithFreeNeighbour(int32_t x, int32_t y)
{
    const bool result = game::map::Landscape::FreeCellWithFreeNeighbour(x, y);
    S4R_NO_TAIL_JUMP();
    return result;
}
