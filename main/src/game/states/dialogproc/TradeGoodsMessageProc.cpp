/* game/states/dialogproc/TradeGoodsMessageProc.cpp - the message procedure of the dialog 0x35 (0x54FBF0; cdecl: msg, wParam, lParam; returns
 * false only without the event engine (0xA32A10), otherwise true). CGuiEventHandler::ReplacePanel's case 0x0E opens it
 * (OpenDialog(0x35, ...)). Its commands are CEvn_Logic events of type 0x1D1 that carry the selected row (0xA17E4C) as wParam.
 * The key (0xA17E50) chooses the rows that the dialog shows (its meaning is not known; see game/GuiRefreshDialogs.hpp).
 *
 * Messages (GuiEngine2): 0 open: the unnamed helper 0x54F720 runs and control 0x338 is selected in dialog 0x35. 1 hover: GUI
 * sound 1 when bit 16 of wParam is set, else 0. 3 click on the control id (low word of wParam): 0x325..0x32A send the command
 * of the selected row when it is not 0 (see OnClick), 0x338..0x33B choose a key (ShowKey), 0x33D..0x345 select a row (when
 * bit 16 of wParam is set) or clear the selected row; every handled control plays the click sound. 8 and 9 the tooltips
 * (plain and ext; the text id of lParam, -1 is the empty text). All other messages return true.
 */
#include "GuiDialogRecordTables.hpp"
#include "msvc6.h"
#include "resources/GuiSound.hpp"
#include "engine/IEventEngine.hpp"
#include "engine/IGuiEngine.hpp"
#include "game/GuiRefreshDialogs.hpp"
#include "resources/CTextManager.hpp"
#include "engine/GuiDialog.hpp"
#include "game/GuiButton.hpp"

using ::game::ControlWord;
using ::game::GuiButton;

namespace {

/* the dialog and its controls */
constexpr engine::GuiDialog kDialog = engine::GuiDialog::Dialog35;
constexpr int32_t kOpenControl = ControlWord(GuiButton::TradeGoodsBasics);   /* selected when the dialog opens */
constexpr int32_t kRowControl = ControlWord(GuiButton::TradeGoodsSlot1);    /* selected by the key clicks; 0x33D..0x345 are the nine row controls */
constexpr unsigned kFirstRowCtrl = ControlWord(GuiButton::TradeGoodsSlot1);
constexpr unsigned kLastRowCtrl = ControlWord(GuiButton::TradeGoodsSlot9);

/* the key controls 0x338..0x33B and the modes they set: 0x338 key 0 and row 0x16, 0x339 key bit 16 and row 9, 0x33A key 2 or
 * 0 and row 0x12, 0x33B key 3 or 0 and row 0x22 */
constexpr unsigned kFirstKeyCtrl = ControlWord(GuiButton::TradeGoodsBasics);
constexpr unsigned kLastKeyCtrl = ControlWord(GuiButton::TradeGoodsWeapons);

/* the command controls 0x325..0x32A: their command values (lParam) */
constexpr unsigned kFirstCommandCtrl = ControlWord(GuiButton::TradeGoodsConstantly);
constexpr unsigned kLastCommandCtrl = ControlWord(GuiButton::TradeGoodsOneLess);
constexpr int32_t kCommandOfCtrl[6] = {0x64, 0, 5, -5, 1, -1};

/* the type of the command events (CEvn_Logic) of this dialog */
constexpr unsigned kEventDialogCommand = 0x1D1;

/* the GUI sounds: 2 is the click sound that a handled control plays */
constexpr int kSoundClick = 2;

/* the selected row (0xA17E4C) and the key of the rows (0xA17E50): the globals of this dialog (their names are guesses) */

/* a command of the dialog: CEvn_Logic (type 0x1D1, wParam = the selected row, lParam, sender 0), sent to the event engine (the
 * inline events of the original: the extra word is the event engine's current handle, as the constructor sets it) */
void SendCommand(engine::IEventEngine *events, int32_t lParam)
{
    engine::CEvn_Logic ev(kEventDialogCommand, static_cast<unsigned>(::GuiRefreshDialogs::Dialog35SelectedRow()), 0);
    ev.lParam = static_cast<unsigned>(lParam);
    events->SendAMessage(ev);
}

/* a key control: the key is set, the rows of the key are shown (0x54F440), the first row control is selected, the row is set
 * and the counts of the rows are shown (0x54F510) */
void ShowKey(int32_t key, int32_t row)
{
    ::GuiRefreshDialogs::Dialog35Key() = key;
    S4R_RefreshDialog35Rows();
    engine::IGuiEngine::Current()->SelectControl(kDialog, kRowControl, true);
    ::GuiRefreshDialogs::Dialog35SelectedRow() = row;
    S4R_RefreshDialog35Counts();
}

/* the click on a control (0x54FD06): the command controls send only while a row is selected; every handled control plays the click sound */
void OnClick(engine::IEventEngine *events, unsigned wParam)
{
    const unsigned ctrl = wParam & 0xFFFF;
    const bool checked = (wParam & 0x10000) != 0;
    if (ctrl >= kFirstCommandCtrl && ctrl <= kLastCommandCtrl) {
        if (::GuiRefreshDialogs::Dialog35SelectedRow() != 0)
            SendCommand(events, kCommandOfCtrl[ctrl - kFirstCommandCtrl]);
    } else if (ctrl == kFirstKeyCtrl) {
        ShowKey(0, 0x16);
    } else if (ctrl == kFirstKeyCtrl + 1) {
        ShowKey(checked ? 1 : 0, 9);
    } else if (ctrl == kFirstKeyCtrl + 2) {
        ShowKey(checked ? 2 : 0, 0x12);
    } else if (ctrl == kLastKeyCtrl) {
        ShowKey(checked ? 3 : 0, 0x22);
    } else if (ctrl >= kFirstRowCtrl && ctrl <= kLastRowCtrl) {
        if (checked)
            S4R_SelectDialog35Row(static_cast<int32_t>(ctrl));
        else
            ::GuiRefreshDialogs::Dialog35SelectedRow() = 0;
    } else {
        return; /* no sound for the other controls */
    }
    S4R_GuiSound(kSoundClick);
}

/* the text of a tooltip: the text id, or the empty text for -1 */
const char *TooltipText(int32_t textId)
{
    if (textId == -1)
        return engine::IGuiEngine::EmptyText();
    return resources::CTextManager::Current()->GetText(textId);
}

} // namespace

/* 0x54FBF0 (cdecl; dialog 0x35). See the file comment. Hover: the sound is the bit 16 of wParam. */
bool CC_CDECL S4R_TradeGoods_MessageProc(int msg, int wParam, int lParam)
{
    engine::IEventEngine *events = engine::IEventEngine::Current();
    if (!events)
        return false;
    switch (msg) {
    case GUI_EVENT_OPEN:
        /* 0x54F720: fills the 43 records of the dialog's table (GuiDialogRecordTables.cpp) */
        S4R_FillDialog35RecordTable();
        engine::IGuiEngine::Current()->SelectControl(kDialog, kOpenControl, true);
        return true;
    case GUI_EVENT_HOVER:
        S4R_GuiSound((static_cast<unsigned>(wParam) & 0x10000) ? 1 : 0);
        return true;
    case GUI_EVENT_CLICK:
        OnClick(events, static_cast<unsigned>(wParam));
        return true;
    case GUI_EVENT_TOOLTIP:
        engine::IGuiEngine::Current()->SetTooltip(TooltipText(lParam));
        return true;
    case GUI_EVENT_TOOLTIP_EXT:
        engine::IGuiEngine::Current()->SetTooltipExt(TooltipText(lParam));
        return true;
    default:
        return true;
    }
}
