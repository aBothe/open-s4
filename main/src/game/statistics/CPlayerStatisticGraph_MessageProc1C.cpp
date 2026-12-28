/* game/statistics/CPlayerStatisticGraph_MessageProc1C.cpp - 0x56C680 (cdecl; msg, wParam, lParam; ret 0; returns al): the message
 * procedure of the statistic panel dialog 0x1C, on the object Panel1C() (global 0xA30D40).
 *   msg 0: init. suppressRedraw = 1, pixels = null, largest = 100, playerCount = 0, RedrawRescaled, RefreshLegend, xScale = width * (1/15),
 *          mode = 0, series = 0, SelectControl(0x1C, 0x61C / 0x63D / 0x61F, true), suppressRedraw = 0, SetModeTexts, DrawPanel1C.
 *   msg 1: GuiSound(bit 16 of lParam).
 *   msg 3: GuiSound(2) (the click), then the control (low word of wParam):
 *          0x61C..0x61E: mode 0, 1, 2; then SetModeTexts and DrawPanel1C, unless suppressRedraw is set.
 *          0x61F..0x626: visible[0..7] toggled; rescale = 1; DrawPanel1C, unless suppressRedraw is set.
 *          0x63D..0x640: series 3, 4, 5, 6; rescale = 1; DrawPanel1C, unless suppressRedraw is set.
 *          0x641 / 0x642: labelColumn + 1 (at most 15) / - 1 (at least 0); DrawPanel1C (no suppressRedraw test).
 *          0x643 / 0x644: largest down / up (ShrinkLargest / GrowLargest with RedrawRescaled).
 *          other controls: nothing.
 *   msg 8 / 9: Draw1C first for msg 8 only; then the tooltip of lParam (plain / extended).
 *   msg 10: the wheel delta (signed high word of wParam): above 10 ShrinkLargest, below 10 GrowLargest, 10 nothing.
 *   msg 11: DrawPanel1C. Every other message: nothing.
 * The original is a switch with two jump tables (0x56CA80 for msg, 0x56CAB0 and the byte map 0x56CB00 for the control); the
 * shared tails are DrawPanel1C and SetModeTexts1C (0x56C550) with the suppressRedraw test.
 * Floating point: largest and xScale are display-only (statistic scale); plain float arithmetic may differ from the x87 code in the
 * last bit (the original keeps the 80-bit intermediate of each product and sum).
 * The event engine is checked first; without it the procedure returns false. */
#include "engine/ExeImage.hpp"
#include "s4.h"
#include "CGuiEventHandler.hpp"
#include "engine/IEventEngine.hpp"
#include "engine/IGuiEngine.hpp"
#include "game/statistics/CPlayerStatisticGraph.hpp"
#include "game/statistics/CPlayerStatisticLegend.hpp"
#include "game/states/DialogProcHelpers.hpp"

namespace game::statistics {

namespace {

/* the panel dialog and its controls (the ids of the original; the mode, series and visibility controls are ranges) */
constexpr int32_t PANEL_DIALOG = 0x1C;
constexpr int32_t CONTROL_MODE_FIRST = 0x61C;     /* 0x61C..0x61E: mode 0, 1, 2 */
constexpr int32_t CONTROL_VISIBLE_FIRST = 0x61F;  /* 0x61F..0x626: visible[0..7] */
constexpr int32_t CONTROL_VISIBLE_LAST = 0x626;
constexpr int32_t CONTROL_SERIES_FIRST = 0x63D;   /* 0x63D..0x640: series 3..6 */
constexpr int32_t CONTROL_SERIES_LAST = 0x640;
constexpr int32_t CONTROL_LABEL_UP = 0x641;       /* labelColumn + 1 */
constexpr int32_t CONTROL_LABEL_DOWN = 0x642;     /* labelColumn - 1 */
constexpr int32_t CONTROL_LARGEST_DOWN = 0x643;
constexpr int32_t CONTROL_LARGEST_UP = 0x644;

/* the width of the image 299.0 (0x602BC4) and the factor 1/15 of the x scale (0x602A08) */
const uintptr_t kWidthAddress1C = EXE_ADDRESS(0x00602BC4);
const uintptr_t kLabelScaleAddress = EXE_ADDRESS(0x00602A08);

float FloatAt(uintptr_t address)
{
    return *reinterpret_cast<const float *>(address);
}

/* the click tails (0x56C8A0 with the mode texts, 0x56C9F8 without): a redraw of the panel unless suppressRedraw is set */
void RedrawAfterClick(CPlayerStatisticGraph &graph, bool withModeTexts)
{
    if (graph.suppressRedraw != 0)
        return;
    if (withModeTexts)
        S4R_CPlayerStatisticGraph_SetModeTexts1C();
    CGuiEventHandler::DrawPanel1C();
}

/* msg 0: the init of the panel (see the file comment) */
void Initialise(CPlayerStatisticGraph &graph)
{
    graph.suppressRedraw = 1;
    graph.pixels = nullptr;
    graph.largest = 100.0f;
    graph.playerCount = 0;
    S4R_CPlayerStatisticGraph_RedrawRescaled1C();
    S4R_CPlayerStatisticGraph_RefreshLegend1C();
    graph.xScale = FloatAt(kWidthAddress1C) * FloatAt(kLabelScaleAddress);
    graph.mode = 0;
    graph.series = 0;
    engine::IGuiEngine *const gui = engine::IGuiEngine::Current();
    gui->SelectControl(PANEL_DIALOG, CONTROL_MODE_FIRST, true);
    gui->SelectControl(PANEL_DIALOG, CONTROL_SERIES_FIRST, true);
    gui->SelectControl(PANEL_DIALOG, CONTROL_VISIBLE_FIRST, true);
    graph.suppressRedraw = 0;
    S4R_CPlayerStatisticGraph_SetModeTexts1C();
    CGuiEventHandler::DrawPanel1C();
}

/* msg 3 with the control (low word of wParam); the click sound was already played */
void Click(CPlayerStatisticGraph &graph, int32_t control)
{
    if (control >= CONTROL_MODE_FIRST && control <= CONTROL_MODE_FIRST + 2) {
        graph.mode = control - CONTROL_MODE_FIRST;
        RedrawAfterClick(graph, true);
        return;
    }
    if (control >= CONTROL_VISIBLE_FIRST && control <= CONTROL_VISIBLE_LAST) {
        uint8_t &visible = graph.visible[control - CONTROL_VISIBLE_FIRST];
        graph.rescale = 1;
        visible = (visible == 0) ? 1 : 0;
        RedrawAfterClick(graph, false);
        return;
    }
    if (control >= CONTROL_SERIES_FIRST && control <= CONTROL_SERIES_LAST) {
        graph.rescale = 1;
        graph.series = control - CONTROL_SERIES_FIRST + 3;
        RedrawAfterClick(graph, false);
        return;
    }
    switch (control) {
    case CONTROL_LABEL_UP:
        if (++graph.labelColumn > 15)
            graph.labelColumn = 15;
        CGuiEventHandler::DrawPanel1C();
        break;
    case CONTROL_LABEL_DOWN:
        if (--graph.labelColumn < 0)
            graph.labelColumn = 0;
        CGuiEventHandler::DrawPanel1C();
        break;
    case CONTROL_LARGEST_DOWN:
        graph.ShrinkLargest(S4R_CPlayerStatisticGraph_RedrawRescaled1C);
        break;
    case CONTROL_LARGEST_UP:
        graph.GrowLargest(S4R_CPlayerStatisticGraph_RedrawRescaled1C);
        break;
    default:
        break;
    }
}

} /* namespace */

} /* namespace game::statistics */

/* 0x56C680 (cdecl; msg, wParam, lParam; ret 0; returns al). See the file comment. */
bool game::statistics::CPlayerStatisticGraph::MessageProc1C(int32_t msg, int32_t wParam, int32_t lParam)
{
    if (engine::IEventEngine::Current() == nullptr)
        return false;
    CPlayerStatisticGraph &graph = Panel1C();
    switch (msg) {
    case 0:
        Initialise(graph);
        return true;
    case 1:
        S4R_GuiSound(game::states::dialogproc::Bit16(static_cast<unsigned>(lParam)));
        return true;
    case 3:
        S4R_GuiSound(game::states::dialogproc::SOUND_CLICK);
        Click(graph, static_cast<int32_t>(static_cast<uint32_t>(wParam) & 0xFFFF));
        return true;
    case 8:
        graph.Draw1C();
        game::states::dialogproc::SetTooltipOf(lParam, false);
        return true;
    case 9:
        game::states::dialogproc::SetTooltipOf(lParam, true);
        return true;
    case 10: {
        /* the wheel delta: the signed high word of wParam (signed compares, as the original's cmp ax / jle / jge) */
        const int16_t delta = static_cast<int16_t>(static_cast<uint32_t>(wParam) >> 16);
        if (delta > 10)
            graph.ShrinkLargest(S4R_CPlayerStatisticGraph_RedrawRescaled1C);
        else if (delta < 10)
            graph.GrowLargest(S4R_CPlayerStatisticGraph_RedrawRescaled1C);
        return true;
    }
    case 11:
        CGuiEventHandler::DrawPanel1C();
        return true;
    default:
        return true;
    }
}

/* the hook of 0x56C680 (the global thunk of the declaration in CPlayerStatisticGraph.hpp) */
bool CC_CDECL S4R_CPlayerStatisticGraph_MessageProc1C(int32_t msg, int32_t wParam, int32_t lParam)
{
    const bool result = game::statistics::CPlayerStatisticGraph::MessageProc1C(msg, wParam, lParam);
    S4R_NO_TAIL_JUMP();
    return result;
}
