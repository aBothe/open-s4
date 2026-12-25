/*
 * game/states/MenuDialogMessageProc.cpp - the message procedure of the menu dialogs of a local game (0x562D60; cdecl: msg,
 * wParam, lParam; returns false without the event engine, true otherwise). Ported from the listing. The original's exception
 * frame only restores fs:[0] on the way out; the one object of the body, the string of control 0x3C9 (msg 3), is freed on the
 * normal path before the procedure returns, so the port has no unwind guard.
 *   msg 0: the menu edit rows (CGuiEventHandler::ShowMenuEditRows, 0x562A00).
 *   msg 1: the GUI sound 1 when bit 16 of wParam is set; no sound otherwise.
 *   msg 2: the GUI sound 1 when the low word of wParam is control 0x3C9.
 *   msg 3: the low word of wParam picks the control:
 *          0x3BE..0x3C1: the event 0x1771 with wParam = the font word of the row (0xA18284 + 0x10 * k), lParam 0, then sound 0.
 *          0x3C6 / 0x3C7: the menu list refreshes at the scroll position - 1 / + 1, then sound 2.
 *          0x3C8: the plain event 0x26A, then sound 2.
 *          0x3C9: the text of control 0x3C9 of the menu dialog goes into a string; when it is not empty, the event 0x26 goes
 *                 out with wParam = the address of the string; the string is freed; CGuiEventHandler::ShowMenuRows4; sound 1.
 *          The other ids return true at once.
 *   msg 4: control 0x3C9: ShowMenuRows4, then sound 0.
 *   msg 5 / 6: the font of control 0x3BE..0x3C1 (low word of wParam) is set large (msg 5) or small (msg 6).
 *   msg 8 / 9: the tooltip of lParam (the empty text for -1), the plain or the extended one.
 *   msg 10: the fonts of 0x3BE..0x3C1 are set small; then the signed high word of wParam moves the menu list: above 0 it
 *           refreshes at scroll - 1, below 0 at scroll + 1, each followed by sound 2; 0 does nothing more.
 * All other messages return true.
 */
#include "s4.h"
#include "CGuiEventHandler.hpp"
#include "CMenuItemList.hpp"
#include "engine/IEventEngine.hpp"
#include "engine/IGuiEngine.hpp"
#include "msvc6_string.h"
#include "game/states/DialogProcHelpers.hpp"

using namespace game::states::dialogproc;

namespace {

/* the font messages of this procedure (the others are in DialogProcHelpers.hpp) */
constexpr int MSG_FONT_LARGE = 5;
constexpr int MSG_FONT_SMALL = 6;

/* the menu dialog's controls and events of this procedure */
constexpr unsigned CONTROL_ROW_FIRST = 0x3BE;      /* the four rows of the menu list: 0x3BE..0x3C1 */
constexpr unsigned CONTROL_ROW_LAST = 0x3C1;
constexpr unsigned CONTROL_MOVE_UP = 0x3C6;        /* the list moves one row up (refresh at scroll - 1) */
constexpr unsigned CONTROL_MOVE_DOWN = 0x3C7;      /* the list moves one row down (refresh at scroll + 1) */
constexpr unsigned CONTROL_PLAIN = 0x3C8;          /* sends the plain event 0x26A */
constexpr unsigned CONTROL_TEXT = 0x3C9;           /* the text control of the menu dialog */

constexpr unsigned EVENT_ROW = 0x1771;             /* sent by the rows 0x3BE..0x3C1, wParam = the row's font word */
constexpr unsigned EVENT_TEXT = 0x26;              /* sent for a non-empty text, wParam = the address of the string */
constexpr unsigned EVENT_PLAIN = 0x26A;            /* sent by control 0x3C8 */

constexpr int SOUND_HOVER_OFF = 0;                 /* the GUI sound 0 after the row events and the 0x3C9 message 4 */
constexpr int SOUND_TEXT = 1;                      /* the GUI sound 1 after the text control */
constexpr int SOUND_LIST = 2;                      /* the click sound after the list moves */

/* the scroll position of the menu list (0xA30C84) and the font word of row k (0xA18284 + 0x10 * k) */
int32_t &MenuScrollPosition() { return GAME_VAR(int32_t, 0x00A30C84); }
int32_t &MenuRowFont(unsigned k) { return GAME_VAR(int32_t, 0x00A18284 + 0x10 * k); }

/* the menu list refreshes at the scroll position moved by delta, then the click sound */
void MoveMenuList(int32_t delta)
{
    CMenuItemList::Instance().Refresh(MenuScrollPosition() + delta);
    S4R_GuiSound(SOUND_LIST);
}

/* control 0x3C9: the text of the menu dialog's control goes into a string; a non-empty one is sent with the event 0x26 */
void SendMenuText()
{
    msvc6::MsvcString text;
    text.InitEmpty();
    const char *s = engine::IGuiEngine::Current()->GetText(CGuiEventHandler::Current()->menuDialog, CONTROL_TEXT);
    if (s != nullptr)
        text.Assign(s);
    if (text.len != 0) {
        engine::CEvn_Event ev(EVENT_TEXT, (unsigned)(uintptr_t)&text, 0);
        engine::IEventEngine::Current()->SendAMessage(ev);
    }
    text.Free(); /* the original erases the string before its destructor; the contents are not read after the event */
}

} // namespace

/* 0x562D60 (cdecl; the menu dialogs of a local game; see the header comment above for the messages). */
bool CC_CDECL S4R_MenuDialog_MessageProc(int msg, int wParam, int lParam)
{
    if (!engine::IEventEngine::Current())
        return false;
    const unsigned control = (unsigned)wParam & WORD_MASK;
    switch (msg) {
    case MSG_TEXTS:                                 /* msg 0 */
        CGuiEventHandler::ShowMenuEditRows();
        return true;
    case MSG_SOUND:                                 /* msg 1 */
        if (Bit16((unsigned)wParam) != 0)
            S4R_GuiSound(SOUND_TEXT);
        return true;
    case 2:
        if (control == CONTROL_TEXT)
            S4R_GuiSound(SOUND_TEXT);
        return true;
    case MSG_EVENT:                                 /* msg 3 */
        if (control >= CONTROL_ROW_FIRST && control <= CONTROL_ROW_LAST) {
            const unsigned k = control - CONTROL_ROW_FIRST;
            engine::CEvn_Event ev(EVENT_ROW, (unsigned)MenuRowFont(k), 0);
            engine::IEventEngine::Current()->SendAMessage(ev);
            S4R_GuiSound(SOUND_HOVER_OFF);
        } else if (control == CONTROL_MOVE_UP) {
            MoveMenuList(-1);
        } else if (control == CONTROL_MOVE_DOWN) {
            MoveMenuList(1);
        } else if (control == CONTROL_PLAIN) {
            SendPlainEvent(EVENT_PLAIN);
            S4R_GuiSound(SOUND_LIST);
        } else if (control == CONTROL_TEXT) {
            SendMenuText();
            CGuiEventHandler::ShowMenuRows4();
            S4R_GuiSound(SOUND_TEXT);
        }
        return true;
    case 4:                                         /* msg 4 */
        if (control == CONTROL_TEXT) {
            CGuiEventHandler::ShowMenuRows4();
            S4R_GuiSound(SOUND_HOVER_OFF);
        }
        return true;
    case MSG_FONT_LARGE:                            /* msg 5 */
    case MSG_FONT_SMALL:                            /* msg 6 */
        if (control >= CONTROL_ROW_FIRST && control <= CONTROL_ROW_LAST)
            CGuiEventHandler::SetMenuFonts(control, msg == MSG_FONT_LARGE ? 1 : 0);
        return true;
    case MSG_TOOLTIP:                               /* msg 8 */
        SetTooltipOf(lParam, false);
        return true;
    case MSG_TOOLTIP_EXT:                           /* msg 9 */
        SetTooltipOf(lParam, true);
        return true;
    case 10:                                        /* msg 10 */
        for (unsigned row = CONTROL_ROW_FIRST; row <= CONTROL_ROW_LAST; ++row)
            CGuiEventHandler::SetMenuFonts(row, 0);
        {
            const int16_t move = (int16_t)((unsigned)wParam >> 16);
            if (move > 0)
                MoveMenuList(-1);
            else if (move < 0)
                MoveMenuList(1);
        }
        return true;
    default:
        return true;
    }
}
