/*
 * GuiSurfaceSlots.hpp - the 14 GUI surface slots of the device (GfxSurface pointers at +0x110).
 */
#ifndef S4R_ENGINE_GFXENGINE_GUISURFACESLOTS_HPP
#define S4R_ENGINE_GFXENGINE_GUISURFACESLOTS_HPP

#include "msvc6.h"
#include "engine/gfxengine/GfxSurface.hpp"

namespace engine::gfxengine {

class GfxDevice;

class GuiSurfaceSlots {
public:
    static constexpr int kCount = 0xE;

    static bool IsValidIndex(int index) { return index >= 0 && index < kCount; }
    static GfxSurface **Of(GfxDevice *device);
    /* the surface of the slot, or NULL without a device or with a bad index */
    static GfxSurface *At(GfxDevice *device, int index);
    /* as At, and NULL when the rendering is stopped (renderingStopped) */
    static GfxSurface *Usable(GfxDevice *device, int index);

    static bool IsLost(GfxSurface *surface);   /* IsLost answers DDERR_SURFACELOST */
    /* restores every lost surface and sets rebuiltSinceLastCheck; a failed Restore is reported, stops the rendering and gives false */
    static bool RestoreLost(GfxDevice *device);

    /* the trace of BB_Support with level 0 */
    static void TraceLevel0(const char *text);
};

} /* namespace engine::gfxengine */

#endif
