/*
 * game/states/dialogproc/FindSettlerMessageProc.cpp - the message procedure of dialog 0x1D (0x5674E0; cdecl: msg, wParam, lParam; ret 0;
 * returns al). The in-game dialog 4 (SettlersTabMessageProc.cpp, control 0x2EC) opens it with SwapPanelDialog.
 * Listing: the jump table of msg 0..9 at 0x567884 (msg 0, 1, 3, 8, 9 are handled; 2 and 4..7 are the default), the
 * control table of msg 3 at 0x5678AC (controls 0x4D4..0x4E0, index = low word of wParam - 0x4D4; others the default).
 *   no event engine (IEventEngine::Current() null): false.
 *   msg 0: S4R_RefreshDialog1D (0x567490): clears the value 0xA30CB0, then control 0x4DA is hidden when the game type is 3 and
 *          control 0x4D8 is selected (the text manager must exist).
 *   msg 1: the GUI sound 1 when bit 16 of wParam is set, else 0.
 *   msg 3: the controls, each followed by the click sound 2:
 *          0x4D4 sets the value to 0x1D, 0x4D5 0x20, 0x4D6 by the race of the local player (race 1: 0x26, race 2: 0x29, race 4:
 *          0x3D, other: 0x23), 0x4D7 0x2C, 0x4D8 0x32, 0x4D9 0x31, 0x4DA 0x2E, 0x4DB 0x2F, 0x4DC 0x30, 0x4E0 0x2D.
 *          0x4DD, 0x4DE and 0x4DF send the logic event 0x1B9 (wParam = the value, lParam 0, 1, 2 for the three) and do not
 *          change the value. Other controls do nothing (no sound).
 *   msg 8 / 9: the tooltip of lParam (the empty text for -1), the plain or the extended one.
 *   every other message returns true.
 * Exception frame of the original: no catch block (its handler has no try table); its unwind states 0, 1 and 2 are the three
 * temporary CEvn_Logic events of the sends above; their destruction only resets the vtable, so the port has no unwind guard.
 * The value 0xA30CB0 is the global that S4R_RefreshDialog1D clears; its meaning is not known, so it is named by its use here.
 */
#include "game/InGameDialogState.hpp"
#include "msvc6.h"
#include "resources/GuiSound.hpp"
#include "UnwindGuard.hpp"
#include "engine/IEventEngine.hpp"
#include "engine/IGuiEngine.hpp"
#include "game/CPlayerManager.hpp"
#include "game/GuiRefresh.hpp"
#include "game/info/CPlayerInfo.hpp"
#include "game/states/dialogproc/DialogProcHelpers.hpp"
#include "game/states/dialogproc/InGameDialogProcs.hpp"
#include "game/GuiButton.hpp"

using ::game::ControlWord;
using ::game::GuiButton;

using namespace game::states::dialogproc;

namespace {

/* the controls of msg 3 (the low word of wParam): 0x4D4..0x4E0; the logic event type of the three controls 0x4DD..0x4DF */
constexpr unsigned CONTROL_FIRST = ControlWord(GuiButton::FindSettlerSwordsmen);
constexpr unsigned CONTROL_LAST = ControlWord(GuiButton::FindSettlerPriests);
constexpr unsigned CONTROL_EVENT_FIRST = ControlWord(GuiButton::FindSettlerOneUnit);
constexpr unsigned CONTROL_EVENT_LAST = ControlWord(GuiButton::FindSettlerSector);
constexpr unsigned EVENT_TYPE = 0x1B9;

/* 0x00A30CB0: the value the controls set and the events send as wParam (set to 0 by S4R_RefreshDialog1D) */
int &Dialog1DValue() { return ::game::InGameDialogState::Instance().dialog1DValue; }

/* the race of the local player: the dword of the record at 0x7D19B4 + 0x30 * the local player */
int LocalRace()
{
    return game::CPlayerManager::Info(game::CPlayerManager::LocalPlayer()).race;
}

/* control 0x4D6: the value of the race of the local player (race 1, 2 and 4 have their own; other races 0x23) */
int RaceValue()
{
    switch (LocalRace()) {
    case 1:  return 0x26;
    case 2:  return 0x29;
    case 4:  return 0x3D;
    default: return 0x23;
    }
}

/* a logic event of type 0x1B9 with the value as wParam, sender 0, and lParam (0, 1 or 2 for the controls 0x4DD..0x4DF) */
void SendValueEvent(unsigned lParam)
{
    engine::CEvn_Logic event(EVENT_TYPE, static_cast<unsigned>(Dialog1DValue()), 0);
    event.lParam = lParam;
    engine::IEventEngine::Current()->SendAMessage(event);
}

/* msg 3 with a control of 0x4D4..0x4E0; every case ends with the click sound 2 (the events of 0x4DD..0x4DF send first) */
void OnControl(unsigned control)
{
    switch (control) {
    case ControlWord(GuiButton::FindSettlerSwordsmen): Dialog1DValue() = 0x1D; break;
    case ControlWord(GuiButton::FindSettlerBowmen): Dialog1DValue() = 0x20; break;
    case ControlWord(GuiButton::FindSettlerAxeWarriors): Dialog1DValue() = RaceValue(); break;
    case ControlWord(GuiButton::FindSettlerSquadLeaders): Dialog1DValue() = 0x2C; break;
    case ControlWord(GuiButton::FindSettlerGardeners): Dialog1DValue() = 0x32; break;
    case ControlWord(GuiButton::FindSettlerGeologists): Dialog1DValue() = 0x31; break;
    case ControlWord(GuiButton::FindSettlerSaboteur): Dialog1DValue() = 0x2E; break;
    case ControlWord(GuiButton::FindSettlerPioneers): Dialog1DValue() = 0x2F; break;
    case ControlWord(GuiButton::FindSettlerThieves): Dialog1DValue() = 0x30; break;
    case ControlWord(GuiButton::FindSettlerPriests): Dialog1DValue() = 0x2D; break;
    default:
        break;
    }
    if (control >= CONTROL_EVENT_FIRST && control <= CONTROL_EVENT_LAST)
        SendValueEvent(control - CONTROL_EVENT_FIRST);
    S4R_GuiSound(SOUND_CLICK);
}

} // namespace

/* 0x5674E0 (cdecl; the in-game dialog 0x1D; ret 0; returns al). See the file comment above. */
bool CC_CDECL S4R_FindSettler_MessageProc(int msg, int wParam, int lParam)
{
    if (!engine::IEventEngine::Current())
        return false;
    const unsigned control = (unsigned)wParam & WORD_MASK;
    switch (msg) {
    case MSG_TEXTS:                                 /* msg 0 */
        S4R_RefreshDialog1D();
        return true;
    case MSG_SOUND:                                 /* msg 1 */
        S4R_GuiSound(Bit16((unsigned)wParam));
        return true;
    case MSG_EVENT:                                 /* msg 3 */
        if (control >= CONTROL_FIRST && control <= CONTROL_LAST)
            OnControl(control);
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
