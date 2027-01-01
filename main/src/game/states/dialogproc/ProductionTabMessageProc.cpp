/*
 * game/states/dialogproc/ProductionTabMessageProc.cpp - the message procedure of the in-game dialog 5 (0x56FD90; cdecl: msg, wParam,
 * lParam; returns false without the event engine, true otherwise). MainMessageProc opens it with control 0x260
 * (OpenDialogCase(5, ...)). Ported from the listing; the original's exception frame only restores fs:[0], and its events are
 * temporaries, so the port has no unwind guard.
 *   msg 0: SelectControl(5, 0x42D, true) on the GUI engine.
 *   msg 1: the GUI sound 1 when bit 16 of wParam is set, else 0.
 *   msg 3: the low word of wParam is the control 0x42B..0x42D; any other control does nothing:
 *          0x42B: the click sound 2, the logic event 0x192 (lParam 0), then the panel swap to dialog 0x1A with the info panel
 *                 procedure S4R_Distribution_MessageProc (game/states/dialogproc/DialogPanelSwap.hpp).
 *          0x42C: the click sound 2, the logic events 0x192 and 0x1B1 (lParam 0).
 *          0x42D: the click sound 2, the logic events 0x192 and 0x1B0 (lParam 0).
 *   msg 8 / 9: the tooltip of lParam (the empty text for -1), the plain or the extended one.
 *   every other message returns true.
 */
#include "msvc6.h"
#include "resources/GuiSound.hpp"
#include "engine/IEventEngine.hpp"
#include "engine/IGuiEngine.hpp"
#include "game/info/CInfoPanel.hpp"
#include "game/states/dialogproc/DialogPanelSwap.hpp"
#include "game/states/dialogproc/DialogProcHelpers.hpp"
#include "game/states/dialogproc/InGameDialogProcs.hpp"
#include "engine/GuiDialog.hpp"
#include "game/GuiButton.hpp"

using ::game::ControlWord;
using ::game::GuiButton;

using namespace game::states::dialogproc;

namespace {

/* the dialog number of this procedure and the controls 0x42B..0x42D */
constexpr engine::GuiDialog DIALOG_NUMBER = engine::GuiDialog::Dialog05;
constexpr unsigned CONTROL_FIRST = ControlWord(GuiButton::ProductionTabDistribution);
constexpr unsigned CONTROL_LAST = ControlWord(GuiButton::ProductionTabGoods);

/* the dialog that control 0x42B opens (0x1A, the info panel) */
constexpr engine::GuiDialog DIALOG_1A = engine::GuiDialog::Dialog1A;

/* a click: the sound 2, then the logic event 0x192 and the logic event of the control (0x42B opens dialog 0x1A instead) */
void OnClick(unsigned control)
{
    S4R_GuiSound(SOUND_CLICK);
    SendLogic(0x192, 0, 0);
    switch (control) {
    case ControlWord(GuiButton::ProductionTabDistribution): SwapPanelDialog(DIALOG_1A, S4R_Distribution_MessageProc); break;
    case ControlWord(GuiButton::ProductionTabTransportPriority): SendLogic(0x1B1, 0, 0); break;
    default:    SendLogic(0x1B0, 0, 0); break;
    }
}

} // namespace

/* 0x56FD90 (cdecl; the in-game dialog 5). See the file comment above. */
bool CC_CDECL S4R_ProductionTab_MessageProc(int msg, int wParam, int lParam)
{
    if (!engine::IEventEngine::Current())
        return false;
    const unsigned control = (unsigned)wParam & WORD_MASK;
    switch (msg) {
    case MSG_TEXTS:                                 /* msg 0 */
        engine::IGuiEngine::Current()->SelectControl(DIALOG_NUMBER, CONTROL_LAST, true);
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
