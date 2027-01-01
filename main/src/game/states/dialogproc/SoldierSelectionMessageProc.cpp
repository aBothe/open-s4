/*
 * game/states/dialogproc/SoldierSelectionMessageProc.cpp - the message procedure of dialog 0x2D (0x52D400; cdecl: msg, wParam, lParam; returns
 * false without the event engine, true otherwise). The dialog is the panel of object type 18 (percent rows, the controls 0x5A0
 * and 0x5A4 are two toggles). Ported from the listing. The original's exception frame only restores fs:[0] on the way out. The
 * CEvn_Logic records are plain stack objects without destructor work, so the port has no unwind guard.
 *   msg 0: the text of control 0x579 is set to the text 0x375, the flags 0xA094FF and 0xA094FC are cleared, 0xA09500 is set,
 *          then the refresh S4R_RefreshDialog2DPanel (0x52D170) runs.
 *   msg 1: the GUI sound of bit 16 of lParam (0 or 1).
 *   msg 3: the low word of wParam (0x59D to 0x5A4) picks the event; the events send a logic, then the GUI sound 2:
 *          0x59D logic 0x19F with wParam = bit 2 of lParam, lParam 0; 0x59E logic 0x19E; 0x59F logic 0x19C (both lParam 0).
 *          The logics 0x59D to 0x59F carry the local player (0x7D2080) as their sender; the others have sender 0.
 *          0x5A0: bit 16 set: when flag 0xA094FF is set, SelectControl(0x2D, 0x5A4, false); then logic 0x1C2, flag 0xA094FC = 1.
 *                 bit 16 clear: logic 0x1CC, then the plain event 0x260, flag 0xA094FC = 0.
 *          0x5A4: bit 16 set: when flag 0xA094FC is set, SelectControl(0x2D, 0x5A0, false); then logic 0x1C1, flag 0xA094FF = 1.
 *                 bit 16 clear: logic 0x1CC, then the plain event 0x260, flag 0xA094FF = 0.
 *          The other words do nothing.
 *   msg 8 / 9: the tooltip of lParam (the empty text for -1), the plain or the extended one.
 * All other messages return true.
 */
#include "msvc6.h"
#include "game/states/dialogproc/MessageProcs.hpp"
#include "resources/GuiSound.hpp"
#include "engine/IEventEngine.hpp"
#include "engine/IGuiEngine.hpp"
#include "resources/CTextManager.hpp"
#include "game/CPlayerManager.hpp"
#include "game/GuiRefreshDialog2DPanel.hpp"
#include "game/states/dialogproc/DialogProcHelpers.hpp"
#include "engine/GuiDialog.hpp"
#include "game/GuiButton.hpp"

using ::game::ControlWord;
using ::game::GuiButton;

using namespace game::states::dialogproc;

namespace {

/* the dialog, its texts and controls */
constexpr engine::GuiDialog DIALOG_2D = engine::GuiDialog::Dialog2D;
constexpr int CONTROL_TEXT = 0x579;               /* the control of the text 0x375 (set by msg 0) */
constexpr int TEXT_ID = 0x375;
constexpr unsigned CONTROL_5A0 = ControlWord(GuiButton::SoldierSelectionSidebarGroups);
constexpr unsigned CONTROL_5A4 = ControlWord(GuiButton::SoldierSelectionSidebarMagic);
constexpr unsigned WORD_FIRST = ControlWord(GuiButton::SoldierSelectionSelectWounded);
constexpr unsigned WORD_LAST = ControlWord(GuiButton::SoldierSelectionSidebarMagic);
constexpr unsigned WORD_EVENT_19F = ControlWord(GuiButton::SoldierSelectionSelectWounded);        /* logic 0x19F, wParam from bit 2 of lParam, sent by the local player */
constexpr unsigned WORD_EVENT_19E = ControlWord(GuiButton::SoldierSelectionPatrol);        /* logic 0x19E, sent by the local player */
constexpr unsigned WORD_EVENT_19C = ControlWord(GuiButton::SoldierSelectionHoldPosition);        /* logic 0x19C, sent by the local player */
constexpr unsigned WORD_TOGGLE_5A0 = ControlWord(GuiButton::SoldierSelectionSidebarGroups);
constexpr unsigned WORD_TOGGLE_5A4 = ControlWord(GuiButton::SoldierSelectionSidebarMagic);
constexpr int PLAIN_EVENT_AFTER_1CC = 0x260;      /* EVENT_PLAIN_AFTER_1CC of the header */

/* the flags of the dialog (bytes): 0xA094FF is the pending flag, 0xA09500 the row select flag (both named in
   GuiRefreshDialog2DPanel.cpp), 0xA094FC the flag of the toggle 0x5A0 (a guess from its writes) */
uint8_t &Flag5A0() { static uint8_t value{}; return value; }

/* the local player (0x7D2080), the sender of the three logics of the rows */
uint8_t LocalPlayerByte() { return static_cast<uint8_t>(game::CPlayerManager::LocalPlayer()); }

/* a CEvn_Logic of the type with wParam and lParam, sent by the player, then sent to the event engine (no sound) */
void SendLogicAsPlayer(unsigned type, unsigned wParam, unsigned lParam, uint8_t player)
{
    engine::CEvn_Logic ev(type, wParam, player);
    ev.lParam = lParam;
    engine::IEventEngine::Current()->SendAMessage(ev);
}

/* the bit 16 set case of a toggle: when the other flag is set, the other control is deselected; then the logic, the flag of
   this toggle is raised and the GUI sound 2 follows */
void ToggleSet(unsigned otherControl, uint8_t &otherFlag, uint8_t &ownFlag, unsigned logicType)
{
    if (otherFlag != 0)
        engine::IGuiEngine::Current()->SelectControl(DIALOG_2D, static_cast<int>(otherControl), false);
    SendLogic(logicType, 0, 0);
    ownFlag = 1;
    S4R_GuiSound(SOUND_CLICK);
}

/* the bit 16 clear case of a toggle: the logic 0x1CC, the plain event 0x260, this flag is cleared and the sound 2 follows */
void ToggleClear(uint8_t &ownFlag)
{
    SendLogic(0x1CC, 0, 0);
    SendPlainEvent(PLAIN_EVENT_AFTER_1CC);
    ownFlag = 0;
    S4R_GuiSound(SOUND_CLICK);
}

} // namespace

/* 0x52D400 (cdecl; dialog 0x2D, the percent panel of object type 18). See the header comment above for the messages. */
bool CC_CDECL S4R_SoldierSelection_MessageProc(int msg, int wParam, int lParam)
{
    if (!engine::IEventEngine::Current())
        return false;
    switch (msg) {
    case MSG_TEXTS: {
        const char *text = resources::CTextManager::Current()->GetText(TEXT_ID);
        engine::IGuiEngine::Current()->SetText(DIALOG_2D, CONTROL_TEXT, text);
        ::GuiRefreshDialog2DPanel::PendingMessageFlag() = 0;
        Flag5A0() = 0;
        ::GuiRefreshDialog2DPanel::RowSelectFlag() = 1;
        S4R_RefreshDialog2DPanel();
        return true;
    }
    case MSG_SOUND:
        S4R_GuiSound(Bit16((unsigned)lParam));
        return true;
    case MSG_EVENT: {
        const unsigned word = (unsigned)wParam & WORD_MASK;
        if (word < WORD_FIRST || word > WORD_LAST)
            return true;
        const uint8_t player = LocalPlayerByte();
        switch (word) {
        case WORD_EVENT_19F:
            SendLogicAsPlayer(0x19F, ((unsigned)lParam >> 2) & 1u, 0, player);
            S4R_GuiSound(SOUND_CLICK);
            break;
        case WORD_EVENT_19E:
            SendLogicAsPlayer(0x19E, 0, 0, player);
            S4R_GuiSound(SOUND_CLICK);
            break;
        case WORD_EVENT_19C:
            SendLogicAsPlayer(0x19C, 0, 0, player);
            S4R_GuiSound(SOUND_CLICK);
            break;
        case WORD_TOGGLE_5A0:
            if (Bit16((unsigned)wParam))
                ToggleSet(CONTROL_5A4, ::GuiRefreshDialog2DPanel::PendingMessageFlag(), Flag5A0(), 0x1C2);
            else
                ToggleClear(Flag5A0());
            break;
        case WORD_TOGGLE_5A4:
            if (Bit16((unsigned)wParam))
                ToggleSet(CONTROL_5A0, Flag5A0(), ::GuiRefreshDialog2DPanel::PendingMessageFlag(), 0x1C1);
            else
                ToggleClear(::GuiRefreshDialog2DPanel::PendingMessageFlag());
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
