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

    uint8_t pad[3];
    uint8_t state;           /* +3: bits 0-2 = primaryLevel, bits 3-5 = secondaryLevel; a cell is visible when the
                                level picked by the rule is below FogLevelVisibleLimit */

    uint8_t Primary() const { return (uint8_t)(state & FogMaskPrimary); }
    uint8_t Secondary() const { return (uint8_t)((state & FogMaskSecondary) >> 3); }
};
static_assert(sizeof(FogCell) == 4, "FogCell size");
static_assert(offsetof(FogCell, state) == 3, "FogCell::state");

} /* namespace game::map */
