/*
 * GfxCameraWindow.cpp - the camera window pass of IGfxEngine::RenderFrame.
 */
#include "s4.h"
#include "engine/gfxengine/GfxCameraWindow.hpp"
#include "engine/gfxengine/CameraViewState.hpp"
#include "engine/gfxengine/GfxCameraRect.hpp"
#include "engine/gfxengine/GfxEngineGlobals.hpp"
#include "engine/gfxengine/GfxFrameCalls.hpp"
#include "engine/gfxengine/GfxFrameState.hpp"
#include "engine/gfxengine/GfxScrollState.hpp"
#include "engine/gfxengine/GfxSurfaceCalls.hpp"
#include "engine/gfxengine/GfxViewState.hpp"
#include "engine/gfxengine/GfxViewport.hpp"

namespace engine::gfxengine {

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
        GfxDevice::Current()->flag718 = 1;
        return false;
    }

    device = GfxDevice::Current();
    status = GfxSurfaceCalls::Blit(device->finalRenderSurface, &window, device->landscapeSurface, &window, 0);
    if (status != 0) {
        ReportError(status, "BlitNewCameraSurfaceToBuffer");
        GfxDevice::Current()->flag718 = 1;
        return false;
    }

    GfxFrameState::CameraScrolled() = 0;
    GfxFrameState::ViewChanged() = 0;
    GfxViewState::Swap(1);
    /* swapped: TriangleScaleBits() is now the camera's scale and CameraTriangleScaleBits() the main view's */
    device = GfxDevice::Current();
    if (device != NULL && Field6FC(device) != 0)
        CameraViewState::TriangleScaleCopy() = GfxViewState::TriangleScaleBits();
    GfxFrameCalls::DrawObjects(1);
    device = GfxDevice::Current();
    if (device != NULL && Field6FC(device) != 0)
        CameraViewState::TriangleScaleCopy() = GfxViewState::CameraTriangleScaleBits();
    GfxViewState::Swap(0);
    const int32_t screenHeight = RenderConfig().height;
    const int32_t screenWidth = RenderConfig().width;
    GfxViewport::Set(GfxDevice::Current(), 0, 0, screenWidth, screenHeight);
    return true;
}

} /* namespace engine::gfxengine */
