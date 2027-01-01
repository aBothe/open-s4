/*
 * game/states/dialogproc/SpecialistMessageProc.cpp - the message procedure of dialog 0x1E (0x567D90; cdecl: msg, wParam, lParam; returns
 * false without the event engine, true otherwise). Ported from the listing. The original's exception frame only restores
 * fs:[0] on the way out, and nothing in the body owns an object that needs unwinding, so the port has no unwind guard.
 *   msg 0: the routine 0x567CC0 (SpecialistControls.cpp: the visibility of the controls of the dialog, which ends by the refresh
 *          0x567A40), then the refresh of the rows, S4R_RefreshDialog1ERows (0x567A40).
 *   msg 1: the GUI sound of bit 16 of lParam (0 or 1). The other messages read wParam, this one reads lParam.
 *   msg 3: the low word of wParam picks the control. 0x4E3 .. 0x4E7 store the selection 0x32, 0x31, 0x2E, 0x2F or 0x30
 *          (the value of the five radio controls). 0x4F4 .. 0x4F8 send the logic event 0x1E1 with the selection as wParam
 *          and the lParam 0, 5, -5, 1 or -1 (in that order), but only while the byte 0x7941A4 (the buttons enabled flag)
 *          is not zero. The other controls return true.
 *   msg 8 / 9: the tooltip of lParam (the empty text for -1), the plain or the extended one.
 * All other messages return true.
 */
#include "msvc6.h"
#include "game/states/dialogproc/MessageProcs.hpp"
#include "resources/GuiSound.hpp"
#include "engine/IEventEngine.hpp"
#include "engine/IGuiEngine.hpp"
#include "game/GuiRefresh.hpp"
#include "game/states/dialogproc/DialogProcHelpers.hpp"
#include "game/states/dialogproc/SpecialistControls.hpp"
#include "resources/CTextManager.hpp"
#include "game/GuiButton.hpp"

using ::game::ControlWord;
using ::game::GuiButton;

using namespace game::states::dialogproc;

namespace {

/* the radio controls 0x4E3 .. 0x4E7 and the buttons 0x4F4 .. 0x4F8 of the dialog (the byte table 0x5681BC of the listing) */
constexpr unsigned CONTROL_RADIO_FIRST = ControlWord(GuiButton::SpecialistGardener);
constexpr unsigned CONTROL_RADIO_LAST = ControlWord(GuiButton::SpecialistThief);
constexpr unsigned CONTROL_BUTTON_FIRST = ControlWord(GuiButton::SpecialistZero);
constexpr unsigned CONTROL_BUTTON_LAST = ControlWord(GuiButton::SpecialistOneLess);
/* the selection each radio control stores, by control id - CONTROL_RADIO_FIRST */
constexpr uint32_t RADIO_SELECTION[] = { 0x32, 0x31, 0x2E, 0x2F, 0x30 };
/* the lParam of the logic event each button sends, by control id - CONTROL_BUTTON_FIRST */
constexpr int32_t BUTTON_LPARAM[] = { 0, 5, -5, 1, -1 };
constexpr unsigned EVENT_DIALOG1E = 0x1E1;         /* the logic event of the buttons */

/* the selection of the radio controls (0xA30CB8): stored by msg 3, cleared by the routine 0x567CC0, sent as wParam */

/* the byte 0x7941A4: the buttons of the dialog are enabled (set by the refresh 0x567A40); the events are sent only then */

/* a CEvn_Logic 0x1E1 (wParam the selection, player 0, lParam as given) sent to the event engine */
void SendButtonEvent(int32_t lParam)
{
    engine::CEvn_Logic ev(EVENT_DIALOG1E, ::SpecialistControls::Selection(), 0);
    ev.lParam = static_cast<unsigned>(lParam);
    engine::IEventEngine::Current()->SendAMessage(ev);
}

} // namespace

/* 0x567D90 (cdecl; dialog 0x1E; see the header comment above for the messages). */
bool CC_CDECL S4R_Specialist_MessageProc(int msg, int wParam, int lParam)
{
    if (!engine::IEventEngine::Current())
        return false;
    switch (msg) {
    case MSG_TEXTS:
        S4R_SpecialistControls();
        S4R_RefreshDialog1ERows();
        return true;
    case MSG_SOUND:
        S4R_GuiSound(Bit16((unsigned)lParam));
        return true;
    case MSG_EVENT: {
        const unsigned control = (unsigned)wParam & WORD_MASK;
        if (control >= CONTROL_RADIO_FIRST && control <= CONTROL_RADIO_LAST) {
            ::SpecialistControls::Selection() = RADIO_SELECTION[control - CONTROL_RADIO_FIRST];
        } else if (control >= CONTROL_BUTTON_FIRST && control <= CONTROL_BUTTON_LAST) {
            if (::GuiRefresh::Dialog1EButtonsEnabledByte() != 0)
                SendButtonEvent(BUTTON_LPARAM[control - CONTROL_BUTTON_FIRST]);
        }
        return true;
    }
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
