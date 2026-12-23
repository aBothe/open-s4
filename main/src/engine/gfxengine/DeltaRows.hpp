/*
 * DeltaRows.hpp - the row range of the delta draw of GfxEngine.dll and the byte that requests the redraw.
 */
#ifndef S4R_ENGINE_GFXENGINE_DELTAROWS_HPP
#define S4R_ENGINE_GFXENGINE_DELTAROWS_HPP

#include "s4.h"

namespace engine::gfxengine {

struct DeltaRows {
    static int32_t &Min() { return GAME_VAR(int32_t, 0x18C39080); }
    static int32_t &Max() { return GAME_VAR(int32_t, 0x18C39084); }
    static uint8_t &Changed() { return GAME_VAR(uint8_t, 0x18C3906C); }
};

} /* namespace engine::gfxengine */

#endif
