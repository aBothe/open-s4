/* game/states/dialogproc/ToolProductionMessageProc.cpp - the message procedure of the dialog 0x2F (0x54CF00; cdecl: msg, wParam, lParam; returns
 * false only without the event engine (0xA32A10), otherwise true). CGuiEventHandler::ReplacePanel's case 0x0C opens it
 * (OpenDialog(0x2F, ...)). Its commands are CEvn_Logic events of type 0x1CE that carry the mode word (0xA17B54) as wParam.
 *
 * Messages (GuiEngine2): 0 open: the mode word becomes 0, the count labels are refreshed (0x54CE70) and control 0xE4 is
 * selected in dialog 0x2F. 1 hover: GUI sound 1 when bit 16 of wParam is set, else 0. 3 click on the control id (low word of
 * wParam): 0xDD..0xE2 send the command of the current mode when it is not 0 (see OnClick), 0xE3..0xE9 set the mode from
 * bit 16 of wParam. Both play the click sound. 8 and 9 the tooltips (plain and ext; the text id of lParam, -1 is the empty
 * text). All other messages return true.
 */
#include "game/InGameDialogState.hpp"
#include "msvc6.h"
#include "resources/GuiSound.hpp"
#include "engine/IEventEngine.hpp"
#include "engine/IGuiEngine.hpp"
#include "game/GuiRefresh.hpp"
#include "resources/CTextManager.hpp"
#include "engine/GuiDialog.hpp"
#include "game/GuiButton.hpp"

using ::game::ControlWord;
using ::game::GuiButton;

namespace {

/* the dialog and the control selected when it opens */
constexpr engine::GuiDialog kDialog = engine::GuiDialog::Dialog2F;
constexpr int32_t kOpenControl = ControlWord(GuiButton::ToolProductionHammer);

/* the mode word of this dialog (0xA17B54; written by the clicks 0xE3..0xE9, sent by the commands; its meaning is not known) */
int32_t &Mode() { return ::game::InGameDialogState::Instance().dialog2FMode; }

/* the type of the command events (CEvn_Logic) of this dialog */
constexpr unsigned kEventDialogCommand = 0x1CE;

/* the GUI sounds: 2 is the click sound that a handled control plays */
constexpr int kSoundClick = 2;

/* the control ids of the click switch */
constexpr unsigned kFirstCommandCtrl = ControlWord(GuiButton::ToolProductionConstantly); /* 0xDD..0xE2: the commands of kCommandOfCtrl */
constexpr unsigned kLastCommandCtrl = ControlWord(GuiButton::ToolProductionOneLess);
constexpr unsigned kFirstModeCtrl = ControlWord(GuiButton::ToolProductionAxe);    /* 0xE3..0xE9: the mode of ModeOfCtrl */
constexpr unsigned kLastModeCtrl = ControlWord(GuiButton::ToolProductionSaw);

/* the command value (lParam) of each of the controls 0xDD..0xE2 */
constexpr int32_t kCommandOfCtrl[6] = {0x64, 0, 5, -5, 1, -1};

/* the mode of a control 0xE3..0xE9 from bit 16 of wParam (the new check state): 0xE3 gives 4 when it is set, the others
 * their mode when it is set, else 0 */
int32_t ModeOfCtrl(unsigned ctrl, bool checked)
{
    switch (ctrl) {
    case ControlWord(GuiButton::ToolProductionAxe): return checked ? 4 : 0;
    case ControlWord(GuiButton::ToolProductionHammer): return checked ? 0x12 : 0;
    case ControlWord(GuiButton::ToolProductionPickaxe): return checked ? 0x19 : 0;
    case ControlWord(GuiButton::ToolProductionFishingPole): return checked ? 0x1B : 0;
    case ControlWord(GuiButton::ToolProductionScythe): return checked ? 0x1D : 0;
    case ControlWord(GuiButton::ToolProductionShovel): return checked ? 0x1F : 0;
    default:   return checked ? 0x1C : 0; /* 0xE9 */
    }
}

/* a command of the dialog: CEvn_Logic (type 0x1CE, wParam = the mode, lParam, sender 0), sent to the event engine (the inline
 * events of the original: the extra word is the event engine's current handle, as the constructor sets it) */
void SendCommand(engine::IEventEngine *events, int32_t lParam)
{
    engine::CEvn_Logic ev(kEventDialogCommand, static_cast<unsigned>(Mode()), 0);
    ev.lParam = static_cast<unsigned>(lParam);
    events->SendAMessage(ev);
}

/* the click on a control (0x54D018): the commands send only while the mode is not 0; every handled control plays the click sound */
void OnClick(engine::IEventEngine *events, unsigned wParam)
{
    const unsigned ctrl = wParam & 0xFFFF;
    const bool checked = (wParam & 0x10000) != 0;
    if (ctrl >= kFirstCommandCtrl && ctrl <= kLastCommandCtrl) {
        if (Mode() != 0)
            SendCommand(events, kCommandOfCtrl[ctrl - kFirstCommandCtrl]);
        S4R_GuiSound(kSoundClick);
    } else if (ctrl >= kFirstModeCtrl && ctrl <= kLastModeCtrl) {
        Mode() = ModeOfCtrl(ctrl, checked);
        S4R_GuiSound(kSoundClick);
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

/* 0x54CF00 (cdecl; dialog 0x2F). See the file comment. Hover: the sound is the bit 16 of wParam. */
bool CC_CDECL S4R_ToolProduction_MessageProc(int msg, int wParam, int lParam)
{
    engine::IEventEngine *events = engine::IEventEngine::Current();
    if (!events)
        return false;
    switch (msg) {
    case GUI_EVENT_OPEN:
        Mode() = 0;
        S4R_RefreshCountLabels();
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
