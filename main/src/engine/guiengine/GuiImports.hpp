/* GuiImports.hpp - the imports of GuiEngine2.dll, called through the DLL's own IAT slots (the loader fills them).
 * Slots from the import table of GuiEngine2.dll (image base 0x18800000). */
#ifndef S4R_GUI_GUIIMPORTS_HPP
#define S4R_GUI_GUIIMPORTS_HPP

#include "msvc6.h"

namespace engine::guiengine {

/* GfxEngine.dll: IGfxEngine members (stdcall, this first) */
#define GUI_DestroyGuiSurface       ((bool (CC_STDCALL *)(void *, int32_t))IAT_PTR(0x18809038))
#define GUI_EndWriteToSurface       ((bool (CC_STDCALL *)(void *, int32_t))IAT_PTR(0x18809044))
#define GUI_BeginWriteToSurface     ((uint16_t *(CC_STDCALL *)(void *, int32_t, uint32_t *))IAT_PTR(0x18809040))
#define GUI_SetGuiSurfacePosition   ((bool (CC_STDCALL *)(void *, int32_t, int32_t, int32_t))IAT_PTR(0x18809048))
#define GUI_SetVisibilityOfGuiSurface ((bool (CC_STDCALL *)(void *, int32_t, bool))IAT_PTR(0x1880904C))
#define GUI_CreateGuiSurface        ((int32_t (CC_STDCALL *)(void *, int32_t, const void *))IAT_PTR(0x18809050))
#define GUI_ConvertRgbToHicol       ((uint16_t (CC_STDCALL *)(int32_t, int32_t, int32_t))IAT_PTR(0x18809068))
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
