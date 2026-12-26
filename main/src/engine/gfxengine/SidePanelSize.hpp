#ifndef S4R_SIDEPANELSIZE_HPP
#define S4R_SIDEPANELSIZE_HPP

#include <stdint.h>

namespace engine::gfxengine {

/* The size of the in-game GUI's side panel in pixels, as far as the map view needs it (rebuild only).
 *   width   from RebuiltGuiEngine::Init, through RebuiltGfxEngine::SetWidthOfLeftGuiBorder
 *   height  from CGuiEventHandler::Redraw: the bottom of the camera dialog, the lowest part of the panel
 *   read by RebuiltGfxEngine::ApplyLeftGuiBorder, which places the map beside or under the panel */
struct SidePanelSize {
    int32_t width = 0;
    int32_t height = 0; /* 0 until the GUI has reported it */

    static SidePanelSize &Instance()
    {
        static SidePanelSize size;
        return size;
    }

    /* a screen taller than the panel has a corner below it */
    bool LeavesCornerBelow(int32_t screenHeight) const { return height > 0 && screenHeight > height; }
};

} /* namespace engine::gfxengine */

#endif
