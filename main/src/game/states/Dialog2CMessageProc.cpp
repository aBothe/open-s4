/*
 * game/states/Dialog2CMessageProc.cpp - the message procedure of dialog 0x2C (0x52DC30; cdecl: msg, wParam, lParam; returns
 * false without the event engine, true otherwise). The dialog is the type panel of object type 19. Ported from the listing.
 * The original's exception frame only restores fs:[0] on the way out. The CEvn_Logic records are plain stack objects
 * without destructor work, so the port has no unwind guard. The events built with the imported CEvn_Event constructor
 * (the 0x5BA path with bit 16 set) follow the convention of game/states/InGameMessageDialogs.cpp (FromImport).
 *   msg 0: the text 0x376 is set into control 0x5AA of dialog 0x2C, then the refresh S4R_RefreshDialog2CRows (0x52DBB0).
 *   msg 1: the GUI sound of bit 16 of lParam (0 or 1).
 *   msg 3: the low word of wParam picks the event. 0x5B9 sends the logic 0x19F; 0x5BA sends the logic 0x1C2 when bit 16 of
 *          wParam is set, else the logic 0x1CC and then the plain event 0x260 (CEvn_Event, the listing at 0x52DE5D);
 *          0x5BB sends the logic 0x1A7. All with wParam 0 and lParam 0, each group followed by the GUI sound 2.
 *   msg 8 / 9: the tooltip of lParam (the empty text for -1), the plain or the extended one.
 * All other messages return true.
 */
#include "s4.h"
#include "engine/IEventEngine.hpp"
#include "engine/IGuiEngine.hpp"
#include "resources/CTextManager.hpp"
#include "game/GuiRefresh.hpp"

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
constexpr int DIALOG = 0x2C;                       /* the dialog id of the texts */
constexpr int CONTROL_TEXT = 0x5AA;                /* the control of the text 0x376 */
constexpr unsigned TEXT_ID = 0x376;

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

/* the event 0x5BA without bit 16: the logic 0x1CC, then the plain CEvn_Event 0x260 (wParam 0, lParam 0), then the GUI sound 2.
   The listing sends both events through the same engine pointer (0x52DE5D to 0x52DF8F). */
void SendLogicThenEventThenSound(unsigned logicType, unsigned eventType)
{
    engine::CEvn_Logic logic(logicType, 0, 0);
    engine::IEventEngine::Current()->SendAMessage(logic);
    engine::CEvn_Event event(eventType, 0, 0);
    engine::IEventEngine::Current()->SendAMessage(event);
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

/* 0x52DC30 (cdecl; dialog 0x2C). See the header comment above for the messages. */
bool CC_CDECL S4R_Dialog2C_MessageProc(int msg, int wParam, int lParam)
{
    if (!engine::IEventEngine::Current())
        return false;
    switch (msg) {
    case MSG_TEXTS:
        engine::IGuiEngine::Current()->SetText(DIALOG, CONTROL_TEXT, resources::CTextManager::Current()->GetText(TEXT_ID));
        S4R_RefreshDialog2CRows();
        return true;
    case MSG_SOUND:
        S4R_GuiSound(SoundOfWord((unsigned)lParam));
        return true;
    case MSG_EVENT: {
        const unsigned word = (unsigned)wParam & WORD_MASK;
        const unsigned wordBit16 = (unsigned)wParam & SOUND_FLAG;
        switch (word) {
        case 0x5B9: SendLogicThenSound(0x19F, 0, 0); break;
        case 0x5BA:
            if (wordBit16)
                SendLogicThenSound(0x1C2, 0, 0);
            else
                SendLogicThenEventThenSound(0x1CC, 0x260);
            break;
        case 0x5BB: SendLogicThenSound(0x1A7, 0, 0); break;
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
