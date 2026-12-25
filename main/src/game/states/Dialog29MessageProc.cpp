/*
 * game/states/Dialog29MessageProc.cpp - the message procedure of dialog 0x29 (0x52ECC0; cdecl: msg, wParam, lParam; returns
 * false without the event engine, true otherwise). The dialog is the type panel of object types 21, 22 and 24. Ported from
 * the listing. The original's exception frame only restores fs:[0] on the way out. The CEvn_Logic records are plain stack
 * objects without destructor work, so the port has no unwind guard. The events built with the imported CEvn_Event
 * constructor (0x6B1 and 0x6B5) follow the convention of game/states/InGameMessageDialogs.cpp (FromImport).
 *   msg 0: the refresh S4R_RefreshDialog29Goods (0x52E850).
 *   msg 1: the GUI sound of bit 16 of lParam (0 or 1).
 *   msg 3: the low word of wParam picks the event: 0x6B1 sends the logic 0x1AB, 0x6B5 the logic 0x1A1, 0x6D6 the logic 0x1A3,
 *          0x6D7 the logic 0x1A5 and 0x6D8 the logic 0x1C0 (each with wParam 0 and lParam 0, then the GUI sound 2).
 *   msg 8 / 9: the tooltip of lParam (the empty text for -1), the plain or the extended one.
 * All other messages return true.
 */
#include "s4.h"
#include "engine/IEventEngine.hpp"
#include "engine/IGuiEngine.hpp"
#include "resources/CTextManager.hpp"
#include "game/GuiRefreshDialog29Goods.hpp"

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

/* 0x52ECC0 (cdecl; dialog 0x29). See the header comment above for the messages. */
bool CC_CDECL S4R_Dialog29_MessageProc(int msg, int wParam, int lParam)
{
    if (!engine::IEventEngine::Current())
        return false;
    switch (msg) {
    case MSG_TEXTS:
        S4R_RefreshDialog29Goods();
        return true;
    case MSG_SOUND:
        S4R_GuiSound(SoundOfWord((unsigned)lParam));
        return true;
    case MSG_EVENT: {
        const unsigned word = (unsigned)wParam & WORD_MASK;
        switch (word) {
        case 0x6B1: SendLogicThenSound(0x1AB, 0, 0); break;
        case 0x6B5: SendLogicThenSound(0x1A1, 0, 0); break;
        case 0x6D6: SendLogicThenSound(0x1A3, 0, 0); break;
        case 0x6D7: SendLogicThenSound(0x1A5, 0, 0); break;
        case 0x6D8: SendLogicThenSound(0x1C0, 0, 0); break;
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
