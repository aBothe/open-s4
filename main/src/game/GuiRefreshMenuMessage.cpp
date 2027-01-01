/* game/GuiRefreshMenuMessage.cpp - CGuiEventHandler::HandleMenuMessage (0x562110, see CGuiEventHandler.hpp and GuiRefreshMenuMessage.hpp).
   The original pushes an exception frame (handler 0x5BDA12) for its event objects; their destructors are inline and trivial
   (IEventEngine.hpp), so nothing is left to unwind and the port has no frame. The fields are the members of CGuiEventHandler; the
   global 0x55C970 is the setter of the flag that the original sets on the handler at 0xA32A30 (called by address, cdecl, one argument). */
#include "msvc6.h"
#include "game/GuiRefreshMenuMessage.hpp"
#include "engine/IEventEngine.hpp"
#include "engine/IGuiEngine.hpp"
#include "game/SetWaitCountdown.hpp"
#include "engine/GuiDialog.hpp"
#include "game/GuiButton.hpp"

using ::game::ControlWord;
using ::game::GuiButton;

namespace {

/* the message types (wParam of the message) that the handler takes */
constexpr unsigned kKeySelectFirst = 0x1B;
constexpr unsigned kKeySelectSecond = 0x75;
constexpr unsigned kKeyWait = 0x76;

/* the dialogs and the controls that are selected */
constexpr engine::GuiDialog kDialogMain = engine::GuiDialog::Dialog00;
constexpr engine::GuiDialog kDialogMenu = engine::GuiDialog::Dialog08;
constexpr int32_t kSelectCtrlMain = ControlWord(GuiButton::MainExtras);
constexpr int32_t kSelectCtrlMenuFirst = ControlWord(GuiButton::ExtrasTabQuit);
constexpr int32_t kSelectCtrlMenuSecond = ControlWord(GuiButton::ExtrasTabChatOptions);

/* the messages sent for the wait key: 0x274 when the wait dialog is open, else 0x273 */
constexpr unsigned kWaitOpenMessage = 0x274;
constexpr unsigned kWaitClosedMessage = 0x273;

void SelectControl(engine::GuiDialog dialog, int32_t ctrl)
{
    engine::IGuiEngine::Current()->SelectControl(dialog, ctrl, true);
}

void SendMessageNoArgs(unsigned type)
{
    engine::CEvn_Event event(type, 0, 0);
    engine::IEventEngine::Current()->SendAMessage(event);
}

} /* namespace */

/* 0x562110 (thiscall, one stack argument; ret 4; returns bool): see CGuiEventHandler.hpp. Each branch returns true; the default returns false.
   The flag that 0x55C970 sets is written through the handler at 0xA32A30 by that function itself. */
uint8_t CGuiEventHandler::HandleMenuMessage(const engine::CEvn_Event &message)
{
    switch (message.wParam) {
    case kKeySelectFirst:
        SelectControl(kDialogMain, kSelectCtrlMain);
        SelectControl(kDialogMenu, kSelectCtrlMenuFirst);
        return 1;

    case kKeySelectSecond:
        if (netGame == 0) {
            SelectControl(kDialogMain, kSelectCtrlMain);
            SelectControl(kDialogMenu, kSelectCtrlMenuSecond);
        }
        return 1;

    case kKeyWait:
        if (pad52 == 0) {
            s_showPerformanceDisplay = waitDialog == engine::GuiDialog::None; /* rebuild only: the player opens or closes the map timer */
            if (waitDialog != engine::GuiDialog::None) {
                SendMessageNoArgs(kWaitOpenMessage);
            } else {
                SendMessageNoArgs(kWaitClosedMessage);
                S4R_SetWaitCountdown(0);
            }
        }
        return 1;

    default:
        return 0;
    }
}

uint8_t CC_THISCALL S4R_CGuiEventHandler_HandleMenuMessage(CGuiEventHandler *self, const engine::CEvn_Event *message)
{
    const uint8_t handled = self->HandleMenuMessage(*message);
    S4R_NO_TAIL_JUMP();
    return handled;
}
