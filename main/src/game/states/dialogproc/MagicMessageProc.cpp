/*
 * game/states/dialogproc/MagicMessageProc.cpp - the message procedure of dialog 0x38 (0x5524F0; cdecl: msg, wParam, lParam; returns
 * false without the event engine, true otherwise). Ported from the listing. The original's exception frame only restores fs:[0]
 * on the way out, and the CEvn_Logic records are plain stack objects with no unwinding, so the port has no unwind guard.
 *   msg 0: the texts of the dialog (S4R_RefreshDialog38Texts).
 *   msg 1: the GUI sound of bit 16 of wParam (0 or 1).
 *   msg 3: the controls 0x3A4 .. 0x3AB send the logic event 0x1DA with wParam = the control - 0x3A4 when bit 16 of wParam is set,
 *          else wParam -1, and lParam 0; then the GUI sound 0. Controls 0x3A4 .. 0x3A9 with bit 16 set and 0x3A4 .. 0x3A8 without
 *          it use the imported constructor (see SendControlEvent). Other controls send nothing and play no sound.
 *   msg 8 / 9: the tooltip of lParam (the empty text for -1), the plain or the extended one.
 * All other messages return true.
 */
#include "msvc6.h"
#include "resources/GuiSound.hpp"
#include "engine/IEventEngine.hpp"
#include "game/GuiRefreshDialog38.hpp"
#include "game/states/dialogproc/DialogProcHelpers.hpp"
#include "game/GuiButton.hpp"

using ::game::ControlWord;
using ::game::GuiButton;

using namespace game::states::dialogproc;

namespace {

constexpr unsigned CONTROL_FIRST = ControlWord(GuiButton::MagicGodlyGift);          /* the controls of msg 3: 0x3A4 .. 0x3AB */
constexpr unsigned CONTROL_LAST = ControlWord(GuiButton::MagicThorsHammer);
constexpr unsigned EVENT_CONTROL = 0x1DA;          /* the logic event of the controls */
constexpr unsigned VALUE_NONE = 0xFFFFFFFF;        /* wParam -1 of the controls without bit 16 */
constexpr unsigned IMPORTED_LAST = 4;              /* controls 0 .. 4 always, control 5 with bit 16: the imported constructor */

/* the logic event of a control (case = control - 0x3A4); the case is wParam when bit 16 of wParam is set, else -1 */
void SendControlEvent(unsigned caseIndex, bool bit16)
{
    const unsigned value = bit16 ? caseIndex : VALUE_NONE;
    const bool imported = (caseIndex <= IMPORTED_LAST) || (caseIndex == 5 && bit16);
    if (imported)
        SendLogicImported(EVENT_CONTROL, value, 0);
    else
        SendLogic(EVENT_CONTROL, value, 0);
}

} // namespace

/* 0x5524F0 (cdecl; dialog 0x38; see the header comment above for the messages). */
bool CC_CDECL S4R_Magic_MessageProc(int msg, int wParam, int lParam)
{
    if (!engine::IEventEngine::Current())
        return false;
    const unsigned control = (unsigned)wParam & WORD_MASK;
    switch (msg) {
    case MSG_TEXTS:
        S4R_RefreshDialog38Texts();
        return true;
    case MSG_SOUND:
        S4R_GuiSound(Bit16((unsigned)wParam));
        return true;
    case MSG_EVENT:
        if (control >= CONTROL_FIRST && control <= CONTROL_LAST) {
            SendControlEvent(control - CONTROL_FIRST, Bit16((unsigned)wParam) != 0);
            S4R_GuiSound(0);
        }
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
