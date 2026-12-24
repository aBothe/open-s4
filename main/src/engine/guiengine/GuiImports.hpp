/* GuiImports.hpp - the imports of GuiEngine2.dll, called through the DLL's own IAT slots (the loader fills them).
 * Slots from the import table of GuiEngine2.dll (image base 0x18800000). */
#ifndef S4R_GUI_GUIIMPORTS_HPP
#define S4R_GUI_GUIIMPORTS_HPP

#include "msvc6.h"

namespace engine::guiengine {

/* GDI32 (stdcall) */
#define GUI_DeleteObject            ((int32_t (CC_STDCALL *)(void *))IAT_PTR(0x18809008))
#define GUI_CreateCompatibleDC      ((HDC (CC_STDCALL *)(HDC))IAT_PTR(0x18809014))
#define GUI_SelectObject            ((HGDIOBJ (CC_STDCALL *)(HDC, HGDIOBJ))IAT_PTR(0x18809020))
#define GUI_DeleteDC                ((BOOL (CC_STDCALL *)(HDC))IAT_PTR(0x18809024))
#define GUI_GetTextExtentPoint32A   ((BOOL (CC_STDCALL *)(HDC, LPCSTR, int, LPSIZE))IAT_PTR(0x18809028))
/* GfxEngine.dll: IGfxEngine members (stdcall, this first) */
#define GUI_DestroyGuiSurface       ((bool (CC_STDCALL *)(void *, int32_t))IAT_PTR(0x18809038))
#define GUI_EndWriteToSurface       ((bool (CC_STDCALL *)(void *, int32_t))IAT_PTR(0x18809044))
#define GUI_BeginWriteToSurface     ((uint16_t *(CC_STDCALL *)(void *, int32_t, uint32_t *))IAT_PTR(0x18809040))
#define GUI_SetGuiSurfacePosition   ((bool (CC_STDCALL *)(void *, int32_t, int32_t, int32_t))IAT_PTR(0x18809048))
#define GUI_SetVisibilityOfGuiSurface ((bool (CC_STDCALL *)(void *, int32_t, bool))IAT_PTR(0x1880904C))
#define GUI_CreateGuiSurface        ((int32_t (CC_STDCALL *)(void *, int32_t, const void *))IAT_PTR(0x18809050))
#define GUI_ConvertRgbToHicol       ((uint16_t (CC_STDCALL *)(int32_t, int32_t, int32_t))IAT_PTR(0x18809068))
/* GDI32 / USER32 / KERNEL32 / GfxEngine.dll (Init only): handles are void * here */
#define GUI_GetDC                   ((void *(CC_STDCALL *)(void *))IAT_PTR(0x188090D8))
#define GUI_ReleaseDC               ((int32_t (CC_STDCALL *)(void *, void *))IAT_PTR(0x188090DC))
#define GUI_CreateFontA             ((void *(CC_STDCALL *)(int32_t, int32_t, int32_t, int32_t, int32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, const char *))IAT_PTR(0x18809010))
#define GUI_GetDeviceCaps           ((int32_t (CC_STDCALL *)(void *, int32_t))IAT_PTR(0x1880900C))
#define GUI_MulDiv                  ((int32_t (CC_STDCALL *)(int32_t, int32_t, int32_t))IAT_PTR(0x18809080))
#define GUI_GetGfxInterfaceVersion  ((uint32_t (CC_STDCALL *)(void))IAT_PTR(0x18809030))
#define GUI_SetWidthOfLeftGuiBorder ((void (CC_STDCALL *)(void *, int32_t))IAT_PTR(0x1880906C))
/* MSVCRT (cdecl) */
#define GUI_mbstrlen                ((size_t (CC_CDECL *)(const char *))IAT_PTR(0x188090A8))
#define GUI_mbscmp                  ((int (CC_CDECL *)(const char *, const char *))IAT_PTR(0x188090B0))
#define GUI_mbsncpy                ((char *(CC_CDECL *)(char *, const char *, size_t))IAT_PTR(0x188090B4))
#define GUI_mbsninc                 ((char *(CC_CDECL *)(const char *, size_t))IAT_PTR(0x188090CC))
#define GUI_strncpy                 ((char *(CC_CDECL *)(char *, const char *, size_t))IAT_PTR(0x188090AC))
/* BB_Support.dll: trace (unsigned category, const char *format, ...) */
#define GUI_BBSupportTracePrintF    ((void (CC_CDECL *)(unsigned, const char *, ...))IAT_PTR(0x18809000))

} /* namespace engine::guiengine */

#endif
