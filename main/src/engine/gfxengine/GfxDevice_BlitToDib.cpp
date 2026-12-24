/*
 * GfxDevice_BlitToDib.cpp - 0x18C0E980 (rebuilt): GfxDevice::BlitToDib, the thiscall behind DeviceQueries::BlitFrameToDib.
 *
 * Calls (the original's order): the final render surface's slot 0x24 (GUESS: GetDC of the wrapper; it gives the surface DC),
 * GetDC(hwnd), CreateCompatibleDC, SelectObject(memory DC, dib), BitBlt(memory DC, 0, 0, width, height, surface DC, 0, 0,
 * SRCCOPY) with the size in the globals 0x18C38FD8 / 0x18C38FDC, the wrapper's slot 0x28 (GUESS: ReleaseDC of the wrapper),
 * ReleaseDC(hwnd, window DC) and DeleteDC(memory DC). The BitBlt import is the IAT slot 0x18C31014 (its name is not in the
 * sources; the nine arguments fit BitBlt).
 */
#include "s4.h"
#include "engine/gfxengine/GfxDevice.hpp"
#include "engine/gfxengine/GfxGdi32.hpp"
#include "engine/gfxengine/MapViewGeometry.hpp"

namespace engine::gfxengine {

namespace {
constexpr uint32_t kDdErrSurfaceLost = 0x887601C2u; /* DDERR_SURFACELOST */
constexpr uint32_t kSrcCopy = 0x00CC0020u;           /* SRCCOPY */
} /* namespace */

bool GfxDevice::BlitToDib(HWND hwnd, uint32_t dib)
{
    GfxSurface *const surface = finalRenderSurface;
    void **const surfaceVtable = *reinterpret_cast<void ***>(surface);
    HDC surfaceDc = NULL;
    uint32_t hr = ((uint32_t(CC_THISCALL *)(void *, HDC *))surfaceVtable[0x24 / 4])(surface, &surfaceDc);
    if (hr == kDdErrSurfaceLost) {
        GFX_TRACE(reinterpret_cast<const char *>(uintptr_t(0x18C397DC)));
        return false;
    }
    if (hr != 0)
        GFX_TRACE(reinterpret_cast<const char *>(uintptr_t(0x18C397B0)));

    HDC windowDc = ((HDC(CC_STDCALL *)(HWND))IAT_PTR(0x18C31098))(hwnd); /* GetDC */
    HDC memoryDc = GfxGdi32::CreateCompatibleDC(windowDc);
    GfxGdi32::SelectObject(memoryDc, reinterpret_cast<HGDIOBJ>(uintptr_t(dib)));

    const int32_t width = MapViewGeometry::RenderWidth();
    const int32_t height = MapViewGeometry::RenderHeight();
    const BOOL copied = ((BOOL(CC_STDCALL *)(HDC, int, int, int, int, HDC, int, int, uint32_t))IAT_PTR(0x18C31014))(
        memoryDc, 0, 0, width, height, surfaceDc, 0, 0, kSrcCopy);
    if (copied == 0)
        GFX_TRACE(reinterpret_cast<const char *>(uintptr_t(0x18C39784)));

    ((uint32_t(CC_THISCALL *)(void *, HDC))surfaceVtable[0x28 / 4])(surface, surfaceDc);
    ((int(CC_STDCALL *)(HWND, HDC))IAT_PTR(0x18C3109C))(hwnd, windowDc); /* ReleaseDC */
    GfxGdi32::DeleteDC(memoryDc);
    return true;
}

bool CC_THISCALL S4R_GfxDevice_BlitToDib(GfxDevice *self, HWND hwnd, uint32_t dib)
{
    return self->BlitToDib(hwnd, dib);
}

} /* namespace engine::gfxengine */
