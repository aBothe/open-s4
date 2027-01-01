/* game/GuiRefreshPanelReset.cpp - CGuiEventHandler::ResetPanelDialogs (0x560960, see CGuiEventHandler.hpp and GuiRefreshPanelReset.hpp).
   The original pushes an exception frame (handler 0x5BD962) for its two CEvn event objects, whose destructors are inline and trivial
   (IEventEngine.hpp): nothing is left to unwind, so the port has no frame. */
#include "msvc6.h"
#include "game/GuiRefreshPanelReset.hpp"
#include "engine/IEventEngine.hpp"
#include "engine/IGuiEngine.hpp"
#include "engine/GuiDialog.hpp"
#include "game/GuiButton.hpp"

using ::game::ControlWord;
using ::game::GuiButton;

namespace {

/* the two messages sent first: a CEvn_Logic of type 0x1CC, then a CEvn_Event of type 0x260 (both without arguments) */
constexpr unsigned kLogicMessageType = 0x1CC;
constexpr unsigned kEventMessageType = 0x260;

/* the radio group of dialog 0 that is reset when the slider dialog is open */
constexpr engine::GuiDialog kRadioDialog = engine::GuiDialog::Dialog00;
constexpr int32_t kRadioCtrl = ControlWord(GuiButton::MainBuildMenu);

void SendResetMessages()
{
    engine::CEvn_Logic logic(kLogicMessageType, 0, 0);
    engine::IEventEngine::Current()->SendAMessage(logic);

    engine::CEvn_Event event(kEventMessageType, 0, 0);
    engine::IEventEngine::Current()->SendAMessage(event);
}

} /* namespace */

/* 0x560960 (thiscall, no arguments; ret 0): see CGuiEventHandler.hpp. The dialog ids of the handler: +0x24 (slider dialog, read only),
   +0x1C (panel dialog, closed and set to -1) and +0x28 (dialog28, closed and set to -1). The GUI engine is read at each use, as the original
   does; no null check, as in the original. */
void CGuiEventHandler::ResetPanelDialogs()
{
    SendResetMessages();

    if (sliderDialog != engine::GuiDialog::None)
        engine::IGuiEngine::Current()->ResetRadioGroup(kRadioDialog, kRadioCtrl);

    if (panelDialog != engine::GuiDialog::None) {
        engine::IGuiEngine::Current()->CloseDialog(panelDialog);
        panelDialog = engine::GuiDialog::None;
    }

    if (dialog28 != engine::GuiDialog::None) {
        engine::IGuiEngine::Current()->CloseDialog(dialog28);
        dialog28 = engine::GuiDialog::None;
    }
}

void CC_THISCALL S4R_CGuiEventHandler_ResetPanelDialogs(CGuiEventHandler *self)
{
    self->ResetPanelDialogs();
    S4R_NO_TAIL_JUMP();
}
