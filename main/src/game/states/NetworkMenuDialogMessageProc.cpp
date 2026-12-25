/*
 * game/states/NetworkMenuDialogMessageProc.cpp - the message procedure of the menu dialogs of a network game (0x56D630;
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
#include "s4.h"
#include "CGuiEventHandler.hpp"
#include "engine/IEventEngine.hpp"
#include "engine/IGuiEngine.hpp"
#include "resources/CTextManager.hpp"

namespace {

/* the message numbers */
constexpr int MSG_TEXTS = 0;
constexpr int MSG_SOUND = 1;
constexpr int MSG_EVENT = 3;
constexpr int MSG_FONT_LARGE = 5;
constexpr int MSG_FONT_SMALL = 6;
constexpr int MSG_TOOLTIP = 8;
constexpr int MSG_TOOLTIP_EXT = 9;

constexpr unsigned WORD_MASK = 0xFFFF;             /* the control id (low word of wParam) */
constexpr unsigned BIT16 = 0x10000;                /* bit 16 of a word: the sound 1 (not 0) */
constexpr int SOUND_OFF = 0;                       /* the GUI sound 0 that follows the two menu events */
constexpr int CONTROL_NONE = -1;                   /* lParam -1: the empty tooltip */

/* the two menu controls with a font template (0x6AF and 0x6B0) */
constexpr unsigned CONTROL_FIRST = 0x6AF;
constexpr unsigned CONTROL_SECOND = 0x6B0;
constexpr unsigned EVENT_FIRST = 0x276;            /* sent by the control 0x6AF */
constexpr unsigned EVENT_SECOND = 0x275;           /* sent by the control 0x6B0 */

/* 1 when bit 16 of the word is set, else 0 (the original's test of the bit) */
int Bit16(unsigned word)
{
    return (word & BIT16) ? 1 : 0;
}

/* a plain CEvn_Event of the type (wParam 0, lParam 0) sent to the event engine */
void SendMenuEvent(unsigned type)
{
    engine::CEvn_Event ev(type, 0, 0);
    engine::IEventEngine::Current()->SendAMessage(ev);
}

/* the tooltip of the dialog's bottom control: the text of lParam, the empty text for -1 */
void SetTooltipOf(int lParam, bool extended)
{
    const char *text = (lParam == CONTROL_NONE)
        ? engine::IGuiEngine::EmptyText()
        : resources::CTextManager::Current()->GetText(lParam);
    if (extended)
        engine::IGuiEngine::Current()->SetTooltipExt(text);
    else
        engine::IGuiEngine::Current()->SetTooltip(text);
}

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
            SendMenuEvent(EVENT_FIRST);
        } else if (control == CONTROL_SECOND) {
            SendMenuEvent(EVENT_SECOND);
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
