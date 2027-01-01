/*
 * game/states/Dialog11MessageProc.cpp - the message procedure of dialog 0x11 (0x52A760; cdecl: msg, wParam, lParam; returns
 * false without the event engine, true otherwise). The dialog is the trade statistic panel of object type 5. Ported from the
 * listing. The original's exception frame only restores fs:[0] on the way out. The CEvn_Logic records are plain stack objects
 * without destructor work, so the port has no unwind guard.
 *   msg 0: the flags 0xA094E4, 0xA094E7 and 0xA094E8 are cleared, then the refresh S4R_RefreshTradeStatPanel (0x52A450) runs.
 *   msg 1: the GUI sound of bit 16 of lParam (0 or 1).
 *   msg 3: the low word of wParam (0x401 to 0x425) picks the event; the events send a logic with sender 0, then the GUI sound 2:
 *          0x401 logic 0x198; 0x402 logic 0x194.
 *          0x403 (while the busy flag 0xA094E4 is zero) logic 0x196 with lParam 0 when bit 16 of wParam is set, else lParam 1.
 *          0x421: bit 16 set: when flag 0xA094E7 is set, SelectControl(0x11, 0x424, false); then logic 0x1C8, flag 0xA094E8 = 1.
 *                 bit 16 clear: logic 0x1CC, then the plain event 0x260, flag 0xA094E8 = 0.
 *          0x424: bit 16 set: when flag 0xA094E8 is set, SelectControl(0x11, 0x421, false); then logic 0x1C7, flag 0xA094E7 = 1.
 *                 bit 16 clear: logic 0x1CC, then the plain event 0x260, flag 0xA094E7 = 0.
 *          0x425: the sound 2 first, then logic 0x199 (no second sound).
 *          The other words do nothing.
 *   msg 8 / 9: the tooltip of lParam (the empty text for -1), the plain or the extended one.
 * All other messages return true.
 */
#include "s4.h"
#include "engine/IEventEngine.hpp"
#include "engine/IGuiEngine.hpp"
#include "resources/CTextManager.hpp"
#include "game/GuiRefreshTradeStats.hpp"
#include "game/states/DialogProcHelpers.hpp"
#include "engine/GuiDialog.hpp"

using namespace game::states::dialogproc;

namespace {

/* the dialog of the panel and the words of its controls and events */
constexpr engine::GuiDialog DIALOG_TRADE = engine::GuiDialog::Dialog11;
constexpr unsigned WORD_FIRST = 0x401;
constexpr unsigned WORD_LAST = 0x425;
constexpr unsigned WORD_EVENT_0 = 0x401;          /* logic 0x198 */
constexpr unsigned WORD_EVENT_1 = 0x402;          /* logic 0x194 */
constexpr unsigned WORD_EVENT_BUSY = 0x403;       /* logic 0x196, gated by the busy flag */
constexpr unsigned WORD_TOGGLE_421 = 0x421;       /* the toggle with the control 0x424 */
constexpr unsigned WORD_TOGGLE_424 = 0x424;       /* the toggle with the control 0x421 */
constexpr unsigned WORD_EVENT_425 = 0x425;        /* logic 0x199 */
constexpr unsigned CONTROL_421 = 0x421;
constexpr unsigned CONTROL_424 = 0x424;
constexpr int PLAIN_EVENT_AFTER_1CC = 0x260;      /* EVENT_PLAIN_AFTER_1CC of the header */

/* the flags of the dialog (bytes; the names are guesses from their writes and reads) */
uint8_t &FlagE7() { static uint8_t value{}; return value; }        /* set by the 0x424 toggle on, read by 0x421 */
uint8_t &FlagE8() { static uint8_t value{}; return value; }        /* set by the 0x421 toggle on, read by 0x424 */

/* the GUI selection of a control of this dialog (SelectControl(0x11, control, select)) */
void SelectTradeControl(unsigned control, bool select)
{
    engine::IGuiEngine::Current()->SelectControl(DIALOG_TRADE, static_cast<int>(control), select);
}

/* the bit 16 set case of a toggle (word 0x421 with other = control 0x424, or word 0x424 with other = control 0x421): when the
   other flag is set, the other control is deselected; then the logic of the set case is sent, this flag is raised, and the
   GUI sound 2 follows. The clear case is ToggleClear. */
void ToggleSet(unsigned otherControl, uint8_t &otherFlag, uint8_t &ownFlag, unsigned logicType)
{
    if (otherFlag != 0)
        SelectTradeControl(otherControl, false);
    SendLogic(logicType, 0, 0);
    ownFlag = 1;
    S4R_GuiSound(SOUND_CLICK);
}

void ToggleClear(uint8_t &ownFlag)
{
    SendLogic(0x1CC, 0, 0);
    SendPlainEvent(PLAIN_EVENT_AFTER_1CC);
    ownFlag = 0;
    S4R_GuiSound(SOUND_CLICK);
}

} // namespace

/* 0x52A760 (cdecl; dialog 0x11, the trade statistic panel). See the header comment above for the messages. */
bool CC_CDECL S4R_Dialog11_MessageProc(int msg, int wParam, int lParam)
{
    if (!engine::IEventEngine::Current())
        return false;
    switch (msg) {
    case MSG_TEXTS:
        ::GuiRefreshTradeStats::TradeStatsBusyFlag() = 0;
        FlagE8() = 0;
        FlagE7() = 0;
        S4R_RefreshTradeStatPanel();
        return true;
    case MSG_SOUND:
        S4R_GuiSound(Bit16((unsigned)lParam));
        return true;
    case MSG_EVENT: {
        const unsigned word = (unsigned)wParam & WORD_MASK;
        if (word < WORD_FIRST || word > WORD_LAST)
            return true;
        switch (word) {
        case WORD_EVENT_0: SendLogicThenSound(0x198, 0, 0); break;
        case WORD_EVENT_1: SendLogicThenSound(0x194, 0, 0); break;
        case WORD_EVENT_BUSY:
            if (::GuiRefreshTradeStats::TradeStatsBusyFlag() != 0)
                break;
            SendLogicThenSound(0x196, 0, Bit16((unsigned)wParam) ? 0u : 1u);
            break;
        case WORD_TOGGLE_421:
            if (Bit16((unsigned)wParam))
                ToggleSet(CONTROL_424, FlagE7(), FlagE8(), 0x1C8);
            else
                ToggleClear(FlagE8());
            break;
        case WORD_TOGGLE_424:
            if (Bit16((unsigned)wParam))
                ToggleSet(CONTROL_421, FlagE8(), FlagE7(), 0x1C7);
            else
                ToggleClear(FlagE7());
            break;
        case WORD_EVENT_425:
            S4R_GuiSound(SOUND_CLICK);
            SendLogic(0x199, 0, 0);
            break;
        default:
            break;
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
