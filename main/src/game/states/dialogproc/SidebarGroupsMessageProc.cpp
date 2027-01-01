/* game/states/dialogproc/SidebarGroupsMessageProc.cpp - the message procedure of the dialog 0x37 (0x551360; cdecl: msg, wParam, lParam; returns
 * false only without the event engine (0xA32A10), otherwise true). CGuiEventHandler::ReplaceSubPanel's case 0x19 opens it
 * (OpenDialog(0x37, ...)). Its commands are CEvn_Logic events: types 0x1D6 or 0x1D8 for the controls 0x369..0x371 (the bit 16 of
 * lParam chooses the type), types 0x1D9 or 0x1D8 for the same controls when the message is 7 (see OnMessage7).
 *
 * Messages (GuiEngine2): 0 open: the unnamed helper 0x551290 refreshes the images of the nine controls (already rebuilt as
 * S4R_RefreshDialog37Images). 1 hover: GUI sound 1 when bit 16 of lParam is set, else 0. 3 click on the control id (low word of
 * wParam, 0x369..0x371): the command event of the control, then the click sound 2. 7 the control id (0x369..0x371): the other
 * command event, then the click sound 2. 8 and 9 the tooltips (plain and ext; the text id of lParam, -1 is the empty text).
 * All other messages return true.
 */
#include "msvc6.h"
#include "resources/GuiSound.hpp"
#include "engine/IEventEngine.hpp"
#include "engine/IGuiEngine.hpp"
#include "game/GuiRefreshDialogs.hpp"
#include "game/states/dialogproc/DialogProcHelpers.hpp"
#include "game/GuiButton.hpp"

using ::game::ControlWord;
using ::game::GuiButton;

namespace {

/* the message number of the second command (the GuiEngine's message 7: a control of the dialog was used the other way) */
constexpr int MSG_OTHER_COMMAND = 7;

/* the nine controls of the command switches: 0x369..0x371 (number = control - 0x368, 1..9) */
constexpr unsigned kFirstControl = ControlWord(GuiButton::SidebarGroupsSelectGroup1);
constexpr unsigned kLastControl = ControlWord(GuiButton::SidebarGroupsSelectGroup9);
constexpr unsigned kControlNumberBase = 0x368;

/* the command types: the click of message 3 sends 0x1D6 (bit 16 of lParam set) or 0x1D8 (clear); message 7 sends 0x1D9 for
 * every control except number 2 (0x1D8) */
constexpr unsigned kTypeClickBitSet = 0x1D6;
constexpr unsigned kTypeClickBitClear = 0x1D8;
constexpr unsigned kTypeOtherControl = 0x1D9;
constexpr unsigned kTypeOtherSecond = 0x1D8;

/* the number of the control of message 7 that sends 0x1D8 instead of 0x1D9 */
constexpr unsigned kOtherSecondNumber = 2;

/* the click of message 3: a command with wParam = the control's number and lParam 0, then the click sound (the command events of
 * the original send their CEvn_Logic with the sender 0) */
void OnClick(unsigned ctrl, bool bitSet)
{
    const unsigned number = ctrl - kControlNumberBase;
    const unsigned type = bitSet ? kTypeClickBitSet : kTypeClickBitClear;
    game::states::dialogproc::SendLogicThenSound(type, number, 0);
}

/* the message 7 command: type 0x1D9 for the numbers 1 and 3..9, 0x1D8 for number 2 */
void OnMessage7(unsigned ctrl)
{
    const unsigned number = ctrl - kControlNumberBase;
    const unsigned type = (number == kOtherSecondNumber) ? kTypeOtherSecond : kTypeOtherControl;
    game::states::dialogproc::SendLogicThenSound(type, number, 0);
}

} // namespace

/* 0x551360 (cdecl; dialog 0x37). See the file comment. */
bool CC_CDECL S4R_SidebarGroups_MessageProc(int msg, int wParam, int lParam)
{
    engine::IEventEngine *events = engine::IEventEngine::Current();
    if (events == nullptr)
        return false;
    using namespace game::states::dialogproc;
    const unsigned ctrl = static_cast<unsigned>(wParam) & WORD_MASK;
    switch (msg) {
    case MSG_TEXTS:
        S4R_RefreshDialog37Images();
        return true;
    case MSG_SOUND:
        S4R_GuiSound(Bit16(static_cast<unsigned>(lParam)));
        return true;
    case MSG_EVENT:
        if (ctrl >= kFirstControl && ctrl <= kLastControl)
            OnClick(ctrl, Bit16(static_cast<unsigned>(lParam)) != 0);
        return true;
    case MSG_OTHER_COMMAND:
        if (ctrl >= kFirstControl && ctrl <= kLastControl)
            OnMessage7(ctrl);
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
