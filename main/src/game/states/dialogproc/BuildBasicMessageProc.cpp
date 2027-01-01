/*
 * game/states/dialogproc/BuildBasicMessageProc.cpp - the message procedure of dialog 0x09 (0x554B10; cdecl: msg, wParam, lParam; returns
 * false without the event engine, true otherwise). The dialog is the sub-panel of the statistic type 28 with sub type 0 (the
 * table kSubPanels of CGuiEventHandler_Panels.cpp). Ported from the listing. The original's exception frame only restores
 * fs:[0] on the way out, and the CEvn records are plain logic objects built the way the listing does, so the port has no
 * unwind guard.
 * The keys are the low word of wParam: 0x175, 0x177, 0x179, 0x17B, 0x17D, 0x17E, 0x17F, 0x18A and 0x191.
 *   msg 0: the row records S4R_RefreshDialog9Rows (0x554920), then the info row S4R_CInfoPanel_RowDialog9(-1, 1) (0x554A50).
 *   msg 1: the GUI sound of bit 16 of wParam (0 or 1). Note: wParam here, not lParam.
 *   msg 3: the key 0x18A does nothing while the busy byte 0xA1820C is set; else the logic 0x1B8 with lParam 1 (bit 16 set) or 0.
 *          The other keys: bit 16 of wParam set: the logic 0x1B5 with the key's lParam; clear: the logic 0x191 with lParam 0.
 *   msg 5: the info row of the key (index 0..7, blank 0), or the default row (-1, 1). Msg 6 is the default row.
 *   msg 7: lParam 0x10001 picks the logic 0x1E6 with the key's lParam; any other lParam picks the logic 0x1B6 with it.
 *          No pending select flag is set by this dialog.
 *   msg 8 / 9: the tooltip of lParam (the empty text for -1), the plain or the extended one.
 * All other messages return true.
 *
 * Key table (the byte tables of the listing, key - 0x175 indexes them; the info index and the lParam of each key):
 *   0x175 info 0 lParam 0x03    0x177 info 1 lParam 0x02    0x179 info 2 lParam 0x04    0x17B info 3 lParam 0x01
 *   0x17D info 4 lParam 0x28    0x17E info 5 lParam 0x29    0x17F info 6 lParam 0x2A    0x191 info 7 lParam 0x0E
 *   0x18A: msg 3 only (the busy case), no info row and no logic of msg 7.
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

/* the busy byte of the dialog 9 row records (0xA1820C): set by S4R_RefreshDialog9Rows while it runs */
uint8_t &Dialog9BusyByte()
{
    return ::game::InGameDialogState::Instance().dialog9Busy;
}

/* the lParam of msg 7 that picks the logic 0x1E6 (the others pick 0x1B6) */
constexpr unsigned LPARAM_1E6 = 0x10001;

/* the key of the busy case of msg 3 (the logic 0x1B8) */
constexpr unsigned KEY_BUSY = ControlWord(GuiButton::BuildBasicEcoSector);

/* the lParam of the key's logic (msg 3 and msg 7); false for a key outside the table */
bool KeyLParam(unsigned word, unsigned &lParam)
{
    switch (word) {
    case ControlWord(GuiButton::BuildBasicSawmill): lParam = 0x03; return true;
    case ControlWord(GuiButton::BuildBasicForestersHut): lParam = 0x02; return true;
    case ControlWord(GuiButton::BuildBasicStonecuttersHut): lParam = 0x04; return true;
    case ControlWord(GuiButton::BuildBasicWoodcuttersHut): lParam = 0x01; return true;
    case ControlWord(GuiButton::BuildBasicSmallResidence): lParam = 0x28; return true;
    case ControlWord(GuiButton::BuildBasicMediumResidence): lParam = 0x29; return true;
    case ControlWord(GuiButton::BuildBasicLargeResidence): lParam = 0x2A; return true;
    case ControlWord(GuiButton::BuildBasicStoneMine): lParam = 0x0E; return true;
    default: return false;
    }
}

/* msg 5 / 6: the info row of the key (index, blank 0); the default row is (-1, 1) */
void InfoRowOfKey(unsigned word)
{
    switch (word) {
    case ControlWord(GuiButton::BuildBasicSawmill): S4R_CInfoPanel_RowDialog9(0, 0); break;
    case ControlWord(GuiButton::BuildBasicForestersHut): S4R_CInfoPanel_RowDialog9(1, 0); break;
    case ControlWord(GuiButton::BuildBasicStonecuttersHut): S4R_CInfoPanel_RowDialog9(2, 0); break;
    case ControlWord(GuiButton::BuildBasicWoodcuttersHut): S4R_CInfoPanel_RowDialog9(3, 0); break;
    case ControlWord(GuiButton::BuildBasicSmallResidence): S4R_CInfoPanel_RowDialog9(4, 0); break;
    case ControlWord(GuiButton::BuildBasicMediumResidence): S4R_CInfoPanel_RowDialog9(5, 0); break;
    case ControlWord(GuiButton::BuildBasicLargeResidence): S4R_CInfoPanel_RowDialog9(6, 0); break;
    case ControlWord(GuiButton::BuildBasicStoneMine): S4R_CInfoPanel_RowDialog9(7, 0); break;
    default: S4R_CInfoPanel_RowDialog9(-1, 1); break;
    }
}

} // namespace

/* 0x554B10 (cdecl; dialog 0x09). See the header comment above for the messages. */
bool CC_CDECL S4R_BuildBasic_MessageProc(int msg, int wParam, int lParam)
{
    if (!engine::IEventEngine::Current())
        return false;
    const unsigned w = (unsigned)wParam;
    const unsigned word = w & WORD_MASK;
    const bool bit16 = Bit16(w) != 0;
    switch (msg) {
    case MSG_TEXTS:
        S4R_RefreshDialog9Rows();
        S4R_CInfoPanel_RowDialog9(-1, 1);
        return true;
    case MSG_SOUND:
        S4R_GuiSound(Bit16(w));
        return true;
    case MSG_EVENT: {
        if (word == KEY_BUSY) {
            if (Dialog9BusyByte() == 0)
                SendLogic(0x1B8, 0, bit16 ? 1u : 0u);
            return true;
        }
        unsigned key = 0;
        if (KeyLParam(word, key)) {
            if (bit16)
                SendLogic(0x1B5, 0, key);
            else
                SendLogic(0x191, 0, 0);
        }
        return true;
    }
    case 5:
        InfoRowOfKey(word);
        return true;
    case 6:
        S4R_CInfoPanel_RowDialog9(-1, 1);
        return true;
    case 7: {
        unsigned key = 0;
        if (!KeyLParam(word, key))
            return true;
        const bool wide = (unsigned)lParam == LPARAM_1E6;
        SendLogic(wide ? 0x1E6u : 0x1B6u, 0, key);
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
