/*
 * GfxFramePresenter.cpp - 0x18C0EA50 (rebuilt).
 */
#include <windows.h>
#include <ddraw.h>

#include "engine/GfxEngineHost.hpp"
#include "engine/gfxengine/GfxFramePresenter.hpp"
#include "engine/gfxengine/GfxFrameState.hpp"
#include "engine/gfxengine/GfxPresentState.hpp"
#include "engine/gfxengine/GfxSurface.hpp"
#include "engine/gfxengine/MiniMapPlacement.hpp"
#include "engine/gfxengine/opengl/DirectDrawBackend.hpp"

namespace engine::gfxengine {

namespace {

constexpr uint32_t kBltAsync = 0x200;               /* DDBLT_ASYNC */
constexpr uint32_t kBltKeySrc = 0x8000;             /* DDBLT_KEYSRC */

} /* namespace */

/* the whole source, to the view rectangle of the configuration */
uint32_t GfxFramePresenter::BlitToView(GfxDeviceFields *device, GfxSurface *source)
{
    RECT dest;
    dest.left = RenderConfig().x;
    dest.top = RenderConfig().y;
    dest.right = RenderConfig().width + RenderConfig().x;
    dest.bottom = RenderConfig().height + RenderConfig().y;
    return device->primarySurface->Blit(&dest, source, NULL, kBltAsync, GfxPresentState::BltFx());
}

bool GfxFramePresenter::BlitMiniMap(GfxDeviceFields *device)
{
    RECT dest = MiniMapPlacement::ScreenRect();
    RECT source = GfxPresentState::MiniMapSource();
    int32_t width, height;
    /* the original reads the primary surface through the global device pointer here */
    (GfxDevice::Current()->primarySurface)->GetSize(reinterpret_cast<uint32_t *>(&width), reinterpret_cast<uint32_t *>(&height));
    source.right -= source.left;
    source.bottom -= source.top;
    source.left = 0;
    source.top = 0;

    if (dest.bottom > height) {
        const int32_t over = dest.bottom - height;
        dest.bottom -= over;
        source.bottom -= over;
    }
    if (dest.right > width) {
        const int32_t over = dest.right - width;
        dest.right -= over;
        source.right -= over;
    }
    if (dest.top < 0) {
        const int32_t over = static_cast<int32_t>(0u - static_cast<uint32_t>(dest.top));
        dest.top += over;
        source.top = over;
    }
    if (dest.left < 0) {
        const int32_t over = static_cast<int32_t>(0u - static_cast<uint32_t>(dest.left));
        dest.left += over;
        source.left = over;
    }
    uint32_t hr;
    /* original bug: the blits are skipped only when the minimap is below AND right of the screen */
    if (!(dest.top > height && dest.left > width)) {
        hr = device->primarySurface->SetClipper(device->clipper2);
        if (hr != 0) {
            ReportError(hr, "SetClipper2");
            return false;
        }
        GfxDevice *current = GfxDevice::Current();
        if constexpr (::engine::kMiniMapHasOwnWindow) {
            /* black first, so that a sizable minimap's corners, which the keyed blits leave as they
             * are, do not show what the map view had drawn there */
            DDBLTFX black = {};
            black.dwSize = sizeof black;
            static_cast<IDirectDrawSurface7 *>(current->primarySurface->Inner())
                ->Blt(&dest, NULL, NULL, DDBLT_COLORFILL, &black);
        }
        hr = current->primarySurface->Blit(&dest, current->minimapSurface, &source, kBltKeySrc, NULL);
        if (hr == 0) {
            current = GfxDevice::Current();
            current->primarySurface->Blit(&dest, current->minimapAreaSurface, &source, kBltKeySrc, NULL);
        }
    }
    hr = device->primarySurface->SetClipper(device->primaryClipper);
    if (hr != 0) {
        ReportError(hr, "SetClipper1");
        return false;
    }
    return true;
}

bool GfxFramePresenter::BlitWithMiniMap(GfxDeviceFields *device, uint32_t &result)
{
    GfxSurface *source = device->surfaces110[0];
    if (source != NULL && device->primarySurface != NULL)
        result = BlitToView(device, source);
    if (GfxFrameState::MiniMapOn() == 0 || device->minimapAreaSurface == NULL || device->primarySurface == NULL)
        return true;
    return BlitMiniMap(device);
}

bool GfxFramePresenter::CheckResult(GfxDeviceFields *device, uint32_t result)
{
    if (result == 0)
        return true;
    if (result == 0x887601C2u) { /* DDERR_SURFACELOST */
        const uint32_t hr = device->primarySurface->Restore();
        if (hr != 0)
            ReportError(hr, "RestorePrimarySurface");
        if (hr != 0x8876024Bu) /* DDERR_WRONGMODE */
            return false;
        GFX_TRACE("GFX ENGINE: Stop rendering because of inaccessability of primary surface!");
        device->renderingStopped = 1;
        return false;
    }
    if (result == 0x887600E1u) { /* DDERR_NOEXCLUSIVEMODE */
        ReportError(result, "Exclusive mode down! Stop rendering...");
        device->renderingStopped = 1;
        return false;
    }
    ReportError(result, "PrimarySurfaceBlit");
    return false;
}

bool GfxFramePresenter::Present(GfxDevice *gfxDevice)
{
    GfxDeviceFields *device = GfxDeviceFields::Of(gfxDevice);
    const opengl::DirectDrawBackend::Frame frame; /* the frame and the minimap over it are shown together */
    uint32_t result = 0;
    if (RenderConfig().Has(GraphicsFlags::Unknown40)) {
        if (!BlitWithMiniMap(device, result))
            return false;
    } else {
        GfxSurface *source = device->finalRenderSurface;
        if (source == NULL || device->primarySurface == NULL)
            return true;
        if (RenderConfig().fullscreen && device->flipPrimary != 0) {
            if (device->flipPending == 0)
                return true;
            result = device->primarySurface->Flip();
            device->flipPending = 0;
        } else {
            result = BlitToView(device, source);
        }
    }
    return CheckResult(device, result);
}

bool CC_THISCALL S4R_GfxFramePresenter_Present(GfxDevice *device)
{
    return GfxFramePresenter::Present(device);
}

} // namespace engine::gfxengine
