/* GuiImports.hpp - the imports of GuiEngine2.dll: GfxEngine calls go to the rebuilt engine; MSVCRT calls use the game's
 * runtime; BB_Support through the game's import. */
#ifndef S4R_GUI_GUIIMPORTS_HPP
#define S4R_GUI_GUIIMPORTS_HPP

#include <stdint.h>
#include <windows.h>
#include "msvc6.h"
#include "msvc6_crt.h"
#include "BBSupportImports.h"

namespace engine::guiengine {

/* The IGfxEngine members that GuiEngine2 imports from GfxEngine.dll, wired to the rebuilt engine (GuiGfx.cpp). The names and
 * the argument lists are those of the imports (`gfx` = GuiHandle). */
bool GUI_DestroyGuiSurface(void *gfx, int32_t surface);
bool GUI_EndWriteToSurface(void *gfx, int32_t surface);
uint16_t *GUI_BeginWriteToSurface(void *gfx, int32_t surface, uint32_t *pitch);
bool GUI_SetGuiSurfacePosition(void *gfx, int32_t surface, int32_t x, int32_t y);
bool GUI_SetVisibilityOfGuiSurface(void *gfx, int32_t surface, bool visible);
int32_t GUI_CreateGuiSurface(void *gfx, int32_t surface, const void *description);
bool GUI_GetGuiSurfaceDC(void *gfx, int32_t surface, HDC *dc);
bool GUI_ReleaseGuiSurfaceDC(void *gfx, int32_t surface, HDC dc);
bool GUI_SolidColorFillGuiSurface(void *gfx, int32_t surface, uint32_t red, uint32_t green, uint32_t blue);
bool GUI_SolidColorFillGuiSurfaceRect(void *gfx, int32_t surface, uint32_t red, uint32_t green, uint32_t blue,
                                      uint32_t left, uint32_t top, uint32_t right, uint32_t bottom);
int32_t GUI_GetGfxMode(void *gfx);
int32_t GUI_GetOutputWidth(void *gfx);
int32_t GUI_GetOutputHeight(void *gfx);
bool GUI_IsGfxEngineRebuilded(void *gfx);
uint16_t GUI_ConvertRgbToHicol(int32_t red, int32_t green, int32_t blue);
uint32_t GUI_GetGfxInterfaceVersion();
void GUI_SetWidthOfLeftGuiBorder(void *gfx, int32_t width);
/* MSVCRT (cdecl): the runtime the game itself uses, so the _mbs functions see the game's code page. All from msvc6_crt.h. (The toolchain's headers would bind another CRT.) */
#define GUI_mbscmp                  crt_mbscmp
#define GUI_mbsninc(text, count)    (reinterpret_cast<char *>(crt_mbsninc((text), (count))))
#define GUI_strncpy                 crt_strncpy

#define GUI_mbstrlen                crt_mbstrlen
#define GUI_mbsnset                 crt_mbsnset
#define GUI_mbsncpy                 crt_mbsncpy
#define GUI_mbscpy                  crt_mbscpy
/* BB_Support.dll: trace (unsigned category, const char *format, ...) */
#define GUI_BBSupportTracePrintF    BBSupportTracePrintF

} /* namespace engine::guiengine */

#endif
