/*
 * game/states/dialogproc/BarracksMessageProc.cpp - the message procedure of dialog 0x16 (0x5271F0; cdecl: msg, wParam, lParam; returns
 * false without the event engine, true otherwise). The dialog is the barracks statistic panel of object type 7 (the table of
 * CGuiEventHandler_Panels.cpp). Ported from the listing; the original's exception frame only restores fs:[0] on the way out, and
 * the CEvn records are plain objects, so the port has no unwind guard.
 *   msg 0: the busy byte 0xA094CC is cleared, then the barracks refresh S4R_RefreshBarracksStats (0x526F00).
 *   msg 1: while the busy byte is clear, the GUI sound of bit 16 of lParam (0 or 1).
 *   msg 3: the low word of wParam picks the event (the listing's byte table at 0x5277B4 and the jump table at 0x52779C). Only
 *          0x14A checks the busy byte (listing 0x527486); the other keys do not check it:
 *            0x148: the logic 0x198, then the GUI sound 2.
 *            0x149: the logic 0x194, then the GUI sound 2.
 *            0x14A: bit 16 of wParam set: the logic 0x196 with lParam 0; clear: the logic 0x196 with lParam 1; then sound 2.
 *            0x158: bit 16 of wParam set: the logic 0x1C3 when the byte 0x794238 is 0x18, else the logic 0x1C6;
 *                   bit 16 clear: the logic 0x1CC, then the plain event 0x260; then sound 2.
 *            0x15B: the logic 0x193, then sound 2.
 *          Every logic has wParam 0 and the sender 0; the events of 0x158 use the same engine pointer as the listing.
 *   msg 8 / 9: the tooltip of lParam (the empty text for -1), the plain or the extended one.
 * All other messages return true.
 */
#include "msvc6.h"
#include "game/states/dialogproc/MessageProcs.hpp"
#include "resources/GuiSound.hpp"
#include "engine/IEventEngine.hpp"
#include "engine/IGuiEngine.hpp"
#include "game/GuiRefreshStatPanels.hpp"
#include "game/roles/buildings/CBarrackRole.hpp"
#include "game/states/dialogproc/DialogProcHelpers.hpp"
#include "game/GuiButton.hpp"

using ::game::ControlWord;
using ::game::GuiButton;

using namespace game::states::dialogproc;

namespace {

/* the busy byte of the barracks refresh (0xA094CC): set while S4R_RefreshBarracksStats runs, cleared at msg 0 */

/* the event sent with a 0x158 wParam: the logic 0x1CC then the plain event 0x260, the same pair as the dialog 0x2C */
void SendLogicThenEventThenSound(unsigned logicType, unsigned eventType)
{
    SendLogic(logicType, 0, 0);
    SendPlainEvent(eventType);
    S4R_GuiSound(SOUND_CLICK);
}

/* the word 0x158 of msg 3 with bit 16 of wParam set: the logic 0x1C3 when the global byte 0x794238 is 0x18, else 0x1C6 */
void SendBit16Event()
{
    const uint8_t typeByte = game::roles::buildings::CBarrackRole::StatTypeLow();
    SendLogic(typeByte == 0x18 ? 0x1C3u : 0x1C6u, 0, 0);
    S4R_GuiSound(SOUND_CLICK);
}

} // namespace

/* 0x5271F0 (cdecl; dialog 0x16). See the header comment above for the messages. */
bool CC_CDECL S4R_Barracks_MessageProc(int msg, int wParam, int lParam)
{
    if (!engine::IEventEngine::Current())
        return false;
    switch (msg) {
    case MSG_TEXTS:
        ::GuiRefreshStatPanels::BarracksBusyFlag() = 0;
        S4R_RefreshBarracksStats();
        return true;
    case MSG_SOUND:
        if (::GuiRefreshStatPanels::BarracksBusyFlag() == 0)
            S4R_GuiSound(Bit16((unsigned)lParam));
        return true;
    case MSG_EVENT: {
        const unsigned word = (unsigned)wParam & WORD_MASK;
        const bool bit16 = Bit16((unsigned)wParam) != 0;
        switch (word) {
        case ControlWord(GuiButton::BarracksNextBuilding): SendLogicThenSound(0x198, 0, 0); break;
        case ControlWord(GuiButton::BarracksCrushBuilding): SendLogicThenSound(0x194, 0, 0); break;
        case ControlWord(GuiButton::BarracksStopProduction):
            if (::GuiRefreshStatPanels::BarracksBusyFlag() != 0)
                break;
            if (bit16)
                SendLogicThenSound(0x196, 0, 0);
            else
                SendLogicThenSound(0x196, 0, 1);
            break;
        case ControlWord(GuiButton::BarracksSidebarMenu):
            if (bit16) {
                SendBit16Event();
            } else {
                SendLogicThenEventThenSound(0x1CC, EVENT_PLAIN_AFTER_1CC);
            }
            break;
        case ControlWord(GuiButton::BarracksSetAssemblyPoint): SendLogicThenSound(0x193, 0, 0); break;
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
