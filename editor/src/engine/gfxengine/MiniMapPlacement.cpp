/*
 * MiniMapPlacement.cpp - 0x18C04F50 (rebuilt): the mini map's screen rectangle from its origin, 240 x 160 pixels.
 */
#include "engine/EditorEngineSupport.hpp"
#include "engine/gfxengine/MiniMapPlacement.hpp"

namespace engine::gfxengine {

int32_t MiniMapPlacement::UpdateScreenRect()
{
    const Origin origin = Position();
    RECT &rect = ScreenRect();
    rect.left = origin.x;
    rect.top = origin.y;
    rect.right = origin.x + kWidth;
    rect.bottom = origin.y + kHeight;
    return rect.right; /* the original leaves the right edge in eax */
}

int32_t CC_CDECL S4R_MiniMapPlacement_UpdateScreenRect()
{
    return MiniMapPlacement::UpdateScreenRect();
}

} // namespace engine::gfxengine
