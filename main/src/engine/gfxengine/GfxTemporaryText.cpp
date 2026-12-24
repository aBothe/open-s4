/*
 * GfxTemporaryText.cpp - 0x18C075D0 of GfxEngine.dll: draws the temporary text with GDI on the final render surface.
 */
#include "engine/WinApi.hpp"
#include "s4.h"
#include <string.h>
#include "engine/gfxengine/GfxTemporaryText.hpp"
#include "engine/gfxengine/GfxDevice.hpp"
#include "engine/gfxengine/GfxSurfaceCalls.hpp"

namespace engine::gfxengine {

void GfxTemporaryText::Draw()
{
    if (Text()[0] == 0)
        return;

    /* the result of GetDC is not checked (the original's DC is then what was on the stack; NULL here) */
    HDC dc = NULL;
    GfxSurfaceCalls::GetDC(GfxDevice::Current()->finalRenderSurface, &dc);
    engine::winapi::gdi32::SetBkMode(dc, 1 /* TRANSPARENT */);
    engine::winapi::gdi32::SetTextColor(dc, Color());
    engine::winapi::gdi32::SetTextAlign(dc, 0x18 /* TA_BASELINE */);
    void *font = engine::winapi::gdi32::CreateFontA(FontHeight(), FontWidth(), 0, 0, 100 /* FW_THIN */, 0, 0, 0, 0, 0, 0, 0, 0x20 /* FF_SWISS */, NULL);
    void *previous = engine::winapi::gdi32::SelectObject(dc, font);
    engine::winapi::gdi32::TextOutA(dc, X(), Y(), Text(), static_cast<int>(strlen(Text())));
    /* bug of the original kept: a leftover debug text at (50, 50) */
    engine::winapi::gdi32::TextOutA(dc, 50, 50, DebugText(), static_cast<int>(strlen(DebugText())));
    engine::winapi::gdi32::SelectObject(dc, previous);
    GfxSurfaceCalls::ReleaseDC(GfxDevice::Current()->finalRenderSurface, dc);
    engine::winapi::gdi32::DeleteObject(font);
}

} /* namespace engine::gfxengine */
