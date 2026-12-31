/*
 * RebuiltGfxEngine_RenderFrame.cpp - IGfxEngine::RenderFrame of GfxEngine.dll as a method of RebuiltGfxEngine
 * (declaration in RebuiltGfxEngine.hpp, to be added by the integrator).
 *   RenderFrame  0x18C055C0  stdcall, ret 0xC (this, bool forceRedraw, bool landscapeChanged)
 * The function draws the frame into the final render surface: the landscape (full or delta), the blit of the landscape
 * surface, the camera window, the minimap and the two cursors. It does not show the frame (ShowFrame does).
 * The camera window is GfxCameraWindow, the minimap GfxFrameMiniMap.
 */
#include "engine/gfxengine/GfxImports.hpp"
#include "engine/WinApi.hpp"
#include "engine/EditorEngineSupport.hpp"
#include "engine/gfxengine/RebuiltGfxEngine.hpp"
#include "engine/gfxengine/DeltaRows.hpp"
#include "engine/gfxengine/GfxCameraWindow.hpp"
#include "engine/gfxengine/GfxDevice.hpp"
#include "engine/gfxengine/GfxEngineGlobals.hpp"
#include "engine/gfxengine/GfxFrameCalls.hpp"
#include "engine/gfxengine/GfxFrameMiniMap.hpp"
#include "engine/gfxengine/GfxFrameState.hpp"
#include "engine/gfxengine/GfxHardwareState.hpp"
#include "engine/gfxengine/GfxGuiSurfaceTable.hpp"
#include "engine/gfxengine/GfxScrollState.hpp"
#include "engine/gfxengine/RenderModeLog.hpp"
#include "engine/gfxengine/GfxSurface.hpp"
#include "engine/gfxengine/GfxTemporaryText.hpp"
#include "engine/gfxengine/MapViewGeometry.hpp"
#include "engine/gfxengine/misc/PerformanceDisplayOverlay.hpp"

namespace engine::gfxengine {

namespace {

constexpr uint32_t kFlagByteHardware = 0x40;        /* bit 6 of the low flag byte of the render configuration */

/* BBSupportTracePrintF with level 0 (GFX_TRACE uses level 1) */
inline void TraceFrame(const char *text) { engine::gfxengine::GfxImports::trace(0, text); }

} /* namespace */

/* 0x18C055C0: RenderFrame (stdcall, ret 0xC; this, forceRedraw, landscapeChanged). forceRedraw asks for a full
 * landscape draw; landscapeChanged asks for the blit of the landscape surface where it is otherwise skipped (bit 6 of the
 * configuration's flag byte). */
bool RebuiltGfxEngine::RenderFrame(uint8_t forceRedraw, uint8_t landscapeChanged)
{
    engine::SGfxRenderConfiguration &cfg = RenderConfig();
    RenderModeLog::Update(LandscapeHardwareActive(), GfxHardwareState::ObjectHardwareActive() != 0, cfg.width, cfg.height);
    /* the bytes of the configuration that the original tests as bytes */
    const volatile uint8_t &fullscreenByte = *reinterpret_cast<const volatile uint8_t *>(&cfg.fullscreen);
    const volatile uint8_t &guiModeByte = *reinterpret_cast<const volatile uint8_t *>(&cfg.guiMode);
    const volatile uint8_t &flagByte = *reinterpret_cast<const volatile uint8_t *>(&cfg.flags);

    /* 0x18C055C0..0x18C055F9: minimized window */
    if (engine::winapi::user32::IsIconic(cfg.hwnd)) {
        GfxDevice *dev = GfxDevice::Current();
        GfxFrameState::WasMinimized() = 1;
        dev->renderingStopped = 1;       /* bug of the original kept: no NULL check of the device */
        return true;
    }

    GfxDevice *dev = GfxDevice::Current();
    if (dev == NULL) {
        TraceFrame("GFX ENGINE: Call to RenderFrame without initializing the engine!");
        return false;
    }

    /* 0x18C05620..0x18C05654: the countdown after a reinitialization */
    if (GfxFrameState::ReinitCountdown() != 0) {
        if (GfxFrameState::WasMinimized() != 0) {
            GfxFrameState::WasMinimized() = 0;
            dev->rebuiltSinceLastCheck = 1;
            dev = GfxDevice::Current();
        }
        uint32_t left = GfxFrameState::ReinitCountdown() - 1;
        GfxFrameState::ReinitCountdown() = left;
        if (left != 0)
            return true;
    }

    /* 0x18C0565A..0x18C05714: rendering was stopped: reinitialize the renderer */
    if (dev->renderingStopped != 0 && dev != NULL) {
        if (fullscreenByte != 0) {
            dev->renderingStopped = 0;
            TraceFrame("GFX ENGINE: Continue with rendering...");
            if (fullscreenByte != 0 && GfxDevice::Current()->renderingStopped != 0)
                return true;
        }
        if (!GfxFrameCalls::SetupRenderObject(this)) {
            TraceFrame("GFX ENGINE: Problem while reinitializing the renderer!");
            return false;
        }
        GfxDevice::Current()->renderingStopped = 0;
        GfxDevice *fresh = GfxDevice::Current();
        GfxFrameState::ViewChanged() = 1;
        LayerFullRedraw() = 1;
        GfxFrameState::ReinitCountdown() = 0xE;
        fresh->rebuiltSinceLastCheck = 1;
        return true;
    }

    /* 0x18C05717..0x18C05742: the GUI mode */
    if (guiModeByte != 0) {
        if (GfxGuiSurfaceTable::Draw())
            return true;
        GfxDevice::Current()->renderingStopped = 1;
        return true;
    }

    ApplyLeftGuiBorder(); /* the screen height changes with the resolution */

    GfxFrameCalls::TickCount();    /* the result is not used */

    /* status is the original's edi: the last draw or blit result; the function returns status == 0 at the end */
    uint32_t status = 1;
    uint8_t blitWanted = landscapeChanged;

    /* 0x18C0574D..0x18C057A3: the full landscape draw */
    bool full;
    if (forceRedraw != 0) {
        GfxFrameState::ViewChanged() = 1;
        LayerFullRedraw() = 1;
        full = true;
    } else {
        full = LayerFullRedraw() != 0 || GfxFrameState::Scrolled() != 0;
    }
    /* Where the map takes the whole width (ApplyLeftGuiBorder), the camera window's pixels in the landscape surface must
     * not be moved into sight by the draw's copy of the previous frame. In hardware all of it is drawn anew; in software
     * GfxCameraWindow puts the pixels back, so the copy stays. */
    if (GfxFrameState::Scrolled() != 0 && LandscapeHardwareActive() && MapViewGeometry::LeftGuiBorderWidth() == 0)
        LayerFullRedraw() = 1;
    if (full) {
        uint32_t y = static_cast<uint32_t>(GfxScrollState::Main().y);
        uint32_t x = static_cast<uint32_t>(GfxScrollState::Main().x);
        status = GfxFrameCalls::DrawLandscapeFull(x, y);
        blitWanted = 1;
        if (status == 0) {
            ReportError(0, "RenderLandscape");
            GfxDevice::Current()->renderingStopped = 1;
            return true;
        }
    }

    /* 0x18C057A3..0x18C057F6: the delta draw */
    uint8_t delta = DeltaRows::Changed();
    GfxFrameState::Scrolled() = 0;
    LayerFullRedraw() = 0;
    if (delta != 0) {
        uint32_t y = static_cast<uint32_t>(GfxScrollState::Main().y);
        uint32_t x = static_cast<uint32_t>(GfxScrollState::Main().x);
        status = GfxFrameCalls::DrawLandscapeDelta(x, y);
        blitWanted = 1;
    }
    if (status == 0) {
        ReportError(0, "RenderLandscapeDelta");
        GfxDevice::Current()->renderingStopped = 1;
        return true;
    }

    /* 0x18C05805..0x18C0586C: the landscape surface to the final surface, then the objects */
    uint8_t hwByte = flagByte;
    DeltaRows::Changed() = 0;
    DeltaRows::Min() = 0x7D0;
    DeltaRows::Max() = -1;
    if ((hwByte & kFlagByteHardware) == 0 || blitWanted != 0) {
        GfxDevice *d = GfxDevice::Current();
        status = d->finalRenderSurface->Blit(NULL, d->landscapeSurface, NULL, 0);
        if (status != 0) {
            ReportError(status, "BlitLandscapeSurfaceToFinal");
            GfxDevice::Current()->renderingStopped = 1;
            return false;
        }
        GfxDevice::Current()->reserved71B = 1;
        GfxFrameCalls::DrawObjects(0);
    }

    /* 0x18C0586F..0x18C05A03: the camera window */
    if (!GfxCameraWindow::Draw(status))
        return false;

    GfxFrameCalls::TickCount();    /* the result is not used */

    /* 0x18C05A0A..0x18C05BBF: the minimap */
    switch (GfxFrameMiniMap::Draw(status)) {
    case GfxFrameMiniMap::Result::ReturnTrue:
        return true;
    case GfxFrameMiniMap::Result::ReturnFalse:
        return false;
    case GfxFrameMiniMap::Result::Continue:
        break;
    }

    /* 0x18C05BC2..0x18C05C39: the temporary text and the cursors */
    GfxTemporaryText::Draw();
    dev = GfxDevice::Current();
    uint32_t hr = GfxFrameCalls::BlitCursor(dev->moveCursor, dev->finalRenderSurface);
    if (hr != 0)
        ReportError(hr, "BlitMoveCursor");
    hr = GfxFrameCalls::BlitCursor(dev->zoomCursor, dev->finalRenderSurface);
    dev->reserved71B = 1;
    if (hr != 0)
        ReportError(hr, "BlitZoomCursor");

    if (!GfxGuiSurfaceTable::Draw())
        GfxDevice::Current()->renderingStopped = 1;

    ::engine::gfxengine::misc::PerformanceDisplayOverlay::Draw(); /* the rebuild's own: on top of the GUI */

    /* bug of the original kept: false when no blit replaced the initial status (bit 6 set, landscapeChanged 0, no full
     * or delta draw, no camera window; the minimap block is skipped with bit 6 set) */
    return status == 0;
}

} /* namespace engine::gfxengine */
