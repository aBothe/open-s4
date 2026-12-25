/* GuiEventProc.hpp - GuiEngine2_EventProc (export, 0x18804B60; stdcall, ret 4) split into one member per case of its event
 * switch. The dispatch (byte table 0x18805F3C, jump table 0x18805F14, types 5..21) and the shared start and end of the
 * original are in GuiEventProc.cpp; the cases are in GuiEventProc_*.cpp. */
#ifndef S4R_GUI_GUIEVENTPROC_HPP
#define S4R_GUI_GUIEVENTPROC_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"
#include "engine/guiengine/GuiEventState.hpp"
#include "engine/guiengine/GuiEventStruct.hpp"

namespace engine::guiengine {

class GuiEventProc {
public:
    static bool CC_STDCALL Proc(GuiEventStruct *event);

    /* one per jump table target; each returns after the point where the original jumps to the shared end (0x18805EF8).
     * A case that jumps to 0x18805F06 (return false, skipping the end) sets handled = 0 and redraw = 0. */
    static void OnMouseMove(GuiEventStruct &event, GuiEventState &state);   /* 0x18805A9C */
    static void OnLeftButtonDown(GuiEventStruct &event, GuiEventState &state);   /* 0x1880530D */
    static void OnLeftButtonUp(GuiEventStruct &event, GuiEventState &state);   /* 0x1880586A */
    static void OnRightButtonDown(GuiEventStruct &event, GuiEventState &state);   /* 0x188056B0 */
    static void OnRightButtonUp(GuiEventStruct &event, GuiEventState &state);  /* 0x188057AD */
    static void OnKeyDown(GuiEventStruct &event, GuiEventState &state);  /* 0x18804EB1 */
    static void OnChar(GuiEventStruct &event, GuiEventState &state);  /* 0x18804BE9 */
    static void OnMouseWheel(GuiEventStruct &event, GuiEventState &state);  /* 0x18804E3C */
    static void OnTick(GuiEventStruct &event, GuiEventState &state);  /* 0x18805170 */
};

} /* namespace engine::guiengine */

#endif
