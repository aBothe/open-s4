/*
 * game/states/dialogproc/TransportMessageProc.cpp - the message procedure of dialog 0x29 (0x52ECC0; cdecl: msg, wParam, lParam; returns
 * false without the event engine, true otherwise). The dialog is the type panel of object types 21, 22 and 24. Ported from
 * the listing. The original's exception frame only restores fs:[0] on the way out. The CEvn_Logic records are plain stack
 * objects without destructor work, so the port has no unwind guard. The events built with the imported CEvn_Event
 * constructor (0x6B1 and 0x6B5) follow the convention of game/states/dialogproc/InGameMessageDialogs.cpp.
 *   msg 0: the refresh S4R_RefreshDialog29Goods (0x52E850).
 *   msg 1: the GUI sound of bit 16 of lParam (0 or 1).
 *   msg 3: the low word of wParam picks the event: 0x6B1 sends the logic 0x1AB, 0x6B5 the logic 0x1A1, 0x6D6 the logic 0x1A3,
 *          0x6D7 the logic 0x1A5 and 0x6D8 the logic 0x1C0 (each with wParam 0 and lParam 0, then the GUI sound 2).
 *   msg 8 / 9: the tooltip of lParam (the empty text for -1), the plain or the extended one.
 * All other messages return true.
 */
#include "msvc6.h"
#include "game/states/dialogproc/MessageProcs.hpp"
#include "resources/GuiSound.hpp"
#include "engine/IEventEngine.hpp"
#include "engine/IGuiEngine.hpp"
#include "resources/CTextManager.hpp"
#include "game/GuiRefreshDialog29Goods.hpp"
#include "game/states/dialogproc/DialogProcHelpers.hpp"
#include "game/GuiButton.hpp"

using ::game::ControlWord;
using ::game::GuiButton;

using namespace game::states::dialogproc;

/* 0x52ECC0 (cdecl; dialog 0x29). See the header comment above for the messages. */
bool CC_CDECL S4R_Transport_MessageProc(int msg, int wParam, int lParam)
{
    if (!engine::IEventEngine::Current())
        return false;
    switch (msg) {
    case MSG_TEXTS:
        S4R_RefreshDialog29Goods();
        return true;
    case MSG_SOUND:
        S4R_GuiSound(Bit16((unsigned)lParam));
        return true;
    case MSG_EVENT: {
        const unsigned word = (unsigned)wParam & WORD_MASK;
        switch (word) {
        case ControlWord(GuiButton::TransportNext): SendLogicThenSound(engine::EvnEventType::kPanelNextVehicle, 0, 0); break;
        case ControlWord(GuiButton::TransportUnload): SendLogicThenSound(engine::EvnEventType::kPanelUnload, 0, 0); break;
        case ControlWord(GuiButton::TransportFoundationCart): SendLogicThenSound(0x1A3, 0, 0); break;
        case ControlWord(GuiButton::TransportEstablishSettlement): SendLogicThenSound(0x1A5, 0, 0); break;
        case ControlWord(GuiButton::TransportCrush): SendLogicThenSound(0x1C0, 0, 0); break;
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
