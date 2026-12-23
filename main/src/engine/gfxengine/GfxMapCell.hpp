/*
 * GfxMapCell.hpp - one 4-byte cell of the map arrays GfxEngine.dll draws from.
 */
#ifndef S4R_ENGINE_GFXENGINE_GFXMAPCELL_HPP
#define S4R_ENGINE_GFXENGINE_GFXMAPCELL_HPP

#include "s4.h"

namespace engine::gfxengine {

struct GfxMapCell {
    uint8_t height; /* +0: scaled into the screen offset by 0x18C06760 */
    uint8_t byte1;  /* +1: meaning unknown here; dark land is only set on a cell with a value above 7 */
    uint8_t flags2; /* +2: bit 0x40 (kDarkLand) */
    uint8_t flags3; /* +3: bit 0x40 (kRedraw), the delta draw redraws the cell */

    static constexpr uint8_t kDarkLand = 0x40; /* flags2 */
    static constexpr uint8_t kRedraw = 0x40;   /* flags3 */
};
static_assert(sizeof(GfxMapCell) == 4, "GfxMapCell size");

} /* namespace engine::gfxengine */

#endif
