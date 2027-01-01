/* game/states/dialogproc/ChatMessageProc.cpp - the message procedure of the dialog 0x3A (0x55C0B0; cdecl: msg, wParam, lParam; returns
 * false only without the event engine (0xA32A10), otherwise true). CGuiEventHandler::ReplacePanel's case 4 opens it
 * (OpenDialog(0x3A, ...)). The records of the dialog are the CStateGame records (see game/GuiRefreshDialog3A.hpp).
 *
 * Messages (GuiEngine2): 0 open: the opening flag (0xA18223) is set, the rows are refreshed (S4R_RefreshDialog3ARows), then the
 * flag is cleared. 1 hover: GUI sound 1 when bit 16 of wParam is set, else 0, unless the opening flag is set. 3 click on the
 * control id (low word of wParam): 0x243..0x24A store bit 16 of wParam in a CStateGame byte (only while the busy flag 0xA18220 is
 * clear) and send a plain event 0x23; 0x24B..0x24D send a plain event 0x24 with wParam 0, 1 or 2; every handled control then plays
 * the click sound. 8 and 9 the tooltips (plain and ext; the text id of lParam, -1 is the empty text). All other messages return true.
 */
#include "game/InGameDialogState.hpp"
#include "msvc6.h"
#include "resources/GuiSound.hpp"
#include "engine/IEventEngine.hpp"
#include "engine/IGuiEngine.hpp"
#include "game/GuiRefreshDialog3A.hpp"
#include "game/states/CStateGame.hpp"
#include "game/states/dialogproc/DialogProcHelpers.hpp"
#include "game/GuiButton.hpp"

using ::game::ControlWord;
using ::game::GuiButton;

using game::states::game::CStateGame;

namespace {

/* the click controls: 0x243..0x24A are the eight flag controls, 0x24B..0x24D the three event controls */
constexpr unsigned kFirstControl = ControlWord(GuiButton::ChatPlayer1);
constexpr unsigned kLastControl = ControlWord(GuiButton::ChatEnemiesOnly);
constexpr unsigned kFirstEventControl = ControlWord(GuiButton::ChatAllPlayers);

/* the event types: 0x23 (plain, wParam 0) for the flag controls, 0x24 (plain, wParam = the control minus 0x24B) for the others */
constexpr unsigned kEventFlag = 0x23;
constexpr unsigned kEventCommand = 0x24;

/* the busy flag of the refresh (0xA18220, set by S4R_RefreshDialog3ARows) and the opening flag (0xA18223) */
uint8_t &OpeningFlag() { return ::game::InGameDialogState::Instance().dialog3AOpening; }

/* a plain CEvn_Event of the type with the wParam (lParam 0), sent to the event engine */
void SendEvent(unsigned type, unsigned wParam)
{
    engine::CEvn_Event ev(type, wParam, 0);
    engine::IEventEngine::Current()->SendAMessage(ev);
}

/* a click on a control: the flag controls store the bit and send the flag event unless the busy flag is set; the event controls
 * send their command event; every handled control plays the click sound */
void OnClick(unsigned wParam)
{
    const unsigned ctrl = wParam & game::states::dialogproc::WORD_MASK;
    if (ctrl < kFirstControl || ctrl > kLastControl)
        return;
    if (ctrl < kFirstEventControl) {
        if (::GuiRefreshDialog3A::Dialog3ABusyFlag() != 0)
            return;
        CStateGame::Current()->options.players[ctrl - kFirstControl].chatOn = static_cast<uint8_t>(game::states::dialogproc::Bit16(wParam));
        SendEvent(kEventFlag, 0);
    } else {
        SendEvent(kEventCommand, ctrl - kFirstEventControl);
    }
    S4R_GuiSound(game::states::dialogproc::SOUND_CLICK);
}

} // namespace

/* 0x55C0B0 (cdecl; dialog 0x3A). See the file comment. */
bool CC_CDECL S4R_Chat_MessageProc(int msg, int wParam, int lParam)
{
    engine::IEventEngine *events = engine::IEventEngine::Current();
    if (events == nullptr)
        return false;
    using namespace game::states::dialogproc;
    switch (msg) {
    case MSG_TEXTS:
        OpeningFlag() = 1;
        ::GuiRefreshDialog3A::Dialog3ABusyFlag() = 0;
        S4R_RefreshDialog3ARows();
        OpeningFlag() = 0;
        return true;
    case MSG_SOUND:
        if (OpeningFlag() == 0)
            S4R_GuiSound(Bit16(static_cast<unsigned>(wParam)));
        return true;
    case MSG_EVENT:
        OnClick(static_cast<unsigned>(wParam));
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
