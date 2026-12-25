/*
 * GfxGuiSurfaceTable.cpp - 0x18C08560 of GfxEngine.dll: the blits of the GUI surfaces.
 */
#include "engine/gfxengine/GfxImports.hpp"
#include "engine/gfxengine/GfxVariables.hpp"
#include "s4.h"
#include "engine/gfxengine/GfxGuiSurfaceTable.hpp"
#include "engine/gfxengine/GfxEngineGlobals.hpp"
#include "engine/gfxengine/GfxSurfaceCalls.hpp"

namespace engine::gfxengine {

bool GfxGuiSurfaceTable::Draw()
{
    GfxDevice *device = GfxDevice::Current();
    if (device == NULL || device->finalRenderSurface == NULL)
        return true;
    if (RenderConfig().Has(engine::GfxConfigFlags::Unknown40))
        return DrawHardware();
    return DrawSoftware();
}

/* the original's test: the entry starts below or right of the screen (signed) */
bool GfxGuiSurfaceTable::IsOffScreen(int32_t index)
{
    return Entry(index).rect.top >= RenderConfig().height || Entry(index).rect.left >= RenderConfig().width;
}

/* the wrapper's SetColorKey (slot 0x30) with 8 and the key at 0x18C38FC0; the result is not read */
void GfxGuiSurfaceTable::SetKey(GfxSurface *surface)
{
    surface->vtable->SetColorKey(surface, 8, reinterpret_cast<void *>(uintptr_t((GFX_ADDR(S4R_cursorKeys) + 0x18))));
}

bool GfxGuiSurfaceTable::Fail(uint32_t hr)
{
    ReportError(hr, "BlitGuiSurface");
    engine::gfxengine::GfxImports::trace(0, "GFX ENGINE: Problem with gui surfaces! Stop rendering...");
    GfxDevice::Current()->flag718 = 1;
    return false;
}

bool GfxGuiSurfaceTable::DrawHardware()
{
    GfxDevice *device = GfxDevice::Current();
    GfxSurface *target = Slot(device, 0);
    if (target == NULL || Visible(0) == 0 || IsOffScreen(0))
        return true;
    uint32_t hr = GfxSurfaceCalls::Blit(target, &ScreenRect(0), device->finalRenderSurface, &SurfaceRect(0), 0);
    if (hr != 0)
        return Fail(hr);

    device = GfxDevice::Current();
    GfxSurface *second = Slot(device, 1);
    if (second == NULL || Visible(1) == 0) {
        device->reserved71B = 1;
        return true;
    }
    if (IsOffScreen(1))
        return true;    /* kept: reserved71B is not set here, although slot 0 was blitted */
    if (static_cast<uint8_t>(Entry(1).flags) == 0) {
        hr = GfxSurfaceCalls::Blit(Slot(device, 0), &ScreenRect(1), second, &SurfaceRect(1), 0);
    } else {
        SetKey(second);
        device = GfxDevice::Current();
        hr = GfxSurfaceCalls::Blit(Slot(device, 0), &ScreenRect(1), Slot(device, 1), &SurfaceRect(1),
                                   GfxSurfaceCalls::kBlitKeySource);
    }
    if (hr != 0)
        return Fail(hr);
    GfxDevice::Current()->reserved71B = 1;
    return true;
}

bool GfxGuiSurfaceTable::DrawSoftware()
{
    for (int32_t i = 0; i < kCount; ++i) {
        GfxDevice *device = GfxDevice::Current();
        GfxSurface *surface = Slot(device, i);
        if (surface == NULL || Visible(i) == 0 || IsOffScreen(i))
            continue;
        uint32_t hr;
        if (static_cast<uint8_t>(Entry(i).flags) == 0) {
            hr = GfxSurfaceCalls::Blit(device->finalRenderSurface, &ScreenRect(i), surface, &SurfaceRect(i), 0);
        } else {
            SetKey(surface);
            device = GfxDevice::Current();
            hr = GfxSurfaceCalls::Blit(device->finalRenderSurface, &ScreenRect(i), Slot(device, i), &SurfaceRect(i),
                                       GfxSurfaceCalls::kBlitKeySource);
        }
        if (hr != 0)
            return Fail(hr);
        GfxDevice::Current()->reserved71B = 1;
    }
    return true;
}

} /* namespace engine::gfxengine */
