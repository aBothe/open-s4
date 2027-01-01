/*
 * game/states/dialogproc/BuildingSiteMessageProc.cpp - the message procedure of dialog 0x0E (0x527C20; cdecl: msg, wParam, lParam; returns
 * false without the event engine, true otherwise). The dialog is the building site panel (object type 1 of the type panels).
 * Ported from the listing. The original's exception frame only restores fs:[0] on the way out. The CEvn_Logic records are
 * plain stack objects without destructor work, so the port has no unwind guard.
 *   msg 0: the busy flag 0xA094D0 is cleared, then the refresh S4R_RefreshBuildingSitePanel (0x527850) runs.
 *   msg 1: the GUI sound of bit 16 of lParam (0 or 1).
 *   msg 3: the low word of wParam picks the event. 0x194 sends the logic 0x198, 0x195 the logic 0x193 and 0x196 the logic
 *          0x194 (each with wParam 0 and lParam 0). 0x197 sends the logic 0x196 and 0x1A1 the logic 0x197, both with
 *          lParam = bit 16 of wParam, and only while the busy flag is zero. Every sent event is followed by the GUI sound 2.
 *   msg 8 / 9: the tooltip of lParam (the empty text for -1), the plain or the extended one.
 * All other messages return true.
 */
#include "msvc6.h"
#include "game/states/dialogproc/MessageProcs.hpp"
#include "resources/GuiSound.hpp"
#include "engine/IEventEngine.hpp"
#include "engine/IGuiEngine.hpp"
#include "resources/CTextManager.hpp"
#include "game/GuiRefreshBuildingSite.hpp"
#include "game/states/dialogproc/DialogProcHelpers.hpp"
#include "game/GuiButton.hpp"

using ::game::ControlWord;
using ::game::GuiButton;

using namespace game::states::dialogproc;

namespace {

/* the events 0x197 and 0x1A1 of the dialog: nothing while the busy flag 0xA094D0 is set; else the logic of the type with
   lParam = bit 16 of the message's wParam (the original tests it with shr 0x10 and test dl,1) */
void SendBusyGatedLogicThenSound(unsigned type, unsigned wParam)
{
    if (::GuiRefreshBuildingSite::RefreshBusyFlag() != 0)
        return;
    SendLogicThenSound(type, 0, Bit16(wParam));
}

} // namespace

/* 0x527C20 (cdecl; dialog 0x0E, the building site panel). See the header comment above for the messages. */
bool CC_CDECL S4R_BuildingSite_MessageProc(int msg, int wParam, int lParam)
{
    if (!engine::IEventEngine::Current())
        return false;
    switch (msg) {
    case MSG_TEXTS:
        ::GuiRefreshBuildingSite::RefreshBusyFlag() = 0;
        S4R_RefreshBuildingSitePanel();
        return true;
    case MSG_SOUND:
        S4R_GuiSound(Bit16((unsigned)lParam));
        return true;
    case MSG_EVENT: {
        const unsigned word = (unsigned)wParam & WORD_MASK;
        switch (word) {
        case ControlWord(GuiButton::BuildingSiteNextBuilding): SendLogicThenSound(0x198, 0, 0); break;
        case ControlWord(GuiButton::BuildingSiteSetWorkingArea): SendLogicThenSound(0x193, 0, 0); break;
        case ControlWord(GuiButton::BuildingSiteCrushBuilding): SendLogicThenSound(0x194, 0, 0); break;
        case ControlWord(GuiButton::BuildingSiteStopProduction): SendBusyGatedLogicThenSound(0x196, (unsigned)wParam); break;
        case ControlWord(GuiButton::BuildingSiteHighPriority): SendBusyGatedLogicThenSound(0x197, (unsigned)wParam); break;
        default: break;
        }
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
