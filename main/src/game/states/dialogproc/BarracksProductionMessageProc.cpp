/* game/states/dialogproc/BarracksProductionMessageProc.cpp - the message procedure of the dialog 0x30 (0x54AA40; cdecl: msg, wParam, lParam; returns
 * false only without the event engine (0xA32A10), otherwise true). CGuiEventHandler::ReplacePanel's case 0x10 opens it
 * (OpenDialog(0x30, ...)). Its commands are CEvn_Logic events of type 0x1CD that carry the mode word as wParam.
 *
 * Messages (GuiEngine2): 0 open: the mode word (0xA17A94) becomes 0, the counts of dialog 0x30 are refreshed (0x54A790) and
 * the control at 0x5FFB58 is selected in dialog 0x30. 1 hover: GUI sound 1 when bit 16 of wParam is set, else 0. 3 click on the
 * control id (low word of wParam): 0x8C..0x91 set the mode, 0x92..0x94 set it by the local player's race, 0x95 sets it, and
 * 0xA0..0xA5 send the command (see OnClick). 8 and 9 the tooltips (plain and ext; the text id of lParam, -1 is the empty text).
 * All other messages return true.
 */
#include "game/InGameDialogState.hpp"
#include "msvc6.h"
#include "resources/GuiSound.hpp"
#include "engine/IEventEngine.hpp"
#include "engine/IGuiEngine.hpp"
#include "game/CPlayerManager.hpp"
#include "game/GuiRefresh.hpp"
#include "resources/CTextManager.hpp"
#include "game/RaceKind.hpp"
#include "engine/GuiDialog.hpp"
#include "game/GuiButton.hpp"

using ::game::ControlWord;
using ::game::GuiButton;

namespace {

/* the dialog */
constexpr engine::GuiDialog kDialog = engine::GuiDialog::Dialog30;

/* the mode word of this dialog (0xA17A94; written by the clicks, sent as wParam of the commands; its meaning is not known) */
int32_t &Mode() { return ::game::InGameDialogState::Instance().dialog30Mode; }
/* the control selected when the dialog opens (0x5FFB58, 0x8C at the start; its meaning is not known) */
const int32_t &SelectedControl() { static const int32_t value = 140; return value; }

/* the type of the command events (CEvn_Logic) of this dialog */
constexpr unsigned kEventDialogCommand = 0x1CD;

/* the GUI sounds: 2 is the click sound that a handled control plays */
constexpr int kSoundClick = 2;

/* the control ids of the click switch */
constexpr unsigned kFirstModeCtrl = ControlWord(GuiButton::BarracksProductionSwordsmanLevel1);    /* 0x8C..0x91: the modes of kModeOfCtrl */
constexpr unsigned kLastModeCtrl = ControlWord(GuiButton::BarracksProductionBowmanLevel3);
constexpr unsigned kRaceCtrlFirst = ControlWord(GuiButton::BarracksProductionAxeWarriorLevel1);    /* 0x92..0x94: the modes by the race of the local player */
constexpr unsigned kRaceCtrlLast = ControlWord(GuiButton::BarracksProductionAxeWarriorLevel3);
constexpr unsigned kCtrlOfMode95 = ControlWord(GuiButton::BarracksProductionSquadLeader);     /* sets the mode 0x2C */
constexpr unsigned kFirstCommandCtrl = ControlWord(GuiButton::BarracksProductionConstantly); /* 0xA0..0xA5: the commands of kCommandOfCtrl */
constexpr unsigned kLastCommandCtrl = ControlWord(GuiButton::BarracksProductionOneLess);

/* the mode of each of the controls 0x8C..0x91 */
constexpr int32_t kModeOfCtrl[6] = {0x1D, 0x1E, 0x1F, 0x20, 0x21, 0x22};
/* the command value (lParam) of each of the controls 0xA0..0xA5 */
constexpr int32_t kCommandOfCtrl[6] = {0x64, 0, 5, -5, 1, -1};

/* the modes of the race controls, by the race of the local player (record 0x7D19B4 + 48 * local, the race is +4 of the
 * CPlayerInfo record): race 1, 2 and 3 pick the first three, any other race the fourth */
int32_t RaceMode(int32_t race1, int32_t race2, int32_t race3, int32_t other)
{
    const int32_t race = game::CPlayerManager::Info(game::CPlayerManager::LocalPlayer()).race;
    if (game::IsRace(race, game::RaceKind::Vikings))
        return race1;
    if (game::IsRace(race, game::RaceKind::Mayans))
        return race2;
    if (game::IsRace(race, game::RaceKind::DarkTribe))
        return race3;
    return other;
}

/* a command of the dialog: CEvn_Logic (type 0x1CD, wParam = the mode, lParam, sender 0), sent to the event engine (the inline
 * events of the original: the extra word is the event engine's current handle, as the constructor sets it) */
void SendCommand(engine::IEventEngine *events, int32_t lParam)
{
    engine::CEvn_Logic ev(kEventDialogCommand, static_cast<unsigned>(Mode()), 0);
    ev.lParam = static_cast<unsigned>(lParam);
    events->SendAMessage(ev);
}

/* the mode is set and the click sound plays */
void SetModeClicked(int32_t mode)
{
    Mode() = mode;
    S4R_GuiSound(kSoundClick);
}

/* the click on a control (0x54AB5A): the controls outside 0x8C..0xA5 and 0x96..0x9F do nothing */
void OnClick(engine::IEventEngine *events, unsigned ctrl)
{
    if (ctrl >= kFirstModeCtrl && ctrl <= kLastModeCtrl) {
        SetModeClicked(kModeOfCtrl[ctrl - kFirstModeCtrl]);
    } else if (ctrl >= kRaceCtrlFirst && ctrl <= kRaceCtrlLast) {
        /* 0x92 has no click sound; 0x93 and 0x94 play it */
        switch (ctrl) {
        case ControlWord(GuiButton::BarracksProductionAxeWarriorLevel1):
            Mode() = RaceMode(0x26, 0x29, 0x3D, 0x23);
            break;
        case ControlWord(GuiButton::BarracksProductionAxeWarriorLevel2):
            SetModeClicked(RaceMode(0x27, 0x2A, 0x3E, 0x24));
            break;
        default:
            SetModeClicked(RaceMode(0x28, 0x2B, 0x3F, 0x25));
            break;
        }
    } else if (ctrl == kCtrlOfMode95) {
        SetModeClicked(0x2C);
    } else if (ctrl >= kFirstCommandCtrl && ctrl <= kLastCommandCtrl) {
        SendCommand(events, kCommandOfCtrl[ctrl - kFirstCommandCtrl]);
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

/* 0x54AA40 (cdecl; dialog 0x30). See the file comment. Hover: the sound is the bit 16 of wParam. */
bool CC_CDECL S4R_BarracksProduction_MessageProc(int msg, int wParam, int lParam)
{
    engine::IEventEngine *events = engine::IEventEngine::Current();
    if (!events)
        return false;
    switch (msg) {
    case GUI_EVENT_OPEN:
        Mode() = 0;
        S4R_RefreshDialog30Counts();
        engine::IGuiEngine::Current()->SelectControl(kDialog, SelectedControl(), true);
        return true;
    case GUI_EVENT_HOVER:
        S4R_GuiSound((static_cast<unsigned>(wParam) & 0x10000) ? 1 : 0);
        return true;
    case GUI_EVENT_CLICK:
        OnClick(events, static_cast<unsigned>(wParam) & 0xFFFF);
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
