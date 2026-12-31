/* HexOffsetTable.hpp - the object that 0x4252F0 fills and info::PointPairCursor reads: (x, y) int16 pairs around a cell
 * of the hexagon grid, nearest first. The cursor at +0x7D00 and +0x7D04 belongs to the reader. Names are guesses. */
#ifndef S4E_VIEWS_HEXOFFSETTABLE_HPP
#define S4E_VIEWS_HEXOFFSETTABLE_HPP

#include <stddef.h>
#include <stdint.h>

#include "msvc6.h"

namespace editor {
namespace views {

class HexOffsetTable {
public:
    /* 0x4252F0 (thiscall, no arguments; ret; returns this) */
    HexOffsetTable *Fill();

    int16_t pairs[0x1F40][2];     /* +0x0000 */
    uint32_t cursorIndex;         /* +0x7D00 */
    uint32_t cursorSecondValue;   /* +0x7D04 */
    int32_t pairCount;            /* +0x7D08: also the loop counter of the first pass */
    int32_t nearestDistance;      /* +0x7D0C */
    int32_t nearestFirst;         /* +0x7D10 */
    int32_t nearestSecond;        /* +0x7D14 */
    int32_t searchOrRing;         /* +0x7D18: the ring of the first pass, then the search index */
    int32_t stepOrNearest;        /* +0x7D1C: the step in the ring, then the index found */
};

static_assert(offsetof(HexOffsetTable, cursorIndex) == 0x7D00, "HexOffsetTable::cursorIndex");
static_assert(offsetof(HexOffsetTable, stepOrNearest) == 0x7D1C, "HexOffsetTable::stepOrNearest");

/* 0x4252F0 hook entry */
HexOffsetTable *CC_THISCALL S4R_HexOffsetTable_Fill(HexOffsetTable *self);

} // namespace views
} // namespace editor

#endif
