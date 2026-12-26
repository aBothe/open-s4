/*
 * PerformanceDisplayOverlay.cpp - see PerformanceDisplayOverlay.hpp.
 */
#include "engine/WinApi.hpp"
#include "s4.h"
#include <string.h>
#include "engine/gfxengine/misc/PerformanceDisplayOverlay.hpp"
#include "engine/gfxengine/DeviceQueries.hpp"
#include "engine/gfxengine/GfxDevice.hpp"
#include "engine/gfxengine/GfxDeviceCleanup.hpp"
#include "engine/gfxengine/GfxEngineGlobals.hpp"
#include "engine/gfxengine/GfxSurfaceCalls.hpp"

namespace engine::gfxengine::misc {

namespace {

/* pure blue: 0x001F in 555 and 565, the key of the GUI surfaces (S4R_cursorKeys +0x18, GfxGuiSurfaceTable::SetKey) */
constexpr COLORREF kKeyColour = 0x00FF0000;

} /* namespace */

void PerformanceDisplayOverlay::Show(const Line (&lines)[kLineCount], int32_t right, int32_t top)
{
    if (memcmp(s_lines, lines, sizeof s_lines) != 0) {
        memcpy(s_lines, lines, sizeof s_lines);
        s_changed = true;
    }
    if (s_left != right - kWidth || s_top != top) /* the shade's pattern follows the position on the screen */
        s_changed = true;
    s_left = right - kWidth;
    s_top = top;
    s_visible = true;
}

/* an offscreen surface as CreateGuiSurface makes the GUI surfaces (RebuiltGfxEngine_GuiSurfaces.cpp) */
bool PerformanceDisplayOverlay::CreateSurface()
{
    GfxDevice *device = GfxDevice::Current();
    GfxSurface *surface = NewSurface(RenderConfig().isNT4);
    if (surface == nullptr)
        return false;
    void *target = RenderConfig().isNT4 ? static_cast<void *>(device->dd) : static_cast<void *>(device->surface34);
    const uint32_t colourClassOne = DeviceQueries::ColourClass() == 1 ? 1u : 0u;
    const uint32_t fullscreen = RenderConfig().fullscreen ? 1u : 0u;
    if (surface->vtable->Create(surface, target, kWidth, kHeight, 1, 0, 0, colourClassOne, 0, 0, fullscreen) != 0) {
        GfxDelete(surface);
        return false;
    }
    s_surface = surface;
    s_changed = true;
    return true;
}

void PerformanceDisplayOverlay::Paint()
{
    HDC dc = NULL;
    GfxSurfaceCalls::GetDC(s_surface, &dc);
    if (dc == NULL)
        return;
    /* no antialiasing: blended edge pixels would not match the colour key and show as a blue fringe */
    void *font = engine::winapi::gdi32::CreateFontA(14, 0, 0, 0, 700 /* FW_BOLD */, 0, 0, 0, 0, 0, 0, 3 /* NONANTIALIASED */,
                                                    0x20 /* FF_SWISS */, "Arial");
    void *previous = engine::winapi::gdi32::SelectObject(dc, font);
    /* every pixel first, with the key, so no earlier text stays */
    const RECT box = {0, 0, kWidth, kHeight};
    engine::winapi::gdi32::SetBkColor(dc, kKeyColour);
    engine::winapi::gdi32::ExtTextOutA(dc, 0, 0, 2 /* ETO_OPAQUE */, &box, "", 0, nullptr);
    /* the wait dialog's shade: black where the screen's x + y is odd, so that both meet without a seam */
    for (int y = 0; y < kHeight; ++y)
        for (int x = (y + s_left + s_top + 1) & 1; x < kWidth; x += 2)
            engine::winapi::gdi32::SetPixelV(dc, x, y, 0);
    engine::winapi::gdi32::SetBkMode(dc, 1 /* TRANSPARENT */);
    engine::winapi::gdi32::SetTextAlign(dc, 0 /* TA_LEFT | TA_TOP */);
    for (int32_t i = 0; i < kLineCount; ++i)
        PaintLine(dc, s_lines[i], 2 + i * kLineHeight);
    engine::winapi::gdi32::SelectObject(dc, previous);
    GfxSurfaceCalls::ReleaseDC(s_surface, dc);
    engine::winapi::gdi32::DeleteObject(font);
    s_changed = false;
}

/* the runs between the colour markers, one after the other, each with its shadow */
void PerformanceDisplayOverlay::PaintLine(HDC dc, const Line &line, int32_t y)
{
    constexpr uint32_t kWhite = 0x00FFFFFF;
    const char markers[] = {kColourBegin, kColourEnd, 0};
    uint32_t colour = kWhite;
    int x = 6;
    for (const char *run = line.text; *run != 0;) {
        const int length = static_cast<int>(strcspn(run, markers));
        if (length > 0) {
            engine::winapi::gdi32::SetTextColor(dc, 0); /* the shadow */
            engine::winapi::gdi32::TextOutA(dc, x + 1, y + 1, run, length);
            engine::winapi::gdi32::SetTextColor(dc, colour);
            engine::winapi::gdi32::TextOutA(dc, x, y, run, length);
            SIZE size = {};
            engine::winapi::gdi32::GetTextExtentPoint32A(dc, run, length, &size);
            x += size.cx;
        }
        run += length;
        if (*run != 0)
            colour = *run++ == kColourBegin ? line.colour : kWhite;
    }
}

void PerformanceDisplayOverlay::Draw()
{
    if (!s_visible || s_failed)
        return;
    GfxDevice *device = GfxDevice::Current();
    if (device == nullptr || device->finalRenderSurface == nullptr)
        return;
    if (s_left < 0 || s_top < 0 || s_left + kWidth > RenderConfig().width || s_top + kHeight > RenderConfig().height)
        return;
    if (s_surface == nullptr && !CreateSurface()) {
        s_failed = true;
        return;
    }
    if (GfxSurfaceCalls::IsLost(s_surface) != 0) {
        if (GfxSurfaceCalls::Restore(s_surface) != 0)
            return;
        s_changed = true;
    }
    if (s_changed)
        Paint();
    const RECT source = {0, 0, kWidth, kHeight};
    const RECT target = {s_left, s_top, s_left + kWidth, s_top + kHeight};
    s_surface->vtable->SetColorKey(s_surface, 8, reinterpret_cast<void *>(uintptr_t(GFX_ADDR(S4R_cursorKeys) + 0x18)));
    if (GfxSurfaceCalls::Blit(device->finalRenderSurface, &target, s_surface, &source, GfxSurfaceCalls::kBlitKeySource) == 0)
        device->reserved71B = 1;
}

void PerformanceDisplayOverlay::Release()
{
    GfxDeviceCleanup::DestroyWrapper(s_surface);
    s_failed = false;
}

} /* namespace engine::gfxengine::misc */
