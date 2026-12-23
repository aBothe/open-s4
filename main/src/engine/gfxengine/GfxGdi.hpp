/*
 * GfxGdi.hpp - the GDI32 functions that GfxEngine.dll imports, called through its import slots (only those the rebuild
 * uses here).
 */
#ifndef S4R_ENGINE_GFXENGINE_GFXGDI_HPP
#define S4R_ENGINE_GFXENGINE_GFXGDI_HPP

#include "msvc6.h"

namespace engine::gfxengine {

struct GfxGdi {
    static void SetBkMode(HDC dc, int mode)
    { ((int(CC_STDCALL *)(HDC, int))IAT_PTR(0x18C31010))(dc, mode); }
    static void SetTextColor(HDC dc, uint32_t color)
    { ((uint32_t(CC_STDCALL *)(HDC, uint32_t))IAT_PTR(0x18C31034))(dc, color); }
    static void SetTextAlign(HDC dc, uint32_t align)
    { ((uint32_t(CC_STDCALL *)(HDC, uint32_t))IAT_PTR(0x18C31020))(dc, align); }
    static void *CreateFontA(int height, int width, int weight, uint32_t pitchAndFamily)
    {
        typedef void *(CC_STDCALL *Fn)(int, int, int, int, int, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t,
                                       uint32_t, uint32_t, uint32_t, const char *);
        return ((Fn)IAT_PTR(0x18C31024))(height, width, 0, 0, weight, 0, 0, 0, 0, 0, 0, 0, pitchAndFamily, NULL);
    }
    static void *SelectObject(HDC dc, void *object)
    { return ((void *(CC_STDCALL *)(HDC, void *))IAT_PTR(0x18C3102C))(dc, object); }
    static void TextOutA(HDC dc, int x, int y, const char *text, int length)
    { ((int(CC_STDCALL *)(HDC, int, int, const char *, int))IAT_PTR(0x18C31038))(dc, x, y, text, length); }
    static void DeleteObject(void *object)
    { ((int(CC_STDCALL *)(void *))IAT_PTR(0x18C31030))(object); }
};

} /* namespace engine::gfxengine */

#endif
