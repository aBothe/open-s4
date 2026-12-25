/*
 * GfxLayerAccess.hpp - GfxLayerAccess: the map layer that the game attaches with IGfxEngine::SetGfxLayerAccess (export
 * 0x18C05020, which writes the three globals and sets the redraw flag).
 */
#ifndef S4R_ENGINE_GFXENGINE_GFXLAYERACCESS_HPP
#define S4R_ENGINE_GFXENGINE_GFXLAYERACCESS_HPP

#include "engine/gfxengine/GfxVariables.hpp"
#include "msvc6.h"

namespace engine::gfxengine {

struct GfxLayerAccess {
    static int32_t &MapSize() { return GAME_VAR(int32_t, (GFX_ADDR(S4R_viewState) + 0x18)); }     /* the row stride in cells */
    static uint32_t &Cells() { return GAME_VAR(uint32_t, (GFX_ADDR(S4R_viewState) + 0x1C)); }     /* the game's cell array, 4 bytes a cell */
    static uint8_t &FullRedraw() { return GAME_VAR(uint8_t, (GFX_ADDR(S4R_viewState) + 0x7B)); }  /* the full-redraw flag */
};

} // namespace engine::gfxengine

#endif
