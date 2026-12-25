/*
 * GfxViewSize.hpp - the triangle size of a view as its two setters store it (width and height). One block for the main
 * view (SetTriangleSize), one for the camera view (SetCameraTriangleSize).
 */
#ifndef S4R_ENGINE_GFXENGINE_GFXVIEWSIZE_HPP
#define S4R_ENGINE_GFXENGINE_GFXVIEWSIZE_HPP

#include "engine/gfxengine/GfxVariables.hpp"
#include "msvc6.h"

namespace engine::gfxengine {

struct GfxViewSize {
    int32_t width;
    int32_t height;

    static GfxViewSize &Main()   { return GAME_VAR(GfxViewSize, (GFX_ADDR(S4R_viewState) + 0x8)); }
    static GfxViewSize &Camera() { return GAME_VAR(GfxViewSize, (GFX_ADDR(S4R_viewState) + 0x10)); }
};
static_assert(sizeof(GfxViewSize) == 0x8, "GfxViewSize");

} /* namespace engine::gfxengine */

#endif
