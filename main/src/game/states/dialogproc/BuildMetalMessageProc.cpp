/*
 * game/states/dialogproc/BuildMetalMessageProc.cpp - the message procedure of dialog 0x0A (0x557E30; cdecl: msg, wParam, lParam; returns
 * false without the event engine, true otherwise). The dialog is the sub-panel of the statistic type 28 with sub type 2 (the
 * table kSubPanels of CGuiEventHandler_Panels.cpp). Ported from the listing. The original's exception frame only restores
 * fs:[0] on the way out, and the CEvn records are plain or logic objects built the way the listing does, so the port has no
 * unwind guard.
 * The keys are the low word of wParam: 0x1DA, 0x1DC, 0x1DE, 0x1E0, 0x1E1, 0x1E2, 0x1EC, 0x1EF, 0x1F2 and 0xB58.
 *   msg 0: the row records S4R_RefreshDialog10Rows (0x557C60), then the info row S4R_CInfoPanel_RowDialog10(-1, 1) (0x557D70).
 *   msg 1: the GUI sound of bit 16 of wParam (0 or 1). Note: wParam here, not lParam.
 *   msg 3: the key picks the logic (wParam 0, no sound). Bit 16 of wParam set: the logic 0x1B5 with the key's lParam; clear:
 *          the logic 0x191 with lParam 0. The key 0x1EF does nothing while the busy byte 0xA18214 is set; else the logic 0x1B8
 *          with lParam 1 (bit 16 set) or 0.
 *   msg 5: the info row of the key (the key table of the listing, 0x558FA4), or the default row (-1, 1). Msg 6 is the default row.
 *   msg 7: lParam 0x10001 picks the logic 0x1E6 with the key's lParam (the keys 0x1E2 and 0x1EC also set the pending select flag
 *          0xA094F1); any other lParam picks the logic 0x1B6 with the key's lParam (no flags).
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

/* the busy byte of the dialog 0xA row records (0xA18214): set by S4R_RefreshDialog10Rows while it runs */
uint8_t &Dialog10BusyByte()
{
    return ::game::InGameDialogState::Instance().dialog10Busy;
}

/* the lParam of msg 7 that picks the logic 0x1E6 (the others pick 0x1B6) */
constexpr unsigned LPARAM_1E6 = 0x10001;

/* the lParam of the key's logic (msg 3 and msg 7); 0 for a key outside the table */
bool KeyLParam(unsigned word, unsigned &lParam)
{
    if (word == ControlWord(GuiButton::BuildMetalCoalMakersHut)) {
        lParam = 0x19;
        return true;
    }
    switch (word) {
    case ControlWord(GuiButton::BuildMetalIronMine): lParam = 0xF; return true;
    case ControlWord(GuiButton::BuildMetalIronSmeltingWorks): lParam = 0x14; return true;
    case ControlWord(GuiButton::BuildMetalCoalMine): lParam = 0x11; return true;
    case ControlWord(GuiButton::BuildMetalGoldMine): lParam = 0x10; return true;
    case ControlWord(GuiButton::BuildMetalGoldSmeltingWorks): lParam = 0x13; return true;
    case ControlWord(GuiButton::BuildMetalToolsmithsWorks): lParam = 0x15; return true;
    case ControlWord(GuiButton::BuildMetalWeaponsmithsWorks): lParam = 0x16; return true;
    case ControlWord(GuiButton::BuildMetalSulfurMine): lParam = 0x12; return true;
    default: return false;
    }
}

/* msg 5 / 6: the info row of the key (index, blank); the default row is (-1, 1) */
void InfoRowOfKey(unsigned word)
{
    if (word == ControlWord(GuiButton::BuildMetalCoalMakersHut)) {
        S4R_CInfoPanel_RowDialog10(8, 0);
        return;
    }
    switch (word) {
    case ControlWord(GuiButton::BuildMetalIronMine): S4R_CInfoPanel_RowDialog10(0, 0); break;
    case ControlWord(GuiButton::BuildMetalIronSmeltingWorks): S4R_CInfoPanel_RowDialog10(1, 0); break;
    case ControlWord(GuiButton::BuildMetalCoalMine): S4R_CInfoPanel_RowDialog10(2, 0); break;
    case ControlWord(GuiButton::BuildMetalGoldMine): S4R_CInfoPanel_RowDialog10(3, 0); break;
    case ControlWord(GuiButton::BuildMetalGoldSmeltingWorks): S4R_CInfoPanel_RowDialog10(5, 0); break;
    case ControlWord(GuiButton::BuildMetalToolsmithsWorks): S4R_CInfoPanel_RowDialog10(6, 0); break;
    case ControlWord(GuiButton::BuildMetalWeaponsmithsWorks): S4R_CInfoPanel_RowDialog10(7, 0); break;
    case ControlWord(GuiButton::BuildMetalSulfurMine): S4R_CInfoPanel_RowDialog10(4, 0); break;
    default: S4R_CInfoPanel_RowDialog10(-1, 1); break;
    }
}

} // namespace

/* 0x557E30 (cdecl; dialog 0x0A). See the header comment above for the messages. */
bool CC_CDECL S4R_BuildMetal_MessageProc(int msg, int wParam, int lParam)
{
    if (!engine::IEventEngine::Current())
        return false;
    const unsigned w = (unsigned)wParam;
    const unsigned word = w & WORD_MASK;
    const bool bit16 = Bit16(w) != 0;
    switch (msg) {
    case MSG_TEXTS:
        S4R_RefreshDialog10Rows();
        S4R_CInfoPanel_RowDialog10(-1, 1);
        return true;
    case MSG_SOUND:
        S4R_GuiSound(Bit16(w));
        return true;
    case MSG_EVENT: {
        if (word == ControlWord(GuiButton::BuildMetalEcoSector)) {
            if (Dialog10BusyByte() == 0)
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
        S4R_CInfoPanel_RowDialog10(-1, 1);
        return true;
    case 7: {
        unsigned key = 0;
        if (!KeyLParam(word, key))
            return true;
        const bool wide = (unsigned)lParam == LPARAM_1E6;
        if (wide && (word == ControlWord(GuiButton::BuildMetalToolsmithsWorks) || word == ControlWord(GuiButton::BuildMetalWeaponsmithsWorks)))
            PendingSelectFlag() = 1;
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
