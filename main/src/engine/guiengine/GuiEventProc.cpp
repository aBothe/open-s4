/* GuiEventProc.cpp - the dispatcher of GuiEngine2_EventProc (0x18804B60, stdcall, ret 4): the shared start and end of the
 * original around its switch (byte table 0x18805F3C over type - 5, jump table 0x18805F14). */
#include "engine/EvnEventType.hpp"
#include "engine/guiengine/GuiEventProc.hpp"
#include "engine/guiengine/GuiEngineGlobals.hpp"
#include "engine/guiengine/GuiImports.hpp"
#include "engine/guiengine/GuiRenderDialog.hpp"
#include "engine/guiengine/RebuiltGuiEngine.hpp"

namespace engine::guiengine {

bool CC_STDCALL GuiEventProc::Proc(GuiEventStruct *event)
{
    if (GuiSetBase() == nullptr || GuiHandle() == nullptr)
        return false;
    if (GUI_IsGfxEngineRebuilded(GuiHandle())) {
        GUI_BBSupportTracePrintF(0, "GUI ENGINE: Refreshing surfaces!");
        RebuiltGuiEngine::ResizeSurfaces();
    }
    /* with the event input disabled only the tick passes */
    if (EventInputFlag() != 0 && event->type != engine::EvnEventType::kTick)
        return false;

    GuiEventState state = {0, 0};
    switch (event->type) {
    case engine::EvnEventType::kMouseMove: OnMouseMove(*event, state); break;
    case engine::EvnEventType::kLeftButtonDown: OnLeftButtonDown(*event, state); break;
    case engine::EvnEventType::kLeftButtonUp: OnLeftButtonUp(*event, state); break;
    case engine::EvnEventType::kRightButtonDown: OnRightButtonDown(*event, state); break;
    case engine::EvnEventType::kRightButtonUp: OnRightButtonUp(*event, state); break;
    case engine::EvnEventType::kKeyDown: OnKeyDown(*event, state); break;
    case engine::EvnEventType::kChar: OnChar(*event, state); break;
    case engine::EvnEventType::kMouseWheel: OnMouseWheel(*event, state); break;
    case engine::EvnEventType::kTick: OnTick(*event, state); break;
    default: break;
    }
    if (state.redraw != 0) {
        RedrawFlag() = 1;
        GuiRenderDialog::Render(-1);
    }
    return state.handled != 0;
}

} /* namespace engine::guiengine */
