/*
 * game/states/dialogproc/BuildMilitaryMessageProc.cpp - the message procedure of dialog 0x0D (0x559330; cdecl: msg, wParam, lParam; returns
 * false without the event engine, true otherwise). The dialog is the sub-panel of the statistic type 28 with sub type 4 (the
 * table kSubPanels of CGuiEventHandler_Panels.cpp). Ported from the listing. The original's exception frame only restores
 * fs:[0] on the way out, and the CEvn records are plain objects, so the port has no unwind guard.
 * The keys of msg 3, 5, 6 and 7 are the low word of wParam from 0x1F9 to 0x20E; the listing's byte tables map the keys
 * 0x1F9, 0x1FB, 0x1FD, 0x1FF, 0x200, 0x201, 0x20D and 0x20E to their cases, the others go to the default.
 *   msg 0: the row records S4R_RefreshDialog13Rows (0x559150), then the info row S4R_CInfoPanel_RowDialog13(-1, 1) (0x559270).
 *   msg 1: the GUI sound of bit 16 of wParam (0 or 1). Note: wParam here, not lParam.
 *   msg 3: the key picks the logic (wParam 0, no sound). Bit 16 of wParam set: the logic of the type 0x1B5 with the case's
 *          lParam; clear: the logic 0x191 with lParam 0. The key 0x211 (not in the table above) is the logic 0x1B8, lParam 1
 *          with bit 16 set else 0, and does nothing while the busy byte 0xA18218 is set.
 *   msg 5 / 6: the info row of the key (msg 5) or the default row (-1, 1) (msg 6 always the default).
 *   msg 7: lParam 0x10001 picks the logic 0x1E6 with the case's lParam (keys 0x1FD and 0x20E also set the pending select flag
 *          0xA094F1); any other lParam picks the logic 0x1B6 with the case's lParam.
 *   msg 8 / 9: the tooltip of lParam (the empty text for -1), the plain or the extended one.
 * All other messages return true.
 */
#include "game/InGameDialogState.hpp"
#include "msvc6.h"
#include "game/states/dialogproc/MessageProcs.hpp"
#include "resources/GuiSound.hpp"
#include "engine/IEventEngine.hpp"
#include "engine/IGuiEngine.hpp"
#include "game/GuiRefresh.hpp"
#include "game/GuiRefreshDialogs.hpp"
#include "game/info/CInfoPanel.hpp"
#include "game/states/dialogproc/DialogProcHelpers.hpp"
#include "game/GuiButton.hpp"

using ::game::ControlWord;
using ::game::GuiButton;

using namespace game::states::dialogproc;

namespace {

/* the busy byte of the dialog 0xD row records (0xA18218): set by S4R_RefreshDialog13Rows while it runs */
uint8_t &Dialog13BusyByte()
{
    return ::game::InGameDialogState::Instance().dialog13Busy;
}

/* the lParam of msg 7 that picks the logic 0x1E6 (the others pick 0x1B6) */
constexpr unsigned LPARAM_1E6 = 0x10001;

/* the info row of msg 5 / 6 for the key (the key of the byte table, -1 for the default) */
void InfoRowOfKey(unsigned word)
{
    switch (word) {
    case ControlWord(GuiButton::BuildMilitarySmallTower): S4R_CInfoPanel_RowDialog13(1, 0); break;
    case ControlWord(GuiButton::BuildMilitaryCastle): S4R_CInfoPanel_RowDialog13(4, 0); break;
    case ControlWord(GuiButton::BuildMilitaryBarracks): S4R_CInfoPanel_RowDialog13(0, 0); break;
    case ControlWord(GuiButton::BuildMilitaryLargeTower): S4R_CInfoPanel_RowDialog13(2, 0); break;
    case 0x200: S4R_CInfoPanel_RowDialog13(9, 0); break;
    case ControlWord(GuiButton::BuildMilitaryHealersQuarters): S4R_CInfoPanel_RowDialog13(5, 0); break;
    case ControlWord(GuiButton::BuildMilitaryLookoutTower): S4R_CInfoPanel_RowDialog13(3, 0); break;
    case ControlWord(GuiButton::BuildMilitaryVehicleHall): S4R_CInfoPanel_RowDialog13(6, 0); break;
    default: S4R_CInfoPanel_RowDialog13(-1, 1); break;
    }
}

/* msg 3: the logic of the case: type typeSet with lParam when bit 16 is set, else the logic 0x191 with lParam 0 */
void SendEventOfKey(unsigned word, bool bit16)
{
    unsigned lParam = 0;
    switch (word) {
    case ControlWord(GuiButton::BuildMilitarySmallTower): lParam = 0x2E; break;
    case ControlWord(GuiButton::BuildMilitaryCastle): lParam = 0x30; break;
    case ControlWord(GuiButton::BuildMilitaryBarracks): lParam = 0x18; break;
    case ControlWord(GuiButton::BuildMilitaryLargeTower): lParam = 0x2F; break;
    case 0x200: lParam = 0x1C; break;
    case ControlWord(GuiButton::BuildMilitaryHealersQuarters): lParam = 0x1B; break;
    case ControlWord(GuiButton::BuildMilitaryLookoutTower): lParam = 0x2D; break;
    case ControlWord(GuiButton::BuildMilitaryVehicleHall): lParam = 0x17; break;
    default: return;
    }
    if (bit16)
        SendLogic(0x1B5, 0, lParam);
    else
        SendLogic(0x191, 0, 0);
}

/* msg 7: the logic of the key with lParam 0x10001 (0x1E6) or another (0x1B6); the keys 0x1FD and 0x20E set the pending flag */
void SendLogicOfKey(unsigned word, bool wide)
{
    unsigned lParam = 0;
    switch (word) {
    case ControlWord(GuiButton::BuildMilitarySmallTower): lParam = 0x2E; break;
    case ControlWord(GuiButton::BuildMilitaryCastle): lParam = 0x30; break;
    case ControlWord(GuiButton::BuildMilitaryBarracks): lParam = 0x18; break;
    case ControlWord(GuiButton::BuildMilitaryLargeTower): lParam = 0x2F; break;
    case 0x200: lParam = 0x1C; break;
    case ControlWord(GuiButton::BuildMilitaryHealersQuarters): lParam = 0x1B; break;
    case ControlWord(GuiButton::BuildMilitaryLookoutTower): lParam = 0x2D; break;
    case ControlWord(GuiButton::BuildMilitaryVehicleHall): lParam = 0x17; break;
    default: return;
    }
    if (wide && (word == ControlWord(GuiButton::BuildMilitaryBarracks) || word == ControlWord(GuiButton::BuildMilitaryVehicleHall)))
        PendingSelectFlag() = 1;
    SendLogic(wide ? 0x1E6u : 0x1B6u, 0, lParam);
}

} // namespace

/* 0x559330 (cdecl; dialog 0x0D). See the header comment above for the messages. */
bool CC_CDECL S4R_BuildMilitary_MessageProc(int msg, int wParam, int lParam)
{
    if (!engine::IEventEngine::Current())
        return false;
    const unsigned w = (unsigned)wParam;
    const unsigned word = w & WORD_MASK;
    switch (msg) {
    case MSG_TEXTS:
        S4R_RefreshDialog13Rows();
        S4R_CInfoPanel_RowDialog13(-1, 1);
        return true;
    case MSG_SOUND:
        S4R_GuiSound(Bit16(w));
        return true;
    case MSG_EVENT:
        if (word == ControlWord(GuiButton::BuildMilitaryEcoSector)) {
            /* the key 0x211: the logic 0x1B8 with lParam 1 (bit 16 set) or 0, only while the busy byte is clear */
            if (Dialog13BusyByte() == 0)
                SendLogic(0x1B8, 0, Bit16(w) ? 1u : 0u);
        } else {
            SendEventOfKey(word, Bit16(w) != 0);
        }
        return true;
    case 5:
        InfoRowOfKey(word);
        return true;
    case 6:
        S4R_CInfoPanel_RowDialog13(-1, 1);
        return true;
    case 7:
        SendLogicOfKey(word, (unsigned)lParam == LPARAM_1E6);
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
