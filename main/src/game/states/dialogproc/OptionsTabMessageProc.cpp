/*
 * game/states/dialogproc/OptionsTabMessageProc.cpp - the message procedure of the in-game dialog 7 (0x56F860; cdecl: msg, wParam,
 * lParam; returns false without the event engine, true otherwise). MainMessageProc opens it with control 0x262
 * (OpenDialogCase(7, ...)). Ported from the listing; the original's exception frame only restores fs:[0], and its events are
 * temporaries, so the port has no unwind guard.
 *   msg 0: SelectControl(7, 0x3FD, true) on the GUI engine.
 *   msg 1: the GUI sound 1 when bit 16 of wParam is set, else 0.
 *   msg 3: the low word of wParam is the control 0x3FD..0x400; any other control does nothing. Each control plays the click
 *          sound 2 first, then sends:
 *          0x3FD: the logic event 0x192 (lParam 0), the plain event 0x1A.
 *          0x3FE: the logic event 0x192 (lParam 0), the plain event 0x1B.
 *          0x3FF: the logic event 0x192 (lParam 0), the plain event 0x1C.
 *          0x400: the logic event 0x192 (lParam 0), the plain event 0x1D.
 *   msg 8 / 9: the tooltip of lParam (the empty text for -1), the plain or the extended one.
 *   every other message returns true.
 */
#include "msvc6.h"
#include "resources/GuiSound.hpp"
#include "engine/IEventEngine.hpp"
#include "engine/IGuiEngine.hpp"
#include "game/states/dialogproc/DialogProcHelpers.hpp"
#include "game/states/dialogproc/InGameDialogProcs.hpp"
#include "engine/GuiDialog.hpp"
#include "game/GuiButton.hpp"

using ::game::ControlWord;
using ::game::GuiButton;

using namespace game::states::dialogproc;

namespace {

/* the dialog number of this procedure and the controls 0x3FD..0x400 */
constexpr engine::GuiDialog DIALOG_NUMBER = engine::GuiDialog::Dialog07;
constexpr unsigned CONTROL_FIRST = ControlWord(GuiButton::OptionsTabGraphics);
constexpr unsigned CONTROL_LAST = ControlWord(GuiButton::OptionsTabMessageFilter);

/* a click: the sound 2, the logic event 0x192, then the plain event of the control */
void OnClick(unsigned control)
{
    S4R_GuiSound(SOUND_CLICK);
    SendLogic(0x192, 0, 0);
    switch (control) {
    case ControlWord(GuiButton::OptionsTabGraphics): SendPlainEvent(0x1A); break;
    case ControlWord(GuiButton::OptionsTabSound): SendPlainEvent(0x1B); break;
    case ControlWord(GuiButton::OptionsTabGameSettings): SendPlainEvent(0x1C); break;
    default:    SendPlainEvent(0x1D); break;
    }
}

} // namespace

/* 0x56F860 (cdecl; the in-game dialog 7). See the file comment above. */
bool CC_CDECL S4R_OptionsTab_MessageProc(int msg, int wParam, int lParam)
{
    if (!engine::IEventEngine::Current())
        return false;
    const unsigned control = (unsigned)wParam & WORD_MASK;
    switch (msg) {
    case MSG_TEXTS:                                 /* msg 0 */
        engine::IGuiEngine::Current()->SelectControl(DIALOG_NUMBER, CONTROL_FIRST, true);
        return true;
    case MSG_SOUND:                                 /* msg 1 */
        S4R_GuiSound(Bit16((unsigned)wParam));
        return true;
    case MSG_EVENT:                                 /* msg 3 */
        if (control >= CONTROL_FIRST && control <= CONTROL_LAST)
            OnClick(control);
        return true;
    case MSG_TOOLTIP:                               /* msg 8 */
        SetTooltipOf(lParam, false);
        return true;
    case MSG_TOOLTIP_EXT:                           /* msg 9 */
        SetTooltipOf(lParam, true);
        return true;
    default:
        return true;
    }
}
