/*
 * GfxCursor.cpp - 0x18C10340 (rebuilt).
 */
#include "engine/WinApi.hpp"
#include "s4.h"
#include "engine/gfxengine/GfxCursor.hpp"
#include "engine/gfxengine/GfxEngineGlobals.hpp"
#include "engine/gfxengine/GfxCursorState.hpp"
#include "engine/gfxengine/GfxSurfaceCalls.hpp"

namespace engine::gfxengine {

void GfxCursor::Load(uint32_t resourceId, GfxSurface *cursorSurface, uint32_t otherColour)
{
    surface = cursorSurface;
    HBITMAP bitmap = engine::winapi::user32::LoadBitmapA((HINSTANCE)(uintptr_t)GfxCursorState::Instance(),
                                         (LPCSTR)(uintptr_t)(resourceId & 0xFFFF));
    if (bitmap == NULL) {
        GFX_TRACE("GFX ENGINE: Cannot open resource bitmap!");
        return;
    }
    HDC dc = engine::winapi::gdi32::CreateCompatibleDC(NULL);
    if (dc == NULL) {
        GFX_TRACE("GFX ENGINE: Cannot open DC for move cursor!");
        engine::winapi::gdi32::DeleteObject(bitmap);
        return;
    }
    HGDIOBJ previous = engine::winapi::gdi32::SelectObject(dc, bitmap);
    if (previous == NULL) {
        GFX_TRACE("GFX ENGINE: Cannot open select bitmap in move cursor dc!");
        engine::winapi::gdi32::DeleteDC(dc);
        engine::winapi::gdi32::DeleteObject(bitmap);
        return;
    }

    uint32_t pitch = 0;
    uint16_t *row = NULL;
    uint32_t hr = GfxSurfaceCalls::Lock(surface, &pitch, &row, 1);
    if (hr != 0) {
        ReportError(hr, "LockCursorSurface");
        engine::winapi::gdi32::SelectObject(dc, previous);
        engine::winapi::gdi32::DeleteDC(dc);
        engine::winapi::gdi32::DeleteObject(bitmap);
        return;
    }
    for (int y = 0; y < kSize; y++) {
        for (int x = 0; x < kSize; x++) {
            const uint32_t low = engine::winapi::gdi32::GetPixel(dc, x, y) & 0xFF;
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
    engine::winapi::gdi32::SelectObject(dc, previous);
    engine::winapi::gdi32::DeleteDC(dc);
    engine::winapi::gdi32::DeleteObject(bitmap);
}

/* 0x18C10260 */
GfxCursor *GfxCursor::Construct()
{
    surface = nullptr;
    destination = RECT{0, 0, 0, 0};
    source = RECT{0, 0, 0, 0};
    visible = 0;
    return this;
}

/* 0x18C104E0 */
uint32_t GfxCursor::Blit(GfxSurface *target)
{
    constexpr uint32_t kBltKeySrc = 0x8000; /* DDBLT_KEYSRC */
    if (visible == 0 || surface == nullptr || target == nullptr)
        return 0;
    /* the wrapper's Blt is slot 0x14 (slot5To10[0]): thiscall, five stack arguments, callee cleans (ret 0x14) */
    using BltProc = uint32_t(CC_THISCALL *)(GfxSurface *self, RECT *dst, GfxSurface *src, RECT *srcRect,
                                            uint32_t flags, void *fx);
    const BltProc blt = reinterpret_cast<BltProc>(target->vtable->slot5To10[0]);
    return blt(target, &destination, surface, &source, kBltKeySrc, nullptr);
}

void CC_THISCALL S4R_GfxCursor_Load(GfxCursor *self, uint32_t resourceId, GfxSurface *cursorSurface,
                                    uint32_t otherColour)
{
    self->Load(resourceId, cursorSurface, otherColour);
}

GfxCursor *CC_THISCALL S4R_GfxCursor_Construct(GfxCursor *self)
{
    return self->Construct();
}

uint32_t CC_THISCALL S4R_GfxCursor_Blit(GfxCursor *self, GfxSurface *target)
{
    return self->Blit(target);
}

} // namespace engine::gfxengine
