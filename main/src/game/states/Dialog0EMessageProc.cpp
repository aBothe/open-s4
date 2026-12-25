/*
 * game/states/Dialog0EMessageProc.cpp - the message procedure of dialog 0x0E (0x527C20; cdecl: msg, wParam, lParam; returns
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
#include "s4.h"
#include "engine/IEventEngine.hpp"
#include "engine/IGuiEngine.hpp"
#include "resources/CTextManager.hpp"
#include "game/GuiRefreshBuildingSite.hpp"

namespace {

/* the message numbers */
constexpr int MSG_TEXTS = 0;
constexpr int MSG_SOUND = 1;
constexpr int MSG_EVENT = 3;
constexpr int MSG_TOOLTIP = 8;
constexpr int MSG_TOOLTIP_EXT = 9;

constexpr unsigned WORD_MASK = 0xFFFF;             /* the control id (low word of wParam) */
constexpr unsigned SOUND_FLAG = 0x10000;           /* bit 16 of a word: the sound 1 (not 0) */
constexpr int SOUND_AFTER_EVENT = 2;               /* the sound the events of the dialog play */
constexpr int CONTROL_NONE = -1;                   /* lParam -1: the empty tooltip */

/* the GUI sound of a word: 1 when bit 16 is set, else 0 (the original's shr 0x10 and test cl,1) */
int SoundOfWord(unsigned word)
{
    return (word & SOUND_FLAG) ? 1 : 0;
}

/* a CEvn_Logic of the type with wParam and lParam, sender 0, sent to the event engine; the GUI sound 2 follows */
void SendLogicThenSound(unsigned type, unsigned wParam, unsigned lParam)
{
    engine::CEvn_Logic ev(type, wParam, 0);
    ev.lParam = lParam;
    engine::IEventEngine::Current()->SendAMessage(ev);
    S4R_GuiSound(SOUND_AFTER_EVENT);
}

/* the events 0x197 and 0x1A1 of the dialog: nothing while the busy flag 0xA094D0 is set; else the logic of the type with
   lParam = bit 16 of the message's wParam (the original tests it with shr 0x10 and test dl,1) */
void SendBusyGatedLogicThenSound(unsigned type, unsigned wParam)
{
    if (GAME_VAR(uint8_t, 0x00A094D0) != 0)
        return;
    SendLogicThenSound(type, 0, SoundOfWord(wParam));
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

} // namespace

/* 0x527C20 (cdecl; dialog 0x0E, the building site panel). See the header comment above for the messages. */
bool CC_CDECL S4R_Dialog0E_MessageProc(int msg, int wParam, int lParam)
{
    if (!engine::IEventEngine::Current())
        return false;
    switch (msg) {
    case MSG_TEXTS:
        GAME_VAR(uint8_t, 0x00A094D0) = 0;
        S4R_RefreshBuildingSitePanel();
        return true;
    case MSG_SOUND:
        S4R_GuiSound(SoundOfWord((unsigned)lParam));
        return true;
    case MSG_EVENT: {
        const unsigned word = (unsigned)wParam & WORD_MASK;
        switch (word) {
        case 0x194: SendLogicThenSound(0x198, 0, 0); break;
        case 0x195: SendLogicThenSound(0x193, 0, 0); break;
        case 0x196: SendLogicThenSound(0x194, 0, 0); break;
        case 0x197: SendBusyGatedLogicThenSound(0x196, (unsigned)wParam); break;
        case 0x1A1: SendBusyGatedLogicThenSound(0x197, (unsigned)wParam); break;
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
