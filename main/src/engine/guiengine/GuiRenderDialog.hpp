/* GuiRenderDialog.hpp - the dialog render of GuiEngine2.dll (image base 0x18800000): the redraw of the open dialogs and the
 * text drawing of one control. Both are plain cdecl functions; the caller pops the arguments. */
#pragma once

#include <stdint.h>
#include <windows.h>
#include "msvc6.h"
#include "engine/guiengine/GuiControl.hpp"
#include "engine/guiengine/GuiExtraFigure.hpp"

namespace engine::guiengine {

struct GuiDialogRecord;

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

    /* not in the original: the extra figure of one dialog (GuiExtraFigure). An open dialog is redrawn when it changes. */
    static void SetExtraFigure(int32_t dialog, const GuiExtraFigure &figure);

private:
    static void DrawExtraFigure(uint16_t *pixels, uint32_t pitch, const GuiDialogRecord &dialog, int32_t number);
    static void DrawExtraCount(HDC dc, int32_t number);

    static inline GuiExtraFigure s_extraFigure{};
    static inline int32_t s_extraDialog = -1;
};

} /* namespace engine::guiengine */
