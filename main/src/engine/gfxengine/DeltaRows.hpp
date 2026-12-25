/*
 * DeltaRows.hpp - the row range of the delta draw of GfxEngine.dll and the byte that requests the redraw.
 */
#ifndef S4R_ENGINE_GFXENGINE_DELTAROWS_HPP
#define S4R_ENGINE_GFXENGINE_DELTAROWS_HPP

#include "engine/gfxengine/GfxVariables.hpp"
#include "s4.h"

namespace engine::gfxengine {

struct DeltaRows {
    static int32_t &Min() { return GAME_VAR(int32_t, (GFX_ADDR(S4R_viewState) + 0x90)); }
    static int32_t &Max() { return GAME_VAR(int32_t, (GFX_ADDR(S4R_viewState) + 0x94)); }
    static uint8_t &Changed() { return GAME_VAR(uint8_t, (GFX_ADDR(S4R_viewState) + 0x7C)); }
};

} /* namespace engine::gfxengine */

#endif
