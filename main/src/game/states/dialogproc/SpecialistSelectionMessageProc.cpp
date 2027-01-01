/*
 * game/states/dialogproc/SpecialistSelectionMessageProc.cpp - the message procedure of dialog 0x2C (0x52DC30; cdecl: msg, wParam, lParam; returns
 * false without the event engine, true otherwise). The dialog is the type panel of object type 19. Ported from the listing.
 * The original's exception frame only restores fs:[0] on the way out. The CEvn_Logic records are plain stack objects
 * without destructor work, so the port has no unwind guard. The events built with the imported CEvn_Event constructor
 * (the 0x5BA path with bit 16 set) follow the convention of game/states/dialogproc/InGameMessageDialogs.cpp.
 *   msg 0: the text 0x376 is set into control 0x5AA of dialog 0x2C, then the refresh S4R_RefreshDialog2CRows (0x52DBB0).
 *   msg 1: the GUI sound of bit 16 of lParam (0 or 1).
 *   msg 3: the low word of wParam picks the event. 0x5B9 sends the logic 0x19F; 0x5BA sends the logic 0x1C2 when bit 16 of
 *          wParam is set, else the logic 0x1CC and then the plain event 0x260 (CEvn_Event, the listing at 0x52DE5D);
 *          0x5BB sends the logic 0x1A7. All with wParam 0 and lParam 0, each group followed by the GUI sound 2.
 *   msg 8 / 9: the tooltip of lParam (the empty text for -1), the plain or the extended one.
 * All other messages return true.
 */
#include "msvc6.h"
#include "game/states/dialogproc/MessageProcs.hpp"
#include "resources/GuiSound.hpp"
#include "engine/IEventEngine.hpp"
#include "engine/IGuiEngine.hpp"
#include "resources/CTextManager.hpp"
#include "game/GuiRefresh.hpp"
#include "game/states/dialogproc/DialogProcHelpers.hpp"
#include "engine/GuiDialog.hpp"
#include "game/GuiButton.hpp"

using ::game::ControlWord;
using ::game::GuiButton;

using namespace game::states::dialogproc;

namespace {

/* the dialog and its text control */
constexpr engine::GuiDialog DIALOG = engine::GuiDialog::Dialog2C;                       /* the dialog id of the texts */
constexpr int CONTROL_TEXT = 0x5AA;                /* the control of the text 0x376 */
constexpr unsigned TEXT_ID = 0x376;

/* the event 0x5BA without bit 16: the logic 0x1CC, then the plain CEvn_Event 0x260 (wParam 0, lParam 0), then the GUI sound 2.
   The listing sends both events through the same engine pointer (0x52DE5D to 0x52DF8F). */
void SendLogicThenEventThenSound(unsigned logicType, unsigned eventType)
{
    engine::CEvn_Logic logic(logicType, 0, 0);
    engine::IEventEngine::Current()->SendAMessage(logic);
    engine::CEvn_Event event(eventType, 0, 0);
    engine::IEventEngine::Current()->SendAMessage(event);
    S4R_GuiSound(SOUND_CLICK);
}

} // namespace

/* 0x52DC30 (cdecl; dialog 0x2C). See the header comment above for the messages. */
bool CC_CDECL S4R_SpecialistSelection_MessageProc(int msg, int wParam, int lParam)
{
    if (!engine::IEventEngine::Current())
        return false;
    switch (msg) {
    case MSG_TEXTS:
        engine::IGuiEngine::Current()->SetText(DIALOG, CONTROL_TEXT, resources::CTextManager::Current()->GetText(TEXT_ID));
        S4R_RefreshDialog2CRows();
        return true;
    case MSG_SOUND:
        S4R_GuiSound(Bit16((unsigned)lParam));
        return true;
    case MSG_EVENT: {
        const unsigned word = (unsigned)wParam & WORD_MASK;
        const unsigned wordBit16 = (unsigned)wParam & SOUND_FLAG;
        switch (word) {
        case ControlWord(GuiButton::SpecialistSelectionSelectWounded): SendLogicThenSound(0x19F, 0, 0); break;
        case ControlWord(GuiButton::SpecialistSelectionSidebarGroups):
            if (wordBit16)
                SendLogicThenSound(0x1C2, 0, 0);
            else
                SendLogicThenEventThenSound(0x1CC, EVENT_PLAIN_AFTER_1CC);
            break;
        case ControlWord(GuiButton::SpecialistSelectionTransformSpecialists): SendLogicThenSound(0x1A7, 0, 0); break;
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
