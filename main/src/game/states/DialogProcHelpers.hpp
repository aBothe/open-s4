/* game/states/DialogProcHelpers.hpp - the helpers that the GUI dialog message procedures share: the message numbers, the bit
 * of a word, the events sent to the event engine and the tooltips. Each one was the same body in the anonymous namespaces of
 * the procedure files (InGameMessageDialogs*, Dialog0E, 1E, 29, 2C, GuiDialogMessageProcs, NetworkMenuDialogMessageProc,
 * OptionsDialog26MessageProc, CGuiEventHandler_InGameSave and _InfoPanel). Inline functions and constants in
 * game::states::dialogproc; no types. The procedures call them unqualified after `using namespace game::states::dialogproc;`.
 */
#ifndef S4R_DIALOGPROCHELPERS_HPP
#define S4R_DIALOGPROCHELPERS_HPP

#include "s4.h"
#include "engine/IEventEngine.hpp"
#include "engine/IGuiEngine.hpp"
#include "resources/CTextManager.hpp"

namespace game {
namespace states {
namespace dialogproc {

/* the message numbers of the dialog procedures (msg of the GuiEngine: 0 texts, 1 sound, 3 event, 8 / 9 tooltips) */
constexpr int MSG_TEXTS = 0;
constexpr int MSG_SOUND = 1;
constexpr int MSG_EVENT = 3;
constexpr int MSG_TOOLTIP = 8;
constexpr int MSG_TOOLTIP_EXT = 9;

constexpr unsigned WORD_MASK = 0xFFFF;             /* the control id (low word of wParam) */
constexpr unsigned SOUND_FLAG = 0x10000;           /* bit 16 of a word: the sound 1 (not 0), or the on flag of an option */
constexpr int SOUND_CLICK = 2;                     /* the click sound that the events of the dialogs play */
constexpr int CONTROL_NONE = -1;                   /* lParam -1: the empty tooltip */

/* the plain event the original sends right after the logic event 0x1CC (the dialogs 0x13, 0x17, 0x18, 0x28 and 0x2C) */
constexpr unsigned EVENT_PLAIN_AFTER_1CC = 0x260;

/* 1 when bit 16 of the word is set, else 0 (the original's shr 0x10 and test cl,1); the GUI sound of a word reads it too */
inline int Bit16(unsigned word)
{
    return (word & SOUND_FLAG) ? 1 : 0;
}

/* a CEvn_Logic of the type with wParam and lParam (sender 0), sent to the event engine */
inline void SendLogic(unsigned type, unsigned wParam, unsigned lParam)
{
    ::engine::CEvn_Logic ev(type, wParam, 0);
    ev.lParam = lParam;
    ::engine::IEventEngine::Current()->SendAMessage(ev);
}

/* the same logic event as SendLogic, then the GUI sound 2 (the click sound) */
inline void SendLogicThenSound(unsigned type, unsigned wParam, unsigned lParam)
{
    SendLogic(type, wParam, lParam);
    S4R_GuiSound(SOUND_CLICK);
}

/* a plain CEvn_Event of the type (wParam 0, lParam 0) sent to the event engine */
inline void SendPlainEvent(unsigned type)
{
    ::engine::CEvn_Event ev(type, 0, 0);
    ::engine::IEventEngine::Current()->SendAMessage(ev);
}

/* a CEvn_Logic made by the imported constructor of CEvn_Event (0x5C10B0, the call the original makes with four arguments), then given
 * the Logic vtable and the zero logic fields by FromImport; lParam is set after the call (the same convention as InGameMessageDialogs) */
inline void SendLogicImported(unsigned type, unsigned wParam, unsigned lParam)
{
    ::engine::CEvn_Logic ev(type, wParam, 0);
    ::engine::CEvn_Logic::FromImport(&ev, type, wParam, 0);
    ev.lParam = lParam;
    ::engine::IEventEngine::Current()->SendAMessage(ev);
}

/* the tooltip of the dialog's bottom control: the text of lParam, the empty text for -1; plain or extended */
inline void SetTooltipOf(int lParam, bool extended)
{
    const char *text = (lParam == CONTROL_NONE)
        ? ::engine::IGuiEngine::EmptyText()
        : ::resources::CTextManager::Current()->GetText(lParam);
    if (extended)
        ::engine::IGuiEngine::Current()->SetTooltipExt(text);
    else
        ::engine::IGuiEngine::Current()->SetTooltip(text);
}

} // namespace dialogproc
} // namespace states
} // namespace game

#endif
