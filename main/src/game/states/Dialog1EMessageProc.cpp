/*
 * game/states/Dialog1EMessageProc.cpp - the message procedure of dialog 0x1E (0x567D90; cdecl: msg, wParam, lParam; returns
 * false without the event engine, true otherwise). Ported from the listing. The original's exception frame only restores
 * fs:[0] on the way out, and nothing in the body owns an object that needs unwinding, so the port has no unwind guard.
 *   msg 0: the routine 0x567CC0 (not rebuilt: the visibility of the controls of the dialog, which ends by the refresh
 *          0x567A40), then the refresh of the rows, S4R_RefreshDialog1ERows (0x567A40).
 *   msg 1: the GUI sound of bit 16 of lParam (0 or 1). The other messages read wParam, this one reads lParam.
 *   msg 3: the low word of wParam picks the control. 0x4E3 .. 0x4E7 store the selection 0x32, 0x31, 0x2E, 0x2F or 0x30
 *          (the value of the five radio controls). 0x4F4 .. 0x4F8 send the logic event 0x1E1 with the selection as wParam
 *          and the lParam 0, 5, -5, 1 or -1 (in that order), but only while the byte 0x7941A4 (the buttons enabled flag)
 *          is not zero. The other controls return true.
 *   msg 8 / 9: the tooltip of lParam (the empty text for -1), the plain or the extended one.
 * All other messages return true.
 */
#include "s4.h"
#include "engine/IEventEngine.hpp"
#include "engine/IGuiEngine.hpp"
#include "game/GuiRefresh.hpp"
#include "resources/CTextManager.hpp"

namespace {

/* the message numbers */
constexpr int MSG_TEXTS = 0;
constexpr int MSG_SOUND = 1;
constexpr int MSG_EVENT = 3;
constexpr int MSG_TOOLTIP = 8;
constexpr int MSG_TOOLTIP_EXT = 9;

constexpr unsigned WORD_MASK = 0xFFFF;             /* the control id (low word of wParam) */
constexpr unsigned BIT16 = 0x10000;                /* bit 16 of a word: the sound 1 (not 0) */
constexpr int CONTROL_NONE = -1;                   /* lParam -1: the empty tooltip */

/* the radio controls 0x4E3 .. 0x4E7 and the buttons 0x4F4 .. 0x4F8 of the dialog (the byte table 0x5681BC of the listing) */
constexpr unsigned CONTROL_RADIO_FIRST = 0x4E3;
constexpr unsigned CONTROL_RADIO_LAST = 0x4E7;
constexpr unsigned CONTROL_BUTTON_FIRST = 0x4F4;
constexpr unsigned CONTROL_BUTTON_LAST = 0x4F8;
/* the selection each radio control stores, by control id - CONTROL_RADIO_FIRST */
constexpr uint32_t RADIO_SELECTION[] = { 0x32, 0x31, 0x2E, 0x2F, 0x30 };
/* the lParam of the logic event each button sends, by control id - CONTROL_BUTTON_FIRST */
constexpr int32_t BUTTON_LPARAM[] = { 0, 5, -5, 1, -1 };
constexpr unsigned EVENT_DIALOG1E = 0x1E1;         /* the logic event of the buttons */

/* the selection of the radio controls (0xA30CB8): stored by msg 3, cleared by the routine 0x567CC0, sent as wParam */
uint32_t &Selection() { return GAME_VAR(uint32_t, 0x00A30CB8); }

/* the byte 0x7941A4: the buttons of the dialog are enabled (set by the refresh 0x567A40); the events are sent only then */
bool ButtonsEnabled() { return GAME_VAR(uint8_t, 0x007941A4) != 0; }

/* the routine 0x567CC0 (cdecl, no arguments; ret 0; not rebuilt): called at its address */
void CallRoutine(uintptr_t address)
{
    reinterpret_cast<void (CC_CDECL *)()>(address)();
}

/* 1 when bit 16 of the word is set, else 0 (the original's shr 0x10 and test cl,1) */
int Bit16(unsigned word)
{
    return (word & BIT16) ? 1 : 0;
}

/* a CEvn_Logic 0x1E1 (wParam the selection, player 0, lParam as given) sent to the event engine */
void SendButtonEvent(int32_t lParam)
{
    engine::CEvn_Logic ev(EVENT_DIALOG1E, Selection(), 0);
    ev.lParam = static_cast<unsigned>(lParam);
    engine::IEventEngine::Current()->SendAMessage(ev);
}

/* the tooltip of the dialog's bottom control: the text of lParam, the empty text for -1 */
void SetTooltipOf(int lParam, bool extended)
{
    const char *text = (lParam == CONTROL_NONE)
        ? engine::IGuiEngine::EmptyText()
        : resources::CTextManager::Current()->GetText(lParam);
    if (extended)
        engine::IGuiEngine::Current()->SetTooltipExt(text);
    else
        engine::IGuiEngine::Current()->SetTooltip(text);
}

} // namespace

/* 0x567D90 (cdecl; dialog 0x1E; see the header comment above for the messages). */
bool CC_CDECL S4R_Dialog1E_MessageProc(int msg, int wParam, int lParam)
{
    if (!engine::IEventEngine::Current())
        return false;
    switch (msg) {
    case MSG_TEXTS:
        CallRoutine(0x00567CC0);
        S4R_RefreshDialog1ERows();
        return true;
    case MSG_SOUND:
        S4R_GuiSound(Bit16((unsigned)lParam));
        return true;
    case MSG_EVENT: {
        const unsigned control = (unsigned)wParam & WORD_MASK;
        if (control >= CONTROL_RADIO_FIRST && control <= CONTROL_RADIO_LAST) {
            Selection() = RADIO_SELECTION[control - CONTROL_RADIO_FIRST];
        } else if (control >= CONTROL_BUTTON_FIRST && control <= CONTROL_BUTTON_LAST) {
            if (ButtonsEnabled())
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
