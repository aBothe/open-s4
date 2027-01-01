/*
 * game/states/dialogproc/NetworkMenuDialogMessageProc.cpp - the message procedure of the menu dialogs of a network game (0x56D630;
 * cdecl: msg, wParam, lParam; returns false without the event engine, true otherwise). Ported from the listing. The
 * original's exception frame only restores fs:[0] on the way out, and nothing in the body owns an object that needs
 * unwinding, so the port has no unwind guard.
 *   msg 0: the font templates and the event (CGuiEventHandler::SetMenuFontsAndSendEvent, 0x56D530).
 *   msg 1: the GUI sound of bit 16 of lParam (0 or 1). The other messages read wParam, this one reads lParam.
 *   msg 3: the low word of wParam picks the control: 0x6AF sends the plain event 0x276, 0x6B0 the plain event 0x275 (wParam
 *          and lParam 0). Each of the two then plays the GUI sound 0 and clears the font of its control (0x56D5F0).
 *   msg 5 / 6: the font of control 0x6AF or 0x6B0 (the low word of wParam) is set large (msg 5) or small (msg 6).
 *   msg 8 / 9: the tooltip of lParam (the empty text for -1), the plain or the extended one.
 * All other messages return true.
 */
#include "msvc6.h"
#include "game/states/dialogproc/MessageProcs.hpp"
#include "resources/GuiSound.hpp"
#include "CGuiEventHandler.hpp"
#include "engine/IEventEngine.hpp"
#include "engine/IGuiEngine.hpp"
#include "resources/CTextManager.hpp"
#include "game/states/dialogproc/DialogProcHelpers.hpp"

using namespace game::states::dialogproc;

namespace {

/* the font messages of this procedure (the others are in the header) */
constexpr int MSG_FONT_LARGE = 5;
constexpr int MSG_FONT_SMALL = 6;

constexpr int SOUND_OFF = 0;                       /* the GUI sound 0 that follows the two menu events */

/* the two menu controls with a font template (0x6AF and 0x6B0) */
constexpr unsigned CONTROL_FIRST = 0x6AF;
constexpr unsigned CONTROL_SECOND = 0x6B0;
constexpr unsigned EVENT_FIRST = 0x276;            /* sent by the control 0x6AF */
constexpr unsigned EVENT_SECOND = 0x275;           /* sent by the control 0x6B0 */

/* the controls 0x6AF and 0x6B0 of the menu dialog, by the low word of wParam */
bool IsFontControl(unsigned control)
{
    return control >= CONTROL_FIRST && control <= CONTROL_SECOND;
}

} // namespace

/* 0x56D630 (cdecl; the network game's menu dialogs; see the header comment above for the messages). */
bool CC_CDECL S4R_NetworkMenuDialog_MessageProc(int msg, int wParam, int lParam)
{
    if (!engine::IEventEngine::Current())
        return false;
    switch (msg) {
    case MSG_TEXTS:
        S4R_CGuiEventHandler_SetMenuFontsAndSendEvent();
        return true;
    case MSG_SOUND:
        S4R_GuiSound(Bit16((unsigned)lParam));
        return true;
    case MSG_EVENT: {
        const unsigned control = (unsigned)wParam & WORD_MASK;
        if (control == CONTROL_FIRST) {
            SendPlainEvent(EVENT_FIRST);
        } else if (control == CONTROL_SECOND) {
            SendPlainEvent(EVENT_SECOND);
        } else {
            return true;
        }
        S4R_GuiSound(SOUND_OFF);
        S4R_CGuiEventHandler_SetMenuControlFont(static_cast<int32_t>(control), 0);
        return true;
    }
    case MSG_FONT_LARGE:
    case MSG_FONT_SMALL: {
        const unsigned control = (unsigned)wParam & WORD_MASK;
        if (IsFontControl(control))
            S4R_CGuiEventHandler_SetMenuControlFont(static_cast<int32_t>(control), msg == MSG_FONT_LARGE ? 1 : 0);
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
