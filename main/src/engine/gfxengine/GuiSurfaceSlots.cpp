/*
 * GuiSurfaceSlots.cpp - see GuiSurfaceSlots.hpp. RestoreLost is the loop inlined in BeginWriteToSurface
 * (0x18C08342..0x18C08377) and GetGuiSurfaceDC (0x18C0882D..0x18C08867).
 */
#include "engine/gfxengine/GfxImports.hpp"
#include "s4.h"
#include "engine/gfxengine/GuiSurfaceSlots.hpp"
#include "engine/gfxengine/GfxDevice.hpp"
#include "engine/gfxengine/GfxEngineGlobals.hpp"
#include "engine/gfxengine/GfxSurfaceCalls.hpp"

namespace engine::gfxengine {

GfxSurface **GuiSurfaceSlots::Of(GfxDevice *device)
{
    return reinterpret_cast<GfxSurface **>(device->reserved110);
}

GfxSurface *GuiSurfaceSlots::At(GfxDevice *device, int index)
{
    if (device == NULL || !IsValidIndex(index))
        return NULL;
    return Of(device)[index];
}

GfxSurface *GuiSurfaceSlots::Usable(GfxDevice *device, int index)
{
    if (device == NULL || !IsValidIndex(index) || device->renderingStopped != 0)
        return NULL;
    return Of(device)[index];
}

bool GuiSurfaceSlots::IsLost(GfxSurface *surface)
{
    return GfxSurfaceCalls::IsLost(surface) == GfxSurfaceCalls::kSurfaceLost;
}

void GuiSurfaceSlots::TraceLevel0(const char *text)
{
    engine::gfxengine::GfxImports::trace(0, text);
}

bool GuiSurfaceSlots::RestoreLost(GfxDevice *device)
{
    for (int i = 0; i < kCount; ++i) {
        GfxSurface *surface = Of(device)[i];
        if (surface == NULL || !IsLost(surface))
            continue;
        const uint32_t hr = Method<NoArgFn>(surface, 0x04)(surface);
        if (hr != 0) {
            /* the texts of the original (0x18C38CBC and 0x18C38C80) */
            ReportError(hr, "RestoreGuiSurface");
            TraceLevel0("GFX ENGINE: Problem with gui surfaces! Stop rendering...");
            device->renderingStopped = 1;
            return false;
        }
    }
    device->rebuiltSinceLastCheck = 1;
    return true;
}

} /* namespace engine::gfxengine */
