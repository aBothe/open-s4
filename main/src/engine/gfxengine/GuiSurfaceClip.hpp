/*
 * GuiSurfaceClip.hpp - 0x18C08920: the clipped rects of a GUI surface slot (the tables of GfxGuiSurfaceTable).
 */
#ifndef S4R_ENGINE_GFXENGINE_GUISURFACECLIP_HPP
#define S4R_ENGINE_GFXENGINE_GUISURFACECLIP_HPP

#include "msvc6.h"

namespace engine::gfxengine {

class GuiSurfaceClip {
public:
    /* 0x18C08920, cdecl: derives the screen rect and the surface rect of the slot from its entry; the screen rect is cut
     * to the configuration's width and height and to 0, and the surface rect by the same amounts */
    static void CC_CDECL Clip(int32_t slot);
};

} /* namespace engine::gfxengine */

#endif
