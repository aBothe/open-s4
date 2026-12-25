/*
 * GfxCameraRect.hpp - the camera window on the screen (0x18C39040..0x18C3904F). While the camera view state is swapped in
 * (GfxViewState::Swap), this block holds the main view's x, y, width and height.
 */
#ifndef S4R_ENGINE_GFXENGINE_GFXCAMERARECT_HPP
#define S4R_ENGINE_GFXENGINE_GFXCAMERARECT_HPP

#include <stddef.h>
#include "engine/gfxengine/GfxVariables.hpp"
#include "msvc6.h"

namespace engine::gfxengine {

struct GfxCameraRect {
    int32_t x;
    int32_t y;
    int32_t width;
    int32_t height;

    static GfxCameraRect &Instance() { return GAME_VAR(GfxCameraRect, (GFX_ADDR(S4R_viewState) + 0x50)); }
};
static_assert(sizeof(GfxCameraRect) == 0x10, "GfxCameraRect");
static_assert(offsetof(GfxCameraRect, width) == 0x8, "GfxCameraRect::width");

} /* namespace engine::gfxengine */

#endif
