/*
 * GfxCameraWindow.cpp - the camera window pass of IGfxEngine::RenderFrame.
 */
#include "engine/EditorEngineSupport.hpp"
#include "engine/gfxengine/GfxCameraWindow.hpp"
#include "engine/gfxengine/CameraViewState.hpp"
#include "engine/gfxengine/GfxCameraRect.hpp"
#include "engine/gfxengine/GfxEngineGlobals.hpp"
#include "engine/gfxengine/GfxFrameCalls.hpp"
#include "engine/gfxengine/GfxFrameState.hpp"
#include "engine/gfxengine/GfxScrollState.hpp"
#include "engine/gfxengine/GfxSurface.hpp"
#include "engine/gfxengine/GfxViewState.hpp"
#include "engine/gfxengine/GfxViewport.hpp"
#include "engine/gfxengine/MapViewGeometry.hpp"

namespace engine::gfxengine {

namespace {

/* The camera window is drawn into the landscape surface, under the side panel. Where the map takes the whole width,
 * the draw's copy of the previous frame would move those pixels into sight, so the map's pixels are put back after the
 * window is shown. Software only (a CPU surface); in hardware RenderFrame draws the whole landscape when it scrolls. */
class UnderCameraWindow {
public:
    /* the window's rectangle with a margin (the draw is not exact at the edges), clipped to the screen */
    void Save(const RECT &window)
    {
        saved = false;
        if (LandscapeHardwareActive() || MapViewGeometry::LeftGuiBorderWidth() != 0)
            return;
        left = Max(window.left - kMargin, 0);
        top = Max(window.top - kMargin, 0);
        width = Min(window.right + kMargin, MapViewGeometry::RenderWidth()) - left;
        height = Min(window.bottom + kMargin, MapViewGeometry::RenderHeight()) - top;
        if (width <= 0 || height <= 0 || width * height > kCapacity)
            return;
        saved = Copy(true);
    }

    void Restore()
    {
        if (saved)
            Copy(false);
        saved = false;
    }

private:
    static constexpr int32_t kMargin = 64;
    static constexpr int32_t kCapacity = 384 * 384;

    static int32_t Max(int32_t a, int32_t b) { return a > b ? a : b; }
    static int32_t Min(int32_t a, int32_t b) { return a < b ? a : b; }

    bool Copy(bool save)
    {
        GfxSurface *surface = GfxDevice::Current()->landscapeSurface;
        uint32_t pitch = 0;
        uint16_t *bits = nullptr;
        if (surface->Lock(&pitch, reinterpret_cast<void **>(&bits), 1) != 0)
            return false;
        for (int32_t row = 0; row < height; ++row) {
            uint16_t *line = reinterpret_cast<uint16_t *>(reinterpret_cast<uint8_t *>(bits) + pitch * (top + row)) + left;
            uint16_t *keep = pixels + row * width;
            __builtin_memcpy(save ? keep : line, save ? line : keep, width * sizeof(uint16_t));
        }
        surface->Unlock();
        return true;
    }

    uint16_t pixels[kCapacity];
    int32_t left, top, width, height;
    bool saved;
};

UnderCameraWindow s_underWindow;

} /* namespace */

bool GfxCameraWindow::Draw(uint32_t &status)
{
    GfxCameraRect &rect = GfxCameraRect::Instance();
    GfxDevice *device = GfxDevice::Current();
    if (Surface(device) == NULL || rect.width <= 0 || device->finalRenderSurface == NULL)
        return true;

    const int32_t width = rect.width;
    const int32_t x = rect.x;
    const int32_t y = rect.y;
    GfxFrameState::ViewChanged() = 1;
    const int32_t height = rect.height;
    RECT window;
    window.left = x;
    window.top = y;
    window.right = static_cast<int32_t>(static_cast<uint32_t>(x) + static_cast<uint32_t>(width));
    window.bottom = static_cast<int32_t>(static_cast<uint32_t>(y) + static_cast<uint32_t>(height));
    GfxViewport::Set(device, x, y, width, height);
    s_underWindow.Save(window);

    const int32_t originY = rect.y;
    const uint32_t mainHeightScale = GfxViewState::HeightScaleBits();
    const int32_t originX = rect.x;
    GfxViewState::OriginY() = originY;
    const uint32_t argY = static_cast<uint32_t>(GfxScrollState::Camera().y);
    const uint32_t argX = static_cast<uint32_t>(GfxScrollState::Camera().x);
    GfxViewState::OriginX() = originX;
    GfxViewState::HeightScaleBits() = GfxViewState::CameraHeightScaleBits();
    const uint8_t drawn = GfxFrameCalls::DrawCameraLandscape(argX, argY);
    GfxViewState::HeightScaleBits() = mainHeightScale;
    GfxViewState::OriginX() = 0;
    GfxViewState::OriginY() = 0;
    if (drawn == 0) {
        ReportError(0, "RenderCamWindow");
        GfxDevice::Current()->renderingStopped = 1;
        return false;
    }

    device = GfxDevice::Current();
    status = device->finalRenderSurface->Blit(&window, device->landscapeSurface, &window, 0);
    if (status != 0) {
        ReportError(status, "BlitNewCameraSurfaceToBuffer");
        GfxDevice::Current()->renderingStopped = 1;
        return false;
    }

    s_underWindow.Restore();

    GfxFrameState::CameraScrolled() = 0;
    GfxFrameState::ViewChanged() = 0;
    GfxViewState::Swap(1);
    /* swapped: TriangleScaleBits() is now the camera's scale and CameraTriangleScaleBits() the main view's */
    device = GfxDevice::Current();
    if (device != NULL && device->pictureManagers[0] != NULL)
        CameraViewState::TriangleScaleCopy() = GfxViewState::TriangleScaleBits();
    GfxFrameCalls::DrawObjects(1);
    device = GfxDevice::Current();
    if (device != NULL && device->pictureManagers[0] != NULL)
        CameraViewState::TriangleScaleCopy() = GfxViewState::CameraTriangleScaleBits();
    GfxViewState::Swap(0);
    const int32_t screenHeight = RenderConfig().height;
    const int32_t screenWidth = RenderConfig().width;
    GfxViewport::Set(GfxDevice::Current(), 0, 0, screenWidth, screenHeight);
    return true;
}

} /* namespace engine::gfxengine */
