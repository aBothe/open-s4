/*
 * game/states/dialogproc/StatisticsTabMessageProc.cpp - the message procedure of the in-game dialog 6 (0x570200; cdecl: msg, wParam,
 * lParam; returns false without the event engine, true otherwise). MainMessageProc opens it with control 0x261
 * (OpenDialogCase(6, ...)). Ported from the listing; the original's exception frame only restores fs:[0], and its events are
 * temporaries, so the port has no unwind guard.
 *   msg 0: SelectControl(6, 0x618, true) on the GUI engine.
 *   msg 1: the GUI sound 1 when bit 16 of wParam is set, else 0.
 *   msg 3: the low word of wParam is the control 0x618..0x61A; any other control does nothing. No click sound is played here.
 *          0x618: the logic event 0x192 (lParam 0); then, when the handler exists, the panel swap to dialog 0x1C (procedure
 *                 CPlayerStatisticGraph::MessageProc1C, 0x56C680) and the redraw S4R_CGuiEventHandler_DrawPanel1C.
 *          0x619: the logic event 0x192 (lParam 0); then, when the handler exists, the panel swap to dialog 0x4B (procedure
 *                 CPlayerStatisticGraph::MessageProc4B, 0x56AFC0) and the redraw S4R_CGuiEventHandler_DrawPanel4B.
 *          0x61A: the logic event 0x192 (lParam 0); then, when the handler exists, the panel swap to dialog 0x4C (procedure
 *                 CLocalStatisticGraph::DialogProc, 0x5693F0) and the redraw S4R_CGuiEventHandler_DrawPanel4C.
 *   msg 8 / 9: the tooltip of lParam (the empty text for -1), the plain or the extended one.
 *   every other message returns true.
 * The panel swap is game/states/dialogproc/DialogPanelSwap.hpp.
 */
#include "msvc6.h"
#include "resources/GuiSound.hpp"
#include "CGuiEventHandler.hpp"
#include "engine/IEventEngine.hpp"
#include "engine/IGuiEngine.hpp"
#include "game/statistics/CLocalStatisticGraph.hpp"
#include "game/statistics/CPlayerStatisticGraph.hpp"
#include "game/states/dialogproc/DialogPanelSwap.hpp"
#include "game/states/dialogproc/DialogProcHelpers.hpp"
#include "game/states/dialogproc/InGameDialogProcs.hpp"
#include "engine/GuiDialog.hpp"
#include "game/GuiButton.hpp"

using ::game::ControlWord;
using ::game::GuiButton;

using namespace game::states::dialogproc;

namespace {

/* the dialog number of this procedure and the controls 0x618..0x61A */
constexpr engine::GuiDialog DIALOG_NUMBER = engine::GuiDialog::Dialog06;
constexpr unsigned CONTROL_FIRST = ControlWord(GuiButton::StatisticsTabWarriors);
constexpr unsigned CONTROL_LAST = ControlWord(GuiButton::StatisticsTabGoods);

/* the swap of a panel dialog and its redraw; the original makes both only when the handler exists */
void SwapAndDraw(engine::GuiDialog dialog, GuiDialogProc proc, void (*draw)())
{
    if (CGuiEventHandler::Current() == nullptr)
        return;
    SwapPanelDialog(dialog, proc);
    draw();
}

/* a click: the logic event 0x192 (lParam 0), then the panel swap of the control */
void OnClick(unsigned control)
{
    SendLogic(0x192, 0, 0);
    switch (control) {
    case ControlWord(GuiButton::StatisticsTabWarriors): SwapAndDraw(engine::GuiDialog::Dialog1C, S4R_CPlayerStatisticGraph_MessageProc1C, S4R_CGuiEventHandler_DrawPanel1C); break;
    case ControlWord(GuiButton::StatisticsTabLand): SwapAndDraw(engine::GuiDialog::Dialog4B, S4R_CPlayerStatisticGraph_MessageProc4B, S4R_CGuiEventHandler_DrawPanel4B); break;
    default:    SwapAndDraw(engine::GuiDialog::Dialog4C, S4R_CLocalStatisticGraph_DialogProc, S4R_CGuiEventHandler_DrawPanel4C); break;
    }
}

} // namespace

/* 0x570200 (cdecl; the in-game dialog 6). See the file comment above. */
bool CC_CDECL S4R_StatisticsTab_MessageProc(int msg, int wParam, int lParam)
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
