/*
 * game/states/dialogproc/MainMessageProc.cpp - the message procedure that CStateGame::SetupGui gives the GUI engine for the
 * initial dialog 0 (0x563590; cdecl: msg, wParam, lParam; returns false without the event engine, true otherwise). Ported
 * from the listing. The original's exception frame only restores fs:[0]; the events of the body are temporaries that need no
 * unwinding, so the port has no unwind guard.
 *   msg 0: the flag byte 0xA30C94 and the flag word 0xA30C90 are cleared. (The helper 0x563580 it calls is a bare ret.)
 *   msg 1: the GUI sound 1 when bit 16 of wParam is set, else 0.
 *   msg 2: the tail (below).
 *   msg 3: the low word of wParam is the control (0x25E..0x269):
 *          0x25E..0x263 open the dialogs 3..8 (OpenDialogCase): the sound 1, the logic events 0x192 and 0x1CC, the event 0x260
 *                 (a logic event for 0x25E, a plain one for the others), CloseDialog28, OpenDialog, dialog28 = the dialog.
 *                 Nothing happens when the dialog is open already at dialog28.
 *          0x266, 0x267, 0x268, 0x269: the flag bit 1, 4, 2, 8 of 0xA30C90 is set (bit 16 of wParam) or cleared, unless the
 *                 byte 0xA30C94 is set; then the sound 2 and the event 0x6A with the new flags as wParam.
 *          anything else goes to the tail.
 *   tail: the event 0x12 with wParam 0 and lParam = the lParam of the message, when the low word of wParam is 0x265.
 *   msg 8 / 9: the tooltip of lParam (the empty text for -1), the plain or the extended one.
 *   msg 4..7 return true at once.
 */
#include "game/InGameDialogState.hpp"
#include "msvc6.h"
#include "game/states/CStateGame_Run.hpp"
#include "game/states/dialogproc/MessageProcs.hpp"
#include "resources/GuiSound.hpp"
#include "CGuiEventHandler.hpp"
#include "engine/IEventEngine.hpp"
#include "engine/IGuiEngine.hpp"
#include "game/states/dialogproc/DialogProcHelpers.hpp"
#include "game/states/dialogproc/InGameDialogProcs.hpp"
#include "engine/GuiDialog.hpp"
#include "game/GuiButton.hpp"

using ::game::ControlWord;
using ::game::GuiButton;

using namespace game::states::dialogproc;

namespace {

constexpr int SOUND_ON = 1;                        /* the GUI sound 1 of the dialog switch and of msg 1 */
constexpr unsigned CONTROL_REPLY = 0x265;          /* sends the event 0x12 with lParam */

constexpr unsigned EVENT_LOGIC_FIRST = 0x192;      /* the logic events opened before every dialog */
constexpr unsigned EVENT_LOGIC_SECOND = 0x1CC;
constexpr unsigned EVENT_DIALOG_PLAIN = 0x260;     /* the plain event (or logic event for dialog 3) after the logic events */
constexpr unsigned EVENT_FLAGS = 0x6A;             /* sent by the four flag controls, wParam = the flag word */
constexpr unsigned EVENT_REPLY = 0x12;             /* sent by control 0x265, lParam = the message's lParam */

/* the flag byte (0xA30C94: set while the flags are blocked) and the flag word (0xA30C90) of the four flag controls */
uint8_t &FlagsBlocked() { return ::game::InGameDialogState::Instance().dialog0Blocked; }

/* the dialog switch of 0x25E..0x263: nothing when the dialog is open already; the events are the same for every dialog,
 * except that the event 0x260 of dialog 3 is a logic event (the listing builds it with the logic vtable) */
void OpenDialogCase(engine::GuiDialog dialog, GuiDialogProc proc, bool logicPlain)
{
    if (CGuiEventHandler::Current()->dialog28 == dialog)
        return;
    S4R_GuiSound(SOUND_ON);
    SendLogic(EVENT_LOGIC_FIRST, 0, 0);
    SendLogic(EVENT_LOGIC_SECOND, 0, 0);
    if (logicPlain)
        SendLogic(EVENT_DIALOG_PLAIN, 0, 0);
    else
        SendPlainEvent(EVENT_DIALOG_PLAIN);
    CGuiEventHandler::CloseDialog28();
    engine::IGuiEngine::Current()->OpenDialog(dialog, proc);
    CGuiEventHandler::Current()->dialog28 = dialog;
}

/* the flag controls 0x266..0x269: the bit is set or cleared by bit 16 of wParam; the click sound; the event with the new word */
void SetFlagCase(unsigned wParam, uint32_t bit)
{
    if (FlagsBlocked() != 0)
        return;
    if ((static_cast<unsigned>(wParam) & 0x10000) != 0)
        ::CGuiEventHandler::MenuButtonFlags() |= bit;
    else
        ::CGuiEventHandler::MenuButtonFlags() &= ~bit;
    S4R_GuiSound(SOUND_CLICK);
    engine::CEvn_Event ev(EVENT_FLAGS, ::CGuiEventHandler::MenuButtonFlags(), 0);
    engine::IEventEngine::Current()->SendAMessage(ev);
}

/* the tail of the procedure: control 0x265 sends the event 0x12 with the message's lParam; every other id does nothing */
void ReplyTail(unsigned control, int lParam)
{
    if (control != CONTROL_REPLY)
        return;
    engine::CEvn_Event ev(EVENT_REPLY, 0, (unsigned)lParam);
    engine::IEventEngine::Current()->SendAMessage(ev);
}

} // namespace

/* 0x563590 (cdecl; the initial dialog 0 of the in-game GUI; see the header comment above for the messages). */
bool CC_CDECL S4R_Main_MessageProc(int msg, int wParam, int lParam)
{
    if (!engine::IEventEngine::Current())
        return false;
    const unsigned control = (unsigned)wParam & WORD_MASK;
    switch (msg) {
    case MSG_TEXTS:                                 /* msg 0 */
        FlagsBlocked() = 0;
        ::CGuiEventHandler::MenuButtonFlags() = 0;
        return true;
    case MSG_SOUND:                                 /* msg 1 */
        S4R_GuiSound(Bit16((unsigned)wParam));
        return true;
    case 2:
        ReplyTail(control, lParam);
        return true;
    case MSG_EVENT:                                 /* msg 3 */
        switch (control) {
        case ControlWord(GuiButton::MainBuildMenu): OpenDialogCase(engine::GuiDialog::Dialog03, S4R_BuildTab_MessageProc, true); break;
        case ControlWord(GuiButton::MainSettlers): OpenDialogCase(engine::GuiDialog::Dialog04, S4R_SettlersTab_MessageProc, false); break;
        case ControlWord(GuiButton::MainProduction): OpenDialogCase(engine::GuiDialog::Dialog05, S4R_ProductionTab_MessageProc, false); break;
        case ControlWord(GuiButton::MainStatistics): OpenDialogCase(engine::GuiDialog::Dialog06, S4R_StatisticsTab_MessageProc, false); break;
        case ControlWord(GuiButton::MainOptions): OpenDialogCase(engine::GuiDialog::Dialog07, S4R_OptionsTab_MessageProc, false); break;
        case ControlWord(GuiButton::MainExtras): OpenDialogCase(engine::GuiDialog::Dialog08, S4R_ExtrasDialogProc, false); break;
        case ControlWord(GuiButton::MainShowBuildings): SetFlagCase((unsigned)wParam, 1); break;
        case ControlWord(GuiButton::MainShowSettlers): SetFlagCase((unsigned)wParam, 4); break;
        case ControlWord(GuiButton::MainShowWarriors): SetFlagCase((unsigned)wParam, 2); break;
        case ControlWord(GuiButton::MainShowSectorColors): SetFlagCase((unsigned)wParam, 8); break;
        default:
            ReplyTail(control, lParam);
            break;
        }
        return true;
    case MSG_TOOLTIP:                               /* msg 8 */
        SetTooltipOf(lParam, false);
        return true;
    case MSG_TOOLTIP_EXT:                           /* msg 9 */
        SetTooltipOf(lParam, true);
        return true;
    default:
        return true;
    }
}
