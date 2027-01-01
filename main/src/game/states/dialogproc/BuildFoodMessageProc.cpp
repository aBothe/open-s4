/*
 * game/states/dialogproc/BuildFoodMessageProc.cpp - the message procedure of dialog 0x0B (0x555F30; cdecl: msg, wParam, lParam; returns
 * false without the event engine, true otherwise). The dialog is the sub-panel of the statistic type 28 with sub type 1 (the
 * table kSubPanels of CGuiEventHandler_Panels.cpp). Ported from the listing. The original's exception frame only restores
 * fs:[0] on the way out, and the CEvn records are logic objects built the way the listing does (inline or through the
 * imported constructor, the same fields), so the port has no unwind guard.
 * The keys are the low word of wParam: 0x1AC to 0x1B4, 0x1BE, 0x1C3, 0x1C8 to 0x1CA, 0x7F3, 0xB3C, 0xB3D, 0xB54 and 0xB55.
 *   msg 0: the row records S4R_RefreshDialog11Rows (0x555CA0), then the info row S4R_CInfoPanel_RowDialog11(-1, 1) (0x555E70).
 *   msg 1: the GUI sound of bit 16 of wParam (0 or 1). Note: wParam here, not lParam.
 *   msg 3: the key 0x1CA does nothing while the busy byte 0xA18210 is set; else the logic 0x1B8 with lParam 1 (bit 16 set) or 0.
 *          The other keys: bit 16 of wParam set: the logic 0x1B5 with the key's lParam; clear: the logic 0x191 with lParam 0.
 *   msg 5: the info row of the key (index, blank 0), or the default row (-1, 1). Msg 6 is the default row.
 *   msg 7: lParam 0x10001 picks the logic 0x1E6 with the key's lParam; any other lParam picks the logic 0x1B6 with it.
 *          No pending select flag is set by this dialog.
 *   msg 8 / 9: the tooltip of lParam (the empty text for -1), the plain or the extended one.
 * All other messages return true.
 *
 * Key table (the switches of the listing): key -> lParam of msg 3 and msg 7; key -> info index of msg 5.
 *   0x1AC lParam 0x0C info 1     0x1AE lParam 0x08 info 4     0x1B0 lParam 0x0B info 0     0x1B2 lParam 0x09 info 2
 *   0x1B3 lParam 0x06 info 5     0x1B4 lParam 0x07 info 6     0x1BE lParam 0x05 info 7     0x1C3 lParam 0x0A info 3
 *   0x1C8 lParam 0x24 info 8     0x1C9 lParam 0x25 info 9     0x7F3 lParam 0x23 info 8     0xB3C lParam 0x52 info 9
 *   0xB3D lParam 0x51 info 8     0xB54 lParam 0x26 info 8     0xB55 lParam 0x27 info 9
 *   0x1CA: msg 3 only (the busy case), no info row and no logic of msg 7.
 */
#include "msvc6.h"
#include "game/states/dialogproc/MessageProcs.hpp"
#include "resources/GuiSound.hpp"
#include "engine/IEventEngine.hpp"
#include "engine/IGuiEngine.hpp"
#include "game/GuiRefresh.hpp"
#include "game/GuiRefreshDialog11.hpp"
#include "game/info/CInfoPanel.hpp"
#include "game/states/dialogproc/DialogProcHelpers.hpp"
#include "game/GuiButton.hpp"

using ::game::ControlWord;
using ::game::GuiButton;

using namespace game::states::dialogproc;

namespace {

/* the busy byte of the dialog 0xB row records (0xA18210): set by S4R_RefreshDialog11Rows while it runs */

/* the lParam of msg 7 that picks the logic 0x1E6 (the others pick 0x1B6) */
constexpr unsigned LPARAM_1E6 = 0x10001;

/* the key of the busy case of msg 3 (the logic 0x1B8) */
constexpr unsigned KEY_BUSY = ControlWord(GuiButton::BuildFoodEcoSector);

/* the lParam of the key's logic (msg 3 and msg 7); false for a key outside the table */
bool KeyLParam(unsigned word, unsigned &lParam)
{
    switch (word) {
    case ControlWord(GuiButton::BuildFoodPigRanch): lParam = 0x0C; return true;
    case ControlWord(GuiButton::BuildFoodSlaughterhouse): lParam = 0x08; return true;
    case ControlWord(GuiButton::BuildFoodGrainFarm): lParam = 0x0B; return true;
    case ControlWord(GuiButton::BuildFoodGrainMill): lParam = 0x09; return true;
    case ControlWord(GuiButton::BuildFoodFishermansHut): lParam = 0x06; return true;
    case ControlWord(GuiButton::BuildFoodHuntersHut): lParam = 0x07; return true;
    case ControlWord(GuiButton::BuildFoodWaterworkersHut): lParam = 0x05; return true;
    case ControlWord(GuiButton::BuildFoodBakery): lParam = 0x0A; return true;
    case 0x1C8: lParam = 0x24; return true;
    case 0x1C9: lParam = 0x25; return true;
    case 0x7F3: lParam = 0x23; return true;
    case 0xB3C: lParam = 0x52; return true;
    case 0xB3D: lParam = 0x51; return true;
    case ControlWord(GuiButton::BuildFoodBeekeepersHut): lParam = 0x26; return true;
    case ControlWord(GuiButton::BuildFoodMeadMakersHut): lParam = 0x27; return true;
    default: return false;
    }
}

/* the info index of msg 5 for the key, -1 for the default row (the info row of the key is then (-1, 1)) */
int InfoIndexOfKey(unsigned word)
{
    switch (word) {
    case ControlWord(GuiButton::BuildFoodPigRanch): return 1;
    case ControlWord(GuiButton::BuildFoodSlaughterhouse): return 4;
    case ControlWord(GuiButton::BuildFoodGrainFarm): return 0;
    case ControlWord(GuiButton::BuildFoodGrainMill): return 2;
    case ControlWord(GuiButton::BuildFoodFishermansHut): return 5;
    case ControlWord(GuiButton::BuildFoodHuntersHut): return 6;
    case ControlWord(GuiButton::BuildFoodWaterworkersHut): return 7;
    case ControlWord(GuiButton::BuildFoodBakery): return 3;
    case 0x1C8: return 8;
    case 0x1C9: return 9;
    case 0x7F3: return 8;
    case 0xB3C: return 9;
    case 0xB3D: return 8;
    case ControlWord(GuiButton::BuildFoodBeekeepersHut): return 8;
    case ControlWord(GuiButton::BuildFoodMeadMakersHut): return 9;
    default: return -1;
    }
}

/* msg 5 / 6: the info row of the key, or the default row (-1, 1) */
void InfoRowOfKey(unsigned word)
{
    const int index = InfoIndexOfKey(word);
    if (index < 0)
        S4R_CInfoPanel_RowDialog11(-1, 1);
    else
        S4R_CInfoPanel_RowDialog11(index, 0);
}

} // namespace

/* 0x555F30 (cdecl; dialog 0x0B). See the header comment above for the messages. */
bool CC_CDECL S4R_BuildFood_MessageProc(int msg, int wParam, int lParam)
{
    if (!engine::IEventEngine::Current())
        return false;
    const unsigned w = (unsigned)wParam;
    const unsigned word = w & WORD_MASK;
    const bool bit16 = Bit16(w) != 0;
    switch (msg) {
    case MSG_TEXTS:
        S4R_RefreshDialog11Rows();
        S4R_CInfoPanel_RowDialog11(-1, 1);
        return true;
    case MSG_SOUND:
        S4R_GuiSound(Bit16(w));
        return true;
    case MSG_EVENT: {
        if (word == KEY_BUSY) {
            if (::GuiRefreshDialog11::Byte18210() == 0)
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
        S4R_CInfoPanel_RowDialog11(-1, 1);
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
