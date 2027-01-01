/*
 * game/states/dialogproc/GameSettingsMessageProc.cpp - the message procedure of the in-game options dialog 0x26 (0x5648B0; cdecl:
 * msg, wParam, lParam; returns false without the event engine, true otherwise). Ported from the listing. The original's
 * exception frame only restores fs:[0] on the way out, and nothing in the body owns an object that needs unwinding, so the
 * port has no unwind guard.
 *   msg 0: the busy flag 0xA30C9C is cleared, then the texts (0x5647C0) and the values (0x5646D0) of the dialog are refreshed.
 *   msg 1: the GUI sound of bit 16 of wParam (0 or 1).
 *   msg 2: when the low word of wParam is the scroll step control 0x47D and the flag is clear, the scroll step is lParam.
 *   msg 3: the low word of wParam picks the control: 0x473 (extended tooltip), 0x47A (border scroll), 0x47D (scroll step)
 *          or 0x47E (popup all messages). Each one (when the flag is clear) plays the GUI sound 1 and sends the event 0x21;
 *          0x473, 0x47A and 0x47E store bit 16 of wParam in their option (0x47D stores nothing here), and 0x47A enables
 *          the controls 0x47D and 0x47C with the new value. Other controls return true.
 *   msg 8 / 9: the tooltip of lParam (the empty text for -1), the plain or the extended one.
 * All other messages return true.
 */
#include "msvc6.h"
#include "game/states/dialogproc/MessageProcs.hpp"
#include "resources/GuiSound.hpp"
#include "engine/IEventEngine.hpp"
#include "engine/IGuiEngine.hpp"
#include "game/GuiRefreshOptions.hpp"
#include "game/states/CStateGame.hpp"
#include "game/states/SGameOptions.hpp"
#include "resources/CTextManager.hpp"
#include "game/states/dialogproc/DialogProcHelpers.hpp"
#include "engine/GuiDialog.hpp"
#include "game/GuiButton.hpp"

using ::game::ControlWord;
using ::game::GuiButton;

using namespace game::states::dialogproc;

namespace {

/* the dialog and its controls (the ids are the low word of wParam in msg 3, and lParam in msg 2) */
constexpr engine::GuiDialog DIALOG = engine::GuiDialog::Dialog26;
constexpr unsigned CONTROL_EXT_TOOLTIP = ControlWord(GuiButton::GameSettingsExtendedToolTips);   /* extended tooltip: the option extendedTooltip */
constexpr unsigned CONTROL_BORDER_SCROLL = ControlWord(GuiButton::GameSettingsBorderScroll); /* border scroll: the option borderScroll, enables 0x47D and 0x47C */
constexpr unsigned CONTROL_SCROLL_STEP = 0x47D;   /* scroll step slider: the option scrollStep (msg 2) */
constexpr unsigned CONTROL_SCROLL_LABEL = 0x47C;  /* enabled together with the scroll step by the border scroll */
constexpr unsigned CONTROL_POPUP_ALL = ControlWord(GuiButton::GameSettingsPopupAllMessages);     /* popup all messages: the option popupAllMsgs */

/* the message number of the value (the others are in the header) */
constexpr int MSG_VALUE = 2;

constexpr int SOUND_ON = 1;                        /* the GUI sound of the options (GuiSound 1) */
constexpr unsigned EVENT_OPTION = 0x21;            /* the plain event each option sends */

/* the busy flag of dialog 0x26 (0xA30C9C; the byte GuiRefreshOptions.cpp also uses): set while the values are refreshed */

/* the options the panel shows: the object at 0xA32A04 is the running game (CStateGame), whose options start at +0xE4 */
game::states::game::SGameOptions &Options() { return *game::states::game::CStateGame::Current()->Options(); }

/* msg 3 for the control id: the option (when the control has one) takes bit 16 of wParam, then the sound and the event.
   Nothing happens while the busy flag is set. */
void OnControlEvent(unsigned control, unsigned wParam)
{
    if (::GuiRefreshOptions::OptionsBusyFlag() != 0)
        return;
    switch (control) {
    case CONTROL_EXT_TOOLTIP:
        Options().extendedTooltip = Bit16(wParam);
        break;
    case CONTROL_BORDER_SCROLL: {
        Options().borderScroll = static_cast<uint8_t>(Bit16(wParam));
        const bool enable = Options().borderScroll != 0;
        engine::IGuiEngine *gui = engine::IGuiEngine::Current();
        gui->EnableControl(DIALOG, CONTROL_SCROLL_STEP, enable);
        gui->EnableControl(DIALOG, CONTROL_SCROLL_LABEL, enable);
        break;
    }
    case CONTROL_SCROLL_STEP:
        break;
    case CONTROL_POPUP_ALL:
        Options().popupAllMsgs = static_cast<uint8_t>(Bit16(wParam));
        break;
    default:
        return;
    }
    S4R_GuiSound(SOUND_ON);
    SendPlainEvent(EVENT_OPTION);
}

} // namespace

/* 0x5648B0 (cdecl; the options dialog 0x26; see the header comment above for the messages). */
bool CC_CDECL S4R_GameSettings_MessageProc(int msg, int wParam, int lParam)
{
    if (!engine::IEventEngine::Current())
        return false;
    switch (msg) {
    case MSG_TEXTS:
        ::GuiRefreshOptions::OptionsBusyFlag() = 0;
        S4R_RefreshOptionsDialog26Texts();
        S4R_RefreshOptionsDialog26Values();
        return true;
    case MSG_SOUND:
        S4R_GuiSound(Bit16((unsigned)wParam));
        return true;
    case MSG_VALUE:
        if (((unsigned)wParam & WORD_MASK) == CONTROL_SCROLL_STEP && ::GuiRefreshOptions::OptionsBusyFlag() == 0)
            Options().scrollStep = lParam;
        return true;
    case MSG_EVENT:
        OnControlEvent((unsigned)wParam & WORD_MASK, (unsigned)wParam);
        return true;
    case MSG_TOOLTIP:
        SetTooltipOf(lParam, false);
        return true;
    case MSG_TOOLTIP_EXT:
        SetTooltipOf(lParam, true);
        return true;
    default:
        return true;
    }
}
