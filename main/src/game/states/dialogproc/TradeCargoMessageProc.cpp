/* game/states/dialogproc/TradeCargoMessageProc.cpp - the message procedure of the dialog 0x36 (0x550B40; cdecl: msg, wParam, lParam; returns
 * false only without the event engine (0xA32A10), otherwise true). CGuiEventHandler::ReplacePanel's case 0x0D opens it
 * (OpenDialog(0x36, ...)). Its commands are CEvn_Logic events of type 0x1E3: wParam is the control's number 1 or 2..8 and lParam
 * the checked bit. The key (0xA18130) selects the rows of the dialog; the busy flag (0xA18128) stops the commands while the
 * refresh of the flags runs (see game/GuiRefreshDialog36Flags.hpp).
 *
 * Messages (GuiEngine2): 0 open: the table fill 0x5505D0 runs and control 0x34A is selected in dialog 0x36. 1 hover: GUI
 * sound 1 when bit 16 of lParam is set, else 0 (the original reads lParam here, while the other dialogs read wParam). 3 click on
 * the control id (low word of wParam): see OnClick. 8 and 9 the tooltips (plain and ext; the text id of lParam, -1 is the
 * empty text). All other messages return true.
 */
#include "GuiDialogRecordTables.hpp"
#include "msvc6.h"
#include "resources/GuiSound.hpp"
#include "engine/IEventEngine.hpp"
#include "engine/IGuiEngine.hpp"
#include "game/GuiRefreshDialog36Flags.hpp"
#include "game/GuiRefreshDialogs.hpp"
#include "resources/CTextManager.hpp"
#include "engine/GuiDialog.hpp"
#include "game/GuiButton.hpp"

using ::game::ControlWord;
using ::game::GuiButton;

namespace {

/* the dialog and the control selected when it opens */
constexpr engine::GuiDialog kDialog = engine::GuiDialog::Dialog36;
constexpr int32_t kOpenControl = ControlWord(GuiButton::TradeCargoBasics);

/* the GUI sounds: 2 is the click sound that a handled control plays */
constexpr int kSoundClick = 2;

/* the control ids of the click switch: 0x34A..0x34D choose the key, 0x34E..0x355 send a command, 0x356..0x35F do nothing,
 * 0x360..0x368 post a row event */
constexpr unsigned kFirstControl = ControlWord(GuiButton::TradeCargoBasics);
constexpr unsigned kLastControl = ControlWord(GuiButton::TradeCargoSlot9);
constexpr unsigned kLastKeyControl = ControlWord(GuiButton::TradeCargoWeapons);
constexpr unsigned kFirstSendControl = ControlWord(GuiButton::TradeCargoPartner8);
constexpr unsigned kLastSendControl = ControlWord(GuiButton::TradeCargoPartner1);
constexpr unsigned kFirstRowEventControl = ControlWord(GuiButton::TradeCargoSlot1);

/* the type of the command events (CEvn_Logic) of this dialog */
constexpr unsigned kEventDialogCommand = 0x1E3;

/* the number (wParam of the event) of the commands of controls 0x34E..0x355: 8, 7, 6, 5, 4, 3, then 2 (0x354) and 1 (0x355) */
constexpr unsigned kCommandOfCtrl[8] = {8, 7, 6, 5, 4, 3, 2, 1};

/* the key of this dialog (0xA18130) and the busy flag of its refresh (0xA18128); their meanings are not known */

/* a command of the dialog: CEvn_Logic (type 0x1E3, wParam = the number, lParam = the checked bit, sender 0), sent to the event
 * engine (the inline events of the original: the extra word is the event engine's current handle, as the constructor sets it) */
void SendCommand(engine::IEventEngine *events, unsigned number, bool checked)
{
    engine::CEvn_Logic ev(kEventDialogCommand, number, 0);
    ev.lParam = checked ? 1u : 0u;
    events->SendAMessage(ev);
}

/* the key controls: the key is set to 0, bit 16, twice bit 16 or three times bit 16 (0x34A..0x34D), then the rows are refreshed
 * (0x550510) and the flags are refreshed (0x5502F0) */
void SetKey(unsigned ctrl, bool checked)
{
    switch (ctrl) {
    case ControlWord(GuiButton::TradeCargoBasics): ::GuiRefreshDialog36Flags::Dialog36Key() = 0; break;
    case ControlWord(GuiButton::TradeCargoFood): ::GuiRefreshDialog36Flags::Dialog36Key() = checked ? 1 : 0; break;
    case ControlWord(GuiButton::TradeCargoTools): ::GuiRefreshDialog36Flags::Dialog36Key() = checked ? 2 : 0; break;
    default:    ::GuiRefreshDialog36Flags::Dialog36Key() = checked ? 3 : 0; break; /* 0x34D */
    }
    S4R_RefreshDialog36Rows();
    S4R_RefreshDialog36Flags();
}

/* the click on a control (0x550C65): the key controls refresh, the command controls send unless the busy flag is set, the
 * row controls post a row event; only the key controls play the click sound */
void OnClick(engine::IEventEngine *events, unsigned wParam)
{
    const unsigned ctrl = wParam & 0xFFFF;
    const bool checked = (wParam & 0x10000) != 0;
    if (ctrl < kFirstControl || ctrl > kLastControl)
        return;
    if (ctrl <= kLastKeyControl) {
        SetKey(ctrl, checked);
        S4R_GuiSound(kSoundClick);
    } else if (ctrl >= kFirstSendControl && ctrl <= kLastSendControl) {
        if (::GuiRefreshDialog36Flags::Dialog36BusyFlag() == 0)
            SendCommand(events, kCommandOfCtrl[ctrl - kFirstSendControl], checked);
    } else if (ctrl >= kFirstRowEventControl) {
        S4R_PostDialog36RowEvent(static_cast<int32_t>(ctrl));
    }
}

/* the text of a tooltip: the text id, or the empty text for -1 */
const char *TooltipText(int32_t textId)
{
    if (textId == -1)
        return engine::IGuiEngine::EmptyText();
    return resources::CTextManager::Current()->GetText(textId);
}

} // namespace

/* 0x550B40 (cdecl; dialog 0x36). See the file comment. */
bool CC_CDECL S4R_TradeCargo_MessageProc(int msg, int wParam, int lParam)
{
    engine::IEventEngine *events = engine::IEventEngine::Current();
    if (!events)
        return false;
    switch (msg) {
    case GUI_EVENT_OPEN:
        /* 0x5505D0: fills the 43 records of the dialog's table (GuiDialogRecordTables.cpp) */
        S4R_FillDialog36RecordTable();
        engine::IGuiEngine::Current()->SelectControl(kDialog, kOpenControl, true);
        return true;
    case GUI_EVENT_HOVER:
        /* the original tests bit 16 of lParam here (the other dialogs test wParam) */
        S4R_GuiSound((static_cast<unsigned>(lParam) & 0x10000) ? 1 : 0);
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
