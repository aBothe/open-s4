/*
 * GfxFrameMiniMap.cpp - the minimap part of IGfxEngine::RenderFrame.
 */
#include "s4.h"
#include "engine/gfxengine/GfxFrameMiniMap.hpp"
#include "engine/gfxengine/GfxDevice.hpp"
#include "engine/gfxengine/GfxEngineGlobals.hpp"
#include "engine/gfxengine/GfxFrameCalls.hpp"
#include "engine/gfxengine/GfxFrameState.hpp"
#include "engine/gfxengine/GfxPresentState.hpp"
#include "engine/gfxengine/GfxSurfaceCalls.hpp"
#include "engine/gfxengine/MiniMapPlacement.hpp"

namespace engine::gfxengine {

GfxFrameMiniMap::Result GfxFrameMiniMap::Draw(uint32_t &status)
{
    if (GfxFrameState::MiniMapOn() == 0)
        return Result::Continue;

    const bool lost =
        GfxSurfaceCalls::IsLost(GfxDevice::Current()->minimapSurface) == GfxSurfaceCalls::kSurfaceLost
        || GfxSurfaceCalls::IsLost(GfxDevice::Current()->minimapAreaSurface) == GfxSurfaceCalls::kSurfaceLost;
    if (GfxFrameState::MiniMapRefresh() != 0) {
        if (lost) {
            GfxDevice::Current()->renderingStopped = 1;
            return Result::ReturnTrue;
        }
        GfxFrameState::MiniMapRefresh() = 0;
        GfxFrameCalls::MiniMapStep10EC0();
        GfxFrameCalls::MiniMapStep11720();
    } else if (lost) {
        GfxDevice::Current()->renderingStopped = 1;
        return Result::ReturnTrue;
    }
    GfxFrameCalls::MiniMapStep10C90();
    GfxFrameCalls::MiniMapStep10920();
    GfxFrameCalls::MiniMapStep11B10();

    RECT src = GfxPresentState::MiniMapSource();
    const bool flag40 = RenderConfig().Has(GraphicsFlags::Unknown40);
    RECT dst = MiniMapPlacement::ScreenRect();
    if (flag40)
        return Result::Continue;

    const int32_t screenHeight = RenderConfig().height;
    const int32_t screenWidth = RenderConfig().width;
    /* a minimap that starts below and right of the screen is not blitted; the status test below is shared */
    if (!(dst.top > screenHeight && dst.left > screenWidth)) {
        if (dst.bottom > screenHeight) {
            const uint32_t over = static_cast<uint32_t>(dst.bottom) - static_cast<uint32_t>(screenHeight);
            dst.bottom = static_cast<int32_t>(static_cast<uint32_t>(dst.bottom) - over);
            src.bottom = static_cast<int32_t>(static_cast<uint32_t>(src.bottom) - over);
        }
        if (dst.right > screenWidth) {
            const uint32_t over = static_cast<uint32_t>(dst.right) - static_cast<uint32_t>(screenWidth);
            dst.right = static_cast<int32_t>(static_cast<uint32_t>(dst.right) - over);
            src.right = static_cast<int32_t>(static_cast<uint32_t>(src.right) - over);
        }
        GfxDevice *device = GfxDevice::Current();
        status = GfxSurfaceCalls::Blit(device->finalRenderSurface, &dst, device->minimapSurface, &src,
                                       GfxSurfaceCalls::kBlitKeySource);
        if (status == 0) {
            device = GfxDevice::Current();
            status = GfxSurfaceCalls::Blit(device->finalRenderSurface, &dst, device->minimapAreaSurface, &src,
                                           GfxSurfaceCalls::kBlitKeySource);
        }
    }
    if (status != 0) {
        ReportError(status, "BlitMiniMap");
        return Result::ReturnFalse;     /* unlike the other blit errors, renderingStopped is not set */
    }
    return Result::Continue;
}

} /* namespace engine::gfxengine */
