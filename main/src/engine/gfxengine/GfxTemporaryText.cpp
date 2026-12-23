/*
 * GfxTemporaryText.cpp - 0x18C075D0 of GfxEngine.dll: draws the temporary text with GDI on the final render surface.
 */
#include "s4.h"
#include <string.h>
#include "engine/gfxengine/GfxTemporaryText.hpp"
#include "engine/gfxengine/GfxDevice.hpp"
#include "engine/gfxengine/GfxGdi.hpp"
#include "engine/gfxengine/GfxSurfaceCalls.hpp"

namespace engine::gfxengine {

void GfxTemporaryText::Draw()
{
    if (Text()[0] == 0)
        return;

    /* the result of GetDC is not checked (the original's DC is then what was on the stack; NULL here) */
    HDC dc = NULL;
    GfxSurfaceCalls::GetDC(GfxDevice::Current()->finalRenderSurface, &dc);
    GfxGdi::SetBkMode(dc, 1 /* TRANSPARENT */);
    GfxGdi::SetTextColor(dc, Color());
    GfxGdi::SetTextAlign(dc, 0x18 /* TA_BASELINE */);
    void *font = GfxGdi::CreateFontA(FontHeight(), FontWidth(), 100 /* FW_THIN */, 0x20 /* FF_SWISS */);
    void *previous = GfxGdi::SelectObject(dc, font);
    GfxGdi::TextOutA(dc, X(), Y(), Text(), static_cast<int>(strlen(Text())));
    /* bug of the original kept: a leftover debug text at (50, 50) */
    GfxGdi::TextOutA(dc, 50, 50, DebugText(), static_cast<int>(strlen(DebugText())));
    GfxGdi::SelectObject(dc, previous);
    GfxSurfaceCalls::ReleaseDC(GfxDevice::Current()->finalRenderSurface, dc);
    GfxGdi::DeleteObject(font);
}

} /* namespace engine::gfxengine */
