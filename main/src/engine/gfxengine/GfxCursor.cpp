/*
 * GfxCursor.cpp - 0x18C10340 (rebuilt).
 */
#include "s4.h"
#include "engine/gfxengine/GfxCursor.hpp"
#include "engine/gfxengine/GfxEngineGlobals.hpp"
#include "engine/gfxengine/GfxCursorState.hpp"
#include "engine/gfxengine/GfxGdi32.hpp"
#include "engine/gfxengine/GfxSurfaceCalls.hpp"
#include "engine/gfxengine/Win32User.hpp"

namespace engine::gfxengine {

void GfxCursor::Load(uint32_t resourceId, GfxSurface *cursorSurface, uint32_t otherColour)
{
    surface = cursorSurface;
    HBITMAP bitmap = user32::LoadBitmapA((HINSTANCE)(uintptr_t)GfxCursorState::Instance(),
                                         (LPCSTR)(uintptr_t)(resourceId & 0xFFFF));
    if (bitmap == NULL) {
        GFX_TRACE("GFX ENGINE: Cannot open resource bitmap!");
        return;
    }
    HDC dc = GfxGdi32::CreateCompatibleDC(NULL);
    if (dc == NULL) {
        GFX_TRACE("GFX ENGINE: Cannot open DC for move cursor!");
        GfxGdi32::DeleteObject(bitmap);
        return;
    }
    HGDIOBJ previous = GfxGdi32::SelectObject(dc, bitmap);
    if (previous == NULL) {
        GFX_TRACE("GFX ENGINE: Cannot open select bitmap in move cursor dc!");
        GfxGdi32::DeleteDC(dc);
        GfxGdi32::DeleteObject(bitmap);
        return;
    }

    uint32_t pitch = 0;
    uint16_t *row = NULL;
    uint32_t hr = GfxSurfaceCalls::Lock(surface, &pitch, &row, 1);
    if (hr != 0) {
        ReportError(hr, "LockCursorSurface");
        GfxGdi32::SelectObject(dc, previous);
        GfxGdi32::DeleteDC(dc);
        GfxGdi32::DeleteObject(bitmap);
        return;
    }
    for (int y = 0; y < kSize; y++) {
        for (int x = 0; x < kSize; x++) {
            const uint32_t low = GfxGdi32::GetPixel(dc, x, y) & 0xFF;
            uint32_t colour = otherColour;
            if (low == 0xFF)
                colour = 0xFFFF;
            else if (low == 0)
                colour = 0;
            row[x] = static_cast<uint16_t>(colour);
        }
        row += pitch >> 1;
    }
    hr = GfxSurfaceCalls::Unlock(surface);
    if (hr != 0)
        ReportError(hr, "UnlockCursorSurface");
    GfxGdi32::SelectObject(dc, previous);
    GfxGdi32::DeleteDC(dc);
    GfxGdi32::DeleteObject(bitmap);
}

void CC_THISCALL S4R_GfxCursor_Load(GfxCursor *self, uint32_t resourceId, GfxSurface *cursorSurface,
                                    uint32_t otherColour)
{
    self->Load(resourceId, cursorSurface, otherColour);
}

} // namespace engine::gfxengine
