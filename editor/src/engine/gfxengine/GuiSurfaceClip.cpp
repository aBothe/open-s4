/*
 * GuiSurfaceClip.cpp - see GuiSurfaceClip.hpp.
 */
#include "engine/EditorEngineSupport.hpp"
#include "engine/gfxengine/GuiSurfaceClip.hpp"
#include "engine/gfxengine/GfxEngineGlobals.hpp"
#include "engine/gfxengine/GfxGuiSurfaceTable.hpp"

namespace engine::gfxengine {

void CC_CDECL GuiSurfaceClip::Clip(int32_t slot)
{
    RECT &screen = GfxGuiSurfaceTable::ScreenRect(slot);
    RECT &surface = GfxGuiSurfaceTable::SurfaceRect(slot);
    screen = GfxGuiSurfaceTable::Entry(slot).rect;
    surface = GfxGuiSurfaceTable::Entry(slot).rect;

    surface.right -= surface.left;
    surface.bottom -= surface.top;
    surface.left = 0;
    surface.top = 0;

    const int32_t height = RenderConfig().height;
    if (screen.bottom > height) {
        const int32_t over = screen.bottom - height;
        screen.bottom -= over;
        surface.bottom -= over;
    }
    const int32_t width = RenderConfig().width;
    if (screen.right > width) {
        const int32_t over = screen.right - width;
        screen.right -= over;
        surface.right -= over;
    }
    if (screen.top < 0) {
        const int32_t over = int32_t(0u - uint32_t(screen.top));
        screen.top += over;
        surface.top += over;
    }
    if (screen.left < 0) {
        const int32_t over = int32_t(0u - uint32_t(screen.left));
        screen.left += over;
        surface.left += over;
    }
}

} /* namespace engine::gfxengine */
