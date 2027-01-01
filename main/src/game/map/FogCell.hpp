/* game/FogCell.hpp - FogCell */
#pragma once

#include <stdint.h>
#include <stddef.h>
#include "game/map/FogMask.hpp"

namespace game::map {

/* One map cell of the fog grid (four bytes). Only the state byte is read by the cell test.
 *
 * The game's fog has three visibility states: fogged, unfogged and revealed. The team's ecosector is normally
 * revealed (some magic powers reveal more). A revealed cell outside the ecosector can become unfogged again when a
 * team entity moves past it. The mapping of the 3-bit levels to these states is NOT verified yet; the cell test
 * only shows that a level below 3 counts as visible. */
struct FogCell {
    /* the bit of state that makes the partial ground draw repaint the cell; the draw clears it */
    static constexpr uint8_t kRedraw = 0x40;

    uint8_t height;          /* +0..2: the terrain bytes, as in GfxEngine's TerrainCells::Cell; not used by the fog */
    uint8_t groundType;
    uint8_t shade;
    uint8_t state;           /* +3: bits 0-2 = previousLevel, bits 3-5 = currentLevel; a cell is visible when the
                                level picked by the rule is below FogLevelVisibleLimit */

    uint8_t PreviousLevel() const { return (uint8_t)(state & FogMaskPreviousLevel); }
    uint8_t CurrentLevel() const { return (uint8_t)((state & FogMaskCurrentLevel) >> 3); }
};
static_assert(sizeof(FogCell) == 4, "FogCell size");
static_assert(offsetof(FogCell, state) == 3, "FogCell::state");

} /* namespace game::map */
