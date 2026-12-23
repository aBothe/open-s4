/*
 * GfxGdi32.hpp - GfxGdi32: the gdi32 functions GfxEngine.dll imports, called through its import slots.
 */
#ifndef S4R_ENGINE_GFXENGINE_GFXGDI32_HPP
#define S4R_ENGINE_GFXENGINE_GFXGDI32_HPP

#include "msvc6.h"

namespace engine::gfxengine {

struct GfxGdi32 {
    static HDC CreateCompatibleDC(HDC dc)
    { return ((HDC(CC_STDCALL *)(HDC))IAT_PTR(0x18C31018))(dc); }
    static BOOL DeleteDC(HDC dc)
    { return ((BOOL(CC_STDCALL *)(HDC))IAT_PTR(0x18C3101C))(dc); }
    static COLORREF GetPixel(HDC dc, int x, int y)
    { return ((COLORREF(CC_STDCALL *)(HDC, int, int))IAT_PTR(0x18C31028))(dc, x, y); }
    static HGDIOBJ SelectObject(HDC dc, HGDIOBJ object)
    { return ((HGDIOBJ(CC_STDCALL *)(HDC, HGDIOBJ))IAT_PTR(0x18C3102C))(dc, object); }
    static BOOL DeleteObject(HGDIOBJ object)
    { return ((BOOL(CC_STDCALL *)(HGDIOBJ))IAT_PTR(0x18C31030))(object); }
};

} // namespace engine::gfxengine

#endif
