/*
 * GfxScrollState.hpp - the scroll position of a view (RebuiltGfxEngine::SetScrollOffsets and UpdateWorldPosition):
 * quotient and fraction per axis. One block for the main view, one for the camera view.
 */
#ifndef S4R_ENGINE_GFXENGINE_GFXSCROLLSTATE_HPP
#define S4R_ENGINE_GFXENGINE_GFXSCROLLSTATE_HPP

#include "engine/gfxengine/GfxVariables.hpp"
#include "msvc6.h"

namespace engine::gfxengine {

struct GfxScrollState {
    int32_t x;
    int32_t y;
    int32_t fracX;
    int32_t fracY;

    static GfxScrollState &Main()   { return GAME_VAR(GfxScrollState, (GFX_ADDR(S4R_viewState) + 0x24)); }
    static GfxScrollState &Camera() { return GAME_VAR(GfxScrollState, (GFX_ADDR(S4R_viewState) + 0x40)); }
};
static_assert(sizeof(GfxScrollState) == 0x10, "GfxScrollState");

} /* namespace engine::gfxengine */

#endif
