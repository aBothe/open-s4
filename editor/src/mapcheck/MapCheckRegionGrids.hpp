/* MapCheckRegionGrids.hpp - the two region grids of the map check (0x420480 up to the header of the report).
 * First grid (kind 1 where CellInfo byte 2 has bit 0): the cells that the map marks; labelled with kind 0.
 * Second grid (kind = CellInfo byte 1 of each cell): labelled once per random map slot, 1 to SlotCount.
 * The grids are freed by Release() on the normal way out only; the early exits of 0x420480 keep them (as the original). */
#pragma once

#include <stdint.h>

#include "views/ViewRegionGrid.hpp"

namespace editor {
namespace mapcheck {

class MapCheckRegionGrids {
public:
    /* the grids of 0x420480: frame locals [esp+0x54] (first) and [esp+0x48] (second). null until built. */
    views::ViewRegionGrid *First = nullptr;
    views::ViewRegionGrid *Second = nullptr;

    /* 0x4204D2 to 0x420598 and 0x420560 to 0x420619 (the allocations, the kinds of the cells, the labelling). Returns false
     * when an allocation or an initialization fails; the original then returns -1 at once. */
    bool Build();

    /* 0x423CF6 and 0x423D01: frees both grids (ViewRegionGrid cell words, then the object). Second first, as the original. */
    void Release();
};

} // namespace mapcheck
} // namespace editor
