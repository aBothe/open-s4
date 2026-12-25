/* GuiRenderDialog.hpp - the dialog render of GuiEngine2.dll (image base 0x18800000): the redraw of the open dialogs and the
 * text drawing of one control. Both are plain cdecl functions; the caller pops the arguments.
 *
 * Import used here that GuiImports.hpp does not have: _mbsnset (0x1880909C), MSVCRT cdecl. */
#ifndef S4R_GUI_GUIRENDERDIALOG_HPP
#define S4R_GUI_GUIRENDERDIALOG_HPP

#include <stdint.h>
#include <windows.h>
#include "msvc6.h"
#include "engine/guiengine/GuiControl.hpp"

/* MSVCRT import missing from GuiImports.hpp (the IAT slot of GuiEngine2.dll; GUI_mbscpy comes from GuiImports.hpp) */
#define GUI_mbsnset  ((char *(CC_CDECL *)(char *, int, size_t))IAT_PTR(0x1880909C))

namespace engine::guiengine {

class GuiRenderDialog {
public:
    /* 0x18803C70 (cdecl, one argument: the dialog index, or -1 for all open dialogs; ret). Redraws the open dialogs through the
     * GfxEngine surfaces. Without a dialog index (-1) it returns at once unless RedrawFlag is set. Nothing is returned in eax
     * by this port (the original leaves whatever the loop ended with there; no caller in the DLL reads it). */
    static void CC_CDECL Render(int32_t dialog);

    /* 0x18804820 (cdecl, two arguments: the device context and the control; ret). Draws the text of one control (the text slot,
     * a static text, or the edit text) with the GUI font, the offsets and the colour of the text style of its font. Returns
     * false, and draws nothing, when the control is hidden or has no text. */
    static bool CC_CDECL DrawControlText(HDC dc, GuiControl *ctrl);
};

} /* namespace engine::guiengine */

#endif
